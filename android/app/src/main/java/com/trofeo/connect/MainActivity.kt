package com.trofeo.connect

import android.os.Bundle
import androidx.activity.ComponentActivity
import androidx.activity.compose.setContent
import androidx.activity.enableEdgeToEdge
import androidx.activity.viewModels
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.padding
import androidx.compose.material.icons.Icons
import androidx.compose.material.icons.filled.Close
import androidx.compose.material.icons.filled.Dashboard
import androidx.compose.material.icons.filled.List
import androidx.compose.material.icons.filled.Send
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
import com.trofeo.connect.data.ConnectionState
import com.trofeo.connect.model.DeviceType
import com.trofeo.connect.ui.ConnectionScreen
import com.trofeo.connect.ui.can.CanDashboardScreen
import com.trofeo.connect.ui.can.CanLogScreen
import com.trofeo.connect.ui.can.SendFrameScreen
import com.trofeo.connect.ui.display.DisplayControlScreen
import com.trofeo.connect.ui.theme.TrofeoConnectTheme
import com.trofeo.connect.vm.MainViewModel

class MainActivity : ComponentActivity() {

    private val viewModel: MainViewModel by viewModels()

    override fun onCreate(savedInstanceState: Bundle?) {
        enableEdgeToEdge()
        super.onCreate(savedInstanceState)
        setContent {
            TrofeoConnectTheme {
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
                    when (val state = connectionState) {
                        is ConnectionState.Connected -> when (state.deviceType) {
                            DeviceType.CAN_GATEWAY -> CanConnectedContent(viewModel)
                            DeviceType.DISPLAY_BRIDGE -> DisplayConnectedContent(viewModel)
                        }

                        else -> ConnectionScreen(
                            connectionState = connectionState,
                            onConnect = { deviceType, host -> viewModel.connect(deviceType, host) },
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
private fun CanConnectedContent(viewModel: MainViewModel) {
    val status by viewModel.status.collectAsStateWithLifecycle()
    val frames by viewModel.frames.collectAsStateWithLifecycle()
    var selectedTab by remember { mutableIntStateOf(0) }

    Scaffold(
        topBar = {
            TopAppBar(
                title = { Text("CAN debug gateway") },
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
            }
        },
    ) { padding ->
        Box(Modifier.padding(padding)) {
            when (selectedTab) {
                0 -> CanDashboardScreen(status = status)
                1 -> CanLogScreen(frames = frames, onClear = { viewModel.clearFrames() })
                else -> SendFrameScreen(onSend = { viewModel.sendFrame(it) })
            }
        }
    }
}

@Composable
private fun DisplayConnectedContent(viewModel: MainViewModel) {
    Scaffold(
        topBar = {
            TopAppBar(
                title = { Text("Display bridge") },
                actions = {
                    IconButton(onClick = { viewModel.disconnect() }) {
                        Icon(Icons.Filled.Close, contentDescription = "Disconnect")
                    }
                },
            )
        },
    ) { padding ->
        Box(Modifier.padding(padding)) {
            DisplayControlScreen(
                onPing = { viewModel.displayPing() },
                onInfo = { viewModel.displayInfo() },
                onBrightness = { viewModel.displaySetBrightness(it) },
                onTestPattern = { viewModel.displayTestPattern(it) },
                onFill = { viewModel.displayFill(it) },
                onStreamTestFrame = { viewModel.streamTestFrame(it) },
            )
        }
    }
}
