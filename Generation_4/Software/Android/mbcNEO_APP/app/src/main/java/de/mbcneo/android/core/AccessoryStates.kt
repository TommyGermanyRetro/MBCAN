package de.mbcneo.android.core

import de.mbcneo.android.transport.CanPacket

// mbcNEO Stellpult (concept 5.4, user 17.11.2026): position per accessory Loc-ID (MM 0x3000 + address - 1,
// DCC 0x3800 + address - 1, cs2CAN 2.0 chapter 1.4) from own commands and every switch command or answer on
// the bus (0x0B, power on). An address without any seen command has no entry = position unknown. Every switch
// also gets a rising sequence number (`orderSnapshot`): a multi-aspect signal shows the aspect of the newer of
// its two addresses, and a switch that leaves the position unchanged still changes the published state.
//
// Outputs currently switched on ("power on" without "off" yet) show an uncoupler taster held at another
// device (CS3: "on" repeated while held, "off" on release, G0.13); without a new "on" for ACTIVE_HOLD_MS an
// output counts as off again, so a lost "off" does not keep it on.
class AccessoryStates {
    private val states = LinkedHashMap<Int, Boolean>()
    private val active = HashMap<Int, Long>()
    private val order = HashMap<Int, Long>()
    private var sequence = 0L
    // counts only switch commands seen on the bus (not own sends): the echo of an own command (concept 6.4)
    private val echo = HashMap<Int, Long>()

    fun snapshot(): Map<Int, Boolean> = LinkedHashMap(states)

    fun activeSnapshot(): Set<Int> = HashSet(active.keys)

    fun orderSnapshot(): Map<Int, Long> = HashMap(order)

    fun echoSnapshot(): Map<Int, Long> = HashMap(echo)

    fun follow(packet: CanPacket, now: Long = System.currentTimeMillis()): Boolean {
        if (packet.canId != CAN_ID_ACCESSORY && packet.canId != CAN_ID_ACCESSORY + 1) return false
        val d = packet.data
        val switch = packet.dataLength == SWITCH_DLC ||
            (packet.dataLength == SWITCH_TIME_DLC && (d[2].toInt() and 0xff) != MBCAN_LOCID)
        if (!switch || d[0] != 0.toByte() || d[1] != 0.toByte()) return false
        val locId = ((d[2].toInt() and 0xff) shl 8) or (d[3].toInt() and 0xff)
        if (locId !in MM_BASE..LAST_LOC_ID) return false
        if (d[5] == 0.toByte()) {
            active.remove(locId)
            return false
        }
        active[locId] = now
        set(locId, d[4] != 0.toByte())
        echo[locId] = sequence
        return true
    }

    // Returns true when an output was dropped.
    fun expire(now: Long): Boolean = active.entries.removeIf { now - it.value > ACTIVE_HOLD_MS }

    fun markSent(locId: Int, green: Boolean) {
        set(locId, green)
    }

    private fun set(locId: Int, green: Boolean) {
        states.remove(locId)
        states[locId] = green
        order[locId] = ++sequence
    }

    companion object {
        const val MM_BASE = 0x3000
        const val DCC_BASE = 0x3800
        const val LAST_LOC_ID = 0x3FFF
        private const val CAN_ID_ACCESSORY = 0x16
        private const val SWITCH_DLC = 6
        private const val SWITCH_TIME_DLC = 8
        private const val MBCAN_LOCID = 0x18
        private const val ACTIVE_HOLD_MS = 1_000L

        fun locId(address: Int, dcc: Boolean): Int = (if (dcc) DCC_BASE else MM_BASE) + address - 1
    }
}
