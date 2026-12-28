package de.mbcneo.android

import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertTrue
import org.junit.Test

// Gleisplan-Ordner reported as empty or not readable for a while (tablet, 28.12.2026).
class LayoutFolderTest {
    private val name = "Felix Welt 2026-12-10 20-37.gbs"
    private val article = CsArticle(1, "W 1", ArtTyp.WL, dcc = false, csTyp = "linksweiche")

    private fun model(): DemoModel = DemoModel().apply {
        conn = Conn.OK
        cs3 = false
        centralCs3 = false
        ms2Central = true
        layoutTree = "a"
        layoutShown = name
        showContent(WebLayout.Content(listOf(LayoutPlan("Felix Welt", 56f, 56f, emptyList(), emptyList())), mapOf(0x3000 to article)))
    }

    @Test
    fun anEmptyAnswerKeepsPlanAndArticles() {
        val m = model()
        assertTrue(m.layoutFolderRead(listOf(WebLayout.Entry(name, 5))))
        assertFalse(m.layoutFolderRead(emptyList()))
        assertEquals(listOf(name), m.choosableFiles.map { it.name })
        assertEquals(1, m.shownPlans.size)
        assertEquals("W 1", m.artikel(0).name)
        assertTrue(m.layoutError.isNotEmpty())
        assertTrue(m.layoutFolderRead(listOf(WebLayout.Entry(name, 5))))
        assertEquals("", m.layoutError)
    }

    @Test
    fun afterAStartTheCopyOfTheLastFileIsShown() {
        val m = model()
        assertFalse(m.layoutFolderRead(emptyList()))
        assertEquals(name, m.chosenFile?.name)
        assertEquals(1, m.shownPlans.size)
    }

    @Test
    fun aReadErrorKeepsTheKnownFiles() {
        val m = model()
        m.layoutFolderRead(listOf(WebLayout.Entry(name, 5), WebLayout.Entry("Alt 2026-12-04 21-10.gbs", 4)))
        m.layoutFolderFailed("nicht lesbar")
        assertEquals(2, m.choosableFiles.size)
        assertEquals(1, m.shownPlans.size)
    }

    @Test
    fun anotherFolderMayBeEmpty() {
        val m = model()
        m.layoutFolderRead(listOf(WebLayout.Entry(name, 5)))
        m.chooseLayoutFolder("b")
        assertTrue(m.layoutFolderRead(emptyList()))
        assertTrue(m.choosableFiles.isEmpty())
        assertTrue(m.shownPlans.isEmpty())
        assertEquals("", m.layoutError)
    }

    @Test
    fun theSameFolderChosenAgainKeepsThePlan() {
        val m = model()
        m.layoutFolderRead(listOf(WebLayout.Entry(name, 5)))
        m.chooseLayoutFolder("a")
        assertEquals(1, m.shownPlans.size)
    }
}
