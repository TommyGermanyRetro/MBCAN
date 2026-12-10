package de.mbcneo.android.core

import de.mbcneo.android.transport.CanPacket
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Test

class DirectLocosTest {

    private val mfx = 0x400a
    private val id = byteArrayOf(0, 0, 0x40, 0x0a)

    @Test
    fun sendsWithTheRealLocIdOfTheLoco() {
        val d = DirectLocos()
        val p = d.buildCommand(LocomotiveCommand.FineSpeed(mfx, 500))!!
        assertEquals(0x08, p.canId)
        assertEquals(id.toList(), p.data.take(4))
        assertEquals(500, ((p.data[4].toInt() and 0xff) shl 8) or (p.data[5].toInt() and 0xff))
        d.markCommandSent(LocomotiveCommand.FineSpeed(mfx, 500))
        assertEquals(500, d.state(mfx).value)
        assertNull(d.buildCommand(LocomotiveCommand.FineSpeed(mfx, 500)))
    }

    @Test
    fun mmStepsAreSentAsStepTimes68() {
        val d = DirectLocos()
        val p = d.buildCommand(LocomotiveCommand.Speed(3, 5))!!
        assertEquals(340, ((p.data[4].toInt() and 0xff) shl 8) or (p.data[5].toInt() and 0xff))
    }

    @Test
    fun switchesF0ToF31AndDirection() {
        val d = DirectLocos()
        val f = d.buildCommand(LocomotiveCommand.Function(mfx, 31, true))!!
        assertEquals(0x0c, f.canId)
        assertEquals(31, f.data[4].toInt())
        d.markCommandSent(LocomotiveCommand.Function(mfx, 31, true))
        assertTrue(d.state(mfx).functions and (1 shl 31) != 0)
        val r = d.buildCommand(LocomotiveCommand.Direction(mfx, false))!!
        assertEquals(0x0a, r.canId)
        assertEquals(2, r.data[4].toInt())
    }

    @Test
    fun followsCommandsOfTheCentralUnitAndOtherDevices() {
        val d = DirectLocos()
        assertTrue(d.follow(CanPacket.create(0, 0x08, 0x87, 0x67, id + byteArrayOf(0x01, 0x4d))))
        assertEquals(333, d.state(mfx).value)
        assertTrue(d.follow(CanPacket.create(0, 0x0b, 0x87, 0x67, id + byteArrayOf(2))))
        assertFalse(d.state(mfx).forward)
        assertTrue(d.follow(CanPacket.create(0, 0x0c, 0x87, 0x67, id + byteArrayOf(20, 1))))
        assertTrue(d.state(mfx).functions and (1 shl 20) != 0)
        assertNull(d.buildCommand(LocomotiveCommand.FineSpeed(mfx, 333)))
    }

    @Test
    fun ignoresQueriesAndAnswersNothing() {
        val d = DirectLocos()
        assertFalse(d.follow(CanPacket.create(0, 0x08, 0x87, 0x67, id)))
        assertFalse(d.follow(CanPacket.create(0, 0x0c, 0x87, 0x67, id + byteArrayOf(3))))
        assertEquals(DirectLocoState(), d.state(mfx))
    }
}
