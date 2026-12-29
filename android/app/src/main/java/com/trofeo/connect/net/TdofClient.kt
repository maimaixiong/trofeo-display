package com.trofeo.connect.net

import com.trofeo.connect.model.DisplayInfo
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
 * One command is in flight at a time; the socket is guarded by a lock. Only the
 * non-pipelined control commands (PING / INFO / brightness / test pattern /
 * fill) are implemented here — full JPEG/rectangle frame streaming is a
 * follow-up.
 */
class TdofClient(
    private val host: String,
    private val port: Int = 5410,
    private val timeoutMs: Int = 5000,
) : AutoCloseable {

    private val socket = Socket()
    private var input: DataInputStream? = null
    private var output: java.io.OutputStream? = null
    private val seq = AtomicInteger(0)
    private val lock = Any()
    @Volatile private var closed = false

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

    /** Send one command and wait for its reply. */
    private suspend fun transact(
        cmd: Int,
        flags: Int = 0,
        arg0: Int = 0,
        arg1: Int = 0,
        arg2: Int = 0,
        arg3: Int = 0,
    ): TdofReply = withContext(Dispatchers.IO) {
        val out = output ?: throw TdofException("not connected")
        val inn = input ?: throw TdofException("not connected")
        val mySeq = seq.incrementAndGet()
        val packet = TdofProtocol.buildCommand(
            cmd = cmd, seq = mySeq, flags = flags, arg0 = arg0, arg1 = arg1, arg2 = arg2, arg3 = arg3,
        )
        synchronized(lock) {
            if (closed) throw TdofException("not connected")
            try {
                out.write(packet)
                out.flush()
                val reply = readExact(inn, TdofProtocol.REPLY_PACKET_SIZE)
                val parsed = TdofProtocol.parseReply(reply)
                if (parsed.status == TdofProtocol.STATUS_BRIDGE) {
                    throw TdofException(
                        "bridge: screen did not answer cmd 0x%04X (esp_err 0x%X)"
                            .format(cmd, parsed.val0),
                    )
                }
                if (parsed.status != 0) {
                    throw TdofException(
                        "cmd 0x%04X failed with status=%d (val0=0x%X)"
                            .format(cmd, parsed.status, parsed.val0),
                    )
                }
                parsed
            } catch (e: InterruptedIOException) {
                throw TdofException("timed out waiting for reply", e)
            } catch (e: IOException) {
                throw TdofException("socket error: ${e.message}", e)
            }
        }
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
