package com.trofeo.connect.net

import com.trofeo.connect.model.DisplayInfo
import com.trofeo.connect.model.PresentState
import com.trofeo.connect.model.TdofConst
import com.trofeo.connect.model.TdofProtocol
import com.trofeo.connect.model.TdofReply
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.withContext
import java.io.DataInputStream
import java.io.IOException
import java.io.InterruptedIOException
import java.net.InetSocketAddress
import java.net.Socket
import java.util.concurrent.atomic.AtomicInteger
import kotlin.random.Random

/** Raised when the bridge reports the screen did not answer, or a TDOF error. */
class TdofException(message: String, cause: Throwable? = null) : Exception(message, cause)

/**
 * Raw-TCP client for the wifi_bridge firmware (TDOF over TCP :5410).
 *
 * Covers the control commands (PING / INFO / brightness / test pattern / fill)
 * and the frame pipeline (FRAME_RAW / FRAME_JPEG / RECT_RAW / RECT_JPEG /
 * PRESENT). RECT replies are pipelined and drained by the next non-pipelined
 * command, mirroring `net_device.NetTrofeoDevice`. The socket is guarded by a
 * lock so one command is in flight at a time.
 */
class TdofClient(
    private val host: String,
    private val port: Int = 5410,
    // Generous default: a full 2 MiB FRAME_RAW takes a couple of seconds to push
    // through the bridge's USB full-speed link before its reply arrives.
    private val timeoutMs: Int = 10000,
) : AutoCloseable {

    private val socket = Socket()
    private var input: DataInputStream? = null
    private var output: java.io.OutputStream? = null
    private val seq = AtomicInteger(0)
    private val lock = Any()
    @Volatile private var closed = false

    /** (cmd, seq) of pipelined RECT replies waiting to be drained. */
    private val pending = ArrayDeque<Pair<Int, Int>>()

    suspend fun connect() = withContext(Dispatchers.IO) {
        socket.tcpNoDelay = true
        socket.connect(InetSocketAddress(host, port), timeoutMs)
        socket.soTimeout = timeoutMs
        input = DataInputStream(socket.getInputStream())
        output = socket.getOutputStream()
        closed = false
    }

    override fun close() {
        closed = true
        runCatching { socket.close() }
        input = null
        output = null
    }

    /**
     * Send one command (optionally with a 512-aligned payload) and handle its
     * reply. RECT commands are pipelined: their replies are queued and drained
     * by the next non-pipelined command (normally PRESENT), mirroring
     * `net_device.NetTrofeoDevice`.
     */
    private suspend fun transact(
        cmd: Int,
        flags: Int = 0,
        arg0: Int = 0,
        arg1: Int = 0,
        arg2: Int = 0,
        arg3: Int = 0,
        payload: ByteArray = ByteArray(0),
    ): TdofReply = withContext(Dispatchers.IO) {
        if (payload.isNotEmpty() && payload.size % 512 != 0) {
            throw TdofException("payload must be 512-byte aligned, got ${payload.size}")
        }
        val mySeq = seq.incrementAndGet()
        val packet = TdofProtocol.buildCommand(
            cmd = cmd, seq = mySeq, flags = flags, payloadLen = payload.size,
            arg0 = arg0, arg1 = arg1, arg2 = arg2, arg3 = arg3,
        )
        synchronized(lock) {
            if (closed) throw TdofException("not connected")
            val out = output ?: throw TdofException("not connected")
            val inn = input ?: throw TdofException("not connected")
            try {
                out.write(packet)
                if (payload.isNotEmpty()) out.write(payload)
                out.flush()
                if (cmd in TdofConst.PIPELINED_COMMANDS) {
                    pending.addLast(cmd to mySeq)
                    TdofReply(
                        cmd = cmd, status = 0, seq = mySeq, val0 = payload.size.toLong(),
                        val1 = 0, val2 = 0, val3 = 0, fwVer = "", capabilities = 0,
                    )
                } else {
                    drainLocked(inn)
                    readReplyLocked(inn, cmd, mySeq)
                }
            } catch (e: InterruptedIOException) {
                throw TdofException("timed out waiting for reply", e)
            } catch (e: IOException) {
                throw TdofException("socket error: ${e.message}", e)
            }
        }
    }

    /** Read and validate every queued pipelined reply (caller holds [lock]). */
    private fun drainLocked(input: DataInputStream) {
        while (pending.isNotEmpty()) {
            val (cmd, cmdSeq) = pending.removeFirst()
            readReplyLocked(input, cmd, cmdSeq)
        }
    }

    /** Read one 64-byte reply and check cmd/seq/status (caller holds [lock]). */
    private fun readReplyLocked(input: DataInputStream, cmd: Int, cmdSeq: Int): TdofReply {
        val parsed = TdofProtocol.parseReply(readExact(input, TdofProtocol.REPLY_PACKET_SIZE))
        if (parsed.cmd != cmd || parsed.seq != cmdSeq) {
            throw TdofException(
                "unexpected TDOF reply: cmd=0x%04X seq=%d".format(parsed.cmd, parsed.seq),
            )
        }
        if (parsed.status == TdofProtocol.STATUS_BRIDGE) {
            throw TdofException(
                "bridge: screen did not answer cmd 0x%04X (esp_err 0x%X)".format(cmd, parsed.val0),
            )
        }
        if (parsed.status != 0) {
            throw TdofException(
                "cmd 0x%04X failed with status=%d (val0=0x%X)".format(cmd, parsed.status, parsed.val0),
            )
        }
        return parsed
    }

    private fun readExact(input: DataInputStream, n: Int): ByteArray {
        val buf = ByteArray(n)
        var off = 0
        while (off < n) {
            val read = input.read(buf, off, n - off)
            if (read < 0) throw IOException("bridge closed the connection")
            off += read
        }
        return buf
    }

    /** PING with a random token; returns the firmware version string on success. */
    suspend fun ping(): String {
        val token = Random.nextInt(1, Int.MAX_VALUE)
        val reply = transact(TdofProtocol.CMD_PING, arg0 = token)
        val expected = (token xor 0xA5A55A5A.toInt())
        if (reply.val0.toInt() != expected) {
            throw TdofException("PING token mismatch")
        }
        return reply.fwVer
    }

    suspend fun info(): DisplayInfo = TdofProtocol.decodeInfo(transact(TdofProtocol.CMD_INFO))

    /** [duty] is 0..100 percent hardware backlight. */
    suspend fun setBrightness(duty: Int) {
        transact(TdofProtocol.CMD_SET_BRIGHTNESS, arg0 = duty.coerceIn(0, 100))
    }

    /** [animate] steps the built-in calibration pattern when true. */
    suspend fun testPattern(animate: Boolean = false) {
        transact(TdofProtocol.CMD_TEST_PATTERN, arg0 = if (animate) 1 else 0)
    }

    /** [rgb565] is a packed 16-bit RGB565 color. */
    suspend fun fill(rgb565: Int) {
        transact(TdofProtocol.CMD_FILL, arg0 = rgb565 and 0xFFFF)
    }

    // ---- Frame streaming (open_protocol.py send_* / present) ----------------

    /** Send a full native RGB565 framebuffer and flip the buffers. */
    suspend fun sendRawFrame(
        fbBytes: ByteArray,
        waitVsync: Boolean = false,
        hold: Boolean = false,
    ): TdofReply {
        val supported = setOf(
            TdofConst.FB_WIDTH * TdofConst.FB_HEIGHT * 2,
            592 * TdofConst.FB_HEIGHT * 2,
        )
        if (fbBytes.size !in supported) {
            throw TdofException(
                "expected a native RGB565 framebuffer (${supported.joinToString()} bytes), " +
                    "got ${fbBytes.size}",
            )
        }
        val flags = frameFlags(waitVsync, hold)
        return transact(TdofProtocol.CMD_FRAME_RAW, flags = flags, payload = fbBytes)
    }

    /** Decode a native baseline JPEG (<= 512 KiB) and submit it for scanout. */
    suspend fun sendJpegFrame(
        jpeg: ByteArray,
        vsync: Boolean = true,
        hold: Boolean = false,
    ): TdofReply {
        requireCompleteJpeg(jpeg)
        val payload = padTo512(jpeg)
        val flags = frameFlags(vsync, hold)
        val rep = transact(
            TdofProtocol.CMD_FRAME_JPEG, flags = flags, arg0 = jpeg.size, payload = payload,
        )
        if (rep.capabilities and TdofConst.CAP_FRAME_JPEG == 0L) {
            throw TdofException("device firmware lacks hardware JPEG support")
        }
        return rep
    }

    /** Send a native-coordinate VYUY rectangle (x and width even). */
    suspend fun sendRectRaw(
        x: Int,
        y: Int,
        width: Int,
        height: Int,
        vyuy: ByteArray,
        generation: Int,
        begin: Boolean = false,
    ): TdofReply {
        requireNativeRect(x, y, width, height)
        val expected = width * height * 2
        if (vyuy.size != expected) {
            throw TdofException("expected $expected VYUY bytes, got ${vyuy.size}")
        }
        return transact(
            TdofProtocol.CMD_RECT_RAW,
            flags = if (begin) TdofConst.RECT_FLAG_BEGIN else 0,
            arg0 = (x and 0xFFFF) or ((y and 0xFFFF) shl 16),
            arg1 = (width and 0xFFFF) or ((height and 0xFFFF) shl 16),
            arg2 = generation,
            payload = padTo512(vyuy),
        )
    }

    /** Decode an MCU-aligned baseline JPEG into a native-coordinate rectangle. */
    suspend fun sendRectJpeg(
        x: Int,
        y: Int,
        width: Int,
        height: Int,
        jpeg: ByteArray,
        generation: Int,
        begin: Boolean = false,
    ): TdofReply {
        requireCompleteJpeg(jpeg)
        if ((width and 7) != 0 || (height and 7) != 0 || (x and 1) != 0) {
            throw TdofException("native JPEG rect needs even x and width/height multiples of 8")
        }
        requireNativeRect(x, y, width, height)
        return transact(
            TdofProtocol.CMD_RECT_JPEG,
            flags = if (begin) TdofConst.RECT_FLAG_BEGIN else 0,
            arg0 = (x and 0xFFFF) or ((y and 0xFFFF) shl 16),
            arg1 = (width and 0xFFFF) or ((height and 0xFFFF) shl 16),
            arg2 = generation,
            arg3 = jpeg.size,
            payload = padTo512(jpeg),
        )
    }

    /** Commit the back buffer prepared by RECT_RAW/RECT_JPEG. */
    suspend fun present(
        generation: Int,
        vsync: Boolean = true,
        hold: Boolean = false,
    ): PresentState {
        val flags = frameFlags(vsync, hold)
        val rep = transact(TdofProtocol.CMD_PRESENT, flags = flags, arg0 = generation)
        return presentState(rep)
    }

    /** Query the current scanout generation and VYUY back-buffer age. */
    suspend fun queryPresent(): PresentState = presentState(
        transact(TdofProtocol.CMD_PRESENT, flags = TdofConst.PRESENT_FLAG_QUERY),
    )

    private fun frameFlags(vsync: Boolean, hold: Boolean): Int {
        var flags = 0
        if (vsync) flags = flags or TdofConst.FRAME_FLAG_VSYNC
        if (hold) flags = flags or TdofConst.FRAME_FLAG_HOLD
        return flags
    }

    private fun presentState(rep: TdofReply) = PresentState(
        frontAddr = rep.val0,
        backAge = rep.val1,
        generation = rep.val2.toInt(),
        backAddr = rep.val3,
    )

    private fun requireCompleteJpeg(jpeg: ByteArray) {
        if (jpeg.size < 4 || jpeg.size > TdofConst.MAX_JPEG_BYTES ||
            jpeg[0] != 0xFF.toByte() || jpeg[1] != 0xD8.toByte() ||
            jpeg[jpeg.size - 2] != 0xFF.toByte() || jpeg[jpeg.size - 1] != 0xD9.toByte()
        ) {
            throw TdofException("expected a complete JPEG of at most 512 KiB")
        }
    }

    private fun requireNativeRect(x: Int, y: Int, width: Int, height: Int) {
        if (x < 0 || y < 0 || width <= 0 || height <= 0 || (x and 1) != 0 || (width and 1) != 0 ||
            x + width > TdofConst.FB_WIDTH || y + height > TdofConst.FB_HEIGHT
        ) {
            throw TdofException("invalid native rectangle ($x,$y ${width}x$height)")
        }
    }

    private fun padTo512(data: ByteArray): ByteArray {
        val pad = (512 - (data.size % 512)) % 512
        return if (pad == 0) data else data + ByteArray(pad)
    }

    companion object {
        /** Pack 8-bit r,g,b into RGB565 for [fill]. */
        fun rgbTo565(r: Int, g: Int, b: Int): Int {
            val r5 = (r and 0xFF) shr 3
            val g6 = (g and 0xFF) shr 2
            val b5 = (b and 0xFF) shr 3
            return ((r5 shl 11) or (g6 shl 5) or b5) and 0xFFFF
        }
    }
}
