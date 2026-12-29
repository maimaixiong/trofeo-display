package com.trofeo.connect.ui.can

import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.verticalScroll
import androidx.compose.material3.Button
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.OutlinedTextField
import androidx.compose.material3.Text
import androidx.compose.material3.TextButton
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Modifier
import androidx.compose.ui.text.font.FontFamily
import androidx.compose.ui.unit.dp

private val OBD_PRESETS = listOf(
    "RPM" to "7DF#02010C0000000000",
    "Speed" to "7DF#02010D0000000000",
    "Coolant" to "7DF#0201050000000000",
    "Voltage" to "7DF#0201420000000000",
)

@Composable
fun SendFrameScreen(
    onSend: (String) -> Unit,
    modifier: Modifier = Modifier,
) {
    var frame by remember { mutableStateOf("") }

    Column(
        modifier = modifier
            .fillMaxWidth()
            .verticalScroll(rememberScrollState())
            .padding(16.dp),
        verticalArrangement = Arrangement.spacedBy(12.dp),
    ) {
        Text("Send a CAN frame", style = MaterialTheme.typography.titleMedium)
        Text(
            "can-utils syntax: ID#DATA",
            style = MaterialTheme.typography.labelSmall,
            color = MaterialTheme.colorScheme.onSurfaceVariant,
        )

        OutlinedTextField(
            value = frame,
            onValueChange = { frame = it },
            label = { Text("Frame") },
            placeholder = { Text("7DF#02010C0000000000", fontFamily = FontFamily.Monospace) },
            singleLine = true,
            modifier = Modifier.fillMaxWidth(),
        )

        Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
            Button(
                onClick = { onSend(frame.trim()) },
                enabled = frame.isNotBlank(),
            ) { Text("Send") }
            TextButton(onClick = { frame = "" }) { Text("Clear") }
        }

        Spacer(Modifier.height(8.dp))
        Text("OBD-II presets", style = MaterialTheme.typography.titleMedium)
        OBD_PRESETS.forEach { (label, value) ->
            TextButton(
                onClick = { frame = value },
                modifier = Modifier.fillMaxWidth(),
            ) {
                Text(
                    "$label  ·  $value",
                    fontFamily = FontFamily.Monospace,
                    style = MaterialTheme.typography.bodySmall,
                )
            }
        }
    }
}
