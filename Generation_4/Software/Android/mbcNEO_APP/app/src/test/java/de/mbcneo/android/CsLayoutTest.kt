package de.mbcneo.android

import de.mbcneo.android.core.LedState
import de.mbcneo.android.core.Mbc89Memory
import de.mbcneo.android.core.MiniJson
import de.mbcneo.android.core.S88States
import de.mbcneo.android.transport.CanPacket
import java.io.File
import org.junit.Assert.assertArrayEquals
import org.junit.Assert.assertEquals
import org.junit.Assert.assertTrue
import org.junit.Before
import org.junit.Test

class CsLayoutTest {

    private fun res(name: String) = javaClass.classLoader!!.getResourceAsStream(name)!!.use { String(it.readBytes(), Charsets.UTF_8) }

    @Before
    fun types() {
        CsLayout.useOwnTypes()
    }

    private fun plan() = CsLayout.parse(res("api_gbs_cs3plus.json"), res("api_mags_cs3plus.json")).single()

    @Test
    fun readsThePlanOfTheCs3() {
        val plan = plan()
        assertEquals("Felix Welt", plan.name)
        assertEquals(945f, plan.width)
        assertEquals(451f, plan.height)
        assertEquals(7, plan.articles.size)
        val w1 = plan.articles.first { it.internname == "W#201" }
        assertEquals("W 1", w1.name)
        assertEquals(240f, w1.x)
        assertEquals(350f, w1.y)
        assertEquals("rechtsweiche", w1.typ)
        assertEquals("005", w1.icon)
        val k1 = plan.articles.first { it.internname == "K1" }
        assertEquals(2, k1.s88Device)
        assertEquals(1001, k1.s88Contact)
        assertTrue(plan.articles.first { it.internname == "S#201" }.dcc)
    }

    // Expected values computed separately with the formulas of the CS WebApp (useGetGbsData.js) in Python.
    @Test
    fun routesAreTheBezierCurvesOfTheCsWebApp() {
        val routes = plan().routes
        assertEquals(3, routes.size)
        assertArrayEquals(floatArrayOf(180f, 273f, 180f, 317f, 179f, 314f, 217f, 336f), routes[0].points, 0f)
        assertArrayEquals(floatArrayOf(272f, 315f, 217f, 315f, 221f, 315f, 194f, 268f), routes[1].points, 0f)
        assertArrayEquals(floatArrayOf(333f, 315f, 329f, 315f, 331f, 315f, 327f, 315f), routes[2].points, 0f)
    }

    // Label places as seen on the CS3 plus screen (18.11.2026): W1, W3, W4, S1 below and horizontal, W2 and W17
    // left and vertical, K1 above and horizontal; turnouts at the straight track.
    @Test
    fun labelsSitWhereTheCs3ShowsThem() {
        fun place(name: String): String {
            val a = plan().articles.first { it.internname == name }
            val (dx, dy, angle) = CsLayout.labelPlacement(a.typ, a.rotation)
            val side = when {
                dy > 5f && kotlin.math.abs(dx) < 5f -> "unten"
                dy < -5f && kotlin.math.abs(dx) < 5f -> "oben"
                dx < -5f && kotlin.math.abs(dy) < 5f -> "links"
                dx > 5f && kotlin.math.abs(dy) < 5f -> "rechts"
                else -> "?($dx,$dy)"
            }
            val dir = if (angle == 0f || angle == 180f) "waagerecht" else if (angle == 90f || angle == 270f) "senkrecht" else "?$angle"
            return "$side $dir"
        }
        assertEquals("unten waagerecht", place("W#201"))
        assertEquals("links senkrecht", place("W#202"))
        assertEquals("unten waagerecht", place("W#203"))
        assertEquals("unten waagerecht", place("W#204"))
        assertEquals("oben waagerecht", place("K1"))
        assertEquals("unten waagerecht", place("S#201"))
        assertEquals("links senkrecht", place("W#2017"))
        // second plan "Thomas Welt" (18.11.2026): lichtsignal_HP01 at 0 degrees, label below and horizontal as S 1
        val hp01 = CsLayout.labelPlacement("lichtsignal_HP01", 0f)
        assertArrayEquals(CsLayout.labelPlacement("urc_lichtsignal_HP012_SH01", 0f), hp01, 0.01f)
        val w1 = CsLayout.labelPlacement("rechtsweiche", 270f)
        val w4 = CsLayout.labelPlacement("linksweiche", 90f)
        assertEquals(w4[1], w1[1], 0.01f)
        assertTrue(plan().articles.all { CsLayout.labelPlacement(it.typ, it.rotation)[2].let { a -> a <= 90f || a > 270f } })
    }

    // G2.1: turnout toggles, signal opens its choice and switches on two addresses, uncoupler pulses its green
    // output while pressed, s88 does nothing.
    @Test
    fun layoutArticlesSwitchOverTheBus() {
        val plan = plan()
        val m = DemoModel()
        m.conn = Conn.OK
        val sent = ArrayList<Pair<Int, Boolean>>()
        val pulses = ArrayList<Triple<Int, Boolean, Boolean>>()
        m.sendAccessory = { id, green -> sent += id to green }
        m.pulseAccessory = { id, green, on -> pulses += Triple(id, green, on) }
        fun art(name: String) = plan.articles.first { it.internname == name }

        m.layoutTap(art("W#201"))
        m.accessoryStates = mapOf(0x3000 to true)
        m.layoutTap(art("W#201"))
        assertEquals(listOf(0x3000 to true, 0x3000 to false), sent)

        val s1 = art("S#201")
        m.layoutTap(s1)
        assertEquals(Dlg.LayoutSignal(s1), m.dialog)
        m.layoutSetSignal(s1, 3)
        assertEquals(0x3800 + 1 to true, sent.last())

        val w17 = art("W#2017")
        assertTrue(w17.green)
        assertTrue(m.layoutTaster(w17))
        m.layoutPress(w17, true)
        m.layoutPress(w17, false)
        assertEquals(listOf(Triple(0x3008, true, true), Triple(0x3008, true, false)), pulses)

        val before = sent.size
        m.layoutTap(art("K1"))
        assertEquals(before, sent.size)

        // during a recording: red/green keys instead of toggling, every press is sent
        m.dialog = null
        m.recRoute = 0
        m.memLeds = listOf(List(Mbc89Memory.BUTTON_IN + 1) { if (it == Mbc89Memory.BUTTON_IN) LedState.ON else LedState.OFF })
        val w1 = art("W#201")
        m.layoutTap(w1)
        assertEquals(Dlg.LayoutKeys(w1), m.dialog)
        m.layoutKey(w1, true)
        m.layoutKey(w1, true)
        assertEquals(listOf(0x3000 to true, 0x3000 to true), sent.takeLast(2))
    }

    // G2.2 (CS3 plus 18.11.2026): arrows "_GX#201"/"_GX#202" (trackconstructions, typ gleisverweis, gleiszusatz =
    // name of the target plan) lead between "Felix Welt" and "Thomas Welt".
    @Test
    fun arrowsJumpToTheirPlan() {
        val plans = CsLayout.parse(res("api_gbs_cs3plus_links.json"), res("api_mags_cs3plus_links.json"))
        assertEquals(listOf("Felix Welt", "Thomas Welt"), plans.map { it.name })
        val arrow = plans[0].articles.first { it.internname == "_GX#201" }
        assertEquals("Thomas Welt", arrow.link)
        assertEquals("Thomas Welt", arrow.name)
        assertEquals(CsLayout.LINK_TYP, arrow.typ)
        val (dx, dy, angle) = CsLayout.labelPlacement(arrow.typ, arrow.rotation)
        assertTrue("links: $dx $dy", dx < -5f && kotlin.math.abs(dy) < 1f)
        assertTrue("senkrecht: $angle", angle == 90f || angle == 270f)
        val m = DemoModel()
        m.cs3 = true
        m.centralCs3 = true
        m.cs3Web = true
        m.layoutPlans = plans
        m.layoutTap(arrow)
        assertEquals(1, m.gbPage)
        m.layoutTap(plans[1].articles.first { it.internname == "_GX#202" })
        assertEquals(0, m.gbPage)
    }

    // Export/import file "<plan> <date>.gbs" (user 18.11.2026): CS3 gbs and mags in one JSON object.
    @Test
    fun anExportFileHoldsTheWholeLayout() {
        val text = "{\"mbcneo\":1,\"gbs\":${res("api_gbs_cs3plus_links.json")},\"mags\":${res("api_mags_cs3plus_links.json")}}"
        val all = MiniJson.parse(text) as Map<*, *>
        val plans = CsLayout.parse(all["gbs"], all["mags"])
        assertEquals(listOf("Felix Welt", "Thomas Welt"), plans.map { it.name })
        assertEquals(8, plans[0].articles.size)
    }

    @Test
    fun namesAreDecoded() {
        assertEquals("W 17", CsLayout.decodeName("W#2017"))
        assertEquals("Felix Welt", CsLayout.decodeName("Felix#20Welt"))
    }

    @Test
    fun theJsonReaderReadsNestedValues() {
        val v = MiniJson.parse("""{"a":[1,-2.5e1,true,null,"x\"yä"],"b":{}}""") as Map<*, *>
        assertEquals(listOf(1.0, -25.0, true, null, "x\"yä"), v["a"])
        assertEquals(emptyMap<String, Any?>(), v["b"])
    }

    @Test
    fun s88EventsSetAndClearTheContact() {
        val s = S88States()
        val occupied = CanPacket.create(0, 0x23, 0x3b, 0x5d, byteArrayOf(0, 2, 0x03, 0xE9.toByte(), 0, 1, 0, 5))
        val free = CanPacket.create(0, 0x23, 0x3b, 0x5d, byteArrayOf(0, 2, 0x03, 0xE9.toByte(), 1, 0, 0, 5))
        s.follow(occupied)
        assertEquals(setOf(S88States.key(2, 1001)), s.snapshot())
        s.follow(free)
        assertTrue(s.snapshot().isEmpty())
    }

    @Test
    fun layoutStatesFollowBusAndS88() {
        val plan = plan()
        val m = DemoModel()
        val w1 = plan.articles.first { it.internname == "W#201" }
        val k1 = plan.articles.first { it.internname == "K1" }
        assertEquals(0, m.layoutState(w1))
        m.accessoryStates = mapOf(0x3000 to true)
        assertEquals(1, m.layoutState(w1))
        m.s88Occupied = setOf(S88States.key(2, 1001))
        assertEquals(1, m.layoutState(k1))
        // uncoupler W17 (address 9.5 = 9, green key at the CS3): pressed while its output is active on the bus
        val w17 = plan.articles.first { it.internname == "W#2017" }
        assertEquals(0, m.layoutState(w17))
        m.accessoryActive = setOf(0x3008)
        assertEquals(1, m.layoutState(w17))
    }
}
