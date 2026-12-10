package de.mbcneo.android

import java.io.File
import org.junit.Assert.assertArrayEquals
import org.junit.Assert.assertEquals
import org.junit.Assert.assertNotNull
import org.junit.Assert.assertTrue
import org.junit.Assume.assumeTrue
import org.junit.Test

// TODO 7.R2/7.R3: the conversion on the device, checked against the web app of a CS3. The Märklin files are not part
// of the project (7.R); the test reads them from the folder in MBCNEO_CS3WEB (downloaded from the CS3) and is skipped
// without it.
class Cs3WebAssetsTest {
    private val dir = System.getenv("MBCNEO_CS3WEB")?.let { File(it) }

    private fun file(prefix: String) = dir?.listFiles()?.firstOrNull { it.name.startsWith(prefix) && it.name.endsWith(".js") }

    // All symbols must load: a bad fill (e.g. "#st4" in the web app source) once stopped the app at start.
    @Test
    fun symbolsFromTheWebAppAreComplete() {
        val js = file("LoadingStateWrapper.")
        assumeTrue("MBCNEO_CS3WEB nicht gesetzt", js != null)
        val lines = Cs3WebAssets.symbolLines(js!!.readText())
        val symbols = Cs3Symbols.parse(lines.asSequence())
        assertEquals(lines.count { it.startsWith("#") }, symbols.size)
        assertEquals(319, symbols.keys.count { it.startsWith("mag_") })
        assertEquals(373, symbols.keys.count { it.startsWith("fct_") })
        assertNotNull(symbols["mag_023_00"])
        val bad = lines.filter { !it.startsWith("#") && it.isNotEmpty() }
            .map { it.split(';')[1] }.filter { it != "0" && it.toLongOrNull(16) == null }
        assertTrue("unlesbare Farben: $bad", bad.isEmpty())
        CsLayout.loadTypes(Cs3WebAssets.typesJson(file("EnhancedErrorBoundary.")!!.readText()))
        val missing = CsLayout.types.filterValues { it.icon.isNotEmpty() && symbols["mag_${it.icon}_00"] == null }.keys
        assertTrue("ohne Symbol: $missing", missing.size <= 5)
    }

    // Colours given as CSS classes in the symbol's <style> block (as the CS WebApp Wartesignal 064, 04.12.2026); own
    // test symbol, no Märklin content
    @Test
    fun classColoursFromTheStyleBlock() {
        val js = "x='<svg xmlns=\"http://www.w3.org/2000/svg\" style=\"display: none;\">" +
            "<symbol id=\"mag_magicon_a_900_01\" viewBox=\"0 0 70 70\"><style type=\"text/css\">\\n .st4 {\\n fill: #FF9600;\\n }" +
            "\\n .st8 { fill: #4C4C4C; }</style><path class=\"st4\" d=\"M1 1h2\" /><path class=\"st8\" d=\"M3 3h2\" />" +
            "<path fill=\"#2FA938\" class=\"st4\" d=\"M5 5h2\" /></symbol></svg>'"
        val lines = Cs3WebAssets.symbolLines(js)
        assertEquals(listOf("#mag_900_01;70", "0;FFFF9600;M1 1h2", "0;FF4C4C4C;M3 3h2", "0;FF2FA938;M5 5h2"), lines)
    }

    // Shapes without a fill are black, as in the CS WebApp (063 Abfahrsignal body, 10.12.2026); own test symbol
    @Test
    fun missingFillIsBlack() {
        val js = "x='<svg xmlns=\"http://www.w3.org/2000/svg\" style=\"display: none;\">" +
            "<symbol id=\"mag_magicon_a_901_00\" viewBox=\"0 0 70 70\"><rect x=\"1\" y=\"2\" width=\"3\" height=\"4\" />" +
            "<g fill=\"#7A7A7A\"><circle cx=\"5\" cy=\"6\" r=\"7\" /></g></symbol>" +
            "<symbol id=\"fct_fkticon_i_901\" viewBox=\"0 0 48 48\"><rect x=\"1\" y=\"2\" width=\"3\" height=\"4\" /></symbol></svg>'"
        val lines = Cs3WebAssets.symbolLines(js)
        assertEquals(listOf("#fct_901;48", "1;0;1,2,3,4,0", "#mag_901_00;70", "1;FF000000;1,2,3,4,0", "2;FF7A7A7A;5,6,7"), lines)
    }

    // The own type table (7.R3) holds the same facts as the table of the CS3: types, positions, connection points,
    // label offsets, Gleisraster values.
    @Test
    fun ownTypeTableEqualsTheWebApp() {
        val js = file("EnhancedErrorBoundary.")
        assumeTrue("MBCNEO_CS3WEB nicht gesetzt", js != null)
        CsLayout.loadTypes(Cs3WebAssets.typesJson(js!!.readText()))
        val web = CsLayout.types
        assertEquals(web.keys.sorted(), OwnTypes.TABLE.keys.sorted())
        for ((typ, w) in web) {
            val o = OwnTypes.TABLE.getValue(typ)
            assertEquals(typ, w.states, o.states)
            assertEquals(typ, w.anchors.size, o.anchors.size)
            w.anchors.zip(o.anchors).forEach { (a, b) -> assertArrayEquals(typ, a, b, 1e-5f) }
            if (w.label == null) assertEquals(typ, null, o.label) else assertArrayEquals(typ, w.label, o.label, 1e-5f)
            assertEquals(typ, w.rasterAnchors.size, o.rasterAnchors.size)
            w.rasterAnchors.zip(o.rasterAnchors).forEach { (a, b) -> assertArrayEquals(typ, a, b, 1e-5f) }
            assertEquals(typ, w.rasterRotation, o.rasterRotation, 0f)
            if (w.rasterSize == null) assertEquals(typ, null, o.rasterSize) else assertArrayEquals(typ, w.rasterSize, o.rasterSize, 0f)
        }
    }
}
