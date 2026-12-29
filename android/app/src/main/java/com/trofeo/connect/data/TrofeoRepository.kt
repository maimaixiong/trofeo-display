package com.trofeo.connect.data

import com.trofeo.connect.model.AppStatus
import com.trofeo.connect.model.CanFrame
import com.trofeo.connect.model.DeviceType
import com.trofeo.connect.model.DisplayInfo
import com.trofeo.connect.model.NativeFrameEncoder
import com.trofeo.connect.net.CanGatewayClient
import com.trofeo.connect.net.SendResult
import com.trofeo.connect.net.TdofClient
import com.trofeo.connect.net.TdofException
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
    data class Connected(val deviceType: DeviceType, val host: String) : ConnectionState
    data class Error(val message: String) : ConnectionState
}

/**
 * Owns the active device connection and the clients that talk to it.
 *
 * The repository is created once per app session and kept alive by the
 * [com.trofeo.connect.vm.MainViewModel]; it cancels its polling jobs on
 * [disconnect].
 */
class TrofeoRepository(private val scope: CoroutineScope) {

    companion object {
        const val DEFAULT_CAN_HTTP_PORT = 80
        const val DEFAULT_DISPLAY_PORT = 5410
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
    private var tdofClient: TdofClient? = null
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
     * Connect to [rawHost] as [deviceType]. Returns success or a user-facing
     * error message; on success [connectionState] becomes [ConnectionState.Connected].
     */
    suspend fun connect(deviceType: DeviceType, rawHost: String): Result<Unit> {
        disconnect()
        _connectionState.value = ConnectionState.Connecting
        _status.value = null
        _frames.value = emptyList()
        lastSeq = 0

        return try {
            when (deviceType) {
                DeviceType.CAN_GATEWAY -> {
                    val (host, port) = splitHostPort(rawHost, DEFAULT_CAN_HTTP_PORT)
                    val client = CanGatewayClient("http://$host:$port")
                    // Probe with a status call so a wrong host fails fast.
                    client.fetchStatus()
                    canClient = client
                    _connectionState.value = ConnectionState.Connected(deviceType, host)
                    startCanPolling()
                }

                DeviceType.DISPLAY_BRIDGE -> {
                    val (host, port) = splitHostPort(rawHost, DEFAULT_DISPLAY_PORT)
                    val client = TdofClient(host, port)
                    client.connect()
                    // A PING proves the bridge is reachable and the screen answers.
                    client.ping()
                    tdofClient = client
                    _connectionState.value = ConnectionState.Connected(deviceType, host)
                }
            }
            Result.success(Unit)
        } catch (e: Exception) {
            closeClients()
            val message = when (e) {
                is TdofException -> e.message ?: "device error"
                else -> e.message ?: "could not reach the device"
            }
            _connectionState.value = ConnectionState.Error(message)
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
        runCatching { tdofClient?.close() }
        tdofClient = null
        canClient = null
    }

    // ---- CAN gateway polling -------------------------------------------------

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
        val client = canClient ?: return SendResult.Failure("not connected to a CAN gateway")
        return client.sendFrame(canUtils)
    }

    fun clearFrames() {
        _frames.value = emptyList()
        lastSeq = 0
    }

    // ---- Display bridge actions --------------------------------------------

    suspend fun displayPing(): String = requireTdof().ping()

    suspend fun displayInfo(): DisplayInfo = requireTdof().info()

    suspend fun displaySetBrightness(duty: Int) = requireTdof().setBrightness(duty)

    suspend fun displayTestPattern(animate: Boolean) = requireTdof().testPattern(animate)

    suspend fun displayFill(rgb565: Int) = requireTdof().fill(rgb565)

    /**
     * Encode the built-in test pattern into a native RGB565 framebuffer and push
     * it with FRAME_RAW. Returns a short status line for the UI.
     */
    suspend fun streamTestFrame(rotate180: Boolean): String {
        val client = requireTdof()
        val info = client.info()
        val pixels = TestFrame.argb()
        val native = NativeFrameEncoder.encode(pixels, info.framebufferWidth, rotate180)
        client.sendRawFrame(native, waitVsync = true, hold = true)
        val angle = if (rotate180) "180°" else "0°"
        return "Sent ${native.size / 1024} KiB frame " +
            "(${info.width}x${info.height}, stride ${info.framebufferWidth}, $angle)"
    }

    private fun requireTdof(): TdofClient =
        tdofClient ?: throw TdofException("not connected to a display bridge")
}
