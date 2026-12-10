package de.mbcneo.android.core

import de.mbcneo.android.transport.CanPacket
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Test

class Mbc89LocomotivesFineTest {

    private val mfx = byteArrayOf(0, 0, 0x40, 0x0a)

    private fun locos(): Mbc89Locomotives {
        val l = Mbc89Locomotives(ByteArray(Mbc89SystemArrayLayout.SIZE))
        l.reset(0)
        l.beginAssignmentBlock()
        l.assign(5, mfx)
        l.endAssignmentBlock(0)
        return l
    }

    private fun value(packet: CanPacket): Int =
        ((packet.data[4].toInt() and 0xff) shl 8) or (packet.data[5].toInt() and 0xff)

    @Test
    fun sendsTheFineSpeedValueWithTheLocIdAndMirrorsTheStep() {
        val l = locos()
        val packet = l.buildCommand(LocomotiveCommand.FineSpeed(5, 500))!!
        assertEquals(0x08, packet.canId)
        assertEquals(mfx.toList(), packet.data.take(4))
        assertEquals(500, value(packet))
        l.markCommandSent(LocomotiveCommand.FineSpeed(5, 500))
        val st = l.state(5)
        assertEquals(500, st.fineSpeed)
        assertEquals(7, st.speed)
        assertNull(l.buildCommand(LocomotiveCommand.FineSpeed(5, 500)))
    }

    @Test
    fun aSmallValueStillShowsStepOne() {
        val l = locos()
        l.markCommandSent(LocomotiveCommand.FineSpeed(5, 10))
        assertEquals(1, l.state(5).speed)
    }

    @Test
    fun switchesFunctionsUpToF31OutsideTheSystemArray() {
        val l = locos()
        val packet = l.buildCommand(LocomotiveCommand.Function(5, 12, true))!!
        assertEquals(0x0c, packet.canId)
        assertEquals(12, packet.data[4].toInt())
        assertEquals(1, packet.data[5].toInt())
        l.markCommandSent(LocomotiveCommand.Function(5, 12, true))
        val st = l.state(5)
        assertTrue(st.functions32 and (1 shl 12) != 0)
        assertEquals(0, st.functions)
        assertFalse(st.f0)
        assertNull(l.buildCommand(LocomotiveCommand.Function(5, 12, true)))
        l.markCommandSent(LocomotiveCommand.Function(5, 3, true))
        assertEquals(1 shl 2, l.state(5).functions)
        assertTrue(l.state(5).functions32 and (1 shl 3) != 0)
    }

    @Test
    fun followsTheFineValueAndHighFunctionsOfOtherDevices() {
        val l = locos()
        assertTrue(l.followForeignCommand(CanPacket.create(0, 0x08, 0x03, 0x00, mfx + byteArrayOf(0x01, 0x4d))))
        assertEquals(333, l.state(5).fineSpeed)
        assertEquals(5, l.state(5).speed)
        assertNull(l.buildCommand(LocomotiveCommand.FineSpeed(5, 333)))
        assertTrue(l.followForeignCommand(CanPacket.create(0, 0x0c, 0x03, 0x00, mfx + byteArrayOf(20, 1))))
        assertTrue(l.state(5).functions32 and (1 shl 20) != 0)
    }

    @Test
    fun answersSpeedQueriesWithTheFineValue() {
        val l = locos()
        l.markCommandSent(LocomotiveCommand.FineSpeed(5, 500))
        val answer = l.answerQuery(CanPacket.create(0, 0x08, 0x87, 0x67, mfx)).single()
        assertEquals(6, answer.dataLength)
        assertEquals(500, value(answer))
        val direction = l.answerQuery(CanPacket.create(0, 0x0a, 0x87, 0x67, mfx))
        assertEquals(500, value(direction[1]))
    }

    @Test
    fun answersFunctionQueriesUpToF31() {
        val l = locos()
        l.markCommandSent(LocomotiveCommand.Function(5, 20, true))
        val on = l.answerQuery(CanPacket.create(0, 0x0c, 0x87, 0x67, mfx + byteArrayOf(20))).single()
        assertEquals(1, on.data[5].toInt())
        val off = l.answerQuery(CanPacket.create(0, 0x0c, 0x87, 0x67, mfx + byteArrayOf(21))).single()
        assertEquals(0, off.data[5].toInt())
    }

    @Test
    fun doesNotAnswerDriveCommandsOfOtherDevices() {
        val l = locos()
        assertTrue(l.answerQuery(CanPacket.create(0, 0x08, 0x87, 0x67, mfx + byteArrayOf(0x01, 0x00))).isEmpty())
        assertTrue(l.answerQuery(CanPacket.create(0, 0x0c, 0x87, 0x67, mfx + byteArrayOf(20, 1))).isEmpty())
    }

    @Test
    fun anMmStepResetsTheFineValue() {
        val l = locos()
        l.markCommandSent(LocomotiveCommand.FineSpeed(5, 500))
        l.markCommandSent(LocomotiveCommand.Speed(5, 3))
        assertEquals(3 * 68, l.state(5).fineSpeed)
    }

    @Test
    fun aReleasedSlotForgetsFineValueAndHighFunctions() {
        val l = locos()
        l.markCommandSent(LocomotiveCommand.FineSpeed(5, 800))
        l.markCommandSent(LocomotiveCommand.Function(5, 25, true))
        l.beginAssignmentBlock()
        l.endAssignmentBlock(0)
        val st = l.state(5)
        assertEquals(0, st.fineSpeed)
        assertEquals(0, st.functions32)
    }
}
