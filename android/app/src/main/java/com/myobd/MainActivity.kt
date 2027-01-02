package com.myobd

import android.os.Bundle
import androidx.activity.ComponentActivity
import androidx.activity.compose.setContent
import androidx.activity.enableEdgeToEdge
import androidx.activity.viewModels
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.padding
import androidx.compose.material.icons.Icons
import androidx.compose.material.icons.filled.Build
import androidx.compose.material.icons.filled.Close
import androidx.compose.material.icons.filled.Dashboard
import androidx.compose.material.icons.filled.List
import androidx.compose.material.icons.filled.Send
import androidx.compose.material.icons.filled.Settings
import androidx.compose.material3.ExperimentalMaterial3Api
import androidx.compose.material3.Icon
import androidx.compose.material3.IconButton
import androidx.compose.material3.NavigationBar
import androidx.compose.material3.NavigationBarItem
import androidx.compose.material3.Scaffold
import androidx.compose.material3.SnackbarHost
import androidx.compose.material3.SnackbarHostState
import androidx.compose.material3.Text
import androidx.compose.material3.TopAppBar
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableIntStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Modifier
import androidx.compose.ui.Alignment
import androidx.lifecycle.compose.collectAsStateWithLifecycle
import com.myobd.data.ConnectionState
import com.myobd.ui.ConnectionScreen
import com.myobd.ui.can.CanDashboardScreen
import com.myobd.ui.can.CanLogScreen
import com.myobd.ui.can.DiagScreen
import com.myobd.ui.can.SendFrameScreen
import com.myobd.ui.SettingsScreen
import com.myobd.ui.theme.MyObdTheme
import com.myobd.vm.MainViewModel

class MainActivity : ComponentActivity() {

    private val viewModel: MainViewModel by viewModels()

    override fun onCreate(savedInstanceState: Bundle?) {
        enableEdgeToEdge()
        super.onCreate(savedInstanceState)
        setContent {
            MyObdTheme {
                val connectionState by viewModel.connectionState.collectAsStateWithLifecycle()
                val message by viewModel.message.collectAsStateWithLifecycle()
                val snackbarHostState = remember { SnackbarHostState() }

                LaunchedEffect(message) {
                    val text = message
                    if (!text.isNullOrBlank()) {
                        snackbarHostState.showSnackbar(text)
                        viewModel.consumeMessage()
                    }
                }

                Box(Modifier.fillMaxSize()) {
                    when (connectionState) {
                        is ConnectionState.Connected -> CanConnectedContent(viewModel)

                        else -> ConnectionScreen(
                            connectionState = connectionState,
                            onConnect = { host -> viewModel.connect(host) },
                        )
                    }
                    SnackbarHost(
                        hostState = snackbarHostState,
                        modifier = Modifier.align(Alignment.BottomCenter),
                    )
                }
            }
        }
    }
}

@Composable
@OptIn(ExperimentalMaterial3Api::class)
private fun CanConnectedContent(viewModel: MainViewModel) {
    val status by viewModel.status.collectAsStateWithLifecycle()
    val frames by viewModel.frames.collectAsStateWithLifecycle()
    val diag by viewModel.diag.collectAsStateWithLifecycle()
    val settings by viewModel.settings.collectAsStateWithLifecycle()
    var selectedTab by remember { mutableIntStateOf(0) }

    Scaffold(
        topBar = {
            TopAppBar(
                title = { Text("myOBD ${BuildConfig.VERSION_NAME}") },
                actions = {
                    IconButton(onClick = { viewModel.disconnect() }) {
                        Icon(Icons.Filled.Close, contentDescription = "Disconnect")
                    }
                },
            )
        },
        bottomBar = {
            NavigationBar {
                NavigationBarItem(
                    selected = selectedTab == 0,
                    onClick = { selectedTab = 0 },
                    icon = { Icon(Icons.Filled.Dashboard, contentDescription = null) },
                    label = { Text("Dashboard") },
                )
                NavigationBarItem(
                    selected = selectedTab == 1,
                    onClick = { selectedTab = 1 },
                    icon = { Icon(Icons.Filled.List, contentDescription = null) },
                    label = { Text("Log") },
                )
                NavigationBarItem(
                    selected = selectedTab == 2,
                    onClick = { selectedTab = 2 },
                    icon = { Icon(Icons.Filled.Send, contentDescription = null) },
                    label = { Text("Send") },
                )
                NavigationBarItem(
                    selected = selectedTab == 3,
                    onClick = { selectedTab = 3 },
                    icon = { Icon(Icons.Filled.Build, contentDescription = null) },
                    label = { Text("Diag") },
                )
                NavigationBarItem(
                    selected = selectedTab == 4,
                    onClick = { selectedTab = 4 },
                    icon = { Icon(Icons.Filled.Settings, contentDescription = null) },
                    label = { Text("Settings") },
                )
            }
        },
    ) { padding ->
        Box(Modifier.padding(padding)) {
            when (selectedTab) {
                0 -> CanDashboardScreen(status = status)
                1 -> CanLogScreen(frames = frames, onClear = { viewModel.clearFrames() })
                2 -> SendFrameScreen(onSend = { viewModel.sendFrame(it) })
                3 -> DiagScreen(
                    diag = diag,
                    onReadDtc = { viewModel.readDtc() },
                    onClearDtc = { viewModel.clearDtc() },
                    onReadReadiness = { viewModel.readReadiness() },
                    onRefreshPids = { viewModel.refreshLivePids() },
                    onReadVin = { viewModel.readVin() },
                    onReadUdsDid = { did -> viewModel.readUdsDid(did) },
                    onSecurityAccess = { viewModel.securityAccess() },
                )
                else -> SettingsScreen(
                    settings = settings,
                    onLoad = { viewModel.loadSettings() },
                    onWifiChange = { mode, ssid, password -> viewModel.setWifiEdit(mode, ssid, password) },
                    onMqttChange = { enabled, broker, port, username, password, baseTopic, deviceId ->
                        viewModel.setMqttEdit(enabled, broker, port, username, password, baseTopic, deviceId)
                    },
                    onCanBaudChange = { kbps -> viewModel.setCanBaudEdit(kbps) },
                    onPollChange = { enabled, interval -> viewModel.setPollEdit(enabled, interval) },
                    onSaveWifi = { viewModel.saveWifi(settings.editWifiMode, settings.editWifiSsid, settings.editWifiPassword) },
                    onSaveMqtt = {
                        viewModel.saveMqtt(
                            settings.editMqttEnabled,
                            settings.editMqttBroker,
                            settings.editMqttPort,
                            settings.editMqttUsername,
                            settings.editMqttPassword,
                            settings.editMqttBaseTopic,
                            settings.editMqttDeviceId,
                        )
                    },
                    onSaveCanBaud = { viewModel.saveCanBaud(settings.editCanBaud) },
                    onApplyPoll = { viewModel.applyPoll(settings.editPollInterval, settings.editPollEnabled) },
                )
            }
        }
    }
}
