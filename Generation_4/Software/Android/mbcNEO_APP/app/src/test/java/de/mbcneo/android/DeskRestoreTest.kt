package de.mbcneo.android

import org.junit.Assert.assertEquals
import org.junit.Assert.assertNull
import org.junit.Test

// Last chosen locos of the Fahrpulte per kind of central (user 23.11.2026): back after connecting unless the loco is
// no longer in the loco list or, at a CS with mapping, no longer assigned.
class DeskRestoreTest {
    private val br01 = Lok(8, "BR 01", Proto.MM, uid = 8)
    private val e10 = Lok(31, "E 10", Proto.DCC, uid = 31)

    private fun cs3(mappingDirect: Boolean): DemoModel {
        val m = DemoModel()
        m.conn = Conn.OK
        m.cs3 = true
        m.centralCs3 = true
        m.mappingDirect = mappingDirect
        m.loks = listOf(br01, e10)
        m.loksOf = "CS3"
        return m
    }

    @Test
    fun keptLocosComeBackAndMissingOnesStayEmpty() {
        val m = cs3(mappingDirect = true)
        m.deskLoks = mapOf("CS3" to mapOf(0 to "BR 01", 1 to "V 200"), "MS2" to mapOf(1 to "E 10"))
        m.startDeskRestore()
        m.restoreDesks()
        assertEquals(br01.key, m.slots[0].lok)
        assertNull(m.slots[1].lok)
        assertEquals(emptyMap<Int, String>(), m.deskPending)
    }

    @Test
    fun withMappingOnlyAnAssignedLocoComesBack() {
        val m = cs3(mappingDirect = false)
        m.deskLoks = mapOf("CS3" to mapOf(0 to "E 10"))
        m.startDeskRestore()
        m.restoreDesks()
        assertNull(m.slots[0].lok)
        // the CS assigns E 10 to slot 5 later in this connection
        m.slotLocIds = List(81) { if (it == 5) 31 else it }
        m.slotAssigned = List(81) { it == 5 }
        m.restoreDesks()
        assertEquals(e10.key, m.slots[0].lok)
    }

    @Test
    fun nothingBeforeTheListOfThisCentralIsLoaded() {
        val m = cs3(mappingDirect = true)
        m.loksOf = null
        m.deskLoks = mapOf("CS3" to mapOf(0 to "BR 01"))
        m.startDeskRestore()
        m.restoreDesks()
        assertNull(m.slots[0].lok)
    }

    @Test
    fun theUsersChoiceIsKeptPerKind() {
        val m = cs3(mappingDirect = true)
        var saved: Map<String, Map<Int, String>> = emptyMap()
        m.saveDeskLoks = { saved = it }
        m.choose(1, e10.key)
        assertEquals(mapOf("CS3" to mapOf(1 to "E 10")), saved)
        m.choose(1, null)
        assertEquals(mapOf("CS3" to emptyMap<Int, String>()), saved)
        // an automatic drop (no longer mapped) does not forget the choice
        m.choose(0, br01.key)
        m.mappingDirect = false
        m.dropInactive()
        assertNull(m.slots[0].lok)
        assertEquals("BR 01", saved["CS3"]!![0])
    }
}
