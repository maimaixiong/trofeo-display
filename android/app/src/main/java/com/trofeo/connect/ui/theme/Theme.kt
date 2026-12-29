package com.trofeo.connect.ui.theme

import androidx.compose.foundation.isSystemInDarkTheme
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.darkColorScheme
import androidx.compose.material3.lightColorScheme
import androidx.compose.runtime.Composable
import androidx.compose.ui.graphics.Color

private val DarkColors = darkColorScheme(
    primary = TrofeoTeal,
    onPrimary = Color(0xFF05241E),
    primaryContainer = TrofeoTealDark,
    onPrimaryContainer = Color(0xFF00201A),
    secondary = TrofeoTeal,
    background = TrofeoBackground,
    onBackground = TrofeoText,
    surface = TrofeoPanel,
    onSurface = TrofeoText,
    surfaceVariant = TrofeoPanel,
    onSurfaceVariant = TrofeoMuted,
    outline = TrofeoBorder,
    error = TrofeoBad,
    onError = Color(0xFF3B0909),
)

private val LightColors = lightColorScheme(
    primary = TrofeoTealDark,
    onPrimary = Color.White,
    secondary = TrofeoTealDark,
)

@Composable
fun TrofeoConnectTheme(
    darkTheme: Boolean = isSystemInDarkTheme(),
    content: @Composable () -> Unit,
) {
    // The firmware UI is dark-first; keep dark unless the system explicitly asks
    // for light and the user has not overridden it.
    val colors = if (darkTheme) DarkColors else LightColors
    MaterialTheme(
        colorScheme = colors,
        content = content,
    )
}
