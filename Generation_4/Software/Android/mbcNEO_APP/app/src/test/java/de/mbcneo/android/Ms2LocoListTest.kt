package de.mbcneo.android

import de.mbcneo.android.core.CsConfigReader
import org.junit.Assert.assertEquals
import org.junit.Assert.assertTrue
import org.junit.Test

class Ms2LocoListTest {

    // Real `lokliste` stream of the master MS2 (G0.10, 13.11.2026), raw bytes as received.
    private fun lokliste(): String {
        val raw = javaClass.classLoader!!.getResourceAsStream("lokliste_ms2.bin")!!.use { it.readBytes() }
        return CsConfigReader.decode(raw).first!!
    }

    // lokinfo in the MS2 form of GBert/railroad print_loco (MS2FKT): "lok", " .fkt" without "..nr", "..typ2".
    private val lokinfo = """
        [lokomotive]
        lok
         .name=BR 89
         .uid=0x8
         .adresse=0x8
         .typ=mm2_prg
         .tachomax=80
         .fkt
         ..typ=1
         .fkt
         .fkt
         ..typ=8
        """.trimIndent()

    @Test
    fun theMs2PaddingIsRemoved() {
        val text = lokliste()
        assertTrue(text.lines().contains(" .name=BR 89"))
        assertTrue(text.lines().contains(" .uid=0x8"))
    }

    @Test
    fun readsNameAndUidFromTheRealLokliste() {
        assertEquals(listOf(Ms2LocoList.Entry("BR 89", 0x8)), Ms2LocoList.entries(lokliste()))
    }

    @Test
    fun aLocoWithoutLokinfoKeepsNameUidAndProtocol() {
        val list = LocoList.parse(Ms2LocoList.combine(Ms2LocoList.entries(lokliste()), emptyMap()))
        val lok = list.single()
        assertEquals("BR 89", lok.name)
        assertEquals(8, lok.adr)
        assertEquals(8, lok.uid)
        assertEquals(Proto.MM, lok.proto)
    }

    @Test
    fun readsTheMs2LokinfoFormat() {
        val entries = listOf(Ms2LocoList.Entry("BR 89", 0x8), Ms2LocoList.Entry("V 200", 0x4005))
        val list = LocoList.parse(Ms2LocoList.combine(entries, mapOf("BR 89" to lokinfo)))
        assertEquals(2, list.size)
        val br89 = list[0]
        assertEquals(80, br89.tmax)
        assertEquals(listOf(0 to 1, 1 to 0, 2 to 8), br89.funcs.map { it.nr to it.typ })
        assertEquals(Proto.MFX, list[1].proto)
        assertEquals("V 200", list[1].name)
    }

    @Test
    fun aFunctionWithoutNumberFollowsTheNumberedOneBefore() {
        val text = "lokomotive\n .name=A\n .uid=0x1\n .funktionen\n ..nr=5\n ..typ=3\n .funktionen\n ..typ=4\n"
        assertEquals(listOf(5 to 3, 6 to 4), LocoList.parse(text).single().funcs.map { it.nr to it.typ })
    }
}
