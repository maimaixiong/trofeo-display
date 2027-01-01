package com.myobd.data

import com.myobd.model.AppStatus
import com.myobd.model.CanFrame
import com.myobd.model.ObdPidValue
import com.myobd.model.UdsDidResult
import com.myobd.net.CanGatewayClient
import com.myobd.net.SendResult
import kotlinx.coroutines.CancellationException
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.Job
import kotlinx.coroutines.delay
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.asStateFlow
import kotlinx.coroutines.launch

/** Connection lifecycle shown on the connection screen. */
sealed interface ConnectionState {
    data object Disconnected : ConnectionState
    data object Connecting : ConnectionState
    data class Connected(val host: String) : ConnectionState
    data class Error(val message: String) : ConnectionState
}

/** On-demand diagnostic state shown on the Diag screen. */
data class DiagState(
    val busy: Boolean = false,
    /** Trouble codes from the last read; null until the first read. */
    val dtcs: List<String>? = null,
    /** Emissions monitor bitmap from the last read; null until the first read. */
    val monitors: String? = null,
    /** VIN from the last `/api/vin` read; null until read. */
    val vin: String? = null,
    /** Last UDS ReadDataByIdentifier result; null until read. */
    val udsDid: UdsDidResult? = null,
    /** Last UDS SecurityAccess outcome; null until run. */
    val udsUnlocked: Boolean? = null,
    /** Latest extra-PID values, keyed by PID text (e.g. `04`). */
    val livePids: Map<String, ObdPidValue> = emptyMap(),
    /** Last outcome or error message, shown on the Diag screen. */
    val message: String? = null,
    /** Whether [message] describes a failure rather than an outcome. */
    val messageIsError: Boolean = false,
)

/**
 * Owns the active OBD gateway connection and the client that talks to it.
 *
 * The repository is created once per app session and kept alive by the
 * [com.myobd.vm.MainViewModel]; it cancels its polling jobs on
 * [disconnect].
 */
class MyObdRepository(private val scope: CoroutineScope) {

    companion object {
        const val DEFAULT_CAN_HTTP_PORT = 80
        const val MAX_FRAME_HISTORY = 250
        private const val POLL_INTERVAL_MS = 500L

        /** Extra PIDs queried on demand from the Diag screen. */
        val EXTRA_DIAG_PIDS = listOf("04", "11", "0F", "2F")
    }

    private val _connectionState = MutableStateFlow<ConnectionState>(ConnectionState.Disconnected)
    val connectionState: StateFlow<ConnectionState> = _connectionState.asStateFlow()

    private val _status = MutableStateFlow<AppStatus?>(null)
    val status: StateFlow<AppStatus?> = _status.asStateFlow()

    private val _frames = MutableStateFlow<List<CanFrame>>(emptyList())
    val frames: StateFlow<List<CanFrame>> = _frames.asStateFlow()

    private val _diag = MutableStateFlow(DiagState())
    val diag: StateFlow<DiagState> = _diag.asStateFlow()

    private var canClient: CanGatewayClient? = null
    private var pollingJob: Job? = null
    private var lastSeq: Long = 0

    /** Split `host` or `host:port` into its parts, applying [defaultPort]. */
    private fun splitHostPort(raw: String, defaultPort: Int): Pair<String, Int> {
        val text = raw.trim()
        val idx = text.lastIndexOf(':')
        return if (idx > 0 && idx < text.length - 1 && text.substring(idx + 1).all(Char::isDigit)) {
            text.substring(0, idx) to (text.substring(idx + 1).toIntOrNull() ?: defaultPort)
        } else {
            text to defaultPort
        }
    }

    /**
     * Connect to the OBD gateway at [rawHost]. Returns success or a user-facing
     * error message; on success [connectionState] becomes [ConnectionState.Connected].
     */
    suspend fun connect(rawHost: String): Result<Unit> {
        disconnect()
        _connectionState.value = ConnectionState.Connecting
        _status.value = null
        _frames.value = emptyList()
        _diag.value = DiagState()
        lastSeq = 0

        return try {
            val (host, port) = splitHostPort(rawHost, DEFAULT_CAN_HTTP_PORT)
            val client = CanGatewayClient("http://$host:$port")
            // Probe with a status call so a wrong host fails fast.
            client.fetchStatus()
            canClient = client
            _connectionState.value = ConnectionState.Connected(host)
            startCanPolling()
            Result.success(Unit)
        } catch (e: Exception) {
            closeClients()
            _connectionState.value = ConnectionState.Error(e.message ?: "could not reach the device")
            Result.failure(e)
        }
    }

    fun disconnect() {
        pollingJob?.cancel()
        pollingJob = null
        closeClients()
        _status.value = null
        _frames.value = emptyList()
        _diag.value = DiagState()
        lastSeq = 0
        _connectionState.value = ConnectionState.Disconnected
    }

    private fun closeClients() {
        canClient = null
    }

    // ---- OBD gateway polling -------------------------------------------------

    private fun startCanPolling() {
        pollingJob?.cancel()
        pollingJob = scope.launch(Dispatchers.Default) {
            while (true) {
                val client = canClient ?: break
                launch {
                    runCatching { client.fetchStatus() }
                        .onSuccess { _status.value = it }
                }
                launch {
                    runCatching { client.fetchFrames(lastSeq) }
                        .onSuccess { newFrames ->
                            if (newFrames.isNotEmpty()) {
                                lastSeq = newFrames.last().seq
                                val merged = _frames.value + newFrames
                                _frames.value =
                                    if (merged.size > MAX_FRAME_HISTORY) {
                                        merged.subList(merged.size - MAX_FRAME_HISTORY, merged.size)
                                    } else {
                                        merged
                                    }
                            }
                        }
                }
                delay(POLL_INTERVAL_MS)
            }
        }
    }

    suspend fun sendFrame(canUtils: String): SendResult {
        val client = canClient ?: return SendResult.Failure("not connected to the OBD gateway")
        return client.sendFrame(canUtils)
    }

    // ---- Diag screen on-demand queries ---------------------------------------

    suspend fun readDtc() {
        val client = canClient ?: return setDiagMessage("not connected to the OBD gateway", isError = true)
        _diag.value = _diag.value.copy(busy = true, message = null, messageIsError = false)
        try {
            val report = client.fetchDtc()
            _diag.value = _diag.value.copy(dtcs = report.dtcs, busy = false)
        } catch (e: Exception) {
            setDiagMessage(e.message ?: "could not read trouble codes", isError = true)
        }
    }

    suspend fun clearDtc() {
        val client = canClient ?: return setDiagMessage("not connected to the OBD gateway", isError = true)
        _diag.value = _diag.value.copy(busy = true, message = null, messageIsError = false)
        try {
            client.clearDtc()
            _diag.value = _diag.value.copy(
                busy = false,
                dtcs = emptyList(),
                message = "Trouble codes cleared",
                messageIsError = false,
            )
        } catch (e: Exception) {
            setDiagMessage(e.message ?: "could not clear trouble codes", isError = true)
        }
    }

    suspend fun readReadiness() {
        val client = canClient ?: return setDiagMessage("not connected to the OBD gateway", isError = true)
        _diag.value = _diag.value.copy(busy = true, message = null, messageIsError = false)
        try {
            val report = client.fetchReadiness()
            _diag.value = _diag.value.copy(monitors = report.monitors, busy = false)
        } catch (e: Exception) {
            setDiagMessage(e.message ?: "could not read emissions readiness", isError = true)
        }
    }

    /** Queries all [EXTRA_DIAG_PIDS]; keeps the values that succeeded and reports the first error. */
    suspend fun refreshLivePids() {
        val client = canClient ?: return setDiagMessage("not connected to the OBD gateway", isError = true)
        _diag.value = _diag.value.copy(busy = true, message = null, messageIsError = false)
        val results = LinkedHashMap<String, ObdPidValue>()
        var firstError: String? = null
        for (pid in EXTRA_DIAG_PIDS) {
            try {
                results[pid] = client.fetchObdPid(pid)
            } catch (e: CancellationException) {
                throw e
            } catch (e: Exception) {
                if (firstError == null) firstError = e.message ?: "PID $pid query failed"
            }
        }
        _diag.value = _diag.value.copy(livePids = results, busy = false)
        if (firstError != null) {
            setDiagMessage(firstError, isError = true)
        }
    }

    private fun setDiagMessage(message: String, isError: Boolean) {
        _diag.value = _diag.value.copy(busy = false, message = message, messageIsError = isError)
    }

    suspend fun readVin() {
        val client = canClient ?: return setDiagMessage("not connected to the OBD gateway", isError = true)
        _diag.value = _diag.value.copy(busy = true, message = null, messageIsError = false)
        try {
            val vin = client.fetchVin()
            _diag.value = _diag.value.copy(vin = vin, busy = false)
        } catch (e: Exception) {
            setDiagMessage(e.message ?: "could not read VIN", isError = true)
        }
    }

    suspend fun readUdsDid(did: String) {
        val client = canClient ?: return setDiagMessage("not connected to the OBD gateway", isError = true)
        _diag.value = _diag.value.copy(busy = true, message = null, messageIsError = false)
        try {
            val result = client.fetchUdsDid(did)
            _diag.value = _diag.value.copy(udsDid = result, busy = false)
        } catch (e: Exception) {
            setDiagMessage(e.message ?: "could not read UDS DID", isError = true)
        }
    }

    suspend fun securityAccess() {
        val client = canClient ?: return setDiagMessage("not connected to the OBD gateway", isError = true)
        _diag.value = _diag.value.copy(busy = true, message = null, messageIsError = false)
        try {
            val unlocked = client.securityAccess()
            _diag.value = _diag.value.copy(udsUnlocked = unlocked, busy = false)
        } catch (e: Exception) {
            setDiagMessage(e.message ?: "UDS security access failed", isError = true)
        }
    }

    fun clearFrames() {
        _frames.value = emptyList()
        lastSeq = 0
    }
}
