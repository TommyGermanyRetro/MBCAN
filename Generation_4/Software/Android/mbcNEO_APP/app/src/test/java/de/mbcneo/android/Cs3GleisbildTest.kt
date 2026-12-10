package de.mbcneo.android

import de.mbcneo.android.core.MiniJson
import org.junit.Assert.assertEquals
import org.junit.Assert.assertTrue
import org.junit.Test

// Gleisbild of the CS3 with track constructions (CS3 plus 23.11.2026, "Felix Welt Gleisbild": 13 turnouts, 6
// gleisende, 5 gleisverlauf, 26 routes). User: "Das importieren von Gleisbildern aus der CS3 ist unvollständig".
class Cs3GleisbildTest {
    private fun res(name: String) = javaClass.classLoader!!.getResourceAsStream(name)!!.use { String(it.readBytes(), Charsets.UTF_8) }

    @Test
    fun trackConstructionsAndTheirRoutesAreImported() {
        CsLayout.useOwnTypes()
        val plans = CsLayout.parse(MiniJson.parse(res("api_gbs_cs3plus_gleisbild.json")), MiniJson.parse(res("api_mags_cs3plus_gleisbild.json")))
        val plan = plans.single()
        assertEquals("Felix Welt Gleisbild", plan.name)
        assertEquals(24, plan.articles.size)
        assertEquals(6, plan.articles.count { it.typ == "gleisende" })
        assertEquals(5, plan.articles.count { it.typ == "gleisverlauf" })
        assertTrue(plan.articles.filter { it.typ.startsWith("gleis") }.all { it.name.isEmpty() && it.address == 0 })
        assertEquals(26, plan.routes.size)
    }
}
