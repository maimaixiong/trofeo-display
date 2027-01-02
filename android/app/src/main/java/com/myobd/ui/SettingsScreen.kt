package com.myobd.ui

import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.verticalScroll
import androidx.compose.material3.Button
import androidx.compose.material3.Card
import androidx.compose.material3.CardDefaults
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.OutlinedButton
import androidx.compose.material3.OutlinedTextField
import androidx.compose.material3.Switch
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.text.font.FontFamily
import androidx.compose.ui.unit.dp
import com.myobd.data.MyObdRepository
import com.myobd.data.SettingsState
import com.myobd.ui.theme.MyObdBad
import com.myobd.ui.theme.MyObdTeal
import com.myobd.ui.theme.MyObdWarn

/**
 * Gateway settings: Wi-Fi, MQTT, CAN baud rate and OBD poll interval.
 * Wi-Fi/MQTT/CAN saves are persisted to NVS and reboot the board; poll
 * changes apply at runtime.
 */
@Composable
fun SettingsScreen(
    settings: SettingsState,
    onLoad: () -> Unit,
    onWifiChange: (String, String, String) -> Unit,
    onMqttChange: (Boolean, String, String, String, String, String, String) -> Unit,
    onCanBaudChange: (Int) -> Unit,
    onPollChange: (Boolean, String) -> Unit,
    onSaveWifi: () -> Unit,
    onSaveMqtt: () -> Unit,
    onSaveCanBaud: () -> Unit,
    onApplyPoll: () -> Unit,
    modifier: Modifier = Modifier,
) {
    // Refresh the current values whenever the tab is opened.
    LaunchedEffect(Unit) { onLoad() }

    Column(
        modifier = modifier
            .fillMaxWidth()
            .verticalScroll(rememberScrollState())
            .padding(16.dp),
        verticalArrangement = Arrangement.spacedBy(12.dp),
    ) {
        Row(
            modifier = Modifier.fillMaxWidth(),
            horizontalArrangement = Arrangement.SpaceBetween,
            verticalAlignment = Alignment.CenterVertically,
        ) {
            Text("Gateway settings", style = MaterialTheme.typography.titleMedium)
            Button(onClick = onLoad, enabled = !settings.busy) { Text("Reload") }
        }

        val message = settings.message
        if (!message.isNullOrBlank()) {
            Text(
                message,
                style = MaterialTheme.typography.bodySmall,
                color = if (settings.messageIsError) MyObdBad
                else MaterialTheme.colorScheme.onSurfaceVariant,
            )
        }

        WifiSection(settings, onWifiChange, onSaveWifi)
        MqttSection(settings, onMqttChange, onSaveMqtt)
        CanBaudSection(settings, onCanBaudChange, onSaveCanBaud)
        PollSection(settings, onPollChange, onApplyPoll)
    }
}

@Composable
private fun WifiSection(
    settings: SettingsState,
    onChange: (String, String, String) -> Unit,
    onSave: () -> Unit,
) {
    Card(colors = CardDefaults.cardColors(containerColor = MaterialTheme.colorScheme.surface)) {
        Column(Modifier.padding(14.dp), verticalArrangement = Arrangement.spacedBy(8.dp)) {
            Text("Wi-Fi", style = MaterialTheme.typography.titleMedium)

            if (!settings.loaded) {
                HintText("Tap “Reload” to read the current configuration.")
            } else {
                Text(
                    "Mode ${settings.wifiMode.orEmpty().uppercase()} · SSID ${settings.wifiSsid.orEmpty().ifEmpty { "—" }}",
                    style = MaterialTheme.typography.bodyMedium,
                    fontFamily = FontFamily.Monospace,
                )
                Text(
                    "IP: " + settings.wifiIp.orEmpty().ifEmpty { "—" },
                    style = MaterialTheme.typography.bodyMedium,
                    fontFamily = FontFamily.Monospace,
                )
                Text(
                    if (settings.wifiConnected) "Connected" else "Not connected",
                    style = MaterialTheme.typography.bodyMedium,
                    color = if (settings.wifiConnected) MyObdTeal else MyObdBad,
                )
                if (settings.wifiOverride) {
                    Text(
                        "Manual override active",
                        style = MaterialTheme.typography.labelMedium,
                        color = MyObdWarn,
                    )
                }
            }

            Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                ModeButton("STA", settings.editWifiMode == "sta") { onChange("sta", settings.editWifiSsid, settings.editWifiPassword) }
                ModeButton("AP", settings.editWifiMode == "ap") { onChange("ap", settings.editWifiSsid, settings.editWifiPassword) }
            }
            OutlinedTextField(
                value = settings.editWifiSsid,
                onValueChange = { onChange(settings.editWifiMode, it, settings.editWifiPassword) },
                label = { Text("SSID") },
                singleLine = true,
                modifier = Modifier.fillMaxWidth(),
            )
            OutlinedTextField(
                value = settings.editWifiPassword,
                onValueChange = { onChange(settings.editWifiMode, settings.editWifiSsid, it) },
                label = { Text("Password") },
                singleLine = true,
                modifier = Modifier.fillMaxWidth(),
            )
            Button(onClick = onSave, enabled = !settings.busy) { Text("Save & restart") }
            HintText("The board saves to NVS and reboots.")
        }
    }
}

@Composable
private fun MqttSection(
    settings: SettingsState,
    onChange: (Boolean, String, String, String, String, String, String) -> Unit,
    onSave: () -> Unit,
) {
    Card(colors = CardDefaults.cardColors(containerColor = MaterialTheme.colorScheme.surface)) {
        Column(Modifier.padding(14.dp), verticalArrangement = Arrangement.spacedBy(8.dp)) {
            Row(
                modifier = Modifier.fillMaxWidth(),
                horizontalArrangement = Arrangement.SpaceBetween,
                verticalAlignment = Alignment.CenterVertically,
            ) {
                Text("MQTT", style = MaterialTheme.typography.titleMedium)
                Switch(
                    checked = settings.editMqttEnabled,
                    onCheckedChange = { enabled ->
                        onChange(
                            enabled,
                            settings.editMqttBroker,
                            settings.editMqttPort,
                            settings.editMqttUsername,
                            settings.editMqttPassword,
                            settings.editMqttBaseTopic,
                            settings.editMqttDeviceId,
                        )
                    },
                )
            }

            if (settings.loaded) {
                Text(
                    "Enabled: ${if (settings.mqttEnabled) "yes" else "no"} · " +
                        if (settings.mqttConnected) "broker connected" else "broker not connected",
                    style = MaterialTheme.typography.bodySmall,
                    color = if (settings.mqttConnected) MyObdTeal
                    else MaterialTheme.colorScheme.onSurfaceVariant,
                )
            }

            OutlinedTextField(
                value = settings.editMqttBroker,
                onValueChange = { onChange(settings.editMqttEnabled, it, settings.editMqttPort, settings.editMqttUsername, settings.editMqttPassword, settings.editMqttBaseTopic, settings.editMqttDeviceId) },
                label = { Text("Broker") },
                singleLine = true,
                modifier = Modifier.fillMaxWidth(),
            )
            OutlinedTextField(
                value = settings.editMqttPort,
                onValueChange = { onChange(settings.editMqttEnabled, settings.editMqttBroker, it, settings.editMqttUsername, settings.editMqttPassword, settings.editMqttBaseTopic, settings.editMqttDeviceId) },
                label = { Text("Port") },
                singleLine = true,
                modifier = Modifier.fillMaxWidth(),
            )
            OutlinedTextField(
                value = settings.editMqttUsername,
                onValueChange = { onChange(settings.editMqttEnabled, settings.editMqttBroker, settings.editMqttPort, it, settings.editMqttPassword, settings.editMqttBaseTopic, settings.editMqttDeviceId) },
                label = { Text("Username") },
                singleLine = true,
                modifier = Modifier.fillMaxWidth(),
            )
            OutlinedTextField(
                value = settings.editMqttPassword,
                onValueChange = { onChange(settings.editMqttEnabled, settings.editMqttBroker, settings.editMqttPort, settings.editMqttUsername, it, settings.editMqttBaseTopic, settings.editMqttDeviceId) },
                label = { Text("Password (never read back)") },
                singleLine = true,
                modifier = Modifier.fillMaxWidth(),
            )
            OutlinedTextField(
                value = settings.editMqttBaseTopic,
                onValueChange = { onChange(settings.editMqttEnabled, settings.editMqttBroker, settings.editMqttPort, settings.editMqttUsername, settings.editMqttPassword, it, settings.editMqttDeviceId) },
                label = { Text("Base topic") },
                singleLine = true,
                modifier = Modifier.fillMaxWidth(),
            )
            OutlinedTextField(
                value = settings.editMqttDeviceId,
                onValueChange = { onChange(settings.editMqttEnabled, settings.editMqttBroker, settings.editMqttPort, settings.editMqttUsername, settings.editMqttPassword, settings.editMqttBaseTopic, it) },
                label = { Text("Device ID") },
                singleLine = true,
                modifier = Modifier.fillMaxWidth(),
            )
            Button(onClick = onSave, enabled = !settings.busy) { Text("Save & restart") }
            HintText("The board saves to NVS and reboots.")
        }
    }
}

@Composable
private fun CanBaudSection(
    settings: SettingsState,
    onChange: (Int) -> Unit,
    onSave: () -> Unit,
) {
    Card(colors = CardDefaults.cardColors(containerColor = MaterialTheme.colorScheme.surface)) {
        Column(Modifier.padding(14.dp), verticalArrangement = Arrangement.spacedBy(8.dp)) {
            Text("CAN bus", style = MaterialTheme.typography.titleMedium)
            if (settings.loaded) {
                val baud = settings.canBaud
                Text(
                    "Current: " + if (baud != null) "$baud kbps" else "—",
                    style = MaterialTheme.typography.bodyMedium,
                    fontFamily = FontFamily.Monospace,
                )
            } else {
                HintText("Tap “Reload” to read the current configuration.")
            }
            Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                MyObdRepository.CAN_BAUD_RATES.forEach { kbps ->
                    ModeButton("$kbps", settings.editCanBaud == kbps) { onChange(kbps) }
                }
            }
            Button(onClick = { onSave() }, enabled = !settings.busy) { Text("Save & restart") }
            HintText("The board saves to NVS and reboots.")
        }
    }
}

@Composable
private fun PollSection(
    settings: SettingsState,
    onChange: (Boolean, String) -> Unit,
    onApply: () -> Unit,
) {
    Card(colors = CardDefaults.cardColors(containerColor = MaterialTheme.colorScheme.surface)) {
        Column(Modifier.padding(14.dp), verticalArrangement = Arrangement.spacedBy(8.dp)) {
            Row(
                modifier = Modifier.fillMaxWidth(),
                horizontalArrangement = Arrangement.SpaceBetween,
                verticalAlignment = Alignment.CenterVertically,
            ) {
                Text("OBD polling", style = MaterialTheme.typography.titleMedium)
                Switch(
                    checked = settings.editPollEnabled,
                    onCheckedChange = { onChange(it, settings.editPollInterval) },
                )
            }

            if (settings.loaded) {
                Text(
                    "Current: " +
                        (if (settings.pollEnabled) "enabled" else "disabled") +
                        " · ${settings.pollInterval} ms",
                    style = MaterialTheme.typography.bodySmall,
                    color = MaterialTheme.colorScheme.onSurfaceVariant,
                )
            }

            OutlinedTextField(
                value = settings.editPollInterval,
                onValueChange = { onChange(settings.editPollEnabled, it) },
                label = { Text("Interval (ms, 0 = stop)") },
                singleLine = true,
                modifier = Modifier.fillMaxWidth(),
            )
            Button(onClick = onApply, enabled = !settings.busy) { Text("Apply") }
            HintText("Applies immediately — no restart needed.")
        }
    }
}

/** Filled button when selected, outlined otherwise (mode / baud pickers). */
@Composable
private fun ModeButton(label: String, selected: Boolean, onClick: () -> Unit) {
    if (selected) {
        Button(onClick = onClick) { Text(label) }
    } else {
        OutlinedButton(onClick = onClick) { Text(label) }
    }
}

@Composable
private fun HintText(text: String) {
    Text(
        text,
        style = MaterialTheme.typography.bodySmall,
        color = MaterialTheme.colorScheme.onSurfaceVariant,
    )
}