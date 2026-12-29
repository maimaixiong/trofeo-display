package com.trofeo.connect.data

import android.graphics.Bitmap
import android.graphics.Canvas
import android.graphics.Color
import android.graphics.Paint
import com.trofeo.connect.model.TdofConst

/**
 * Generates a 1920x462 logical test pattern as ARGB pixels, for verifying that
 * frame streaming and the native orientation land correctly on the panel.
 *
 * The pattern is vertical color bars with a white strip at the top and a red
 * strip at the bottom (so a flipped image is obvious) plus centered text.
 */
object TestFrame {

    fun argb(): IntArray {
        val w = TdofConst.LOGICAL_WIDTH
        val h = TdofConst.LOGICAL_HEIGHT
        val bmp = Bitmap.createBitmap(w, h, Bitmap.Config.ARGB_8888)
        val canvas = Canvas(bmp)
        val paint = Paint(Paint.ANTI_ALIAS_FLAG)

        canvas.drawColor(Color.rgb(16, 27, 45))

        val bars = intArrayOf(
            Color.WHITE, Color.YELLOW, Color.CYAN, Color.GREEN,
            Color.MAGENTA, Color.RED, Color.BLUE, Color.rgb(20, 20, 20),
        )
        val barW = w.toFloat() / bars.size
        for (i in bars.indices) {
            paint.color = bars[i]
            canvas.drawRect(i * barW, 28f, (i + 1) * barW, h - 28f, paint)
        }

        // Orientation markers: white at the top, red at the bottom.
        paint.color = Color.WHITE
        canvas.drawRect(0f, 0f, w.toFloat(), 22f, paint)
        paint.color = Color.RED
        canvas.drawRect(0f, h - 22f, w.toFloat(), h.toFloat(), paint)

        // Centered text verifies orientation and readability.
        paint.color = Color.WHITE
        paint.textSize = 72f
        paint.textAlign = Paint.Align.CENTER
        paint.isFakeBoldText = true
        canvas.drawText("TROFEO 1920x462", w / 2f, h / 2f + 24f, paint)

        val pixels = IntArray(w * h)
        bmp.getPixels(pixels, 0, w, 0, 0, w, h)
        bmp.recycle()
        return pixels
    }
}
