package com.trofeo.connect.model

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
}
