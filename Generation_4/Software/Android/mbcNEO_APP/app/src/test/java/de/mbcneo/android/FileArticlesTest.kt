package de.mbcneo.android

import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertTrue
import org.junit.Test

// Stellpult at the MS2 with the article list of the shown CS3 state (concept 5.4.1, TODO 3.6).
class FileArticlesTest {
    private fun resource(name: String) = javaClass.classLoader!!.getResourceAsStream(name)!!.use { String(it.readBytes()) }

    private fun file(gbs: String, mags: String) =
        WebLayout.content("{\"mbcneo\":1,\"gbs\":${resource(gbs)},\"mags\":${resource(mags)}}")

    private fun mags(vararg entries: String) =
        WebLayout.content("{\"mbcneo\":1,\"gbs\":{\"plans\":[],\"routes\":[]},\"mags\":[${entries.joinToString(",")}]}")

    private fun entry(name: String, address: String, typ: String, prot: String = "mm") =
        "{\"internname\":\"$name\",\"address\":$address,\"typ\":\"$typ\",\"prot\":\"$prot\"}"

    private fun model(content: WebLayout.Content, name: String = "Plan 2026-12-28 12-00.gbs"): DemoModel = DemoModel().apply {
        conn = Conn.OK
        cs3 = false
        centralCs3 = false
        ms2Central = true
        layoutFiles = listOf(WebLayout.Entry(name, 1))
        layoutKinds = mapOf(name to WebLayout.kind(name))
        layoutShown = name
        showContent(content)
    }

    @Test
    fun ms2TakesNamesAndTypesFromTheFile() {
        val m = model(file("api_gbs_cs3plus.json", "api_mags_cs3plus.json"))
        assertEquals("W 1", m.artikel(0).name)
        assertEquals(ArtTyp.WR, m.artikel(0).typ)
        assertEquals("rechtsweiche", m.artikel(0).csTyp)
        assertEquals("W 17", m.artikel(8).name)
        assertTrue(m.artikel(8).taster)
        assertTrue(m.artikel(8).greenOutput)
        m.ms2Dcc = true
        assertEquals("S 1", m.artikel(0).name)
        assertEquals(ArtTyp.SIGM, m.artikel(0).typ)
        assertEquals(ArtTyp.SIGM2, m.artikel(1).typ)
    }

    @Test
    fun trackContactsAreNoArticles() {
        val list = file("api_gbs_cs3plus.json", "api_mags_cs3plus.json").articles
        assertEquals(10, list.size)
        assertFalse(list.values.any { it.csTyp.startsWith("s88") })
    }

    @Test
    fun addressesWithoutArticleStaySwitchableAtTheMs2() {
        val m = model(mags(entry("W#201", "1", "linksweiche")))
        val sent = ArrayList<Pair<Int, Boolean>>()
        m.sendAccessory = { id, green -> sent += id to green }
        assertEquals("", m.artikel(4).name)
        assertFalse(m.artLocked(4))
        m.switchArt(4, true)
        assertEquals(listOf(0x3004 to true), sent)
    }

    @Test
    fun followingAddressesBelongToTheArticle() {
        val m = model(mags(entry("W#202", "1", "dreiwegweiche"), entry("S#205", "3", "formsignal_HP012_SH01")))
        assertTrue(m.artikel(1).partOf)
        assertEquals("W 2", m.artikel(1).name)
        assertEquals(ArtTyp.SIGM2, m.artikel(3).typ)
        assertTrue(m.artikel(4).partOf)
        assertEquals("", m.artikel(5).name)
    }

    @Test
    fun rasterSignalSwitchesByTheTypeOfTheFile() {
        val m = model(mags(entry("S#208", "54", "profi_formsignal_HP012")))
        val signal = LayoutArticle("S#208", "S 8", 0f, 0f, 0f, RocrailPlan.CS3_SIGNAL_3, "", 3, 54, false, 0, 0)
        val sent = ArrayList<Pair<Int, Boolean>>()
        m.sendAccessorySequence = { sent += it }
        m.layoutSetSignal3(signal, 2)
        assertEquals(listOf(0x3000 + 54 to true), sent)
    }

    @Test
    fun theFileListIsUsedOnlyAtTheMs2AndOnlyForTheShownFile() {
        val m = model(mags(entry("W#201", "1", "linksweiche")))
        m.layoutShown = "anderer Stand.gbs"
        assertEquals("", m.artikel(0).name)
        m.layoutShown = m.chosenFile!!.name
        assertEquals("W 1", m.artikel(0).name)
        m.cs3 = true
        m.centralCs3 = true
        assertEquals("", m.artikel(0).name)
        assertTrue(m.artLocked(0))
    }
}
