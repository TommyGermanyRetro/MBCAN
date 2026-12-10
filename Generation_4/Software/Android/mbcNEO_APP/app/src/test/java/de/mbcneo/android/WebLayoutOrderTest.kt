package de.mbcneo.android

import org.junit.Assert.assertEquals
import org.junit.Test

// Order of the layout files: by the date in the name, not by the file time (copied files share one time).
class WebLayoutOrderTest {
    @Test
    fun newestByTheDateInTheName() {
        val same = 1_000L
        val files = listOf(
            WebLayout.Entry("Felix Welt 2026-11-18 21-16.gbs", same),
            WebLayout.Entry("Felix Welt 2026-11-19 20-34.gbs", same),
            WebLayout.Entry("Felix Welt 2026-11-19 20-34-07.gbs", same),
        )
        assertEquals(
            listOf("Felix Welt 2026-11-19 20-34-07.gbs", "Felix Welt 2026-11-19 20-34.gbs", "Felix Welt 2026-11-18 21-16.gbs"),
            WebLayout.newestFirst(files).map { it.name },
        )
    }

    @Test
    fun withoutDateTheFileTimeCounts() {
        val dated = WebLayout.stamp("A 2026-11-19 20-34.gbs")!!
        val files = listOf(WebLayout.Entry("A 2026-11-19 20-34.gbs", 0), WebLayout.Entry("eigener Plan.gbs", dated + 60_000))
        assertEquals("eigener Plan.gbs", WebLayout.newestFirst(files).first().name)
        assertEquals(null, WebLayout.stamp("Plan 2026-13-40 99-99.gbs"))
    }
}
