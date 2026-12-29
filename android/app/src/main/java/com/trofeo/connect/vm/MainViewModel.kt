package com.trofeo.connect.vm

import androidx.lifecycle.ViewModel
import androidx.lifecycle.viewModelScope
import com.trofeo.connect.data.ConnectionState
import com.trofeo.connect.data.TrofeoRepository
import com.trofeo.connect.model.AppStatus
import com.trofeo.connect.model.CanFrame
import com.trofeo.connect.model.DeviceType
import com.trofeo.connect.model.DisplayInfo
import com.trofeo.connect.net.SendResult
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.asStateFlow
import kotlinx.coroutines.launch

/**
 * Application-scoped view model: owns the [TrofeoRepository] and exposes its
 * state to the Compose UI.
 */
class MainViewModel : ViewModel() {

    private val repository = TrofeoRepository(viewModelScope)

    val connectionState: StateFlow<ConnectionState> = repository.connectionState
    val status: StateFlow<AppStatus?> = repository.status
    val frames: StateFlow<List<CanFrame>> = repository.frames

    /** Transient feedback (send results, display errors) shown as a snack message. */
    private val _message = MutableStateFlow<String?>(null)
    val message: StateFlow<String?> = _message.asStateFlow()

    fun consumeMessage() {
        _message.value = null
    }

    fun connect(deviceType: DeviceType, host: String) {
        viewModelScope.launch {
            repository.connect(deviceType, host)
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

    fun clearFrames() {
        repository.clearFrames()
    }

    fun displayPing() = runDisplayAction { repository.displayPing().let { "Firmware $it" } }

    fun displayInfo() = runDisplayAction {
        val info = repository.displayInfo()
        "Display ${info.width}x${info.height}, ${info.brightness}%, ${info.fps} FPS"
    }

    fun displaySetBrightness(duty: Int) = runDisplayAction {
        repository.displaySetBrightness(duty)
        "Brightness $duty%"
    }

    fun displayTestPattern(animate: Boolean) = runDisplayAction {
        repository.displayTestPattern(animate)
        if (animate) "Test pattern (animated)" else "Test pattern"
    }

    fun displayFill(rgb565: Int) = runDisplayAction {
        repository.displayFill(rgb565)
        "Fill sent"
    }

    fun streamTestFrame(rotate180: Boolean) = runDisplayAction {
        repository.streamTestFrame(rotate180)
    }

    private fun runDisplayAction(block: suspend () -> String) {
        viewModelScope.launch {
            _message.value = runCatching { block() }
                .getOrElse { it.message ?: "device error" }
        }
    }

    override fun onCleared() {
        repository.disconnect()
        super.onCleared()
    }
}
