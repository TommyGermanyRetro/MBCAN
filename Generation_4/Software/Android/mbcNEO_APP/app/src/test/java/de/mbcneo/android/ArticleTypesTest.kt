package de.mbcneo.android

import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNotNull
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Before
import org.junit.Test

// Own article types of the Stellpult at the MS2 and the Rocrail plan (concept 5.4.1, TODO 3.7-3.10).
class ArticleTypesTest {
    private val rocrail = "Felix Welt Rocrail.xml"

    private fun resource(name: String) = javaClass.classLoader!!.getResourceAsStream(name)!!.use { String(it.readBytes(), Charsets.UTF_8) }

    @Before
    fun types() {
        CsLayout.useOwnTypes()
    }

    private fun model(name: String? = rocrail, content: WebLayout.Content? = WebLayout.content(resource("rocrail_felix_welt.xml"))) =
        DemoModel().apply {
            conn = Conn.OK
            cs3 = false
            centralCs3 = false
            ms2Central = true
            ms2Dcc = true
            if (name != null && content != null) {
                layoutFiles = listOf(WebLayout.Entry(name, 1))
                layoutKinds = mapOf(name to WebLayout.kind(name))
                layoutShown = name
                showContent(content)
            }
        }

    private fun plan(vararg articles: LayoutArticle) =
        LayoutPlan("Plan", 56f, 56f, articles.toList(), emptyList(), raster = true).let { WebLayout.Content(listOf(it), RocrailPlan.articles(listOf(it))) }

    private fun element(name: String, typ: String, address: Int, states: Int) =
        LayoutArticle(name, name, 0f, 0f, 0f, typ, "", states, address, true, 0, 0)

    private fun DemoModel.element(address: Int) = shownPlans.flatMap { it.articles }.first { it.address == address }

    @Test
    fun theRocrailPlanPresetsNameAndType() {
        val m = model()
        assertEquals("m03", m.artikel(2).name)
        assertTrue(m.artikel(2).csTyp.endsWith("weiche"))
        assertEquals("m05", m.artikel(4).name)
        assertEquals("lichtsignal_HP01", m.artikel(4).csTyp)
        assertEquals("dkw_1antrieb", m.artikel(9).csTyp)
        assertFalse(m.artLocked(200))
        m.ms2Dcc = false
        assertEquals("", m.artikel(2).name)
    }

    @Test
    fun aSignalWithThreeAspectsNeedsAFreeSecondAddress() {
        val free = plan(element("a", RocrailPlan.SIGNAL_3, 5, 3)).articles
        assertEquals("lichtsignal_HP012", free.values.single().csTyp)
        val taken = plan(element("a", RocrailPlan.SIGNAL_3, 5, 3), element("b", RocrailPlan.LEFT, 6, 2)).articles
        assertEquals(setOf("lichtsignal_HP01", "linksweiche"), taken.values.map { it.csTyp }.toSet())
    }

    @Test
    fun theChosenTypeWinsOverTheRocrailPlanAndTakesTheNextAddress() {
        val m = model()
        assertEquals(listOf("m06"), m.ownArticleConflicts(5, true, "urc_lichtsignal_HP012_SH01").map { it.name })
        assertTrue(m.setOwnArticle(5, true, "urc_lichtsignal_HP012_SH01", "Einfahrt"))
        assertEquals("Einfahrt", m.artikel(4).name)
        assertEquals(ArtTyp.SIGM, m.artikel(4).typ)
        assertEquals(ArtTyp.SIGM2, m.artikel(5).typ)
        assertEquals("Einfahrt", m.artikel(5).name)
        m.clearOwnArticle(5, true)
        assertEquals("m05", m.artikel(4).name)
        assertEquals("m06", m.artikel(5).name)
    }

    @Test
    fun theChosenTypeAlsoWorksInTheRocrailRaster() {
        val m = model()
        m.setOwnArticle(5, true, "urc_lichtsignal_HP012_SH01", "")
        val four = m.element(5)
        assertEquals(RocrailPlan.SIGNAL_4, four.typ)
        m.layoutTap(four)
        assertTrue(m.dialog is Dlg.LayoutSignal)
        val single = ArrayList<Pair<Int, Boolean>>()
        m.sendAccessory = { id, green -> single += id to green }
        m.layoutSetSignal(four, 3)
        assertEquals(listOf(0x3800 + 5 to true), single)

        m.setOwnArticle(5, true, "urc_lichtsignal_HP012", "")
        val three = m.element(5)
        assertEquals(RocrailPlan.SIGNAL_3, three.typ)
        m.layoutTap(three)
        assertTrue(m.dialog is Dlg.LayoutThreeWay)
        assertEquals("urc_lichtsignal_HP012", m.layoutCsTyp(three))

        m.setOwnArticle(10, true, "dkw_2antriebe", "")
        assertEquals(RocrailPlan.DKW2_RIGHT, m.element(10).typ)
        assertTrue(m.layoutSlip(m.element(10)))
    }

    @Test
    fun aTypeThatDoesNotFitTheElementSendsNothingFromThePlan() {
        val m = model()
        var sent = 0
        var text = ""
        m.sendAccessory = { _, _ -> sent++ }
        m.sendAccessorySequence = { sent++ }
        m.toast = { text = it }
        m.setOwnArticle(3, true, "dkw_2antriebe", "")
        m.layoutTap(m.element(3))
        assertEquals(0, sent)
        assertTrue(text.isNotEmpty())
    }

    @Test
    fun theCs3StateWinsOverTheOwnType() {
        val file = WebLayout.Content(emptyList(), mapOf(0x3800 to CsArticle(1, "W 1", ArtTyp.WL, dcc = true, csTyp = "linksweiche")))
        val m = model("Plan 2026-12-28 12-00.gbs", file)
        m.ownArticles = mapOf(0x3800 to CsArticle(1, "eigen", ArtTyp.SIG, dcc = true, csTyp = "lichtsignal_HP01"))
        assertEquals("W 1", m.artikel(0).name)
        m.editArticle(0)
        assertNull(m.dialog)
        m.editArticle(4)
        assertEquals(Dlg.ArticleType(5, true), m.dialog)
        assertTrue(m.setOwnArticle(5, true, "schranke", "BÜ"))
        assertEquals("BÜ", m.artikel(4).name)
    }

    @Test
    fun aTypeReachingIntoAnArticleOfTheCs3StateIsRefused() {
        val file = WebLayout.Content(emptyList(), mapOf(0x3801 to CsArticle(2, "W 2", ArtTyp.WL, dcc = true, csTyp = "linksweiche")))
        val m = model("Plan 2026-12-28 12-00.gbs", file)
        assertNotNull(m.ownArticleBlocked(1, true, "dreiwegweiche"))
        assertFalse(m.setOwnArticle(1, true, "dreiwegweiche", "W 1"))
        assertTrue(m.ownArticles.isEmpty())
        assertNotNull(m.ownArticleBlocked(320, true, "dreiwegweiche"))
        assertNull(m.ownArticleBlocked(320, true, "linksweiche"))
    }

    @Test
    fun ownTypesWorkWithoutAPlanAndNotAtTheCs3() {
        val m = model(null, null)
        m.setOwnArticle(1, true, "dreiwegweiche", "W 1")
        assertEquals("W 1", m.artikel(0).name)
        assertTrue(m.artikel(1).partOf)
        m.editArticle(1)
        assertEquals(Dlg.ArticleType(1, true), m.dialog)
        m.dialog = null
        m.cs3 = true
        m.centralCs3 = true
        m.accDccView = true
        assertEquals("", m.artikel(0).name)
        m.editArticle(0)
        assertNull(m.dialog)
    }

    @Test
    fun aNewTypeReplacesOwnTypesOnItsAddresses() {
        val m = model(null, null)
        m.setOwnArticle(2, true, "linksweiche", "alt")
        m.setOwnArticle(1, true, "dreiwegweiche", "neu")
        assertEquals(listOf("neu"), m.ownArticles.values.map { it.name })
    }

    @Test
    fun ownTypesAreStoredAndRead() {
        val m = model(null, null)
        var stored = ""
        m.saveOwnArticles = { stored = encodeOwnArticles(it) }
        m.setOwnArticle(21, true, "urc_lichtsignal_HP012", " S 1 ")
        m.setOwnArticle(3, false, "linksweiche", "")
        assertEquals(m.ownArticles, decodeOwnArticles(stored))
        assertEquals("S 1", decodeOwnArticles(stored).getValue(0x3800 + 20).name)
        assertTrue(decodeOwnArticles("").isEmpty())
        assertTrue(decodeOwnArticles("DCC\tx\tlinksweiche\tA\nkaputt").isEmpty())
    }

    // every offered type is known, has a symbol number of positions and only types on several addresses have steps
    @Test
    fun theOfferedTypesAreComplete() {
        val all = ARTICLE_CHOICES.flatMap { it.second }.map { it.typ }
        assertEquals(all.size, all.toSet().size)
        all.forEach { typ ->
            val states = OwnTypes.TABLE[typ]?.states
            assertNotNull(typ, states)
            val steps = articleSteps(typ)
            if (AccessoryList.addressCount(typ) == 1) assertTrue(typ, steps.isEmpty() && states!! <= 2)
            else assertEquals(typ, states, steps.size)
            assertEquals(typ, AccessoryList.addressCount(typ) - 1, steps.flatMap { it.second }.maxOfOrNull { it.first } ?: 0)
        }
    }

    // the switching text of the dialog is what the track plan sends
    @Test
    fun theShownStepsAreTheSentOnes() {
        val first = 0x3800 + 20
        for (typ in ARTICLE_CHOICES.flatMap { it.second }.map { it.typ }.filter { AccessoryList.addressCount(it) > 1 }) {
            val m = model(null, null)
            m.setOwnArticle(21, true, typ, "")
            val sent = ArrayList<Pair<Int, Boolean>>()
            m.sendAccessory = { id, green -> sent += id to green }
            m.sendAccessorySequence = { sent += it }
            val a = element("x", typ, 21, OwnTypes.TABLE.getValue(typ).states)
            articleSteps(typ).forEachIndexed { k, (_, steps) ->
                sent.clear()
                when {
                    m.layoutSignal(a) -> m.layoutSetSignal(a, k)
                    m.layoutThreeWay(a) -> m.layoutSetThreeWay(a, k)
                    m.layoutSlip(a) -> m.layoutSetSlip(a, k)
                    m.layoutSignal3(a) -> m.layoutSetSignal3(a, k)
                }
                assertEquals("$typ $k", steps.map { (offset, green) -> first + offset to green }, sent.toList())
            }
        }
    }
}
