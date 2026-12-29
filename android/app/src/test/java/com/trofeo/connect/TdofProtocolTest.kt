package com.trofeo.connect

import com.trofeo.connect.model.TdofProtocol
import org.junit.Assert.assertEquals
import org.junit.Test
import java.nio.ByteBuffer
import java.nio.ByteOrder

class TdofProtocolTest {

    @Test
    fun buildCommandHasMagicAndFields() {
        val pkt = TdofProtocol.buildCommand(
            cmd = TdofProtocol.CMD_PING, seq = 7, flags = 0x02, arg0 = 0x1234,
        )
        assertEquals(TdofProtocol.CMD_PACKET_SIZE, pkt.size)
        val bb = ByteBuffer.wrap(pkt).order(ByteOrder.LITTLE_ENDIAN)
        assertEquals(TdofProtocol.CMD_MAGIC, bb.getInt(0))
        assertEquals(TdofProtocol.CMD_PING.toShort(), bb.getShort(4))
        assertEquals(0x02.toShort(), bb.getShort(6))
        assertEquals(7, bb.getInt(8))
        assertEquals(0x1234, bb.getInt(16))
    }

    @Test
    fun parsesReplyAndDecodesInfo() {
        // Craft a 64-byte INFO reply: 1920x462, brightness 80, 60 FPS.
        val reply = ByteArray(TdofProtocol.REPLY_PACKET_SIZE)
        val bb = ByteBuffer.wrap(reply).order(ByteOrder.LITTLE_ENDIAN)
        bb.putInt(0, TdofProtocol.REPLY_MAGIC)
        bb.putShort(4, TdofProtocol.CMD_INFO.toShort())
        bb.putShort(6, 0) // status ok
        bb.putInt(8, 3) // seq
        bb.putInt(12, (1920 shl 16) or 462) // val0 width/height
        bb.putInt(16, (80 shl 16) or 60) // val1 brightness/fps
        val fw = "TDOF-DISP-1.2"
        System.arraycopy(fw.toByteArray(), 0, reply, 28, fw.size)

        val parsed = TdofProtocol.parseReply(reply)
        assertEquals(TdofProtocol.CMD_INFO, parsed.cmd)
        assertEquals(0, parsed.status)
        assertEquals(3, parsed.seq)
        assertEquals("TDOF-DISP-1.2", parsed.fwVer)

        val info = TdofProtocol.decodeInfo(parsed)
        assertEquals(1920, info.width)
        assertEquals(462, info.height)
        assertEquals(80, info.brightness)
        assertEquals(60, info.fps)
    }

    @Test(expected = IllegalStateException::class)
    fun rejectsBadMagic() {
        val reply = ByteArray(TdofProtocol.REPLY_PACKET_SIZE) // all zero -> bad magic
        TdofProtocol.parseReply(reply)
    }
}
