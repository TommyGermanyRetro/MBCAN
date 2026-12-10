package de.mbcneo.android

import de.mbcneo.android.transport.CanPacket

// Watches the bus outside the core: which central unit is present and whether a config data stream runs.
// A CS is recognised by its answer to a participant ping (0x31, DLC 8) with device code 0x0050, 0x0000 or
// 0xFFFF in D6/D7 (same rule as the ParaCenter). An MS2 answers with device code 0x0030 (cs2CAN 2.0, 6.1,
// page 41); alone at the track box only the MS2 pings, so a ping (0x30, DLC 0) without a CS answer within
// PING_ANSWER_MS also means MS2 (the CS3 pings as well, but its own answer follows at once). mbcNEO sends
// no ping itself. A data stream (0x42) is regarded as finished after STREAM_QUIET_MS without a stream packet.
class BusWatch {
    var csPresent = false
        private set
    // The CS is a CS3 (device code 0x0050, CS3 plus 13.11.2026): its CAN grid pages are converted plans and are
    // never shown (user 18.11.2026), its layout comes over the network only.
    var cs3Present = false
        private set
    var ms2Present = false
        private set
    var streaming = false
        private set

    private var lastCsAnswerMs = 0L
    private var lastCs3AnswerMs = 0L
    private var lastMs2Ms = 0L
    private var pingMs: Long? = null
    private var lastStreamMs = 0L

    // Returns true when csPresent, ms2Present or streaming changed.
    fun onPacket(packet: CanPacket, nowMs: Long): Boolean {
        val before = listOf(csPresent, cs3Present, ms2Present, streaming)
        when (packet.canId) {
            CAN_ID_PING -> if (packet.dataLength == 0) pingMs = nowMs
            CAN_ID_PING_RESPONSE -> if (packet.dataLength == PING_RESPONSE_DLC) {
                when (deviceCode(packet)) {
                    in CS_DEVICE_CODES -> {
                        lastCsAnswerMs = nowMs
                        csPresent = true
                        if (deviceCode(packet) == CS3_DEVICE_CODE) {
                            lastCs3AnswerMs = nowMs
                            cs3Present = true
                        }
                        ms2Present = false
                        pingMs = null
                    }
                    MS2_DEVICE_CODE -> if (!csPresent) {
                        lastMs2Ms = nowMs
                        ms2Present = true
                    }
                }
            }
            CAN_ID_CONFIG_STREAM -> {
                lastStreamMs = nowMs
                streaming = true
            }
        }
        return before != listOf(csPresent, cs3Present, ms2Present, streaming)
    }

    // Returns true when the stream ended with this call.
    fun tick(nowMs: Long): Boolean {
        if (csPresent && nowMs - lastCsAnswerMs > CS_TIMEOUT_MS) csPresent = false
        if (cs3Present && nowMs - lastCs3AnswerMs > CS_TIMEOUT_MS) cs3Present = false
        val ping = pingMs
        if (ping != null && nowMs - ping > PING_ANSWER_MS) {
            if (!csPresent) {
                lastMs2Ms = ping
                ms2Present = true
            }
            pingMs = null
        }
        if (ms2Present && nowMs - lastMs2Ms > CS_TIMEOUT_MS) ms2Present = false
        if (streaming && nowMs - lastStreamMs > STREAM_QUIET_MS) {
            streaming = false
            return true
        }
        return false
    }

    fun reset() {
        csPresent = false
        cs3Present = false
        ms2Present = false
        streaming = false
        pingMs = null
    }

    private fun deviceCode(packet: CanPacket): Int =
        ((packet.data[6].toInt() and 0xff) shl 8) or (packet.data[7].toInt() and 0xff)

    companion object {
        const val CS_TIMEOUT_MS = 25_000L
        const val STREAM_QUIET_MS = 1_000L
        const val PING_ANSWER_MS = 1_000L
        private const val CAN_ID_PING = 0x30
        private const val CAN_ID_PING_RESPONSE = 0x31
        private const val CAN_ID_CONFIG_STREAM = 0x42
        private const val PING_RESPONSE_DLC = 8
        private const val MS2_DEVICE_CODE = 0x0030
        private const val CS3_DEVICE_CODE = 0x0050
        private val CS_DEVICE_CODES = setOf(0x0050, 0x0000, 0xffff)
    }
}
