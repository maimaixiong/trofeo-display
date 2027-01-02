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
 * Settings screen state: the board's current configuration, the editable
 * field values, and busy/message handling (mirrors [DiagState]).
 */
data class SettingsState(
    val busy: Boolean = false,
    /** Whether the current values have been loaded from the board. */
    val loaded: Boolean = false,
    // ---- Current values from the board (null until loaded) -----------------
    /** Wi-Fi mode, `sta` or `ap`. */
    val wifiMode: String? = null,
    val wifiSsid: String? = null,
    val wifiIp: String? = null,
    val wifiConnected: Boolean = false,
    val wifiOverride: Boolean = false,
    val mqttEnabled: Boolean = false,
    val mqttBroker: String = "",
    val mqttPort: Int = 0,
    val mqttUsername: String = "",
    val mqttBaseTopic: String = "",
    val mqttDeviceId: String = "",
    val mqttConnected: Boolean = false,
    /** CAN baud rate in kbps. */
    val canBaud: Int? = null,
    val pollEnabled: Boolean = false,
    val pollInterval: Int = 0,
    // ---- Editable field values (prefilled from the current values) ---------
    val editWifiMode: String = "sta",
    val editWifiSsid: String = "",
    val editWifiPassword: String = "",
    val editMqttEnabled: Boolean = false,
    val editMqttBroker: String = "",
    /** Kept as text so the field tolerates in-progress input. */
    val editMqttPort: String = "1883",
    val editMqttUsername: String = "",
    /** Never returned by the board; only sent on save. */
    val editMqttPassword: String = "",
    val editMqttBaseTopic: String = "myobd",
    val editMqttDeviceId: String = "myobd",
    val editCanBaud: Int = 500,
    val editPollEnabled: Boolean = true,
    val editPollInterval: String = "200",
    /** Last outcome or error message, shown on the Settings screen. */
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
        /** Wait before reloading settings after a save that reboots the board. */
        private const val RESTART_SETTLE_MS = 7000L
        /** Allowed OBD poll interval bounds, in milliseconds. */
        val POLL_INTERVAL_RANGE = 0..10000

        /** CAN baud rates the firmware accepts, in kbps. */
        val CAN_BAUD_RATES = listOf(125, 250, 500, 1000)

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

    private val _settings = MutableStateFlow(SettingsState())
    val settings: StateFlow<SettingsState> = _settings.asStateFlow()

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
        _settings.value = SettingsState()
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
        _settings.value = SettingsState()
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

    // ---- Settings screen -----------------------------------------------------

    /** GETs all four config endpoints and prefills the edit fields. */
    suspend fun loadSettings() {
        val client = canClient
            ?: return setSettingsMessage("not connected to the OBD gateway", isError = true)
        _settings.value = _settings.value.copy(busy = true, message = null, messageIsError = false)
        try {
            val wifi = client.fetchWifi()
            val mqtt = client.fetchMqtt()
            val canBaud = client.fetchCanBaud()
            val poll = client.fetchPoll()
            _settings.value = _settings.value.copy(
                busy = false,
                loaded = true,
                wifiMode = wifi.mode,
                wifiSsid = wifi.ssid,
                wifiIp = wifi.ip,
                wifiConnected = wifi.connected,
                wifiOverride = wifi.override,
                mqttEnabled = mqtt.enabled,
                mqttBroker = mqtt.broker,
                mqttPort = mqtt.port,
                mqttUsername = mqtt.username,
                mqttBaseTopic = mqtt.baseTopic,
                mqttDeviceId = mqtt.deviceId,
                mqttConnected = mqtt.connected,
                canBaud = canBaud,
                pollEnabled = poll.enabled,
                pollInterval = poll.intervalMs,
                editWifiMode = wifi.mode.ifEmpty { "sta" },
                editWifiSsid = wifi.ssid,
                editMqttEnabled = mqtt.enabled,
                editMqttBroker = mqtt.broker,
                editMqttPort = mqtt.port.toString(),
                editMqttUsername = mqtt.username,
                editMqttBaseTopic = mqtt.baseTopic,
                editMqttDeviceId = mqtt.deviceId,
                editCanBaud = canBaud,
                editPollEnabled = poll.enabled,
                editPollInterval = poll.intervalMs.toString(),
                message = null,
                messageIsError = false,
            )
        } catch (e: Exception) {
            setSettingsMessage(e.message ?: "could not load settings", isError = true)
        }
    }

    /** Saves Wi-Fi settings; the board reboots, so settings reload afterwards. */
    suspend fun saveWifi(mode: String, ssid: String, password: String) {
        saveAndReload("Wi-Fi", "could not save Wi-Fi settings") {
            it.setWifi(mode, ssid, password)
        }
    }

    /** Saves MQTT settings; the board reboots, so settings reload afterwards. */
    suspend fun saveMqtt(
        enabled: Boolean,
        broker: String,
        portText: String,
        username: String,
        password: String,
        baseTopic: String,
        deviceId: String,
    ) {
        val port = portText.trim().toIntOrNull()
        if (port == null || port !in 1..65535) {
            return setSettingsMessage("Port must be a number between 1 and 65535", isError = true)
        }
        saveAndReload("MQTT", "could not save MQTT settings") {
            it.setMqtt(enabled, broker, port, username, password, baseTopic, deviceId)
        }
    }

    /** Saves the CAN baud rate; the board reboots, so settings reload afterwards. */
    suspend fun saveCanBaud(kbps: Int) {
        if (kbps !in CAN_BAUD_RATES) {
            return setSettingsMessage("Unsupported baud rate: $kbps kbps", isError = true)
        }
        saveAndReload("CAN baud", "could not save CAN baud rate") {
            it.setCanBaud(kbps)
        }
    }

    /** Applies OBD poll settings at runtime; no reboot involved. */
    suspend fun applyPoll(intervalText: String, enable: Boolean) {
        val client = canClient
            ?: return setSettingsMessage("not connected to the OBD gateway", isError = true)
        val intervalMs = intervalText.trim().toIntOrNull()
        if (intervalMs == null || intervalMs !in POLL_INTERVAL_RANGE) {
            return setSettingsMessage(
                "Interval must be a number between 0 and 10000 ms",
                isError = true,
            )
        }
        _settings.value = _settings.value.copy(busy = true, message = null, messageIsError = false)
        try {
            val result = client.setPoll(intervalMs, enable)
            _settings.value = _settings.value.copy(
                busy = false,
                pollEnabled = result.enabled,
                pollInterval = result.intervalMs,
                message = "Polling applied",
                messageIsError = false,
            )
        } catch (e: Exception) {
            setSettingsMessage(e.message ?: "could not apply poll settings", isError = true)
        }
    }

    /** Shared flow for saves that make the board reboot: ack, message, delayed reload. */
    private suspend fun saveAndReload(
        what: String,
        failureMessage: String,
        save: suspend (CanGatewayClient) -> Boolean,
    ) {
        val client = canClient
            ?: return setSettingsMessage("not connected to the OBD gateway", isError = true)
        _settings.value = _settings.value.copy(busy = true, message = null, messageIsError = false)
        try {
            save(client)
            // The ack arrived; the board is rebooting and the connection will drop.
            _settings.value = _settings.value.copy(
                busy = false,
                message = "Saved — the gateway is restarting…",
                messageIsError = false,
            )
            delay(RESTART_SETTLE_MS)
            loadSettings()
        } catch (e: Exception) {
            setSettingsMessage(e.message ?: failureMessage, isError = true)
        }
    }

    fun setWifiEdit(mode: String, ssid: String, password: String) {
        _settings.value = _settings.value.copy(
            editWifiMode = mode,
            editWifiSsid = ssid,
            editWifiPassword = password,
        )
    }

    fun setMqttEdit(
        enabled: Boolean,
        broker: String,
        portText: String,
        username: String,
        password: String,
        baseTopic: String,
        deviceId: String,
    ) {
        _settings.value = _settings.value.copy(
            editMqttEnabled = enabled,
            editMqttBroker = broker,
            editMqttPort = portText,
            editMqttUsername = username,
            editMqttPassword = password,
            editMqttBaseTopic = baseTopic,
            editMqttDeviceId = deviceId,
        )
    }

    fun setCanBaudEdit(kbps: Int) {
        _settings.value = _settings.value.copy(editCanBaud = kbps)
    }

    fun setPollEdit(enabled: Boolean, intervalText: String) {
        _settings.value = _settings.value.copy(
            editPollEnabled = enabled,
            editPollInterval = intervalText,
        )
    }

    private fun setSettingsMessage(message: String, isError: Boolean) {
        _settings.value = _settings.value.copy(
            busy = false,
            message = message,
            messageIsError = isError,
        )
    }
}
