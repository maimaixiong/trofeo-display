package com.myobd.ui.theme

import androidx.compose.foundation.isSystemInDarkTheme
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.darkColorScheme
import androidx.compose.material3.lightColorScheme
import androidx.compose.runtime.Composable
import androidx.compose.ui.graphics.Color

private val DarkColors = darkColorScheme(
    primary = MyObdTeal,
    onPrimary = Color(0xFF05241E),
    primaryContainer = MyObdTealDark,
    onPrimaryContainer = Color(0xFF00201A),
    secondary = MyObdTeal,
    background = MyObdBackground,
    onBackground = MyObdText,
    surface = MyObdPanel,
    onSurface = MyObdText,
    surfaceVariant = MyObdPanel,
    onSurfaceVariant = MyObdMuted,
    outline = MyObdBorder,
    error = MyObdBad,
    onError = Color(0xFF3B0909),
)

private val LightColors = lightColorScheme(
    primary = MyObdTealDark,
    onPrimary = Color.White,
    secondary = MyObdTealDark,
)

@Composable
fun MyObdTheme(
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
