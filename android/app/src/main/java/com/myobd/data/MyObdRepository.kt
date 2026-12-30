package com.myobd.data

import com.myobd.model.AppStatus
import com.myobd.model.CanFrame
import com.myobd.net.CanGatewayClient
import com.myobd.net.SendResult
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
    }

    private val _connectionState = MutableStateFlow<ConnectionState>(ConnectionState.Disconnected)
    val connectionState: StateFlow<ConnectionState> = _connectionState.asStateFlow()

    private val _status = MutableStateFlow<AppStatus?>(null)
    val status: StateFlow<AppStatus?> = _status.asStateFlow()

    private val _frames = MutableStateFlow<List<CanFrame>>(emptyList())
    val frames: StateFlow<List<CanFrame>> = _frames.asStateFlow()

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

    fun clearFrames() {
        _frames.value = emptyList()
        lastSeq = 0
    }
}