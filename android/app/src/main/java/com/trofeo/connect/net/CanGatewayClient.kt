package com.trofeo.connect.net

import com.trofeo.connect.model.AppStatus
import com.trofeo.connect.model.CanFrame
import com.trofeo.connect.model.StatusParser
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
 * HTTP client for the wifi_can gateway: `/api/status`, `/api/frames`, `/api/send`.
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

    private fun ensureOk(response: Response, what: String) {
        if (!response.isSuccessful) {
            throw IllegalStateException("GET /api/$what failed: HTTP ${response.code}")
        }
    }

    private fun extractError(text: String): String? =
        Regex("\"error\":\"([^\"]*)\"").find(text)?.groupValues?.get(1)
}
