package com.myobd.ui.can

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
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.text.font.FontFamily
import androidx.compose.ui.unit.dp
import com.myobd.data.DiagState
import com.myobd.data.MyObdRepository
import com.myobd.model.ObdPidValue
import com.myobd.ui.theme.MyObdBad
import com.myobd.ui.theme.MyObdTeal

/** Human-readable labels for the extra PIDs queried on the Diag screen. */
private val LIVE_PID_LABELS = mapOf(
    "04" to "Engine load",
    "11" to "Throttle position",
    "0F" to "Intake temp",
    "2F" to "Fuel level",
)

@Composable
fun DiagScreen(
    diag: DiagState,
    onReadDtc: () -> Unit,
    onClearDtc: () -> Unit,
    onReadReadiness: () -> Unit,
    onRefreshPids: () -> Unit,
    onReadVin: () -> Unit,
    onReadUdsDid: (String) -> Unit,
    onSecurityAccess: () -> Unit,
    modifier: Modifier = Modifier,
) {
    Column(
        modifier = modifier
            .fillMaxWidth()
            .verticalScroll(rememberScrollState())
            .padding(16.dp),
        verticalArrangement = Arrangement.spacedBy(12.dp),
    ) {
        Text("OBD diagnostics", style = MaterialTheme.typography.titleMedium)

        val message = diag.message
        if (!message.isNullOrBlank()) {
            Text(
                message,
                style = MaterialTheme.typography.bodySmall,
                color = if (diag.messageIsError) MyObdBad
                else MaterialTheme.colorScheme.onSurfaceVariant,
            )
        }

        TroubleCodesSection(diag, onReadDtc, onClearDtc)
        ReadinessSection(diag, onReadReadiness)
        LivePidsSection(diag, onRefreshPids)
        VehicleSection(diag, onReadVin, onReadUdsDid, onSecurityAccess)
    }
}

@Composable
private fun VehicleSection(
    diag: DiagState,
    onReadVin: () -> Unit,
    onReadUdsDid: (String) -> Unit,
    onSecurityAccess: () -> Unit,
) {
    var did by remember { mutableStateOf("F190") }
    Card(colors = CardDefaults.cardColors(containerColor = MaterialTheme.colorScheme.surface)) {
        Column(Modifier.padding(14.dp), verticalArrangement = Arrangement.spacedBy(8.dp)) {
            Text("Vehicle identity / UDS", style = MaterialTheme.typography.titleMedium)
            Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                Button(onClick = onReadVin, enabled = !diag.busy) { Text("Read VIN") }
                Button(onClick = onSecurityAccess, enabled = !diag.busy) { Text("UDS unlock") }
            }
            Text(
                "VIN: " + (diag.vin ?: "—"),
                style = MaterialTheme.typography.bodyMedium,
                fontFamily = FontFamily.Monospace,
            )
            Row(
                verticalAlignment = Alignment.CenterVertically,
                horizontalArrangement = Arrangement.spacedBy(8.dp),
            ) {
                OutlinedTextField(
                    value = did,
                    onValueChange = { did = it },
                    label = { Text("DID") },
                    singleLine = true,
                    modifier = Modifier.weight(1f),
                )
                Button(onClick = { onReadUdsDid(did.trim()) }, enabled = !diag.busy) { Text("Read DID") }
            }
            val uds = diag.udsDid
            if (uds != null) {
                Text("DID ${uds.did}", style = MaterialTheme.typography.bodyMedium)
                if (!uds.vin.isNullOrEmpty()) {
                    Text(
                        "VIN: ${uds.vin}",
                        style = MaterialTheme.typography.bodyMedium,
                        fontFamily = FontFamily.Monospace,
                    )
                }
                if (uds.data.isNotEmpty()) {
                    Text(
                        uds.data,
                        style = MaterialTheme.typography.bodySmall,
                        fontFamily = FontFamily.Monospace,
                    )
                }
            }
            val unlocked = diag.udsUnlocked
            if (unlocked != null) {
                Text(
                    if (unlocked) "UDS security: unlocked" else "UDS security: locked",
                    style = MaterialTheme.typography.bodyMedium,
                    color = if (unlocked) MyObdTeal else MyObdBad,
                )
            }
        }
    }
}

@Composable
private fun TroubleCodesSection(
    diag: DiagState,
    onReadDtc: () -> Unit,
    onClearDtc: () -> Unit,
) {
    Card(colors = CardDefaults.cardColors(containerColor = MaterialTheme.colorScheme.surface)) {
        Column(Modifier.padding(14.dp), verticalArrangement = Arrangement.spacedBy(8.dp)) {
            Text("Trouble codes", style = MaterialTheme.typography.titleMedium)
            Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                Button(onClick = onReadDtc, enabled = !diag.busy) { Text("Read codes") }
                OutlinedButton(onClick = onClearDtc, enabled = !diag.busy) { Text("Clear codes") }
            }
            val dtcs = diag.dtcs
            when {
                dtcs == null -> HintText("Tap “Read codes” to query the ECU.")
                dtcs.isEmpty() -> HintText("No trouble codes stored")
                else -> dtcs.forEach { code ->
                    Text(
                        code,
                        style = MaterialTheme.typography.bodyMedium,
                        fontFamily = FontFamily.Monospace,
                        color = MyObdBad,
                    )
                }
            }
        }
    }
}

@Composable
private fun ReadinessSection(diag: DiagState, onReadReadiness: () -> Unit) {
    Card(colors = CardDefaults.cardColors(containerColor = MaterialTheme.colorScheme.surface)) {
        Column(Modifier.padding(14.dp), verticalArrangement = Arrangement.spacedBy(8.dp)) {
            Text("Emissions readiness", style = MaterialTheme.typography.titleMedium)
            Button(onClick = onReadReadiness, enabled = !diag.busy) { Text("Read monitors") }
            val monitors = diag.monitors
            if (monitors == null) {
                HintText("Tap “Read monitors” to query the ECU.")
            } else {
                Text(
                    monitors.ifEmpty { "(empty response)" },
                    style = MaterialTheme.typography.bodyMedium,
                    fontFamily = FontFamily.Monospace,
                )
            }
        }
    }
}

@Composable
private fun LivePidsSection(diag: DiagState, onRefreshPids: () -> Unit) {
    Card(colors = CardDefaults.cardColors(containerColor = MaterialTheme.colorScheme.surface)) {
        Column(Modifier.padding(14.dp), verticalArrangement = Arrangement.spacedBy(8.dp)) {
            Row(
                modifier = Modifier.fillMaxWidth(),
                horizontalArrangement = Arrangement.SpaceBetween,
                verticalAlignment = Alignment.CenterVertically,
            ) {
                Text("Live PIDs", style = MaterialTheme.typography.titleMedium)
                Button(onClick = onRefreshPids, enabled = !diag.busy) { Text("Refresh") }
            }
            MyObdRepository.EXTRA_DIAG_PIDS.forEach { pid ->
                LivePidRow(
                    label = LIVE_PID_LABELS[pid] ?: "PID $pid",
                    pid = pid,
                    value = diag.livePids[pid],
                )
            }
        }
    }
}

@Composable
private fun LivePidRow(label: String, pid: String, value: ObdPidValue?) {
    Row(
        modifier = Modifier.fillMaxWidth(),
        horizontalArrangement = Arrangement.SpaceBetween,
        verticalAlignment = Alignment.CenterVertically,
    ) {
        Column {
            Text(label, style = MaterialTheme.typography.bodyMedium)
            Text(
                "PID 0x$pid",
                style = MaterialTheme.typography.labelSmall,
                color = MaterialTheme.colorScheme.onSurfaceVariant,
            )
        }
        val text = when {
            value == null -> "—"
            value.value != null -> "${formatPidValue(value.value)} ${value.unit}".trim()
            else -> value.raw.ifEmpty { "—" }
        }
        Text(
            text,
            style = MaterialTheme.typography.bodyMedium,
            fontFamily = FontFamily.Monospace,
        )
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

private fun formatPidValue(value: Float): String =
    if (value % 1.0f == 0.0f) value.toInt().toString() else String.format("%.1f", value)
