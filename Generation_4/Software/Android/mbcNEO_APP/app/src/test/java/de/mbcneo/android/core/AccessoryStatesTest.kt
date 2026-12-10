package de.mbcneo.android.core

import de.mbcneo.android.transport.CanPacket
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Test

class AccessoryStatesTest {

    private fun switch(locId: Int, green: Boolean, power: Int = 1, canId: Int = 0x16, extra: ByteArray = byteArrayOf()) =
        CanPacket.create(0, canId, 0x03, 0x00, byteArrayOf(0, 0, (locId shr 8).toByte(), locId.toByte(), if (green) 1 else 0, power.toByte()) + extra)

    @Test
    fun anAddressIsUnknownUntilACommandWasSeen() {
        val s = AccessoryStates()
        assertNull(s.snapshot()[0x3000])
        assertTrue(s.follow(switch(0x3000, true)))
        assertEquals(true, s.snapshot()[0x3000])
        assertTrue(s.follow(switch(0x3000, false, canId = 0x17)))
        assertEquals(false, s.snapshot()[0x3000])
    }

    @Test
    fun ignoresPowerOffParaCenterTrafficAndOtherIds() {
        val s = AccessoryStates()
        assertFalse(s.follow(switch(0x3001, true, power = 0)))
        assertFalse(s.follow(switch(0x1801, true, extra = byteArrayOf(0, 0))))
        assertFalse(s.follow(switch(0x3002, true, canId = 0x08)))
        assertFalse(s.follow(switch(0x4005, true)))
        assertTrue(s.snapshot().isEmpty())
        assertTrue(s.follow(switch(0x3803, true, extra = byteArrayOf(0, 20))))
        assertEquals(true, s.snapshot()[0x3803])
    }

    // 6.4: an own command changes the position at once, the echo counter only with the answer from the bus.
    @Test
    fun echoCountsOnlyTheBus() {
        val s = AccessoryStates()
        s.markSent(0x3020, true)
        assertNull(s.echoSnapshot()[0x3020])
        assertTrue(s.follow(switch(0x3020, true, canId = 0x17)))
        val first = s.echoSnapshot()[0x3020]
        s.markSent(0x3020, false)
        assertEquals(first, s.echoSnapshot()[0x3020])
        assertTrue(s.follow(switch(0x3020, false, canId = 0x17)))
        assertTrue(s.echoSnapshot()[0x3020]!! > first!!)
    }

    @Test
    fun ownCommandsSetTheState() {
        val s = AccessoryStates()
        s.markSent(0x3010, false)
        assertEquals(false, s.snapshot()[0x3010])
    }

    @Test
    fun locIdFollowsTheCsAddressRanges() {
        assertEquals(0x3000, AccessoryStates.locId(1, dcc = false))
        assertEquals(0x313F, AccessoryStates.locId(320, dcc = false))
        assertEquals(0x3940, AccessoryStates.locId(321, dcc = true))
        assertEquals(0x3FFF, AccessoryStates.locId(2048, dcc = true))
    }

    @Test
    fun theCoreCanSwitchAnOutputOff() {
        val core = Mbc89Core()
        val on = core.buildAccessorySwitch(0x3018, false)!!
        val off = core.buildAccessorySwitch(0x3018, false, power = false)!!
        assertEquals(1, on.data[5].toInt())
        assertEquals(0, off.data[5].toInt())
        assertEquals(0x30, off.data[2].toInt() and 0xff)
        assertEquals(0x18, off.data[3].toInt() and 0xff)
    }

    @Test
    fun theSnapshotKeepsTheOrderOfTheLastSwitch() {
        val s = AccessoryStates()
        s.markSent(0x3814, true)
        s.markSent(0x3815, false)
        s.markSent(0x3814, false)
        val order = s.orderSnapshot()
        assertTrue(order.getValue(0x3814) > order.getValue(0x3815))
        val before = s.orderSnapshot()
        s.markSent(0x3814, false)
        assertTrue(s.orderSnapshot() != before)
    }

    @Test
    fun anOutputHeldAtAnotherDeviceIsActiveUntilOffOrTimeout() {
        val s = AccessoryStates()
        s.follow(switch(0x3018, false), now = 1_000)
        assertEquals(setOf(0x3018), s.activeSnapshot())
        assertFalse(s.follow(switch(0x3018, false, power = 0), now = 1_200))
        assertTrue(s.activeSnapshot().isEmpty())
        s.follow(switch(0x3018, false), now = 2_000)
        assertFalse(s.expire(2_900))
        assertTrue(s.expire(3_100))
        assertTrue(s.activeSnapshot().isEmpty())
    }
}
