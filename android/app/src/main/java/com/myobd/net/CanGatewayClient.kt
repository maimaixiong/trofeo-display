package com.myobd.net

import com.myobd.model.AppStatus
import com.myobd.model.CanFrame
import com.myobd.model.DtcReport
import com.myobd.model.ObdPidValue
import com.myobd.model.ReadinessReport
import com.myobd.model.StatusParser
import com.myobd.model.UdsDidResult
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.withContext
import okhttp3.MediaType.Companion.toMediaType
import okhttp3.OkHttpClient
import okhttp3.Request
import okhttp3.RequestBody.Companion.toRequestBody
import okhttp3.Response
import java.util.concurrent.TimeUnit

/** Result of a `/api/send` call. */
sealed class SendResult {
    data class Success(val frame: String) : SendResult()
    data class Failure(val error: String) : SendResult()
}

/**
 * HTTP client for the wifi_can gateway: `/api/status`, `/api/frames`, `/api/send`
 * and the on-demand OBD diagnostic endpoints (`/api/obd`, `/api/dtc`,
 * `/api/dtc/clear`, `/api/readiness`).
 *
 * All calls are blocking OkHttp requests wrapped in [withContext] so they can be
 * invoked from coroutines on the main dispatcher.
 */
class CanGatewayClient(
    private val baseUrl: String,
    private val client: OkHttpClient = defaultClient(),
) {

    companion object {
        fun defaultClient(): OkHttpClient = OkHttpClient.Builder()
            .connectTimeout(4, TimeUnit.SECONDS)
            .readTimeout(4, TimeUnit.SECONDS)
            .writeTimeout(4, TimeUnit.SECONDS)
            .retryOnConnectionFailure(false)
            .build()
    }

    suspend fun fetchStatus(): AppStatus = withContext(Dispatchers.IO) {
        val request = Request.Builder().url("$baseUrl/api/status").get().build()
        client.newCall(request).execute().use { response ->
            ensureOk(response, "status")
            StatusParser.parseStatus(response.body?.string().orEmpty())
        }
    }

    suspend fun fetchFrames(afterSeq: Long): List<CanFrame> = withContext(Dispatchers.IO) {
        val request = Request.Builder()
            .url("$baseUrl/api/frames?after=$afterSeq")
            .get()
            .build()
        client.newCall(request).execute().use { response ->
            ensureOk(response, "frames")
            StatusParser.parseFrames(response.body?.string().orEmpty())
        }
    }

    suspend fun sendFrame(canUtils: String): SendResult = withContext(Dispatchers.IO) {
        val body = canUtils.toRequestBody("text/plain".toMediaType())
        val request = Request.Builder().url("$baseUrl/api/send").post(body).build()
        try {
            client.newCall(request).execute().use { response ->
                val text = response.body?.string().orEmpty()
                // The firmware answers 200 with {"ok":true,...}; errors come as 4xx/5xx.
                if (!response.isSuccessful) {
                    val error = extractError(text) ?: "HTTP ${response.code}"
                    return@use SendResult.Failure(error)
                }
                if (text.contains("\"ok\":true")) {
                    val frame = Regex("\"frame\":\"([^\"]*)\"").find(text)?.groupValues?.get(1)
                    SendResult.Success(frame ?: canUtils)
                } else {
                    SendResult.Failure(extractError(text) ?: "unexpected response")
                }
            }
        } catch (e: Exception) {
            SendResult.Failure(e.message ?: "network error")
        }
    }

    // ---- On-demand OBD diagnostics ------------------------------------------

    /** Queries a single PID, e.g. `pid = "0C"`. Throws on errors/timeouts. */
    suspend fun fetchObdPid(pid: String): ObdPidValue = withContext(Dispatchers.IO) {
        val request = Request.Builder().url("$baseUrl/api/obd?pid=$pid").get().build()
        client.newCall(request).execute().use { response ->
            val text = response.body?.string().orEmpty()
            ensureOk(response, text, "obd")
            StatusParser.parseObdPid(text)
        }
    }

    /** Reads stored trouble codes. Throws on errors/timeouts. */
    suspend fun fetchDtc(): DtcReport = withContext(Dispatchers.IO) {
        val request = Request.Builder().url("$baseUrl/api/dtc").get().build()
        client.newCall(request).execute().use { response ->
            val text = response.body?.string().orEmpty()
            ensureOk(response, text, "dtc")
            StatusParser.parseDtc(text)
        }
    }

    /** Clears stored trouble codes. Throws on errors/timeouts. */
    suspend fun clearDtc() = withContext(Dispatchers.IO) {
        val body = "".toRequestBody("text/plain".toMediaType())
        val request = Request.Builder().url("$baseUrl/api/dtc/clear").post(body).build()
        client.newCall(request).execute().use { response ->
            val text = response.body?.string().orEmpty()
            ensureOk(response, text, "dtc/clear")
            if (!text.contains("\"ok\":true")) {
                throw IllegalStateException(extractError(text) ?: "unexpected response")
            }
        }
    }

    /** Reads the emissions readiness monitors. Throws on errors/timeouts. */
    suspend fun fetchReadiness(): ReadinessReport = withContext(Dispatchers.IO) {
        val request = Request.Builder().url("$baseUrl/api/readiness").get().build()
        client.newCall(request).execute().use { response ->
            val text = response.body?.string().orEmpty()
            ensureOk(response, text, "readiness")
            StatusParser.parseReadiness(text)
        }
    }

    // ---- VIN / UDS ----------------------------------------------------------

    /** Reads the VIN (OBD service 09 over ISO-TP). Throws on errors/timeouts. */
    suspend fun fetchVin(): String = withContext(Dispatchers.IO) {
        val request = Request.Builder().url("$baseUrl/api/vin").get().build()
        client.newCall(request).execute().use { response ->
            val text = response.body?.string().orEmpty()
            ensureOk(response, text, "vin")
            StatusParser.parseVin(text)
        }
    }

    /** UDS ReadDataByIdentifier (0x22) for one DID, e.g. `F190`. */
    suspend fun fetchUdsDid(did: String): UdsDidResult = withContext(Dispatchers.IO) {
        val request = Request.Builder().url("$baseUrl/api/uds/did?did=$did").get().build()
        client.newCall(request).execute().use { response ->
            val text = response.body?.string().orEmpty()
            ensureOk(response, text, "uds/did")
            StatusParser.parseUdsDid(text)
        }
    }

    /** UDS SecurityAccess (0x27) requestSeed/sendKey handshake. */
    suspend fun securityAccess(): Boolean = withContext(Dispatchers.IO) {
        val body = "".toRequestBody("text/plain".toMediaType())
        val request = Request.Builder().url("$baseUrl/api/uds/security").post(body).build()
        client.newCall(request).execute().use { response ->
            val text = response.body?.string().orEmpty()
            ensureOk(response, text, "uds/security")
            StatusParser.parseUdsSecurity(text)
        }
    }

    private fun ensureOk(response: Response, what: String) {
        if (!response.isSuccessful) {
            throw IllegalStateException("GET /api/$what failed: HTTP ${response.code}")
        }
    }

    /** Like [ensureOk] but prefers the body's `error` text (e.g. OBD timeouts). */
    private fun ensureOk(response: Response, text: String, what: String) {
        if (!response.isSuccessful) {
            throw IllegalStateException(extractError(text) ?: "HTTP ${response.code} on /api/$what")
        }
    }

    private fun extractError(text: String): String? =
        Regex("\"error\":\"([^\"]*)\"").find(text)?.groupValues?.get(1)
}
