package de.mbcneo.android.core

import de.mbcneo.android.transport.CanPacket

// fineSpeed: bus value 0-1000 (DCC/mfx); functions32: bit n = function n (F0-F31).
data class LocomotiveState(
    val speed: Int,
    val forward: Boolean,
    val f0: Boolean,
    val functions: Int,
    val controllable: Boolean,
    val fineSpeed: Int = speed * 68,
    val functions32: Int = 0,
)

sealed interface LocomotiveCommand {
    val address: Int

    data class Speed(override val address: Int, val step: Int) : LocomotiveCommand
    data class Direction(override val address: Int, val forward: Boolean) : LocomotiveCommand
    data class Function(override val address: Int, val index: Int, val on: Boolean) : LocomotiveCommand
    data class FineSpeed(override val address: Int, val value: Int) : LocomotiveCommand
}

// Loco database inside the system array (Mbc89Com::lokAt(): 80 records of 10 bytes from offset
// MBC_89_S_LOKS); address 80 is stored in record 0.
// mbcNEO (concept 5.2.1): the fine speed value and F5-F31 of DCC/mfx locos are kept outside the system
// array; speed step and f0-f4 in the array follow them, so ParaCenter and CS still see an unchanged mbc89.
class Mbc89Locomotives(private val array: ByteArray) {
    private val assignedInBlock = BooleanArray(COUNT)
    private var assignmentBlockOpen = false
    private val fine = IntArray(COUNT) { -1 }
    private val extFunctions = IntArray(COUNT)

    fun reset(mapping: Int) {
        for (index in 0 until COUNT) {
            val base = recordOffset(index)
            array[base + SPEED] = 0
            array[base + DIR] = DIR_FORWARD.toByte()
            array[base + F0] = 0
            array[base + FX] = 0
            array[base + ADDR4] = 0
            array[base + ADDR3] = 0
            array[base + ADDR2] = 0
            array[base + ADDR1] = index.toByte()
            array[base + MAPPED] = mapping.toByte()
            array[base + INFRA] = 0
            fine[index] = -1
            extFunctions[index] = 0
        }
        array[recordOffset(0) + ADDR1] = SLOT_80.toByte()
    }

    fun resetAddresses() {
        for (index in 0 until COUNT) {
            val base = recordOffset(index)
            array[base + ADDR4] = 0
            array[base + ADDR3] = 0
            array[base + ADDR2] = 0
            array[base + ADDR1] = index.toByte()
        }
        array[recordOffset(0) + ADDR1] = SLOT_80.toByte()
    }

    fun beginAssignmentBlock() {
        resetAddresses()
        assignedInBlock.fill(false)
        assignmentBlockOpen = true
    }

    // The CS sends the complete list of assignments in every block. A slot that was handed over before
    // but is missing from the list returns to its MM address with the configured mapping and an idle state.
    fun endAssignmentBlock(mapping: Int) {
        if (!assignmentBlockOpen) return
        assignmentBlockOpen = false
        for (index in 0 until COUNT) {
            val base = recordOffset(index)
            if (assignedInBlock[index] || byte(base + MAPPED) and MAPPED_ECHT == 0) continue
            array[base + SPEED] = 0
            array[base + DIR] = DIR_FORWARD.toByte()
            array[base + F0] = 0
            array[base + FX] = 0
            array[base + MAPPED] = mapping.toByte()
            fine[index] = -1
            extFunctions[index] = 0
        }
    }

    fun assign(slot: Int, guid: ByteArray) {
        val index = if (slot == SLOT_80) 0 else slot
        val base = recordOffset(index)
        guid.copyInto(array, destinationOffset = base + ADDR4, endIndex = GUID_LENGTH)
        array[base + MAPPED] = (MAPPED_ON or MAPPED_ECHT).toByte()
        assignedInBlock[index] = true
    }

    fun applyMapping(mapping: Int) {
        for (index in 0 until COUNT) {
            val base = recordOffset(index)
            if (byte(base + MAPPED) and MAPPED_ECHT == 0) array[base + MAPPED] = mapping.toByte()
        }
    }

    fun mapping(slot: Int): LocomotiveMapping {
        val base = recordOffset(slot)
        return LocomotiveMapping(
            guid = (0 until GUID_LENGTH).map { byte(base + ADDR4 + it) },
            assigned = byte(base + MAPPED) != 0,
        )
    }

    fun state(address: Int): LocomotiveState {
        val base = addressOffset(address)
        val index = slotIndex(address)
        return LocomotiveState(
            speed = byte(base + SPEED),
            forward = byte(base + DIR) == DIR_FORWARD,
            f0 = byte(base + F0) != 0,
            functions = byte(base + FX),
            controllable = isControllable(base),
            fineSpeed = fineValue(index, base),
            functions32 = (0..FUNCTION_MAX_EXT).fold(0) { bits, n -> if (functionOn(index, base, n)) bits or (1 shl n) else bits },
        )
    }

    fun buildCommand(command: LocomotiveCommand): CanPacket? {
        val base = addressOffset(command.address)
        if (!isControllable(base)) return null
        return when (command) {
            is LocomotiveCommand.Speed -> {
                require(command.step in 0..MAX_SPEED_STEP) { "Speed step is out of range." }
                if (command.step == byte(base + SPEED)) null else speedPacket(base, command.step)
            }
            is LocomotiveCommand.Direction -> {
                val dir = directionValue(command.forward)
                if (dir == byte(base + DIR)) null else directionPacket(base, dir)
            }
            is LocomotiveCommand.Function -> {
                require(command.index in 0..FUNCTION_MAX_EXT) { "Function index is out of range." }
                if (command.on == functionOn(slotIndex(command.address), base, command.index)) {
                    null
                } else {
                    functionPacket(base, command.index, command.on)
                }
            }
            is LocomotiveCommand.FineSpeed -> {
                require(command.value in 0..FINE_SPEED_MAX) { "Speed value is out of range." }
                if (command.value == fineValue(slotIndex(command.address), base)) {
                    null
                } else {
                    command(CAN_ID_SPEED, base, byteArrayOf((command.value ushr 8).toByte(), command.value.toByte()))
                }
            }
        }
    }

    fun markCommandSent(command: LocomotiveCommand) {
        val base = addressOffset(command.address)
        val index = slotIndex(command.address)
        when (command) {
            is LocomotiveCommand.Speed -> {
                array[base + SPEED] = command.step.toByte()
                fine[index] = -1
            }
            is LocomotiveCommand.Direction -> array[base + DIR] = directionValue(command.forward).toByte()
            is LocomotiveCommand.Function -> setFunction(index, base, command.index, command.on)
            is LocomotiveCommand.FineSpeed -> {
                fine[index] = command.value
                array[base + SPEED] = stepOf(command.value).toByte()
            }
        }
    }

    fun buildSync(address: Int): List<CanPacket> {
        val base = addressOffset(address)
        if (!isControllable(base)) return emptyList()
        return listOf(
            speedPacket(base, byte(base + SPEED)),
            directionPacket(base, byte(base + DIR)),
        ) + (0..FUNCTION_MAX).map { index -> functionPacket(base, index, functionOn(base, index)) }
    }

    fun answerQuery(packet: CanPacket): List<CanPacket> {
        val canId = packet.canId
        if (canId != CAN_ID_SPEED && canId != CAN_ID_DIRECTION && canId != CAN_ID_FUNCTION) {
            return emptyList()
        }
        // Only real queries are answered (cs2CAN: speed/direction DLC 4, function DLC 5). A drive command
        // of another device must not be answered: the answer carries this module's own state and would
        // act as a new command, two modules would answer each other endlessly.
        val queryDlc = if (canId == CAN_ID_FUNCTION) FUNCTION_QUERY_DLC else ADDRESS_QUERY_DLC
        if (packet.dataLength != queryDlc) return emptyList()
        val request = packet.toByteArray()
        val responses = ArrayList<CanPacket>()
        for (index in 0 until COUNT) {
            val base = recordOffset(index)
            val matches = (0 until GUID_LENGTH).all {
                array[base + ADDR4 + it] == request[PACKET_DATA + it]
            } && byte(base + MAPPED) != 0
            if (!matches) continue

            val response = request.copyOf()
            when (canId) {
                CAN_ID_DIRECTION -> {
                    response[PACKET_DLC] = DIRECTION_DLC.toByte()
                    response[PACKET_DATA + 4] = array[base + DIR]
                    responses += CanPacket.fromBytes(response.copyOf())
                    val speed = fineValue(index, base)
                    response[PACKET_ID] = CAN_ID_SPEED.toByte()
                    response[PACKET_DLC] = SPEED_DLC.toByte()
                    response[PACKET_DATA + 4] = (speed ushr 8).toByte()
                    response[PACKET_DATA + 5] = speed.toByte()
                    responses += CanPacket.fromBytes(response)
                }
                CAN_ID_FUNCTION -> {
                    val function = request[PACKET_DATA + 4].toInt() and 0xff
                    response[PACKET_DLC] = FUNCTION_DLC.toByte()
                    if (function in 0..FUNCTION_MAX_EXT) {
                        response[PACKET_DATA + 5] = if (functionOn(index, base, function)) 1 else 0
                    }
                    responses += CanPacket.fromBytes(response)
                }
                else -> {
                    val speed = fineValue(index, base)
                    response[PACKET_DLC] = SPEED_DLC.toByte()
                    response[PACKET_DATA + 4] = (speed ushr 8).toByte()
                    response[PACKET_DATA + 5] = speed.toByte()
                    responses += CanPacket.fromBytes(response)
                }
            }
        }
        return responses
    }

    // Speed, direction and function commands of other devices (CSx, MS2, other apps) and the answers of the
    // track format processor for the Loc-ID of a mapped slot are taken over into the state, for slots handed
    // over by the CS as well as for directly addressed ones. Nothing is sent.
    fun followForeignCommand(packet: CanPacket): Boolean {
        val command = packet.canId and 0xfe
        val data = packet.data
        val valid = when (command) {
            CAN_ID_SPEED -> packet.dataLength == SPEED_DLC
            CAN_ID_DIRECTION -> packet.dataLength == DIRECTION_DLC
            CAN_ID_FUNCTION -> packet.dataLength == FUNCTION_DLC || packet.dataLength == FUNCTION_VALUE_DLC
            else -> false
        }
        if (!valid) return false
        var changed = false
        for (index in 0 until COUNT) {
            val base = recordOffset(index)
            val matches = (0 until GUID_LENGTH).all { array[base + ADDR4 + it] == data[it] } &&
                byte(base + MAPPED) != 0
            if (!matches) continue
            when (command) {
                CAN_ID_SPEED -> {
                    val value = ((data[4].toInt() and 0xff) shl 8) or (data[5].toInt() and 0xff)
                    array[base + SPEED] = stepOf(value).toByte()
                    fine[index] = value.coerceIn(0, FINE_SPEED_MAX)
                }
                CAN_ID_DIRECTION -> when (data[4].toInt() and 0xff) {
                    DIR_FORWARD, DIR_BACKWARD -> array[base + DIR] = data[4]
                    DIR_TOGGLE -> array[base + DIR] =
                        (if (byte(base + DIR) == DIR_FORWARD) DIR_BACKWARD else DIR_FORWARD).toByte()
                    else -> continue
                }
                else -> {
                    val function = data[4].toInt() and 0xff
                    if (function !in 0..FUNCTION_MAX_EXT) continue
                    setFunction(index, base, function, data[5].toInt() != 0)
                }
            }
            changed = true
        }
        return changed
    }

    private fun isControllable(base: Int): Boolean =
        byte(base + MAPPED) != 0 && byte(base + INFRA) == 0

    private fun functionOn(base: Int, index: Int): Boolean =
        if (index == 0) byte(base + F0) != 0 else byte(base + FX) and (1 shl (index - 1)) != 0

    private fun functionOn(slot: Int, base: Int, function: Int): Boolean =
        if (function <= FUNCTION_MAX) functionOn(base, function) else extFunctions[slot] and (1 shl function) != 0

    private fun setFunction(slot: Int, base: Int, function: Int, on: Boolean) {
        when {
            function == 0 -> array[base + F0] = if (on) 1 else 0
            function <= FUNCTION_MAX -> {
                val bit = 1 shl (function - 1)
                val fx = byte(base + FX)
                array[base + FX] = (if (on) fx or bit else fx and bit.inv()).toByte()
            }
            else -> extFunctions[slot] = if (on) extFunctions[slot] or (1 shl function) else extFunctions[slot] and (1 shl function).inv()
        }
    }

    private fun fineValue(slot: Int, base: Int): Int = if (fine[slot] >= 0) fine[slot] else speedValue(byte(base + SPEED))

    private fun stepOf(value: Int): Int {
        var step = ((value + MM_SPEED_STEP / 2) / MM_SPEED_STEP).coerceIn(0, MAX_SPEED_STEP)
        if (value > 0 && step == 0) step = 1
        return step
    }

    private fun slotIndex(address: Int): Int = if (address == SLOT_80) 0 else address

    private fun speedPacket(base: Int, step: Int): CanPacket {
        val speed = speedValue(step)
        return command(CAN_ID_SPEED, base, byteArrayOf((speed ushr 8).toByte(), speed.toByte()))
    }

    private fun directionPacket(base: Int, dir: Int): CanPacket =
        command(CAN_ID_DIRECTION, base, byteArrayOf(dir.toByte()))

    private fun functionPacket(base: Int, index: Int, on: Boolean): CanPacket =
        command(CAN_ID_FUNCTION, base, byteArrayOf(index.toByte(), if (on) 1 else 0))

    private fun command(canId: Int, base: Int, payload: ByteArray): CanPacket =
        CanPacket.create(
            priority = 0,
            canId = canId,
            hashHigh = COMMAND_HASH_HIGH,
            hashLow = COMMAND_HASH_LOW,
            data = array.copyOfRange(base + ADDR4, base + ADDR4 + GUID_LENGTH) + payload,
        )

    private fun directionValue(forward: Boolean): Int = if (forward) DIR_FORWARD else DIR_BACKWARD

    // Linear like the MSX port (user decision for digital controls) instead of the potentiometer
    // mapping (step - 1) * 68 of Mbc89Com.
    private fun speedValue(step: Int): Int = step * MM_SPEED_STEP

    private fun addressOffset(address: Int): Int {
        require(address in 1..SLOT_80) { "Locomotive address is out of range." }
        return recordOffset(if (address == SLOT_80) 0 else address)
    }

    private fun recordOffset(index: Int): Int {
        require(index in 0 until COUNT) { "Locomotive slot is out of range." }
        return Mbc89SystemArrayLayout.LOCOMOTIVE_OFFSET + index * RECORD_LENGTH
    }

    private fun byte(offset: Int): Int = array[offset].toInt() and 0xff

    companion object {
        const val COUNT = 80
        const val SLOT_80 = 80
        const val MAX_SPEED_STEP = 15
        const val FUNCTION_MAX = 4
        const val FUNCTION_MAX_EXT = 31
        const val FINE_SPEED_MAX = 1000
        const val CAN_ID_SPEED = 0x08
        const val CAN_ID_DIRECTION = 0x0a
        const val CAN_ID_FUNCTION = 0x0c
        const val RECORD_LENGTH = 10
        private const val SPEED = 0
        private const val DIR = 1
        private const val F0 = 2
        private const val FX = 3
        private const val ADDR4 = 4
        private const val ADDR3 = 5
        private const val ADDR2 = 6
        private const val ADDR1 = 7
        private const val MAPPED = 8
        private const val INFRA = 9
        private const val MAPPED_ON = 0x01
        private const val MAPPED_ECHT = 0x02
        private const val DIR_FORWARD = 1
        private const val DIR_BACKWARD = 2
        private const val DIR_TOGGLE = 3
        private const val MM_SPEED_STEP = 68
        private const val GUID_LENGTH = 4
        private const val SPEED_DLC = 6
        private const val DIRECTION_DLC = 5
        private const val FUNCTION_DLC = 6
        private const val FUNCTION_VALUE_DLC = 8
        private const val ADDRESS_QUERY_DLC = 4
        private const val FUNCTION_QUERY_DLC = 5
        private const val COMMAND_HASH_HIGH = 0x03
        private const val COMMAND_HASH_LOW = 0x00
        private const val PACKET_ID = 1
        private const val PACKET_DLC = 4
        private const val PACKET_DATA = 5
    }
}
