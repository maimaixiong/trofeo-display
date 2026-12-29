package com.trofeo.connect.model

/**
 * can-utils text codec, matching the firmware's `can_frame_parse`.
 *
 * Accepted syntax:
 *  - `7DF#02010C0000000000`  standard 11-bit id
 *  - `18DAF110#02010C0000000000`  extended 29-bit id
 *  - `123#R`  remote frame
 */
object CanFrameCodec {

    class ParseException(message: String) : Exception(message)

    fun encode(id: Long, ext: Boolean, rtr: Boolean, data: ByteArray): String {
        val idText = if (ext) "%08X".format(id) else "%03X".format(id)
        if (rtr) return "$idText#R"
        val sb = StringBuilder(idText).append('#')
        for (b in data) sb.append("%02X".format(b.toInt() and 0xFF))
        return sb.toString()
    }

    fun decode(text: String): CanFrameSpec {
        val s = text.trim()
        if (s.isEmpty()) throw ParseException("empty frame")
        if (s.length > 64) throw ParseException("frame too long")

        val hash = s.indexOf('#')
        if (hash < 0) throw ParseException("expected ID#DATA")
        val idText = s.substring(0, hash)
        val dataText = s.substring(hash + 1)

        if (idText.length != 3 && idText.length != 8) {
            throw ParseException("ID must be 3 (standard) or 8 (extended) hex digits")
        }
        val ext = idText.length == 8
        val id = idText.toLongOrNull(16)
            ?: throw ParseException("ID is not hexadecimal")
        val maxId = if (ext) 0x1FFFFFFFL else 0x7FFL
        if (id > maxId) throw ParseException("ID out of range")

        if (dataText.equals("R", ignoreCase = true)) {
            return CanFrameSpec(id, ext, rtr = true, data = ByteArray(0))
        }
        if (dataText.length > 16 || dataText.length % 2 != 0) {
            throw ParseException("DATA must be 0-8 bytes of hex pairs")
        }
        val data = ByteArray(dataText.length / 2)
        for (i in data.indices) {
            val hi = Character.digit(dataText[i * 2], 16)
            val lo = Character.digit(dataText[i * 2 + 1], 16)
            if (hi < 0 || lo < 0) throw ParseException("DATA is not hexadecimal")
            data[i] = ((hi shl 4) or lo).toByte()
        }
        return CanFrameSpec(id, ext, rtr = false, data = data)
    }

    /** Format a received frame's numeric id/data back to can-utils text. */
    fun formatFromFrame(frame: CanFrame): String {
        val dataBytes = hexToBytes(frame.data)
        return encode(
            id = frame.id.toLongOrNull(16) ?: 0L,
            ext = frame.ext,
            rtr = frame.rtr,
            data = if (frame.rtr) ByteArray(0) else dataBytes,
        )
    }

    fun hexToBytes(hex: String): ByteArray {
        val clean = hex.replace(" ", "")
        if (clean.length % 2 != 0) return ByteArray(0)
        return ByteArray(clean.length / 2) { i ->
            ((Character.digit(clean[i * 2], 16) shl 4) or
                Character.digit(clean[i * 2 + 1], 16)).toByte()
        }
    }
}
