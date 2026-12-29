package com.trofeo.connect.ui.display

import androidx.compose.foundation.background
import androidx.compose.foundation.clickable
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.shape.CircleShape
import androidx.compose.foundation.verticalScroll
import androidx.compose.material3.Button
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.OutlinedButton
import androidx.compose.material3.Slider
import androidx.compose.material3.Switch
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableFloatStateOf
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.unit.dp
import com.trofeo.connect.net.TdofClient

private data class Swatch(val label: String, val argb: Int)

private val SWATCHES = listOf(
    Swatch("Red", 0xFFFF0000.toInt()),
    Swatch("Green", 0xFF00FF00.toInt()),
    Swatch("Blue", 0xFF0000FF.toInt()),
    Swatch("White", 0xFFFFFFFF.toInt()),
    Swatch("Black", 0xFF000000.toInt()),
)

@Composable
fun DisplayControlScreen(
    onPing: () -> Unit,
    onInfo: () -> Unit,
    onBrightness: (Int) -> Unit,
    onTestPattern: (Boolean) -> Unit,
    onFill: (Int) -> Unit,
    onStreamTestFrame: (Boolean) -> Unit,
    modifier: Modifier = Modifier,
) {
    var brightness by remember { mutableFloatStateOf(80f) }
    var rotate180 by remember { mutableStateOf(false) }

    Column(
        modifier = modifier
            .fillMaxWidth()
            .verticalScroll(rememberScrollState())
            .padding(16.dp),
        verticalArrangement = Arrangement.spacedBy(16.dp),
    ) {
        Text("Display bridge control", style = MaterialTheme.typography.titleMedium)
        Text(
            "TDOF over TCP :5410. The screen must be attached to the bridge's USB port.",
            style = MaterialTheme.typography.labelSmall,
            color = MaterialTheme.colorScheme.onSurfaceVariant,
        )

        Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
            Button(onClick = onPing) { Text("Ping") }
            OutlinedButton(onClick = onInfo) { Text("Read info") }
        }

        Column {
            Text("Brightness: ${brightness.toInt()}%", style = MaterialTheme.typography.bodyMedium)
            Slider(
                value = brightness,
                onValueChange = { brightness = it },
                onValueChangeFinished = { onBrightness(brightness.toInt()) },
                valueRange = 0f..100f,
            )
        }

        Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
            Button(onClick = { onTestPattern(false) }) { Text("Test pattern") }
            OutlinedButton(onClick = { onTestPattern(true) }) { Text("Animated") }
        }

        Column {
            Text("Fill color", style = MaterialTheme.typography.bodyMedium)
            Spacer(Modifier.height(8.dp))
            Row(
                horizontalArrangement = Arrangement.spacedBy(12.dp),
                verticalAlignment = Alignment.CenterVertically,
            ) {
                SWATCHES.forEach { swatch ->
                    val r = (swatch.argb shr 16) and 0xFF
                    val g = (swatch.argb shr 8) and 0xFF
                    val b = swatch.argb and 0xFF
                    val color = Color(r / 255f, g / 255f, b / 255f)
                    Column(
                        horizontalAlignment = Alignment.CenterHorizontally,
                    ) {
                        Spacer(
                            Modifier
                                .size(40.dp)
                                .clip(CircleShape)
                                .background(color)
                                .clickable { onFill(TdofClient.rgbTo565(r, g, b)) },
                        )
                        Spacer(Modifier.height(2.dp))
                        Text(
                            swatch.label,
                            style = MaterialTheme.typography.labelSmall,
                            color = MaterialTheme.colorScheme.onSurfaceVariant,
                        )
                    }
                }
            }
        }

        Column(verticalArrangement = Arrangement.spacedBy(8.dp)) {
            Text("Frame streaming", style = MaterialTheme.typography.bodyMedium)
            Text(
                "Encode a 1920x462 test pattern to native RGB565 and send it with " +
                    "FRAME_RAW (~2 MiB; a few seconds over the USB full-speed link).",
                style = MaterialTheme.typography.labelSmall,
                color = MaterialTheme.colorScheme.onSurfaceVariant,
            )
            Row(verticalAlignment = Alignment.CenterVertically) {
                Switch(checked = rotate180, onCheckedChange = { rotate180 = it })
                Text(" 180° rotation", style = MaterialTheme.typography.bodyMedium)
            }
            Button(onClick = { onStreamTestFrame(rotate180) }) {
                Text("Send test frame")
            }
        }
    }
}
