package com.trofeo.connect.model

/** Which Trofeo firmware the app is talking to. */
enum class DeviceType {
    /** wifi_can: HTTP :80 status/frames/send + TCP :3333 raw CAN. */
    CAN_GATEWAY,

    /** wifi_bridge: TCP :5410 binary TDOF display protocol. */
    DISPLAY_BRIDGE,
}

/** `wifi` block of `/api/status`. */
data class WifiInfo(
    val mode: String,
    val ssid: String,
    val ip: String,
    val connected: Boolean,
)

/** `can` block of `/api/status`. */
data class CanStatus(
    val state: String,
    val rx: Long,
    val tx: Long,
    val txErrors: Long,
    val txQueued: Long,
    val txDrops: Long,
    val rxMissed: Long,
    val busErrors: Long,
    val arbLost: Long,
    val obdSeen: Boolean,
)

/** `obd` block of `/api/status`. */
data class ObdValues(
    val rpm: Float,
    val speed: Float,
    val coolant: Float,
    val voltage: Float,
    val rpmValid: Boolean,
    val speedValid: Boolean,
    val coolantValid: Boolean,
    val voltageValid: Boolean,
)

/** Full `/api/status` response. */
data class AppStatus(
    val uptimeMs: Long,
    val httpPort: Int,
    val tcpPort: Int,
    val wifi: WifiInfo,
    val can: CanStatus,
    val obd: ObdValues,
)

/** One received CAN frame, as returned by `/api/frames` and the TCP stream. */
data class CanFrame(
    val seq: Long,
    val ms: Long,
    /** Identifier as hex text, e.g. `7E8` (std) or `18DAF110` (ext). */
    val id: String,
    val ext: Boolean,
    val rtr: Boolean,
    val dlc: Int,
    /** Payload as uppercase hex pairs, e.g. `04410C2EE0000000`. */
    val data: String,
)

/** A frame the user wants to transmit, before it is serialized to can-utils text. */
data class CanFrameSpec(
    val id: Long,
    val ext: Boolean,
    val rtr: Boolean,
    val data: ByteArray,
) {
    /** can-utils text, e.g. `7DF#02010C0000000000`. */
    fun toCanUtils(): String = CanFrameCodec.encode(id, ext, rtr, data)

    override fun equals(other: Any?): Boolean {
        if (this === other) return true
        if (other !is CanFrameSpec) return false
        return id == other.id && ext == other.ext && rtr == other.rtr &&
            data.contentEquals(other.data)
    }

    override fun hashCode(): Int = 31 * (31 * (31 * id.hashCode() + ext.hashCode()) +
        rtr.hashCode()) + data.contentHashCode()
}

/** Parsed 64-byte TDOF reply from the display bridge. */
data class TdofReply(
    val cmd: Int,
    val status: Int,
    val seq: Int,
    val val0: Long,
    val val1: Long,
    val val2: Long,
    val val3: Long,
    val fwVer: String,
    val capabilities: Long,
)

/** Decoded `INFO` (cmd 0x0002) reply, with capability bits. */
data class DisplayInfo(
    val width: Int,
    val height: Int,
    val brightness: Int,
    val fps: Int,
    val fwVer: String,
    /** `val3`: native full-frame byte count (e.g. 544*1920*2). */
    val maxFbBytes: Long,
    val capabilities: Long,
) {
    val supportsJpeg: Boolean get() = capabilities and TdofConst.CAP_FRAME_JPEG != 0L
    val supportsRectRaw: Boolean get() = capabilities and TdofConst.CAP_RECT_RAW != 0L
    val supportsRectJpeg: Boolean get() = capabilities and TdofConst.CAP_RECT_JPEG != 0L

    /** Native framebuffer column count implied by [maxFbBytes] (544 or 592). */
    val framebufferWidth: Int
        get() = if (maxFbBytes > 0) (maxFbBytes / (TdofConst.FB_HEIGHT * 2)).toInt() else TdofConst.FB_WIDTH
}

/** Result of `PRESENT` / `query_present`: scanout generation and back-buffer age. */
data class PresentState(
    val frontAddr: Long,
    val backAge: Long,
    val generation: Int,
    val backAddr: Long,
)
