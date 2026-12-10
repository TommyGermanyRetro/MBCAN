package de.mbcneo.android

import de.mbcneo.android.core.Mbc89Memory
import de.mbcneo.android.core.MemoryCommand
import de.mbcneo.android.core.MemoryRouteCall
import de.mbcneo.android.core.MemoryRouteView
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Test

class DemoModelTest {
    @Test
    fun aLocoThatBecomesInactiveLeavesItsDesk() {
        val m = DemoModel()
        m.cs3 = true
        m.mappingDirect = true
        val l = m.loks.first { it.uid > 80 || it.proto != Proto.MM }
        m.pick(0, l.key)
        m.dropInactive()
        assertEquals(l.key, m.slots[0].lok)
        m.mappingDirect = false
        m.dropInactive()
        assertNull(m.slots[0].lok)
    }

    private fun memoryModel(): Pair<DemoModel, MutableList<Pair<Int, List<Int>>>> {
        val m = DemoModel()
        m.conn = Conn.OK
        val keys = ArrayList<Pair<Int, List<Int>>>()
        m.pressMemory = { g, k -> keys += g to k }
        return m to keys
    }

    @Test
    fun recordingIsInputAndRouteThenEnd() {
        val (m, keys) = memoryModel()
        m.memGroup = 1
        m.choosingRec = true
        m.routeTap(4)
        assertFalse(m.choosingRec)
        assertEquals(4, m.recRoute)
        m.removeLastStep()
        m.endRec()
        assertNull(m.recRoute)
        val f = Mbc89Memory.FIRST_ROUTE_BUTTON
        assertEquals(
            listOf(1 to listOf(Mbc89Memory.BUTTON_IN, f + 4), 1 to listOf(Mbc89Memory.BUTTON_CLR), 1 to listOf(Mbc89Memory.BUTTON_END)),
            keys,
        )
    }

    @Test
    fun tapSetsReleaseAndDeleteUseTheManualSequences() {
        val (m, keys) = memoryModel()
        val f = Mbc89Memory.FIRST_ROUTE_BUTTON
        m.routeTap(2)
        m.releaseRoute(0, 2)
        m.deleteRoute(0, 2)
        assertEquals(
            listOf(
                0 to listOf(f + 2),
                0 to listOf(Mbc89Memory.BUTTON_CLR, f + 2),
                0 to listOf(Mbc89Memory.BUTTON_IN, Mbc89Memory.BUTTON_CLR, f + 2),
            ),
            keys,
        )
    }

    @Test
    fun nothingIsPressedWithoutConnectionOrInStop() {
        val (m, keys) = memoryModel()
        m.stopped = true
        m.routeTap(0)
        m.conn = Conn.OFF
        m.stopped = false
        m.routeTap(0)
        assertTrue(keys.isEmpty())
    }

    @Test
    fun stepsShowArticleNameProtocolAndFollowUpRoute() {
        val m = DemoModel()
        m.articles = mapOf(0x3800 to CsArticle(1, "X 1", ArtTyp.SIG, dcc = true, csTyp = "lichtsignal_HP01"))
        assertEquals(Step("X 1 · DCC 1", true, 2), m.stepOf(MemoryCommand(0x3800, true, 2)))
        assertEquals(Step("MM 5", false, 1), m.stepOf(MemoryCommand(0x3004, false)))
        assertEquals(Step("→ B3", true, 1, follow = true), m.stepOf(MemoryRouteCall(10)))
        assertEquals("A1", routeLabel(0))
        assertEquals("C8", routeLabel(23))
    }

    @Test
    fun routeNamesAreKeptPerGroupAndRoute() {
        val m = DemoModel()
        var saved: Map<String, String>? = null
        m.saveRouteNames = { saved = it }
        m.setRouteName(1, 0, " Einfahrt ")
        assertEquals("A1 Einfahrt", m.routeName(1, 0))
        assertEquals("A1", m.routeName(0, 0))
        assertEquals(mapOf("1:0" to "Einfahrt"), saved)
        assertEquals(saved, decodeRouteNames(encodeRouteNames(saved!!)))
        m.setRouteName(1, 0, "")
        assertEquals("A1", m.routeName(1, 0))
    }

    @Test
    fun stellpultPagesAndAddressesFollowCsAndMs2() {
        val m = DemoModel()
        m.cs3 = true
        assertEquals(20, m.kbPages)
        m.showKeyboard(20)
        assertEquals(305, m.accAddress(0))
        assertEquals(0x3000 + 319, m.accLocId(15))
        m.showProtocol(dcc = true)
        assertEquals(128, m.kbPages)
        assertEquals(0x3800 + 319, m.accLocId(15))
        m.showKeyboard(500)
        assertEquals(128, m.kb)
        m.showProtocol(dcc = false)
        assertEquals(20, m.kb)
        m.cs3 = false
        m.accDccView = true
        assertEquals(20, m.kbPages)
        assertEquals(0x3000 + 319, m.accLocId(15))
    }

    @Test
    fun aKeyWithoutSeenCommandIsUnknownAndSendingUsesTheLocId() {
        val m = DemoModel()
        m.cs3 = false
        val sent = ArrayList<Pair<Int, Boolean>>()
        m.sendAccessory = { id, green -> sent += id to green }
        assertEquals(null, m.artState(2))
        m.switchArt(2, true)
        assertEquals(listOf(0x3002 to true), sent)
        m.accessoryStates = mapOf(0x3002 to true)
        assertEquals(true, m.artState(2))
    }

    @Test
    fun atTheMs2TheProtocolFollowsTheMs2AndCannotBeChosen() {
        val m = DemoModel()
        m.cs3 = false
        assertEquals(0x3000, m.accLocId(0))
        m.showProtocol(dcc = true)
        assertEquals(0x3000, m.accLocId(0))
        m.ms2Dcc = true
        assertEquals(0x3800, m.accLocId(0))
        assertEquals(20, m.kbPages)
        m.cs3 = true
        assertEquals(0x3800, m.accLocId(0))
        assertEquals(128, m.kbPages)
    }

    @Test
    fun deletingARouteOrClearingTheGroupRemovesTheNames() {
        val (m, _) = memoryModel()
        m.setRouteName(0, 0, "Test")
        m.setRouteName(0, 1, "Zwei")
        m.setRouteName(1, 0, "Andere")
        m.deleteRoute(0, 0)
        assertEquals(null, m.routeNameOnly(0, 0))
        assertEquals("Zwei", m.routeNameOnly(0, 1))
        m.clearGroup(0)
        assertEquals(null, m.routeNameOnly(0, 1))
        assertEquals("Andere", m.routeNameOnly(1, 0))
    }

    @Test
    fun pendingAndReleaseHeldComeFromTheRouteView() {
        val m = DemoModel()
        m.memRoutes = listOf(
            MemoryRouteView(0, 4, listOf(MemoryCommand(0x3000, true)), active = false, pending = true),
            MemoryRouteView(0, 0, listOf(MemoryCommand(0x3000, false)), active = false, releaseHeld = true),
        )
        assertTrue(m.memPending(0, 4))
        assertFalse(m.memReleaseHeld(0, 4))
        assertTrue(m.memReleaseHeld(0, 0))
        assertFalse(m.memPending(1, 4))
    }
}
