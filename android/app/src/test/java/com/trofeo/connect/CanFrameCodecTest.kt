package com.trofeo.connect

import com.trofeo.connect.model.CanFrameCodec
import org.junit.Assert.assertArrayEquals
import org.junit.Assert.assertEquals
import org.junit.Assert.assertThrows
import org.junit.Test

class CanFrameCodecTest {

    @Test
    fun encodesStandardFrame() {
        val data = byteArrayOf(0x02, 0x01, 0x0C, 0x00, 0x00, 0x00, 0x00, 0x00)
        assertEquals("7DF#02010C0000000000", CanFrameCodec.encode(0x7DF, false, false, data))
    }

    @Test
    fun encodesExtendedFrame() {
        val data = byteArrayOf(0x02, 0x01, 0x10)
        assertEquals("18DAF110#020110", CanFrameCodec.encode(0x18DAF110, true, false, data))
    }

    @Test
    fun encodesRemoteFrame() {
        assertEquals("123#R", CanFrameCodec.encode(0x123, false, true, ByteArray(0)))
    }

    @Test
    fun decodesStandardFrame() {
        val spec = CanFrameCodec.decode("7DF#02010C0000000000")
        assertEquals(0x7DF, spec.id)
        assertEquals(false, spec.ext)
        assertEquals(false, spec.rtr)
        assertArrayEquals(
            byteArrayOf(0x02, 0x01, 0x0C, 0x00, 0x00, 0x00, 0x00, 0x00),
            spec.data,
        )
    }

    @Test
    fun decodesRemoteFrame() {
        val spec = CanFrameCodec.decode("123#R")
        assertEquals(0x123, spec.id)
        assertEquals(true, spec.rtr)
        assertEquals(0, spec.data.size)
    }

    @Test
    fun roundTrips() {
        val original = "7E8#04410C2EE0000000"
        val spec = CanFrameCodec.decode(original)
        assertEquals(original, CanFrameCodec.encode(spec.id, spec.ext, spec.rtr, spec.data))
    }

    @Test
    fun rejectsMissingHash() {
        assertThrows(Exception::class.java) { CanFrameCodec.decode("7DF02010C") }
    }

    @Test
    fun rejectsBadIdLength() {
        assertThrows(Exception::class.java) { CanFrameCodec.decode("7D#02010C") }
    }

    @Test
    fun rejectsOddDataLength() {
        assertThrows(Exception::class.java) { CanFrameCodec.decode("7DF#020") }
    }
}
