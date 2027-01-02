package com.myobd.model

import org.json.JSONArray
import org.json.JSONObject
import org.json.JSONException

/** Parses the firmware's JSON responses with the platform `org.json`. */
object StatusParser {

    fun parseStatus(json: String): AppStatus {
        val root: JSONObject
        try {
            root = JSONObject(json)
        } catch (e: JSONException) {
            throw IllegalStateException("Invalid /api/status JSON", e)
        }

        val ports = root.optJSONObject("ports")
        val wifiObj = root.getJSONObject("wifi")
        val canObj = root.getJSONObject("can")
        val obdObj = root.getJSONObject("obd")
        val validObj = obdObj.optJSONObject("valid") ?: JSONObject()

        val wifi = WifiInfo(
            mode = wifiObj.optString("mode", ""),
            ssid = wifiObj.optString("ssid", ""),
            ip = wifiObj.optString("ip", ""),
            connected = wifiObj.optBoolean("connected", false),
        )
        val can = CanStatus(
            state = canObj.optString("state", ""),
            rx = canObj.optLong("rx", 0),
            tx = canObj.optLong("tx", 0),
            txErrors = canObj.optLong("tx_errors", 0),
            txQueued = canObj.optLong("tx_queued", 0),
            txDrops = canObj.optLong("tx_drops", 0),
            rxMissed = canObj.optLong("rx_missed", 0),
            busErrors = canObj.optLong("bus_errors", 0),
            arbLost = canObj.optLong("arb_lost", 0),
            obdSeen = canObj.optBoolean("obd_seen", false),
        )
        val obd = ObdValues(
            rpm = obdObj.optDouble("rpm", 0.0).toFloat(),
            speed = obdObj.optDouble("speed", 0.0).toFloat(),
            coolant = obdObj.optDouble("coolant", 0.0).toFloat(),
            voltage = obdObj.optDouble("voltage", 0.0).toFloat(),
            rpmValid = validObj.optBoolean("rpm", false),
            speedValid = validObj.optBoolean("speed", false),
            coolantValid = validObj.optBoolean("coolant", false),
            voltageValid = validObj.optBoolean("voltage", false),
        )

        return AppStatus(
            uptimeMs = root.optLong("uptime_ms", 0),
            httpPort = ports?.optInt("http", 80) ?: 80,
            tcpPort = ports?.optInt("tcp", 3333) ?: 3333,
            wifi = wifi,
            can = can,
            obd = obd,
        )
    }

    fun parseFrames(json: String): List<CanFrame> {
        val arr: JSONArray
        try {
            arr = JSONArray(json)
        } catch (e: JSONException) {
            throw IllegalStateException("Invalid /api/frames JSON", e)
        }
        val out = ArrayList<CanFrame>(arr.length())
        for (i in 0 until arr.length()) {
            val o = arr.getJSONObject(i)
            out += CanFrame(
                seq = o.optLong("seq", 0),
                ms = o.optLong("ms", 0),
                id = o.optString("id", ""),
                ext = o.optBoolean("ext", false),
                rtr = o.optBoolean("rtr", false),
                dlc = o.optInt("dlc", 0),
                data = o.optString("data", ""),
            )
        }
        return out
    }

    fun parseObdPid(json: String): ObdPidValue {
        val root = parseRoot(json, "obd")
        requireOk(root, "obd")
        return ObdPidValue(
            pid = root.optString("pid", ""),
            // `value` is JSON null when the PID could not be decoded.
            value = if (root.isNull("value")) null else root.optDouble("value", 0.0).toFloat(),
            unit = root.optString("unit", ""),
            raw = root.optString("raw", ""),
        )
    }

    fun parseDtc(json: String): DtcReport {
        val root = parseRoot(json, "dtc")
        requireOk(root, "dtc")
        val arr = root.optJSONArray("dtcs") ?: JSONArray()
        val dtcs = ArrayList<String>(arr.length())
        for (i in 0 until arr.length()) {
            dtcs += arr.optString(i, "")
        }
        return DtcReport(count = root.optInt("count", dtcs.size), dtcs = dtcs)
    }

    fun parseReadiness(json: String): ReadinessReport {
        val root = parseRoot(json, "readiness")
        requireOk(root, "readiness")
        return ReadinessReport(monitors = root.optString("monitors", ""))
    }

    /** `GET /api/vin` → {"ok":true,"vin":"..."} */
    fun parseVin(json: String): String {
        val root = parseRoot(json, "vin")
        requireOk(root, "vin")
        return root.optString("vin", "")
    }

    /** `GET /api/uds/did?did=` → {"ok":true,"did":"F190","vin":"...","data":"..."} */
    fun parseUdsDid(json: String): UdsDidResult {
        val root = parseRoot(json, "uds/did")
        requireOk(root, "uds/did")
        return UdsDidResult(
            did = root.optString("did", ""),
            vin = if (root.isNull("vin")) null else root.optString("vin", ""),
            data = root.optString("data", ""),
        )
    }

    /** `POST /api/uds/security` → {"ok":true,"unlocked":true} */
    fun parseUdsSecurity(json: String): Boolean {
        val root = parseRoot(json, "uds/security")
        requireOk(root, "uds/security")
        return root.optBoolean("unlocked", false)
    }

    /** `GET /api/wifi` → {"ok":true,"mode":"sta","ssid":"...","ip":"...","connected":true,"override":true} */
    fun parseWifi(json: String): WifiSettings {
        val root = parseRoot(json, "wifi")
        requireOk(root, "wifi")
        return WifiSettings(
            mode = root.optString("mode", ""),
            ssid = root.optString("ssid", ""),
            ip = root.optString("ip", ""),
            connected = root.optBoolean("connected", false),
            override = root.optBoolean("override", false),
        )
    }

    /** `GET /api/mqtt` → {"ok":true,"enabled":B,"broker":"...","port":N,...} (never carries a password). */
    fun parseMqtt(json: String): MqttSettings {
        val root = parseRoot(json, "mqtt")
        requireOk(root, "mqtt")
        return MqttSettings(
            enabled = root.optBoolean("enabled", false),
            broker = root.optString("broker", ""),
            port = root.optInt("port", 0),
            username = root.optString("username", ""),
            baseTopic = root.optString("base_topic", ""),
            deviceId = root.optString("device_id", ""),
            connected = root.optBoolean("connected", false),
        )
    }

    /** `GET /api/poll` → {"ok":true,"enabled":true,"interval_ms":200} */
    fun parsePoll(json: String): PollSettings {
        val root = parseRoot(json, "poll")
        requireOk(root, "poll")
        return PollSettings(
            enabled = root.optBoolean("enabled", false),
            intervalMs = root.optInt("interval_ms", 0),
        )
    }

    /** `GET /api/can` → {"ok":true,"baud_kbps":500} */
    fun parseCanBaud(json: String): Int {
        val root = parseRoot(json, "can")
        requireOk(root, "can")
        return root.optInt("baud_kbps", 0)
    }

    /**
     * Ack of a config POST that is applied immediately or after a reboot:
     * {"ok":true,"restarting":true}. Returns true when the board accepted the
     * change; throws with the firmware's `error` text otherwise.
     */
    fun parseAck(json: String): Boolean {
        val root = parseRoot(json, "ack")
        requireOk(root, "ack")
        return true
    }

    private fun parseRoot(json: String, what: String): JSONObject {
        try {
            return JSONObject(json)
        } catch (e: JSONException) {
            throw IllegalStateException("Invalid /api/$what JSON", e)
        }
    }

    /** Throws with the firmware's `error` text when the response is not `ok`. */
    private fun requireOk(root: JSONObject, what: String) {
        if (!root.optBoolean("ok", false)) {
            throw IllegalStateException(root.optString("error", "unknown error from /api/$what"))
        }
    }
}
