package de.mbcneo.android.core

// mbcNEO (user 17.11.2026): a bouncing s88 contact (mbc90, CAN log 17.11.2026: 12 changes within 0.4 s) must not
// request its Memory route again and again. After an accepted "occupied" every further change of the same contact
// is held back for HOLD_MS; afterwards `settle` hands over the last state if it differs from the delivered one,
// so the Memory still knows the real contact state (release contacts 9-16 act while occupied).
class S88Debounce {
    private val delivered = HashMap<Int, Boolean>()
    private val latest = HashMap<Int, Boolean>()
    private val holdUntil = HashMap<Int, Long>()

    // Returns true when the event goes to the Memory now; true for an "occupied" also means: call settle later.
    fun accept(pin: Int, occupied: Boolean, now: Long): Boolean {
        latest[pin] = occupied
        if (now < (holdUntil[pin] ?: 0L)) return false
        if (occupied) holdUntil[pin] = now + HOLD_MS
        delivered[pin] = occupied
        return true
    }

    // Last state after the hold time, or null when the Memory already has it.
    fun settle(pin: Int): Boolean? {
        val last = latest[pin] ?: return null
        if (last == delivered[pin]) return null
        delivered[pin] = last
        return last
    }

    companion object {
        const val HOLD_MS = 500L
    }
}
