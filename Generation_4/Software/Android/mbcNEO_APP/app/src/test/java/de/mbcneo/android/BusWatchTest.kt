package de.mbcneo.android

import de.mbcneo.android.transport.CanPacket
import org.junit.Assert.assertFalse
import org.junit.Assert.assertTrue
import org.junit.Test

class BusWatchTest {
    private fun pingAnswer(code: Int) = CanPacket.create(
        0, 0x31, 0xcb, 0x56,
        byteArrayOf(0x63, 0x73, 0x86.toByte(), 0x66, 0x11, 0x11, (code ushr 8).toByte(), code.toByte()),
    )

    @Test
    fun recognisesCs3PlusButNotMs2GleisboxOrModules() {
        val watch = BusWatch()
        watch.onPacket(CanPacket.create(0, 0x30, 0x5f, 0x16, byteArrayOf()), 0)
        watch.onPacket(pingAnswer(0x0010), 0)
        watch.onPacket(pingAnswer(0x0040), 0)
        watch.onPacket(pingAnswer(0x0020), 0)
        assertFalse(watch.csPresent)

        assertTrue(watch.onPacket(pingAnswer(0x0050), 1_000))
        assertTrue(watch.csPresent)
        assertTrue(watch.cs3Present)
    }

    // A CS2 (0xFFFF) is a CS but no CS3: its CAN grid pages may be shown (user 18.11.2026).
    @Test
    fun aCs2IsNoCs3() {
        val watch = BusWatch()
        watch.onPacket(pingAnswer(0xffff), 0)
        assertTrue(watch.csPresent)
        assertFalse(watch.cs3Present)
    }

    @Test
    fun csDisappearsAfterTimeoutAndReturnsWithTheNextAnswer() {
        val watch = BusWatch()
        watch.onPacket(pingAnswer(0xffff), 0)
        watch.tick(BusWatch.CS_TIMEOUT_MS)
        assertTrue(watch.csPresent)
        watch.tick(BusWatch.CS_TIMEOUT_MS + 1)
        assertFalse(watch.csPresent)
        watch.onPacket(pingAnswer(0x0000), 30_000)
        assertTrue(watch.csPresent)
    }

    @Test
    fun streamEndsAfterQuietTime() {
        val watch = BusWatch()
        watch.onPacket(CanPacket.create(0, 0x42, 0, 0, ByteArray(8)), 0)
        assertTrue(watch.streaming)
        watch.onPacket(CanPacket.create(0, 0x42, 0, 0, ByteArray(8)), 800)
        assertFalse(watch.tick(1_500))
        assertTrue(watch.streaming)
        assertTrue(watch.tick(1_801))
        assertFalse(watch.streaming)
        assertFalse(watch.tick(2_000))
    }

    private fun ping(hashHigh: Int, hashLow: Int) = CanPacket.create(0, 0x30, hashHigh, hashLow, byteArrayOf())

    @Test
    fun aPingWithoutCsAnswerMeansMs2() {
        val watch = BusWatch()
        watch.onPacket(ping(0x5f, 0x16), 0)
        watch.onPacket(pingAnswer(0x0010), 5)
        watch.tick(500)
        assertFalse(watch.ms2Present)
        watch.tick(1_100)
        assertTrue(watch.ms2Present)
        assertFalse(watch.csPresent)
        watch.tick(1_100 + BusWatch.CS_TIMEOUT_MS)
        assertFalse(watch.ms2Present)
    }

    @Test
    fun theCs3PingIsNoMs2() {
        val watch = BusWatch()
        watch.onPacket(ping(0x87, 0x67), 0)
        watch.onPacket(pingAnswer(0x0000), 20)
        watch.tick(1_500)
        assertTrue(watch.csPresent)
        assertFalse(watch.ms2Present)
    }

    @Test
    fun anMs2AnswerIsRecognisedAndACsWins() {
        val watch = BusWatch()
        assertTrue(watch.onPacket(pingAnswer(0x0030), 0))
        assertTrue(watch.ms2Present)
        watch.onPacket(pingAnswer(0xffff), 10)
        assertTrue(watch.csPresent)
        assertFalse(watch.ms2Present)
        watch.onPacket(pingAnswer(0x0030), 20)
        assertFalse(watch.ms2Present)
    }
}
