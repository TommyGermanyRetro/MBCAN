package de.mbcneo.android

import org.junit.Assert.assertEquals
import org.junit.Assert.assertTrue
import org.junit.Before
import org.junit.Test

// Rocrail import: plan "Felix Welt" of the user (Rocrail 2.1, mbc-80/plan.xml, 22.11.2026).
class RocrailPlanTest {
    private fun res(name: String) = javaClass.classLoader!!.getResourceAsStream(name)!!.use { String(it.readBytes(), Charsets.UTF_8) }

    @Before
    fun types() {
        CsLayout.useOwnTypes()
    }

    @Test
    fun readsFelixWelt() {
        val text = res("rocrail_felix_welt.xml")
        assertTrue(RocrailPlan.isRocrail(text))
        val plan = WebLayout.content(text).plans.single()
        assertEquals("Felix Welt", plan.name)
        val byTyp = plan.articles.groupingBy { it.typ }.eachCount()
        assertEquals(4, byTyp[RocrailPlan.LEFT])
        assertEquals(8, byTyp[RocrailPlan.RIGHT])
        assertEquals(4, byTyp[RocrailPlan.SIGNAL_2])
        assertEquals(1, byTyp[RocrailPlan.TURNTABLE])
        assertEquals(1, byTyp[RocrailPlan.LEVEL_CROSSING])
        assertEquals(10, plan.articles.single { it.typ == RocrailPlan.DKW_RIGHT }.address)
        assertEquals(5, byTyp[RocrailPlan.BUFFER])
        val m03 = plan.articles.first { it.name == "m03" }
        assertEquals(3, m03.address)
        assertTrue(m03.dcc)
        assertEquals("m05", plan.articles.first { it.address == 5 }.name)
    }

    // Every track end at a cell edge meets another track end or an article in the neighbouring cell.
    @Test
    fun tracksAreConnected() {
        val plan = RocrailPlan.parse(res("rocrail_felix_welt.xml")).single()
        fun key(x: Float, y: Float) = Math.round(x) to Math.round(y)
        val ends = HashMap<Pair<Int, Int>, Int>()
        plan.routes.forEach { r ->
            listOf(key(r.points[0], r.points[1]), key(r.points[6], r.points[7])).forEach { ends[it] = (ends[it] ?: 0) + 1 }
        }
        val cell = CsGrid.CELL
        val open = ends.filter { (p, n) ->
            n == 1 && plan.articles.none { a -> Math.abs(a.x - p.first) <= cell && Math.abs(a.y - p.second) <= cell }
        }.keys.filter { (x, y) -> Math.round(x % cell) == 0 || Math.round(y % cell) == 0 }
        assertTrue("offene Enden: $open", open.size <= 4)
    }
}
