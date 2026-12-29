package com.trofeo.connect.ui

import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.safeDrawingPadding
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.text.KeyboardOptions
import androidx.compose.foundation.verticalScroll
import androidx.compose.material3.Button
import androidx.compose.material3.CircularProgressIndicator
import androidx.compose.material3.FilterChip
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.OutlinedTextField
import androidx.compose.material3.Text
import androidx.compose.material3.TextButton
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.text.font.FontFamily
import androidx.compose.ui.text.input.ImeAction
import androidx.compose.ui.text.input.KeyboardType
import androidx.compose.ui.unit.dp
import com.trofeo.connect.data.ConnectionState
import com.trofeo.connect.model.DeviceType

@Composable
fun ConnectionScreen(
    connectionState: ConnectionState,
    onConnect: (DeviceType, String) -> Unit,
    modifier: Modifier = Modifier,
) {
    var deviceType by remember { mutableStateOf(DeviceType.CAN_GATEWAY) }
    var host by remember { mutableStateOf("") }

    val connecting = connectionState is ConnectionState.Connecting
    val errorMessage = (connectionState as? ConnectionState.Error)?.message

    Column(
        modifier = modifier
            .fillMaxWidth()
            .safeDrawingPadding()
            .verticalScroll(rememberScrollState())
            .padding(24.dp),
        verticalArrangement = Arrangement.Center,
    ) {
        Text(
            text = "Trofeo Connect",
            style = MaterialTheme.typography.headSmall,
            color = MaterialTheme.colorScheme.primary,
        )
        Spacer(Modifier.height(4.dp))
        Text(
            text = "Connect to a Trofeo device on your Wi-Fi network",
            style = MaterialTheme.typography.bodyMedium,
            color = MaterialTheme.colorScheme.onSurfaceVariant,
        )

        Spacer(Modifier.height(24.dp))
        Text("Device type", style = MaterialTheme.typography.titleMedium)
        Spacer(Modifier.height(8.dp))
        Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
            FilterChip(
                selected = deviceType == DeviceType.CAN_GATEWAY,
                onClick = { deviceType = DeviceType.CAN_GATEWAY },
                label = { Text("CAN debug") },
            )
            FilterChip(
                selected = deviceType == DeviceType.DISPLAY_BRIDGE,
                onClick = { deviceType = DeviceType.DISPLAY_BRIDGE },
                label = { Text("Display bridge") },
            )
        }

        Spacer(Modifier.height(20.dp))
        OutlinedTextField(
            value = host,
            onValueChange = { host = it },
            label = { Text("Device IP / hostname") },
            placeholder = {
                Text(
                    text = if (deviceType == DeviceType.CAN_GATEWAY) "192.168.4.1" else "192.168.4.1",
                    fontFamily = FontFamily.Monospace,
                )
            },
            singleLine = true,
            keyboardOptions = KeyboardOptions(
                keyboardType = KeyboardType.Text,
                imeAction = ImeAction.Done,
            ),
            modifier = Modifier.fillMaxWidth(),
            enabled = !connecting,
        )
        Text(
            text = if (deviceType == DeviceType.CAN_GATEWAY)
                "HTTP status / CAN log / send (port 80)"
            else
                "TDOF display control (port 5410)",
            style = MaterialTheme.typography.labelSmall,
            color = MaterialTheme.colorScheme.onSurfaceVariant,
            modifier = Modifier.padding(top = 4.dp),
        )

        Spacer(Modifier.height(24.dp))
        Row(
            verticalAlignment = Alignment.CenterVertically,
            horizontalArrangement = Arrangement.spacedBy(12.dp),
        ) {
            Button(
                onClick = { onConnect(deviceType, host.trim()) },
                enabled = !connecting && host.isNotBlank(),
            ) {
                if (connecting) {
                    CircularProgressIndicator(
                        modifier = Modifier.width(18.dp).height(18.dp),
                        strokeWidth = 2.dp,
                        color = MaterialTheme.colorScheme.onPrimary,
                    )
                    Spacer(Modifier.width(8.dp))
                    Text("Connecting…")
                } else {
                    Text("Connect")
                }
            }
            if (errorMessage != null) {
                TextButton(onClick = { /* retry by pressing Connect again */ }) {
                    Text("Retry", color = MaterialTheme.colorScheme.error)
                }
            }
        }

        if (errorMessage != null) {
            Spacer(Modifier.height(12.dp))
            Text(
                text = errorMessage,
                style = MaterialTheme.typography.bodyMedium,
                color = MaterialTheme.colorScheme.error,
            )
        }
    }
}
