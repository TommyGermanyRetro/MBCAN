package de.mbcneo.android

import de.mbcneo.android.core.MiniJson
import org.junit.Assert.assertEquals
import org.junit.Assert.assertTrue
import org.junit.Before
import org.junit.Test

// Gleisraster of the CS3 (plan type "stellpult"): data of the user's CS3 plus 22.11.2026, plan "Felix Welt" and the
// Gleisraster "test" (W 1 - W 4, track piece _GX#202, 4 routes).
class Cs3RasterTest {
    private fun res(name: String) = javaClass.classLoader!!.getResourceAsStream(name)!!.use { String(it.readBytes(), Charsets.UTF_8) }

    @Before
    fun types() {
        CsLayout.useOwnTypes()
    }

    @Test
    fun gleisbildAndGleisrasterAreSeparated() {
        val plans = CsLayout.parse(MiniJson.parse(res("api_gbs_cs3plus_raster.json")), MiniJson.parse(res("api_mags_cs3plus_raster.json")))
        assertEquals(listOf("Felix Welt" to false, "test" to true), plans.map { it.name to it.raster })
        val raster = plans[1]
        assertEquals(listOf("W 1", "W 2", "W 3", "W 4"), raster.articles.map { it.name }.sorted())
        assertTrue(raster.articles.all { it.typ == RocrailPlan.RIGHT || it.typ == RocrailPlan.LEFT })
        // routes as in the CS3 web app: pieces only horizontal, vertical or at 45 degrees
        assertTrue(raster.routes.size >= 5)
        raster.routes.forEach { r ->
            val dx = Math.abs(r.points[6] - r.points[0])
            val dy = Math.abs(r.points[7] - r.points[1])
            assertTrue("Abschnitt ${r.points.toList()}", dx < 0.01f || dy < 0.01f || Math.abs(dx - dy) < 0.01f)
        }
        // every cell centre on the 56 px raster with half a cell margin
        raster.articles.forEach { a ->
            assertEquals(0f, (a.x - CsGrid.CELL) % CsGrid.CELL, 0.01f)
            assertEquals(0f, (a.y - CsGrid.CELL) % CsGrid.CELL, 0.01f)
            assertEquals(0f, a.rotation % 90f, 0.01f)
        }
    }

    // Route W 3 (an 0) -> track piece _GX#202 (an 1), as the CS3 shows it (user 22.11.2026): from the left edge of W 3
    // diagonal up-left, then vertical up into the vertical track piece (stellpultRotationOffset 90).
    @Test
    fun routeOfTheTrackPieceAsOnTheCs3() {
        val path = Cs3RasterRoute.points(doubleArrayOf(140.0, 455.0, Math.PI), doubleArrayOf(105.0, 350.0, Math.PI / 2))
        assertEquals(listOf(140.0, 455.0, 105.0, 420.0, 105.0, 350.0), path)
    }

    // Second track piece _GX#201 below the first (CS3 22.11.2026, 22:34): from its bottom straight diagonal to W 3.
    @Test
    fun diagonalFromTheTrackPieceToW3() {
        val path = Cs3RasterRoute.points(doubleArrayOf(105.0, 420.0, Math.PI / 2), doubleArrayOf(140.0, 455.0, Math.PI))
        assertEquals(listOf(105.0, 420.0, 140.0, 455.0), path)
    }

    // Rotation in the raster as on the CS3: a double slip at 45 degrees is its second shape at 0 degrees with
    // the connection points 3, 5, 1, 4; straight turnouts keep their shape.
    @Test
    fun rasterTurnAsTheWebApp() {
        val dkw = Cs3Raster.rasterTurn("dkw_1antrieb", 45f)
        assertEquals(0f, dkw.first, 0.001f)
        assertEquals(listOf(3, 5, 1, 4), dkw.second!!.an.toList())
        assertEquals(270f, Cs3Raster.rasterTurn("dkw_1antrieb", 0f).first, 0.001f)
        assertEquals(null, Cs3Raster.rasterTurn("rechtsweiche", 90f).second)
        assertEquals("linksweiche", Cs3Raster.rasterTurn("rechtsweiche", 45f).second!!.typ)
    }

    // Gleisraster "test" with the double slip m10 at 45 degrees (CS3 plus 22.11.2026, 23:06): as the web app straight
    // horizontal over two cells (m09 side) and diagonal "/" (from m04), shown by the own symbol at the crossing with
    // its position; the routes end at its connection points.
    @Test
    fun doubleSlipAt45DegreesAsTheWebApp() {
        val plans = CsLayout.parse(MiniJson.parse(res("api_gbs_cs3plus_raster4.json")), MiniJson.parse(res("api_mags_cs3plus_raster4.json")))
        val raster = plans.first { it.raster }
        val m10 = raster.articles.first { it.name == "m10" }
        assertEquals(RocrailPlan.DKW_RIGHT, m10.typ)
        assertEquals(0f, m10.rotation, 0.01f)
        assertEquals(2, m10.states)
        // signals (user 22.11.2026): m05 (rotation 90) head down, m06 (rotation 180) head left
        assertEquals(RocrailPlan.CS3_SIGNAL_2, raster.articles.first { it.name == "m05" }.typ)
        assertEquals(270f, raster.articles.first { it.name == "m05" }.rotation, 0.01f)
        assertEquals(0f, raster.articles.first { it.name == "m06" }.rotation, 0.01f)
        val c = CsGrid.CELL
        fun reaches(x: Float, y: Float) = raster.routes.any { r ->
            (Math.abs(r.points[0] - x) < 0.01f && Math.abs(r.points[1] - y) < 0.01f) ||
                (Math.abs(r.points[6] - x) < 0.01f && Math.abs(r.points[7] - y) < 0.01f)
        }
        assertTrue("m09 an das linke Ende", reaches(m10.x - c, m10.y))
        assertTrue("m04 an das untere Ende der Schraege", reaches(m10.x - c / 2, m10.y + c / 2))
        // all route pieces horizontal, vertical or at 45 degrees
        raster.routes.forEach { r ->
            val dx = Math.abs(r.points[6] - r.points[0])
            val dy = Math.abs(r.points[7] - r.points[1])
            assertTrue("Abschnitt ${r.points.toList()}", dx < 0.01f || dy < 0.01f || Math.abs(dx - dy) < 0.01f)
        }
    }

    // Multi-aspect signal W 1 (urc_lichtsignal_HP012_SH01) in "Felix Welt Gleisraster" (CS3 plus 23.11.2026): user
    // "W1 im Gleisraster meldet im Gleisbild noch nicht unterstützt"; four positions, tap opens the aspect choice.
    @Test
    fun multiAspectSignalOpensTheChoice() {
        val plans = CsLayout.parse(MiniJson.parse(res("api_gbs_cs3plus_raster5.json")), MiniJson.parse(res("api_mags_cs3plus_raster5.json")))
        val w1 = plans.first { it.raster }.articles.first { it.name == "W 1" }
        assertEquals(RocrailPlan.CS3_SIGNAL_4, w1.typ)
        assertEquals(4, w1.states)
        assertTrue(DemoModel().layoutSignal(w1))
    }

    // Every type of a CS3 Stellpult gets its raster symbol (user 23.11.2026: "Na klar, was hat die App sonst für einen
    // Sinn"): a made-up Stellpult with one element of each type.
    @Test
    fun everyStellpultTypeHasARasterSymbol() {
        val placed = listOf(
            "y1" to "y_weiche", "d1" to "dreiwegweiche", "e1" to "entkupplungsgleis", "e2" to "entkupplungsgleis_1",
            "h1" to "hosentraeger", "k1" to "dkw_2antriebe", "t1" to "drehscheibe_mfx",
        )
        val mags = placed.mapIndexed { i, (n, t) ->
            val states = when (t) { "dreiwegweiche" -> 3; "dkw_2antriebe" -> 4; "entkupplungsgleis" -> 1; else -> 2 }
            """{"internname":"$n","typ":"$t","address":${i + 1},"states":$states}"""
        } + """{"internname":"m01","typ":"rechtsweiche","address":20,"states":2}"""
        // the turntable article itself lies off the raster as on the CS3 (-40/-40), its exit is a track construction
        val articles = placed.mapIndexed { i, (n, t) ->
            val at = if (t == "drehscheibe_mfx") -40 else 35 + 140 * i
            """{"internname":"$n","x":$at,"y":${if (t == "drehscheibe_mfx") -40 else 105},"rotation":0}"""
        } +
            listOf(
                """{"internname":"_DSV#201","x":455,"y":315,"rotation":90}""",
                """{"internname":"_GT#201","x":35,"y":315,"rotation":0}""",
                """{"internname":"_GB#201","x":175,"y":315,"rotation":0}""",
                """{"internname":"_GV#201","x":315,"y":315,"rotation":0}""",
                """{"internname":"_GBM#201","x":595,"y":315,"rotation":90}""",
                """{"internname":"_GX#2011","x":735,"y":315,"rotation":90}""",
                """{"internname":"_GX#2012","x":875,"y":315,"rotation":90}""",
                """{"internname":"_GX#2013","x":1015,"y":315,"rotation":90}""",
                """{"internname":"_GX#2014","x":1155,"y":315,"rotation":0}""",
            )
        val gbs = """{"plans":[{"name":"P","type":"stellpult","articles":[${articles.joinToString(",")}]},
            {"name":"Anderer","type":"plan","articles":[{"internname":"m01","x":35,"y":35,"rotation":0}]}],
            "routes":[{"startPoint":{"name":"y1","an":0},"endPoint":{"name":"m01","an":0}}],
            "trackconstructions":[{"internname":"_GT#201","typ":"gleistunnel"},{"internname":"_GB#201","typ":"gleisbruecke"},
            {"internname":"_GV#201","typ":"gleisverweis","gleiszusatz":"Anderer"},
            {"internname":"_DSV#201","typ":"ds_16pos","gleiszusatz":"0;W 6"},
            {"internname":"_GBM#201","typ":"gleisbruecke_mitte"},{"internname":"_GX#2011","typ":"pultunterfuehrung"},
            {"internname":"_GX#2012","typ":"pultbruecke"},{"internname":"_GX#2013","typ":"pulttunnel"},
            {"internname":"_GX#2014","typ":"freitext","gleiszusatz":"Text 123"}]}"""
        val plan = CsLayout.parse(MiniJson.parse(gbs), MiniJson.parse("[${mags.joinToString(",")}]")).first { it.raster }
        val typ = plan.articles.associate { it.internname to it.typ }
        assertEquals(RocrailPlan.Y_TURNOUT, typ["y1"])
        assertEquals(RocrailPlan.THREE_WAY, typ["d1"])
        assertEquals(RocrailPlan.UNCOUPLER, typ["e1"])
        assertEquals(RocrailPlan.UNCOUPLER, typ["e2"])
        assertEquals(RocrailPlan.SCISSORS, typ["h1"])
        assertTrue(typ["k1"] == RocrailPlan.DKW2_RIGHT || typ["k1"] == RocrailPlan.DKW2_LEFT)
        assertEquals(null, typ["t1"])
        assertEquals("W 6", plan.articles.first { it.typ == RocrailPlan.TURNTABLE_EXIT }.name)
        assertEquals("1", plan.articles.first { it.typ == RocrailPlan.TEXT }.name)
        assertEquals(RocrailPlan.TUNNEL, typ["raster:_GT#201"])
        assertEquals(RocrailPlan.BRIDGE, typ["raster:_GB#201"])
        // elements shown only by their symbol (CS3 plus 10.12.2026), turned as placed, not switchable
        for ((n, t) in listOf("_GBM#201" to "gleisbruecke_mitte", "_GX#2011" to "pultunterfuehrung", "_GX#2012" to "pultbruecke", "_GX#2013" to "pulttunnel")) {
            val a = plan.articles.first { it.internname == "raster:$n" }
            assertEquals(t, a.typ)
            assertEquals(90f, a.iconRotation)
            assertEquals(0, a.states)
        }
        // free text: its text from gleiszusatz (CS3 plus 10.12.2026)
        assertEquals("Text 123", plan.articles.first { it.internname == "raster:_GX#2014" }.name)
        assertEquals("Anderer", plan.articles.first { it.internname == "raster:_GV#201" }.link)
        // the track from y1 into the other plan ends in a link box to it
        assertTrue(plan.articles.any { it.typ == RocrailPlan.LINK && it.link == "Anderer" && it.internname.startsWith("raster:link") })
    }

    @Test
    fun modelSwitchesBetweenGleisbildAndGleisraster() {
        val m = DemoModel()
        m.conn = Conn.OK
        m.cs3 = true
        m.centralCs3 = true
        m.cs3Web = true
        m.layoutPlans = CsLayout.parse(MiniJson.parse(res("api_gbs_cs3plus_raster.json")), MiniJson.parse(res("api_mags_cs3plus_raster.json")))
        assertTrue(m.layoutChoice)
        assertEquals("Gleisbild", m.layoutTitle)
        assertEquals(listOf("Felix Welt"), m.shownPlans.map { it.name })
        m.chooseRasterView(true)
        assertEquals("Gleisraster", m.layoutTitle)
        assertEquals(listOf("test"), m.shownPlans.map { it.name })
    }
}
