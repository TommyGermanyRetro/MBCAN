package de.mbcneo.android.core

import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Test

class S88DebounceTest {

    @Test
    fun aBouncingContactRequestsOnceAndEndsWithItsRealState() {
        val d = S88Debounce()
        assertTrue(d.accept(1, true, 0))
        assertFalse(d.accept(1, false, 5))
        assertFalse(d.accept(1, true, 170))
        assertFalse(d.accept(1, false, 400))
        assertEquals(false, d.settle(1))
        assertNull(d.settle(1))
        assertTrue(d.accept(1, true, 600))
    }

    @Test
    fun aContactThatStaysOccupiedNeedsNoSettle() {
        val d = S88Debounce()
        assertTrue(d.accept(9, true, 0))
        assertFalse(d.accept(9, false, 10))
        assertFalse(d.accept(9, true, 20))
        assertNull(d.settle(9))
    }

    @Test
    fun otherContactsAreNotHeldBack() {
        val d = S88Debounce()
        assertTrue(d.accept(1, true, 0))
        assertTrue(d.accept(2, true, 10))
        assertTrue(d.accept(3, false, 20))
    }
}
