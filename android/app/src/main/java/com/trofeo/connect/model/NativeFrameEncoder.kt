package com.trofeo.connect.model

/**
 * Encodes a logical 1920x462 landscape ARGB image into the device's native
 * RGB565 framebuffer layout, mirroring `host/examples/pixel_demo.py` and the
 * mapping documented in `docs/USB_PROTOCOL.md`:
 *
 * - 0°:   `native[x, 461 - y] = pixel(x, y)`
 * - 180°: `native[1919 - x, y] = pixel(x, y)`
 *
 * Each pixel is a little-endian u16 RGB565; columns past the visible 462 stay 0.
 * The result is exactly [TdofConst.FB_BYTES] (or the 592-stride equivalent) and
 * is what [com.trofeo.connect.net.TdofClient.sendRawFrame] expects.
 */
object NativeFrameEncoder {

    /** Pack 8-bit r/g/b (from an ARGB int) into a 16-bit RGB565 value. */
    fun rgb565(argb: Int): Int {
        val r = (argb shr 16) and 0xFF
        val g = (argb shr 8) and 0xFF
        val b = argb and 0xFF
        return ((r shr 3) shl 11) or ((g shr 2) shl 5) or (b shr 3)
    }

    /**
     * @param argb logical pixels, row-major, [TdofConst.LOGICAL_WIDTH] x
     *   [TdofConst.LOGICAL_HEIGHT] (1920 x 462).
     * @param stride native framebuffer column count (544 or 592), from INFO.
     * @param rotate180 apply the 180° panel compensation.
     */
    fun encode(argb: IntArray, stride: Int, rotate180: Boolean = false): ByteArray {
        require(argb.size == TdofConst.LOGICAL_WIDTH * TdofConst.LOGICAL_HEIGHT) {
            "expected ${TdofConst.LOGICAL_WIDTH * TdofConst.LOGICAL_HEIGHT} pixels, got ${argb.size}"
        }
        require(stride >= TdofConst.LOGICAL_HEIGHT) {
            "stride $stride must be at least the visible height ${TdofConst.LOGICAL_HEIGHT}"
        }
        val native = ByteArray(stride * TdofConst.FB_HEIGHT * 2)
        val lastX = TdofConst.LOGICAL_WIDTH - 1
        val lastY = TdofConst.LOGICAL_HEIGHT - 1
        for (y in 0 until TdofConst.LOGICAL_HEIGHT) {
            val rowBase = y * TdofConst.LOGICAL_WIDTH
            for (x in 0 until TdofConst.LOGICAL_WIDTH) {
                val row = if (rotate180) lastX - x else x
                val col = if (rotate180) y else lastY - y
                val offset = (row * stride + col) * 2
                val c = rgb565(argb[rowBase + x])
                native[offset] = (c and 0xFF).toByte()
                native[offset + 1] = ((c shr 8) and 0xFF).toByte()
            }
        }
        return native
    }
}
