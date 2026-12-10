package de.mbcneo.android.core

import de.mbcneo.android.transport.CanPacket

// value: speed bus value 0-1000; functions: bit n = function n (F0-F31).
data class DirectLocoState(val value: Int = 0, val forward: Boolean = true, val functions: Int = 0)

// mbcNEO driving desks (user 14.11.2026): every loco of the loco list has its own desk and is driven with its
// real Loc-ID, independent of the Connect6021 slots and of "Mapping"/"Mapping & Direkt". The state per Loc-ID
// follows own commands and all speed, direction and function commands on the bus. Queries are not answered,
// that is done by the central unit the loco belongs to. In commands, `address` is the Loc-ID.
class DirectLocos {
    private val states = HashMap<Int, DirectLocoState>()

    fun state(locId: Int): DirectLocoState = states[locId] ?: DirectLocoState()

    fun snapshot(): Map<Int, DirectLocoState> = HashMap(states)

    fun buildCommand(command: LocomotiveCommand): CanPacket? {
        val st = state(command.address)
        return when (command) {
            is LocomotiveCommand.Speed -> speed(command.address, command.step * MM_SPEED_STEP, st)
            is LocomotiveCommand.FineSpeed -> speed(command.address, command.value, st)
            is LocomotiveCommand.Direction ->
                if (command.forward == st.forward) null else packet(CAN_ID_DIRECTION, command.address, byteArrayOf(dir(command.forward).toByte()))
            is LocomotiveCommand.Function -> {
                require(command.index in 0..FUNCTION_MAX) { "Function index is out of range." }
                if (command.on == on(st, command.index)) {
                    null
                } else {
                    packet(CAN_ID_FUNCTION, command.address, byteArrayOf(command.index.toByte(), if (command.on) 1 else 0))
                }
            }
        }
    }

    fun markCommandSent(command: LocomotiveCommand) {
        val id = command.address
        val st = state(id)
        states[id] = when (command) {
            is LocomotiveCommand.Speed -> st.copy(value = command.step * MM_SPEED_STEP)
            is LocomotiveCommand.FineSpeed -> st.copy(value = command.value)
            is LocomotiveCommand.Direction -> st.copy(forward = command.forward)
            is LocomotiveCommand.Function -> st.copy(functions = withFunction(st.functions, command.index, command.on))
        }
    }

    // Commands and answers of the track format processor for any Loc-ID (cs2CAN 2.0: speed DLC 6, direction
    // DLC 5, function DLC 6 or 8); nothing is sent.
    fun follow(packet: CanPacket): Boolean {
        val command = packet.canId and 0xfe
        val d = packet.data
        val valid = when (command) {
            CAN_ID_SPEED -> packet.dataLength == 6
            CAN_ID_DIRECTION -> packet.dataLength == 5
            CAN_ID_FUNCTION -> packet.dataLength == 6 || packet.dataLength == 8
            else -> false
        }
        if (!valid) return false
        val id = ((d[0].toInt() and 0xff) shl 24) or ((d[1].toInt() and 0xff) shl 16) or
            ((d[2].toInt() and 0xff) shl 8) or (d[3].toInt() and 0xff)
        val st = state(id)
        val next = when (command) {
            CAN_ID_SPEED -> st.copy(value = (((d[4].toInt() and 0xff) shl 8) or (d[5].toInt() and 0xff)).coerceIn(0, FINE_SPEED_MAX))
            CAN_ID_DIRECTION -> when (d[4].toInt() and 0xff) {
                DIR_FORWARD -> st.copy(forward = true)
                DIR_BACKWARD -> st.copy(forward = false)
                DIR_TOGGLE -> st.copy(forward = !st.forward)
                else -> return false
            }
            else -> {
                val index = d[4].toInt() and 0xff
                if (index !in 0..FUNCTION_MAX) return false
                st.copy(functions = withFunction(st.functions, index, d[5].toInt() != 0))
            }
        }
        if (next == states[id]) return false
        states[id] = next
        return true
    }

    private fun speed(id: Int, value: Int, st: DirectLocoState): CanPacket? {
        require(value in 0..FINE_SPEED_MAX) { "Speed value is out of range." }
        return if (value == st.value) null else packet(CAN_ID_SPEED, id, byteArrayOf((value ushr 8).toByte(), value.toByte()))
    }

    private fun on(st: DirectLocoState, index: Int): Boolean = st.functions and (1 shl index) != 0

    private fun withFunction(bits: Int, index: Int, on: Boolean): Int = if (on) bits or (1 shl index) else bits and (1 shl index).inv()

    private fun dir(forward: Boolean): Int = if (forward) DIR_FORWARD else DIR_BACKWARD

    private fun packet(canId: Int, id: Int, payload: ByteArray): CanPacket = CanPacket.create(
        priority = 0,
        canId = canId,
        hashHigh = COMMAND_HASH_HIGH,
        hashLow = COMMAND_HASH_LOW,
        data = byteArrayOf((id ushr 24).toByte(), (id ushr 16).toByte(), (id ushr 8).toByte(), id.toByte()) + payload,
    )

    companion object {
        const val FUNCTION_MAX = 31
        const val FINE_SPEED_MAX = 1000
        const val MM_SPEED_STEP = 68
        private const val CAN_ID_SPEED = 0x08
        private const val CAN_ID_DIRECTION = 0x0a
        private const val CAN_ID_FUNCTION = 0x0c
        private const val DIR_FORWARD = 1
        private const val DIR_BACKWARD = 2
        private const val DIR_TOGGLE = 3
        private const val COMMAND_HASH_HIGH = 0x03
        private const val COMMAND_HASH_LOW = 0x00
    }
}
