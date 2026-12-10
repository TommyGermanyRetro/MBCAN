package de.mbcneo.android

import org.junit.Assert.assertArrayEquals
import org.junit.Test

// Clock element of the Gleisraster/Gleisbild (CS3 plus 10.12.2026): hands of the device time.
class ClockTest {
    @Test
    fun handsFollowTheTime() {
        assertArrayEquals(floatArrayOf(0f, 0f, 0f), clockHands(0, 0, 0), 1e-4f)
        assertArrayEquals(floatArrayOf(90f, 0f, 0f), clockHands(15, 0, 0), 1e-4f)
        assertArrayEquals(floatArrayOf(285f, 180f, 0f), clockHands(9, 30, 0), 1e-4f)
        assertArrayEquals(floatArrayOf(359.99167f, 359.9f, 354f), clockHands(23, 59, 59), 1e-3f)
    }
}
