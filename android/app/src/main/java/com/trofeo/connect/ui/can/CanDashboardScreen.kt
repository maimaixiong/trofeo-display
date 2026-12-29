package com.trofeo.connect.ui.can

import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.verticalScroll
import androidx.compose.material3.Card
import androidx.compose.material3.CardDefaults
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.text.font.FontFamily
import androidx.compose.ui.unit.dp
import com.trofeo.connect.model.AppStatus
import com.trofeo.connect.ui.theme.TrofeoBad
import com.trofeo.connect.ui.theme.TrofeoWarn

@Composable
fun CanDashboardScreen(
    status: AppStatus?,
    modifier: Modifier = Modifier,
) {
    Column(
        modifier = modifier
            .fillMaxWidth()
            .verticalScroll(rememberScrollState())
            .padding(16.dp),
        verticalArrangement = Arrangement.spacedBy(12.dp),
    ) {
        if (status == null) {
            Text(
                "Waiting for data…",
                color = MaterialTheme.colorScheme.onSurfaceVariant,
            )
            return@Column
        }

        StatusHeader(status)

        val obd = status.obd
        Column(verticalArrangement = Arrangement.spacedBy(12.dp)) {
            Row(horizontalArrangement = Arrangement.spacedBy(12.dp)) {
                ObdCard(
                    label = "RPM",
                    value = if (obd.rpmValid) obd.rpm.toInt().toString() else "—",
                    unit = "rpm",
                    valid = obd.rpmValid,
                    modifier = Modifier.weight(1f),
                )
                ObdCard(
                    label = "Speed",
                    value = if (obd.speedValid) obd.speed.toInt().toString() else "—",
                    unit = "km/h",
                    valid = obd.speedValid,
                    modifier = Modifier.weight(1f),
                )
            }
            Row(horizontalArrangement = Arrangement.spacedBy(12.dp)) {
                ObdCard(
                    label = "Coolant",
                    value = if (obd.coolantValid) obd.coolant.toInt().toString() else "—",
                    unit = "°C",
                    valid = obd.coolantValid,
                    modifier = Modifier.weight(1f),
                )
                ObdCard(
                    label = "Voltage",
                    value = if (obd.voltageValid) String.format("%.1f", obd.voltage) else "—",
                    unit = "V",
                    valid = obd.voltageValid,
                    modifier = Modifier.weight(1f),
                )
            }
        }

        CanCounters(status)
    }
}

@Composable
private fun StatusHeader(status: AppStatus) {
    val wifi = status.wifi
    val can = status.can
    Card(colors = CardDefaults.cardColors(containerColor = MaterialTheme.colorScheme.surface)) {
        Column(Modifier.padding(14.dp), verticalArrangement = Arrangement.spacedBy(4.dp)) {
            Text(
                "WiFi: ${wifi.mode} · ${wifi.ssid} · ${wifi.ip}",
                style = MaterialTheme.typography.bodyMedium,
            )
            val canColor = when (can.state) {
                "RUNNING" -> MaterialTheme.colorScheme.primary
                "BUS_OFF", "RECOVERING" -> TrofeoBad
                else -> TrofeoWarn
            }
            Row(verticalAlignment = Alignment.CenterVertically) {
                Text("CAN: ", style = MaterialTheme.typography.bodyMedium)
                Text(
                    can.state,
                    style = MaterialTheme.typography.bodyMedium,
                    color = canColor,
                )
                Text(
                    "   RX ${can.rx} · TX ${can.tx} · err ${can.txErrors + can.busErrors}",
                    style = MaterialTheme.typography.bodySmall,
                    color = MaterialTheme.colorScheme.onSurfaceVariant,
                )
            }
            if (!can.obdSeen) {
                Text(
                    "No OBD-II response yet — check the CAN wiring / bus.",
                    style = MaterialTheme.typography.labelSmall,
                    color = TrofeoWarn,
                )
            }
        }
    }
}

@Composable
private fun ObdCard(
    label: String,
    value: String,
    unit: String,
    valid: Boolean,
    modifier: Modifier = Modifier,
) {
    Card(
        modifier = modifier,
        colors = CardDefaults.cardColors(containerColor = MaterialTheme.colorScheme.surface),
    ) {
        Column(Modifier.padding(14.dp)) {
            Text(
                label,
                style = MaterialTheme.typography.labelSmall,
                color = MaterialTheme.colorScheme.onSurfaceVariant,
            )
            Spacer(Modifier.height(6.dp))
            Row(verticalAlignment = Alignment.Bottom) {
                Text(
                    value,
                    style = MaterialTheme.typography.headSmall,
                    fontFamily = FontFamily.Monospace,
                    color = if (valid) MaterialTheme.colorScheme.primary
                    else MaterialTheme.colorScheme.onSurfaceVariant,
                )
                Spacer(Modifier.width(4.dp))
                Text(
                    unit,
                    style = MaterialTheme.typography.labelSmall,
                    color = MaterialTheme.colorScheme.onSurfaceVariant,
                    modifier = Modifier.padding(bottom = 3.dp),
                )
            }
        }
    }
}

@Composable
private fun CanCounters(status: AppStatus) {
    val can = status.can
    Card(colors = CardDefaults.cardColors(containerColor = MaterialTheme.colorScheme.surface)) {
        Column(Modifier.padding(14.dp), verticalArrangement = Arrangement.spacedBy(2.dp)) {
            Text("CAN counters", style = MaterialTheme.typography.titleMedium)
            CounterRow("RX frames", can.rx)
            CounterRow("TX frames", can.tx)
            CounterRow("TX errors", can.txErrors)
            CounterRow("TX drops", can.txDrops)
            CounterRow("RX missed", can.rxMissed)
            CounterRow("Bus errors", can.busErrors)
            CounterRow("Arb lost", can.arbLost)
            CounterRow("TX queued", can.txQueued)
        }
    }
}

@Composable
private fun CounterRow(label: String, value: Long) {
    Row(
        modifier = Modifier.fillMaxWidth(),
        horizontalArrangement = Arrangement.SpaceBetween,
    ) {
        Text(label, style = MaterialTheme.typography.bodySmall)
        Text(
            value.toString(),
            style = MaterialTheme.typography.bodySmall,
            fontFamily = FontFamily.Monospace,
        )
    }
}
