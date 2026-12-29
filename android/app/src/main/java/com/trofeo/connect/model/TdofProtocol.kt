package com.trofeo.connect.model

import java.nio.ByteBuffer
import java.nio.ByteOrder

/**
 * Binary TDOF protocol used by the wifi_bridge firmware over TCP :5410.
 *
 * Mirrors `host/trofeo/open_protocol.py`: a 512-byte little-endian command
 * header (optionally followed by a 512-aligned payload) and a 64-byte reply.
 */
object TdofProtocol {

    const val CMD_MAGIC = 0x464F4454      // "TDOF"
    const val REPLY_MAGIC = 0x524F4454    // "TDOR"
    const val CMD_PACKET_SIZE = 512
    const val REPLY_PACKET_SIZE = 64

    // Command ids (open_protocol.py).
    const val CMD_PING = 0x0001
    const val CMD_INFO = 0x0002
    const val CMD_SET_BRIGHTNESS = 0x0003
    const val CMD_SET_DISPLAY_CFG = 0x0004
    const val CMD_FRAME_RAW = 0x0011
    const val CMD_FRAME_JPEG = 0x0012
    const val CMD_TEST_PATTERN = 0x0013
    const val CMD_FILL = 0x0014
    const val CMD_RECT_RAW = 0x0022
    const val CMD_PRESENT = 0x0023
    const val CMD_RECT_JPEG = 0x0024

    /** Bridge-only status returned when the screen did not answer. */
    const val STATUS_BRIDGE = 0x00FE

    /** Build a 512-byte command packet. */
    fun buildCommand(
        cmd: Int,
        seq: Int,
        flags: Int = 0,
        payloadLen: Int = 0,
        arg0: Int = 0,
        arg1: Int = 0,
        arg2: Int = 0,
        arg3: Int = 0,
        inlineData: ByteArray = ByteArray(0),
    ): ByteArray {
        require(inlineData.size <= 480) { "inline_data too large" }
        val pkt = ByteArray(CMD_PACKET_SIZE)
        val bb = ByteBuffer.wrap(pkt).order(ByteOrder.LITTLE_ENDIAN)
        bb.putInt(0, CMD_MAGIC)
        bb.putShort(4, cmd.toShort())
        bb.putShort(6, flags.toShort())
        bb.putInt(8, seq)
        bb.putInt(12, payloadLen)
        bb.putInt(16, arg0)
        bb.putInt(20, arg1)
        bb.putInt(24, arg2)
        bb.putInt(28, arg3)
        if (inlineData.isNotEmpty()) {
            System.arraycopy(inlineData, 0, pkt, 32, inlineData.size)
        }
        return pkt
    }

    /** Parse a 64-byte reply. Throws on a short or bad-magic packet. */
    fun parseReply(raw: ByteArray): TdofReply {
        if (raw.size < REPLY_PACKET_SIZE) {
            throw IllegalStateException("Short TDOR reply: ${raw.size} < $REPLY_PACKET_SIZE")
        }
        val bb = ByteBuffer.wrap(raw).order(ByteOrder.LITTLE_ENDIAN)
        val magic = bb.getInt(0)
        if (magic != REPLY_MAGIC) {
            throw IllegalStateException("Bad TDOR reply magic: 0x%08X".format(magic))
        }
        val cmd = bb.getShort(4).toInt() and 0xFFFF
        val status = bb.getShort(6).toInt() and 0xFFFF
        val seq = bb.getInt(8)
        val v0 = bb.getInt(12).toLong() and 0xFFFFFFFFL
        val v1 = bb.getInt(16).toLong() and 0xFFFFFFFFL
        val v2 = bb.getInt(20).toLong() and 0xFFFFFFFFL
        val v3 = bb.getInt(24).toLong() and 0xFFFFFFFFL
        val fwVer = String(raw, 28, 16, Charsets.US_ASCII).trimEnd('\u0000').trim()
        val capabilities = bb.getInt(44).toLong() and 0xFFFFFFFFL
        return TdofReply(
            cmd = cmd,
            status = status,
            seq = seq,
            val0 = v0,
            val1 = v1,
            val2 = v2,
            val3 = v3,
            fwVer = fwVer,
            capabilities = capabilities,
        )
    }

    /** Decode an `INFO` (0x0002) reply into [DisplayInfo]. */
    fun decodeInfo(reply: TdofReply): DisplayInfo {
        // val0 high/low 16 bits = visible width/height; val1 = brightness + target fps.
        val width = (reply.val0 shr 16).toInt() and 0xFFFF
        val height = (reply.val0 and 0xFFFFL).toInt()
        val brightness = (reply.val1 shr 16).toInt() and 0xFF
        val fps = (reply.val1 and 0xFFFFL).toInt()
        return DisplayInfo(
            width = width,
            height = height,
            brightness = brightness,
            fps = fps,
            fwVer = reply.fwVer,
            maxFbBytes = reply.val3,
            capabilities = reply.capabilities,
        )
    }
}

/** Frame/capability/framebuffer constants from `open_protocol.py`. */
object TdofConst {
    // Capability bits (reply 0x2C).
    const val CAP_FRAME_JPEG = 0x00000001L
    const val CAP_READ_MEM = 0x00000002L
    const val CAP_STATS = 0x00000004L
    const val CAP_RECT_RAW = 0x00000008L
    const val CAP_RECT_JPEG = 0x00000010L
    const val CAP_TRIPLE_BUF = 0x00000020L
    const val CAP_DASHBOARD = 0x00000040L
    const val CAP_USB_FS = 0x00000080L

    // Frame / rect / present flags.
    const val FRAME_FLAG_CHECKSUM = 0x0001
    const val FRAME_FLAG_VSYNC = 0x0002
    const val FRAME_FLAG_HOLD = 0x0004
    const val RECT_FLAG_BEGIN = 0x0001
    const val PRESENT_FLAG_QUERY = 0x0001

    // Native framebuffer geometry.
    const val FB_WIDTH = 544
    const val FB_HEIGHT = 1920
    const val FB_BYTES = FB_WIDTH * FB_HEIGHT * 2

    // Logical (visible) panel geometry.
    const val LOGICAL_WIDTH = 1920
    const val LOGICAL_HEIGHT = 462

    const val MAX_JPEG_BYTES = 512 * 1024

    /** Commands whose replies are pipelined (drained on the next non-pipelined command). */
    val PIPELINED_COMMANDS = setOf(
        TdofProtocol.CMD_RECT_RAW,
        TdofProtocol.CMD_RECT_JPEG,
    )
}
