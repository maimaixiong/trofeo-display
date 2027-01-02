package com.myobd.vm

import androidx.lifecycle.ViewModel
import androidx.lifecycle.viewModelScope
import com.myobd.data.ConnectionState
import com.myobd.data.DiagState
import com.myobd.data.MyObdRepository
import com.myobd.data.SettingsState
import com.myobd.model.AppStatus
import com.myobd.model.CanFrame
import com.myobd.net.SendResult
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.asStateFlow
import kotlinx.coroutines.launch

/**
 * Application-scoped view model: owns the [MyObdRepository] and exposes its
 * state to the Compose UI.
 */
class MainViewModel : ViewModel() {

    private val repository = MyObdRepository(viewModelScope)

    val connectionState: StateFlow<ConnectionState> = repository.connectionState
    val status: StateFlow<AppStatus?> = repository.status
    val frames: StateFlow<List<CanFrame>> = repository.frames
    val diag: StateFlow<DiagState> = repository.diag
    val settings: StateFlow<SettingsState> = repository.settings

    /** Transient feedback (send results) shown as a snack message. */
    private val _message = MutableStateFlow<String?>(null)
    val message: StateFlow<String?> = _message.asStateFlow()

    fun consumeMessage() {
        _message.value = null
    }

    fun connect(host: String) {
        viewModelScope.launch {
            repository.connect(host)
                .onFailure { /* error surfaced through connectionState */ }
        }
    }

    fun disconnect() {
        repository.disconnect()
    }

    fun sendFrame(canUtils: String) {
        viewModelScope.launch {
            val result = repository.sendFrame(canUtils)
            _message.value = when (result) {
                is SendResult.Success -> "Queued ${result.frame}"
                is SendResult.Failure -> "Send failed: ${result.error}"
            }
        }
    }

    // ---- Diag screen ----------------------------------------------------------

    fun readDtc() {
        viewModelScope.launch { repository.readDtc() }
    }

    fun clearDtc() {
        viewModelScope.launch { repository.clearDtc() }
    }

    fun readReadiness() {
        viewModelScope.launch { repository.readReadiness() }
    }

    fun refreshLivePids() {
        viewModelScope.launch { repository.refreshLivePids() }
    }

    fun readVin() {
        viewModelScope.launch { repository.readVin() }
    }

    fun readUdsDid(did: String) {
        viewModelScope.launch { repository.readUdsDid(did) }
    }

    fun securityAccess() {
        viewModelScope.launch { repository.securityAccess() }
    }

    fun clearFrames() {
        repository.clearFrames()
    }

    // ---- Settings screen ------------------------------------------------------

    fun loadSettings() {
        viewModelScope.launch { repository.loadSettings() }
    }

    fun setWifiEdit(mode: String, ssid: String, password: String) {
        repository.setWifiEdit(mode, ssid, password)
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
        repository.setMqttEdit(enabled, broker, portText, username, password, baseTopic, deviceId)
    }

    fun setCanBaudEdit(kbps: Int) {
        repository.setCanBaudEdit(kbps)
    }

    fun setPollEdit(enabled: Boolean, intervalText: String) {
        repository.setPollEdit(enabled, intervalText)
    }

    fun saveWifi(mode: String, ssid: String, password: String) {
        viewModelScope.launch { repository.saveWifi(mode, ssid, password) }
    }

    fun saveMqtt(
        enabled: Boolean,
        broker: String,
        portText: String,
        username: String,
        password: String,
        baseTopic: String,
        deviceId: String,
    ) {
        viewModelScope.launch {
            repository.saveMqtt(enabled, broker, portText, username, password, baseTopic, deviceId)
        }
    }

    fun saveCanBaud(kbps: Int) {
        viewModelScope.launch { repository.saveCanBaud(kbps) }
    }

    fun applyPoll(intervalText: String, enable: Boolean) {
        viewModelScope.launch { repository.applyPoll(intervalText, enable) }
    }

    override fun onCleared() {
        repository.disconnect()
        super.onCleared()
    }
}
