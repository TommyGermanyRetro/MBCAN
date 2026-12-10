package de.mbcneo.android.core

import de.mbcneo.android.transport.CanPacket

// Occupancy of s88 contacts for the track layout (concept 5.5): every s88 event (0x11, in the CAN id 0x23, DLC 8:
// device D0-D1, contact D2-D3, old D4, new D5; CAN log 17.11.2026: 00 02 03 E9 00 01 = device 2, contact 1001
// occupied). Key = device << 16 | contact, as the CS3 article (s88kennung, s88kontakt).
class S88States {
    private val occupied = HashSet<Int>()

    fun snapshot(): Set<Int> = HashSet(occupied)

    fun follow(packet: CanPacket): Boolean {
        if (packet.canId != CAN_ID_S88_EVENT || packet.dataLength != EVENT_DLC) return false
        val d = packet.data
        val key = key(((d[0].toInt() and 0xff) shl 8) or (d[1].toInt() and 0xff), ((d[2].toInt() and 0xff) shl 8) or (d[3].toInt() and 0xff))
        return if (d[5] != 0.toByte()) occupied.add(key) else occupied.remove(key)
    }

    companion object {
        private const val CAN_ID_S88_EVENT = 0x23
        private const val EVENT_DLC = 8

        fun key(device: Int, contact: Int): Int = (device shl 16) or (contact and 0xffff)
    }
}
