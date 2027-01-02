package com.myobd.model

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

/** Response of `GET /api/obd?pid=NN`: one on-demand PID query. */
data class ObdPidValue(
    /** Echoed PID identifier, e.g. `0x0C`. */
    val pid: String,
    /** Decoded value, or null when the PID could not be decoded. */
    val value: Float?,
    /** Unit reported by the gateway, empty when not decoded. */
    val unit: String,
    /** Response payload as space-separated hex bytes, e.g. `18 74 00 00 00`. */
    val raw: String,
)

/** Response of `GET /api/dtc`: stored trouble codes. */
data class DtcReport(
    val count: Int,
    val dtcs: List<String>,
)

/** Response of `GET /api/readiness`: emissions monitor status. */
data class ReadinessReport(
    /** Monitor bitmap as space-separated hex bytes, e.g. `81 00 00 00`. */
    val monitors: String,
)

/** Response of `GET /api/uds/did?did=NNNN`: UDS ReadDataByIdentifier (0x22). */
data class UdsDidResult(
    /** Echoed DID, e.g. `F190`. */
    val did: String,
    /** VIN when the DID is 0xF190 (17 ASCII chars), otherwise null. */
    val vin: String?,
    /** Identifier bytes as space-separated hex. */
    val data: String,
)

/** Response of `GET /api/wifi`: the gateway's current Wi-Fi configuration. */
data class WifiSettings(
    /** Connection mode, `sta` (client) or `ap` (hotspot). */
    val mode: String,
    /** SSID the board is associated with (STA) or broadcasts (AP). */
    val ssid: String,
    /** Current IP address, empty when not yet assigned. */
    val ip: String,
    /** Whether the STA interface has an active link. */
    val connected: Boolean,
    /** Whether a manual override configuration is active. */
    val override: Boolean,
)

/** Response of `GET /api/mqtt`: the gateway's current MQTT configuration. */
data class MqttSettings(
    val enabled: Boolean,
    val broker: String,
    val port: Int,
    val username: String,
    val baseTopic: String,
    val deviceId: String,
    /** Whether the broker connection is currently up. */
    val connected: Boolean,
)

/** Response of `GET /api/poll`: the gateway's current OBD poll settings. */
data class PollSettings(
    val enabled: Boolean,
    /** Poll interval in milliseconds; 0 stops polling. */
    val intervalMs: Int,
)
