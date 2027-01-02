package com.myobd.net

import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.async
import kotlinx.coroutines.awaitAll
import kotlinx.coroutines.coroutineScope
import kotlinx.coroutines.withContext
import okhttp3.OkHttpClient
import okhttp3.Request
import org.json.JSONObject
import java.net.Inet4Address
import java.net.NetworkInterface
import java.util.concurrent.TimeUnit

/** One myOBD gateway found on the local network. */
data class DiscoveredDevice(
    /** IPv4 address, e.g. `192.168.3.116`. */
    val ip: String,
    /** Short human-readable label for the list row. */
    val label: String,
)

/** Outcome of a LAN scan. */
sealed interface ScanResult {
    /** No usable private Wi-Fi subnet (e.g. mobile data): scanning is impossible. */
    data object NoNetwork : ScanResult

    /** Scan finished; [devices] may be empty. [subnetBase] is the "192.168.3" prefix. */
    data class Found(val subnetBase: String, val devices: List<DiscoveredDevice>) : ScanResult
}

/**
 * Discovers myOBD gateways on the current Wi-Fi subnet by probing each host's
 * `/api/status` endpoint and matching the gateway's distinctive JSON shape.
 * No firmware support is required; it uses the existing HTTP server.
 */
object DeviceDiscovery {

    private const val PROBE_TIMEOUT_MS = 700L

    /**
     * The "192.168.3" style base of the current private Wi-Fi subnet, or null
     * when the device is not on a usable private network (e.g. mobile data).
     * Prefers a Wi-Fi-like interface when several qualify.
     */
    fun localSubnetBase(): String? {
        val candidates = mutableListOf<Pair<String, String>>() // ifaceName -> subnet base
        try {
            val ifaces = NetworkInterface.getNetworkInterfaces()
            while (ifaces.hasMoreElements()) {
                val iface = ifaces.nextElement()
                if (iface.isLoopback || !iface.isUp) continue
                val addrs = iface.inetAddresses
                while (addrs.hasMoreElements()) {
                    val addr = addrs.nextElement()
                    if (addr is Inet4Address && addr.isSiteLocalAddress) {
                        privateSubnetBase(addr.hostAddress)?.let {
                            candidates += iface.name to it
                        }
                    }
                }
            }
        } catch (_: Exception) {
            // Interface enumeration unavailable; treat as "no network".
        }
        return candidates.firstOrNull { (name, _) ->
            name.contains("wlan") || name.contains("wl") || name.contains("ap")
        }?.second ?: candidates.firstOrNull()?.second
    }

    private fun privateSubnetBase(ip: String?): String? {
        if (ip == null || !ip.contains('.')) return null
        val parts = ip.split(".")
        if (parts.size != 4) return null
        val o1 = parts[0].toIntOrNull() ?: return null
        val o2 = parts[1].toIntOrNull() ?: return null
        val isPrivate = o1 == 10 || (o1 == 192 && o2 == 168) || (o1 == 172 && o2 in 16..31)
        return if (isPrivate) "${parts[0]}.${parts[1]}.${parts[2]}" else null
    }

    /** Probes the whole /24 of the active subnet and returns the myOBD gateways. */
    suspend fun scan(): ScanResult {
        val base = localSubnetBase() ?: return ScanResult.NoNetwork
        val client = OkHttpClient.Builder()
            .connectTimeout(PROBE_TIMEOUT_MS, TimeUnit.MILLISECONDS)
            .readTimeout(PROBE_TIMEOUT_MS, TimeUnit.MILLISECONDS)
            .retryOnConnectionFailure(false)
            .build()
        val devices = coroutineScope {
            (1..254).map { octet ->
                async(Dispatchers.IO) { probe(client, "$base.$octet") }
            }.awaitAll().filterNotNull()
        }
        return ScanResult.Found(base, devices)
    }

    private suspend fun probe(client: OkHttpClient, ip: String): DiscoveredDevice? =
        withContext(Dispatchers.IO) {
            try {
                val request = Request.Builder().url("http://$ip/api/status").get().build()
                client.newCall(request).execute().use { resp ->
                    if (!resp.isSuccessful) return@use null
                    val body = resp.body?.string() ?: return@use null
                    if (isMyObdGateway(body)) DiscoveredDevice(ip, "myOBD gateway") else null
                }
            } catch (_: Exception) {
                null // host absent, closed port, or non-HTTP: not a gateway
            }
        }

    /** A myOBD gateway's /api/status has an `obd` object with `rpm` and a `can`
     * object with `state`; ordinary web servers do not. */
    private fun isMyObdGateway(json: String): Boolean = try {
        val root = JSONObject(json)
        val obd = root.optJSONObject("obd")
        val can = root.optJSONObject("can")
        obd != null && obd.has("rpm") && can != null && can.has("state")
    } catch (_: Exception) {
        false
    }
}
