package de.mbcneo.android

import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertTrue
import org.junit.Test

class AccessoryListTest {

    // Real `mags` of the CS3 plus (G0.2, 13.11.2026).
    private val text = javaClass.classLoader!!.getResourceAsStream("mags_cs3plus.txt")!!.use { String(it.readBytes()) }

    @Test
    fun readsAddressNameTypeAndProtocol() {
        val list = AccessoryList.parse(text)
        assertEquals(9, list.size)
        assertEquals("W 14", list.getValue(0x3004).name)
        val s1 = list.getValue(0x3800 + 20)
        assertEquals("S 1", s1.name)
        assertEquals(ArtTyp.SIGM, s1.typ)
        assertTrue(s1.dcc)
        val w1 = list.getValue(0x3000)
        assertEquals(ArtTyp.WR, w1.typ)
        assertFalse(w1.dcc)
        assertEquals(ArtTyp.WL, list.getValue(0x3001).typ)
        assertEquals(ArtTyp.SIG, list.getValue(0x3004).typ)
        assertEquals(ArtTyp.ENT, list.getValue(0x3018).typ)
    }

    @Test
    fun mmAndDccArticlesOnTheSameAddressBothExist() {
        val dccText = javaClass.classLoader!!.getResourceAsStream("mags_cs3plus_dcc.txt")!!.use { String(it.readBytes()) }
        val m = DemoModel()
        m.cs3 = true
        m.articles = AccessoryList.parse(dccText)
        assertEquals("W 1", m.artikel(0).name)
        assertEquals(0x3000, m.accLocId(0))
        m.showProtocol(dcc = true)
        assertEquals("X 1", m.artikel(0).name)
        assertEquals(0x3800, m.accLocId(0))
    }

    @Test
    fun theProtocolOfTheCsWinsOverTheDefaultRule() {
        val m = DemoModel()
        m.cs3 = true
        m.articles = mapOf(0x3800 to CsArticle(1, "D 1", ArtTyp.WL, dcc = true, csTyp = "linksweiche"))
        val sent = ArrayList<Int>()
        m.sendAccessory = { id, _ -> sent += id }
        m.switchArt(0, true)
        assertEquals(ArtTyp.SONST, m.artikel(0).typ)
        assertTrue(m.artLocked(0))
        m.showProtocol(dcc = true)
        m.switchArt(0, true)
        m.switchArt(1, true)
        assertEquals(listOf(0x3800), sent)
        assertEquals("D 1", m.artikel(0).name)
        assertFalse(m.artLocked(0))
        assertTrue(m.artLocked(1))
        m.cs3 = false
        assertFalse(m.artLocked(1))
    }

    @Test
    fun aMultiAspectSignalCoversTwoAddressesWithItsProtocol() {
        val m = DemoModel()
        m.cs3 = true
        m.articles = AccessoryList.parse(text)
        m.showProtocol(dcc = true)
        m.showKeyboard(2)
        assertEquals(21, m.accAddress(4))
        assertEquals(0x3800 + 20, m.accLocId(4))
        assertEquals(0x3800 + 21, m.accLocId(5))
        assertEquals(ArtTyp.SIGM, m.artikel(4).typ)
        assertEquals(ArtTyp.SIGM2, m.artikel(5).typ)
        assertEquals("S 1", m.artikel(5).name)
        m.cs3 = false
        assertEquals(0x3000 + 20, m.accLocId(4))
        assertEquals(ArtTyp.SONST, m.artikel(4).typ)
    }

    @Test
    fun takesThePositionsFromMagstatInTheOrderOfMags() {
        val res = { n: String -> javaClass.classLoader!!.getResourceAsStream(n)!!.use { String(it.readBytes()) } }
        val positions = AccessoryList.positions(res("mags_cs3plus_dcc.txt"), res("magstat_cs3plus_dcc.txt"))
        assertEquals(true, positions[0x3002])
        assertEquals(false, positions[0x3000])
        assertEquals(false, positions[0x3800])
        assertEquals(false, positions[0x3004])
        assertEquals(null, positions[0x3800 + 20])
        assertEquals(true, positions[0x3800 + 21])
        assertEquals(null, positions[0x3018])
    }

    @Test
    fun anUncouplerIsATasterOnTheRedOutput() {
        val m = DemoModel()
        m.cs3 = true
        m.articles = AccessoryList.parse(text)
        m.showKeyboard(2)
        val a = m.artikel(8)
        assertEquals(25, m.accAddress(8))
        assertTrue(a.taster)
        assertFalse(a.greenOutput)
        val pulses = ArrayList<Triple<Int, Boolean, Boolean>>()
        m.pulseAccessory = { id, green, on -> pulses += Triple(id, green, on) }
        m.pulseArt(8, false, on = false)
        assertEquals(listOf(Triple(0x3018, false, false)), pulses)
    }

    // CS3 plus 18.11.2026: W 17 put on the green key, the mags block then has " .ungerade=1".
    @Test
    fun anUncouplerOnTheGreenKeyUsesTheGreenOutput() {
        val m = DemoModel()
        m.cs3 = true
        m.articles = AccessoryList.parse(
            listOf("[magnetartikel]", "artikel", " .name=W 17", " .id=9", " .ungerade=1", " .typ=entkupplungsgleis",
                " .dectyp=mm2").joinToString("\n"),
        )
        m.showKeyboard(1)
        assertEquals(9, m.accAddress(8))
        assertTrue(m.artikel(8).greenOutput)
    }

    @Test
    fun theSignalAspectFollowsTheNewerOfBothAddresses() {
        val m = DemoModel()
        m.cs3 = true
        m.articles = AccessoryList.parse(text)
        m.showProtocol(dcc = true)
        m.showKeyboard(2)
        val sent = ArrayList<Pair<Int, Boolean>>()
        m.sendAccessory = { id, green -> sent += id to green }
        assertEquals(null, m.artAspect(4))
        (0..3).forEach { m.setSignal(4, it) }
        assertEquals(listOf(0x3814 to false, 0x3814 to true, 0x3815 to false, 0x3815 to true), sent)
        m.accessoryStates = mapOf(0x3815 to true, 0x3814 to false)
        m.accessoryOrder = mapOf(0x3815 to 1L, 0x3814 to 2L)
        assertEquals(0, m.artAspect(4))
        m.accessoryStates = mapOf(0x3814 to false, 0x3815 to false)
        m.accessoryOrder = mapOf(0x3814 to 3L, 0x3815 to 4L)
        assertEquals(2, m.artAspect(4))
        m.accessoryStates = mapOf(0x3814 to true)
        m.accessoryOrder = mapOf(0x3814 to 5L)
        assertEquals(1, m.artAspect(4))
    }

    @Test
    fun position128IsHp0() {
        val mags = listOf("[magnetartikel]", "artikel", " .name=S 1", " .id=21", " .typ=urc_lichtsignal_HP012_SH01", " .dectyp=dcc")
            .joinToString("\n")
        val magstat = listOf("[magnetartikel]", "artikel", " .id=21", " .stellung=128").joinToString("\n")
        assertEquals(mapOf(0x3814 to false), AccessoryList.positions(mags, magstat))
    }

    @Test
    fun theSecondSignalTileSwitchesSh1AndHp2() {
        val m = DemoModel()
        m.cs3 = true
        m.articles = AccessoryList.parse(text)
        m.showProtocol(dcc = true)
        m.showKeyboard(2)
        val sent = ArrayList<Pair<Int, Boolean>>()
        m.sendAccessory = { id, green -> sent += id to green }
        m.setSignal(5, 2)
        m.setSignal(5, 3)
        assertEquals(listOf(0x3815 to false, 0x3815 to true), sent)
        m.accessoryStates = mapOf(0x3815 to true)
        m.accessoryOrder = mapOf(0x3815 to 1L)
        assertEquals(3, m.artAspect(5))
        assertEquals(3, m.artAspect(4))
    }
}
