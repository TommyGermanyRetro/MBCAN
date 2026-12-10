package de.mbcneo.android

import de.mbcneo.android.core.AccessoryStates
import org.junit.Assert.assertEquals
import org.junit.Assert.assertTrue
import org.junit.Test

// Three-way turnout W 2 on MM 21/22 (CS3 plus 23.11.2026, CAN log and magstat): links = 21 red + 22 green (position 0),
// gerade = both green (1), rechts = 21 green + 22 red (2); the CS3 sends links and gerade 22 first, rechts 21 first.
class ThreeWayTest {
    private val mags = "[magnetartikel]\nartikel\n .id=21\n .name=W 2\n .typ=dreiwegweiche\n .dectyp=mm2\n"

    @Test
    fun magstatPositionsSetBothAddresses() {
        val a = AccessoryStates.locId(21, false)
        for ((position, expected) in listOf(0 to (false to true), 1 to (true to true), 2 to (true to false))) {
            val magstat = "[magnetartikel]\nartikel\n .id=21\n" + (if (position > 0) " .stellung=$position\n" else "")
            val states = AccessoryList.positions(mags, magstat)
            assertEquals(expected.first, states[a])
            assertEquals(expected.second, states[a + 1])
        }
    }

    // as the CS3 the last command counts (01.12.2026: 21 red + 22 red, then 21 green -> CS3 "gerade", app showed
    // "rechts"); the order of magstat positions makes the deciding address the last one
    @Test
    fun lastCommandCounts() {
        val m = DemoModel()
        val a = AccessoryStates.locId(21, false)
        m.accessoryStates = mapOf(a to true, a + 1 to false)
        m.accessoryOrder = mapOf(a + 1 to 1L, a to 2L)
        assertEquals(1, m.threeWayPosition(a))
        m.accessoryOrder = mapOf(a to 1L, a + 1 to 2L)
        assertEquals(2, m.threeWayPosition(a))
        m.accessoryStates = mapOf(a to false, a + 1 to false)
        m.accessoryOrder = mapOf(a + 1 to 1L, a to 2L)
        assertEquals(0, m.threeWayPosition(a))
        for (position in 0..2) {
            val magstat = "[magnetartikel]\nartikel\n .id=21\n" + (if (position > 0) " .stellung=$position\n" else "")
            val states = AccessoryList.positions(mags, magstat)
            m.accessoryStates = states
            m.accessoryOrder = states.keys.mapIndexed { i, id -> id to i.toLong() }.toMap()
            assertEquals(position, m.threeWayPosition(a))
        }
    }

    @Test
    fun positionFromBothAddressesAndCommandOrder() {
        val m = DemoModel()
        m.conn = Conn.OK
        val a = AccessoryStates.locId(21, false)
        m.accessoryStates = mapOf(a to false, a + 1 to true)
        assertEquals(0, m.threeWayPosition(a))
        m.accessoryStates = mapOf(a to true, a + 1 to true)
        assertEquals(1, m.threeWayPosition(a))
        m.accessoryStates = mapOf(a to true, a + 1 to false)
        assertEquals(2, m.threeWayPosition(a))
        val sent = ArrayList<List<Pair<Int, Boolean>>>()
        m.sendAccessorySequence = { sent += it }
        val w2 = LayoutArticle("W#202", "W 2", 0f, 0f, 0f, "dreiwegweiche", "", 3, 21, false, 0, 0)
        m.layoutSetThreeWay(w2, 0)
        m.layoutSetThreeWay(w2, 1)
        m.layoutSetThreeWay(w2, 2)
        assertEquals(
            listOf(
                listOf(a + 1 to true, a to false),
                listOf(a + 1 to true, a to true),
                listOf(a to true, a + 1 to false),
            ),
            sent,
        )
    }
    // Double slip with two drives W 5 on MM 28/29 (CS3 plus 01.12.2026): positions 0-3 from magstat (last address
    // decides) and the command order of the CS3
    @Test
    fun slipWithTwoDrives() {
        val slipMags = "[magnetartikel]\nartikel\n .id=28\n .name=W 5\n .typ=dkw_2antriebe\n .dectyp=mm2\n"
        val m = DemoModel()
        m.conn = Conn.OK
        val a = AccessoryStates.locId(28, false)
        val w5 = LayoutArticle("W#205", "W 5", 0f, 0f, 0f, "dkw_2antriebe", "", 4, 28, false, 0, 0)
        for (position in 0..3) {
            val magstat = "[magnetartikel]\nartikel\n .id=28\n" + (if (position > 0) " .stellung=$position\n" else "")
            val states = AccessoryList.positions(slipMags, magstat)
            m.accessoryStates = states
            m.accessoryOrder = states.keys.mapIndexed { i, id -> id to i.toLong() }.toMap()
            assertEquals(position, m.layoutState(w5))
        }
        val sent = ArrayList<List<Pair<Int, Boolean>>>()
        m.sendAccessorySequence = { sent += it }
        for (position in 0..3) m.layoutSetSlip(w5, position)
        assertEquals(
            listOf(
                listOf(a + 1 to false, a to false),
                listOf(a + 1 to true, a to true),
                listOf(a to true, a + 1 to false),
                listOf(a to false, a + 1 to true),
            ),
            sent,
        )
    }
    // magstat with blocks that have no article in mags (light and sound of turntable W 6, CS3 plus 01.12.2026): the
    // positions are matched by address, W 5 (stellung 3) and S 1 (stellung 1) arrive
    @Test
    fun magstatWithExtraBlocks() {
        fun res(n: String) = javaClass.classLoader!!.getResourceAsStream(n)!!.use { String(it.readBytes(), Charsets.UTF_8) }
        val states = AccessoryList.positions(res("mags_cs3plus_20261201.txt"), res("magstat_cs3plus_20261201.txt"))
        val w5 = AccessoryStates.locId(28, false)
        assertEquals(false, states[w5])
        assertEquals(true, states[w5 + 1])
        assertEquals(true, states[AccessoryStates.locId(20, false)])
    }
    // Signal with three aspects S 4 (formsignal_HP012, MM 32/33, CS3 plus 01.12.2026): Hp0 = 32 red, Hp1 = 32 red then
    // 33 green, Hp2 = 32 green; magstat 0-2 and the position from the last command
    @Test
    fun signalWithThreeAspects() {
        val sMags = "[magnetartikel]\nartikel\n .id=32\n .name=S 4\n .typ=formsignal_HP012\n .dectyp=mm2\n"
        val m = DemoModel()
        m.conn = Conn.OK
        val a = AccessoryStates.locId(32, false)
        val s4 = LayoutArticle("S#204", "S 4", 0f, 0f, 0f, "formsignal_HP012", "022", 3, 32, false, 0, 0)
        for (position in 0..2) {
            val magstat = "[magnetartikel]\nartikel\n .id=32\n" + (if (position > 0) " .stellung=$position\n" else "")
            val states = AccessoryList.positions(sMags, magstat)
            m.accessoryStates = states
            m.accessoryOrder = states.keys.mapIndexed { i, id -> id to i.toLong() }.toMap()
            assertEquals(position, m.layoutState(s4))
        }
        val sent = ArrayList<List<Pair<Int, Boolean>>>()
        m.sendAccessorySequence = { sent += it }
        for (position in 0..2) m.layoutSetSignal3(s4, position)
        assertEquals(listOf(listOf(a to false), listOf(a to false, a + 1 to true), listOf(a to true)), sent)
    }
    // All signal types with three aspects, CAN logs of the CS3 plus 04.12.2026: one command per aspect (Hp0/Vr0 = first
    // red, Hp1/Vr1 = first green, Hp2/Vr2 = second green) or Hp1 as first red then second green and Hp2 = first green;
    // in the Gleisraster (raster type) the CS3 type comes from the article list
    @Test
    fun signalTypesWithThreeAspects() {
        val single = listOf("profi_formsignal_HP012", "profi_vorsignal_HP012", "urc_lichtsignal_HP012", "urc_lichtvorsignal_HP012")
        val pair = listOf("formsignal_HP012", "lichtsignal_HP012", "lichtvorsignal_VR012")
        for ((i, typ) in (single + pair).withIndex()) {
            val address = 21 + 2 * i
            val pMags = "[magnetartikel]\nartikel\n .id=$address\n .name=S\n .typ=$typ\n .dectyp=mm2\n"
            val m = DemoModel()
            m.conn = Conn.OK
            val a = AccessoryStates.locId(address, false)
            val plan = LayoutArticle("S#20", "S", 0f, 0f, 0f, typ, "022", 3, address, false, 0, 0)
            val raster = LayoutArticle("S#20", "S", 0f, 0f, 0f, RocrailPlan.CS3_SIGNAL_3, "", 3, address, false, 0, 0)
            m.articles = mapOf(a to CsArticle(address, "S", ArtTyp.SIG, false, typ))
            for (position in 0..2) {
                val magstat = "[magnetartikel]\nartikel\n .id=$address\n" + (if (position > 0) " .stellung=$position\n" else "")
                val states = AccessoryList.positions(pMags, magstat)
                m.accessoryStates = states
                m.accessoryOrder = states.keys.mapIndexed { i, id -> id to i.toLong() }.toMap()
                assertEquals(typ, position, m.layoutState(plan))
                assertEquals(typ, position, m.layoutState(raster))
            }
            val sent = ArrayList<List<Pair<Int, Boolean>>>()
            m.sendAccessorySequence = { sent += it }
            for (position in 0..2) m.layoutSetSignal3(plan, position)
            for (position in 0..2) m.layoutSetSignal3(raster, position)
            val expected = if (typ in single) listOf(listOf(a to false), listOf(a to true), listOf(a + 1 to true))
            else listOf(listOf(a to false), listOf(a to false, a + 1 to true), listOf(a to true))
            assertEquals(typ, expected + expected, sent)
        }
    }
    // Light signal S 3 (lichtsignal_HP012_SH01, MM 24/25, CS3 plus 04.12.2026): Hp0 = 24 red; Hp1 = 24 red, 25 red,
    // 25 green; Sh1 = 24 red, 25 red; Hp2 = 24 red, 25 red, 24 green; magstat 0-3 and the Gleisraster (raster type)
    @Test
    fun lightSignalWithFourAspects() {
        val lMags = "[magnetartikel]\nartikel\n .id=24\n .name=S 3\n .typ=lichtsignal_HP012_SH01\n .dectyp=mm2\n"
        val m = DemoModel()
        m.conn = Conn.OK
        val a = AccessoryStates.locId(24, false)
        val plan = LayoutArticle("S#203", "S 3", 0f, 0f, 0f, "lichtsignal_HP012_SH01", "018", 4, 24, false, 0, 0)
        val raster = LayoutArticle("S#203", "S 3", 0f, 0f, 0f, RocrailPlan.CS3_SIGNAL_4, "018", 4, 24, false, 0, 0)
        m.articles = mapOf(a to CsArticle(24, "S 3", ArtTyp.SIGM, false, "lichtsignal_HP012_SH01"))
        for (position in 0..3) {
            val magstat = "[magnetartikel]\nartikel\n .id=24\n" + (if (position > 0) " .stellung=$position\n" else "")
            val states = AccessoryList.positions(lMags, magstat)
            m.accessoryStates = states
            m.accessoryOrder = states.keys.mapIndexed { i, id -> id to i.toLong() }.toMap()
            assertEquals(position, m.layoutState(plan))
            assertEquals(position, m.layoutState(raster))
        }
        val sent = ArrayList<List<Pair<Int, Boolean>>>()
        m.sendAccessorySequence = { sent += it }
        for (aspect in 0..3) m.layoutSetSignal(plan, aspect)
        for (aspect in 0..3) m.layoutSetSignal(raster, aspect)
        val expected = listOf(
            listOf(a to false),
            listOf(a to false, a + 1 to false, a + 1 to true),
            listOf(a to false, a + 1 to false),
            listOf(a to false, a + 1 to false, a to true),
        )
        assertEquals(expected + expected, sent)
    }
    // Signal lamp L 11 (profi_signallampe_4, MM 29/30, CS3 plus 10.12.2026): Aus/Rot/Grün/Gelb, one command each
    @Test
    fun profiSignalLampWithFourPositions() {
        val lMags = "[magnetartikel]\nartikel\n .id=29\n .name=L 11\n .typ=profi_signallampe_4\n .dectyp=mm2\n"
        val m = DemoModel()
        m.conn = Conn.OK
        val a = AccessoryStates.locId(29, false)
        val plan = LayoutArticle("L#2011", "L 11", 0f, 0f, 0f, "profi_signallampe_4", "057", 4, 29, false, 0, 0)
        assertTrue(m.layoutSignal(plan))
        for (position in 0..3) {
            val magstat = "[magnetartikel]\nartikel\n .id=29\n" + (if (position > 0) " .stellung=$position\n" else "")
            val states = AccessoryList.positions(lMags, magstat)
            m.accessoryStates = states
            m.accessoryOrder = states.keys.mapIndexed { i, id -> id to i.toLong() }.toMap()
            assertEquals(position, m.layoutState(plan))
        }
        val sent = ArrayList<Pair<Int, Boolean>>()
        m.sendAccessory = { id, green -> sent += id to green }
        for (aspect in 0..3) m.layoutSetSignal(plan, aspect)
        assertEquals(listOf(a to false, a to true, a + 1 to false, a + 1 to true), sent)
    }

    // K84 double output X 4 (k84_doppelausgang, MM 21/22, CS3 plus 10.12.2026): magstat 0-3 and the command sequences
    @Test
    fun k84DoubleOutputWithFourPositions() {
        val lMags = "[magnetartikel]\nartikel\n .id=21\n .name=X 4\n .typ=k84_doppelausgang\n .dectyp=mm2\n"
        val m = DemoModel()
        m.conn = Conn.OK
        val a = AccessoryStates.locId(21, false)
        val plan = LayoutArticle("X#204", "X 4", 0f, 0f, 0f, "k84_doppelausgang", "009", 4, 21, false, 0, 0)
        assertTrue(m.layoutDoubleOutput(plan))
        for ((position, shown) in listOf(0 to 0, 1 to 1, 2 to 0, 3 to 3)) {
            val magstat = "[magnetartikel]\nartikel\n .id=21\n" + (if (position > 0) " .stellung=$position\n" else "")
            val states = AccessoryList.positions(lMags, magstat)
            m.accessoryStates = states
            m.accessoryOrder = states.keys.mapIndexed { i, id -> id to i.toLong() }.toMap()
            assertEquals(shown, m.layoutState(plan))
        }
        val sent = ArrayList<List<Pair<Int, Boolean>>>()
        m.sendAccessorySequence = { sent += it }
        for (position in 0..3) m.layoutSetDoubleOutput(plan, position)
        assertEquals(
            listOf(
                listOf(a + 1 to false, a to false),
                listOf(a + 1 to false, a to true),
                listOf(a + 1 to false, a to false),
                listOf(a to false, a + 1 to true),
            ),
            sent,
        )
    }

    // Form signal S 5 (formsignal_HP012_SH01, MM 34-36, CS3 plus 01.12.2026): magstat 0-3 and the command sequences
    @Test
    fun formSignalOnThreeAddresses() {
        val fMags = "[magnetartikel]\nartikel\n .id=34\n .name=S 5\n .typ=formsignal_HP012_SH01\n .dectyp=mm2\n"
        val m = DemoModel()
        m.conn = Conn.OK
        val a = AccessoryStates.locId(34, false)
        val s5 = LayoutArticle("S#205", "S 5", 0f, 0f, 0f, "formsignal_HP012_SH01", "023", 4, 34, false, 0, 0)
        for (position in 0..3) {
            val magstat = "[magnetartikel]\nartikel\n .id=34\n" + (if (position > 0) " .stellung=$position\n" else "")
            val states = AccessoryList.positions(fMags, magstat)
            m.accessoryStates = states
            m.accessoryOrder = states.keys.mapIndexed { i, id -> id to i.toLong() }.toMap()
            assertEquals(position, m.layoutState(s5))
        }
        val sent = ArrayList<List<Pair<Int, Boolean>>>()
        m.sendAccessorySequence = { sent += it }
        for (aspect in 0..3) m.layoutSetSignal(s5, aspect)
        assertEquals(
            listOf(
                listOf(a to false),
                listOf(a to false, a + 1 to true),
                listOf(a to false, a + 2 to true),
                listOf(a to false, a + 2 to true, a to true),
            ),
            sent,
        )
    }
}
