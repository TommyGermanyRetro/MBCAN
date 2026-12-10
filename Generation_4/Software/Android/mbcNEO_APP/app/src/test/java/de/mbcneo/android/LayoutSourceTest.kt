package de.mbcneo.android

import org.junit.Assert.assertEquals
import org.junit.Assert.assertTrue
import org.junit.Test

// Source of the track layout tab, one test per row of the table "Bereitstellung" (user 22.11.2026).
class LayoutSourceTest {
    private fun plan(name: String, raster: Boolean = false) = LayoutPlan(name, 56f, 56f, emptyList(), emptyList(), raster)

    private fun model(): DemoModel = DemoModel().apply {
        conn = Conn.OK
        cs3 = false
        centralCs3 = false
        ms2Central = false
        csHost = ""
        layoutPlans = listOf(plan("Felix Welt"), plan("test", raster = true))
        layoutFiles = listOf(
            WebLayout.Entry("Felix Welt 2026-11-22 21-00.gbs", 3),
            WebLayout.Entry("Felix Welt 2026-11-21 10-00.gbs", 2),
            WebLayout.Entry("Felix Welt Rocrail.xml", 1),
        )
        layoutKinds = mapOf(
            "Felix Welt 2026-11-22 21-00.gbs" to FILE_CS3,
            "Felix Welt 2026-11-21 10-00.gbs" to FILE_CS3,
            "Felix Welt Rocrail.xml" to FILE_ROCRAIL,
        )
    }

    @Test
    fun noConnectionShowsNothing() {
        val m = model()
        m.conn = Conn.OFF
        assertEquals(LayoutSource.OFFLINE, m.layoutSource)
        assertTrue(m.shownPlans.isEmpty())
    }

    @Test
    fun centralStillSearchedShowsNothing() {
        val m = model()
        assertEquals(LayoutSource.SEARCH, m.layoutSource)
        assertTrue(m.shownPlans.isEmpty())
    }

    @Test
    fun cs3OverTheNetworkShowsItsGleisbildAndGleisraster() {
        val m = model()
        m.cs3 = true
        m.centralCs3 = true
        m.csHost = "192.168.202.105"
        assertEquals(LayoutSource.SEARCH, m.layoutSource)
        m.cs3Web = true
        assertEquals(LayoutSource.CS3_WEB, m.layoutSource)
        assertTrue(m.layoutChoice)
        assertEquals(listOf("Felix Welt"), m.shownPlans.map { it.name })
    }

    @Test
    fun cs3WithoutNetworkTakesTheNewestCs3StateAndOffersRocrail() {
        val m = model()
        m.cs3 = true
        m.centralCs3 = true
        m.cs3Web = false
        assertEquals(LayoutSource.CS3_FILE, m.layoutSource)
        assertEquals("Felix Welt 2026-11-22 21-00.gbs", m.chosenFile?.name)
        assertEquals(
            listOf("Felix Welt 2026-11-22 21-00.gbs", "Felix Welt 2026-11-21 10-00.gbs", "Felix Welt Rocrail.xml"),
            m.choosableFiles.map { it.name },
        )
    }

    // mbcNEO is for CS3, CS3+ and MS2 (user 23.11.2026): a CS that is no CS3 only gets the hint, no plans, no locos
    @Test
    fun cs2IsNotSupported() {
        val m = model()
        m.cs3 = true
        assertTrue(m.cs2Unsupported)
        assertEquals(LayoutSource.CS2_UNSUPPORTED, m.layoutSource)
        assertTrue(m.shownPlans.isEmpty())
        assertTrue(m.choosableFiles.isEmpty())
        assertTrue(m.shownLoks.isEmpty())
        assertEquals(null, m.centralKind)
    }

    // a choice made at the MS2 (Rocrail) does not change the default at a CS3 without network (user 22.11.2026)
    @Test
    fun theChoiceIsKeptPerSource() {
        val m = model()
        m.ms2Central = true
        m.chooseLayout("Felix Welt Rocrail.xml")
        assertEquals("Felix Welt Rocrail.xml", m.chosenFile?.name)
        m.ms2Central = false
        m.cs3 = true
        m.centralCs3 = true
        m.cs3Web = false
        assertEquals("Felix Welt 2026-11-22 21-00.gbs", m.chosenFile?.name)
    }

    @Test
    fun ms2ShowsAnyFileOfTheFolder() {
        val m = model()
        m.ms2Central = true
        assertEquals(LayoutSource.MS2, m.layoutSource)
        assertEquals(3, m.choosableFiles.size)
        assertEquals("Felix Welt 2026-11-22 21-00.gbs", m.chosenFile?.name)
    }

    @Test
    fun noPositionsWithoutConnection() {
        val m = model()
        m.conn = Conn.OFF
        assertEquals(null, m.artState(0))
    }
}
