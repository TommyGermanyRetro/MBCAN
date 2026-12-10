package de.mbcneo.android

import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertTrue
import org.junit.Test

class LocoListTest {

    private val loks = LocoList.parse(
        javaClass.classLoader!!.getResource("loks_cs3plus.txt")!!.readText(),
    )

    @Test
    fun readsAllLocosOfTheCs3plusList() {
        assertEquals(25, loks.size)
        assertEquals((0 until 25).toList(), loks.map { it.key })
    }

    @Test
    fun readsNameAddressProtocolAndTacho() {
        val l = loks.first()
        assertEquals("01 1057", l.name)
        assertEquals(0x400a, l.uid)
        assertEquals(0xa, l.adr)
        assertEquals(Proto.MFX, l.proto)
        assertEquals(120, l.tmax)
        assertEquals("DB BR 01 1057", l.icon)
        val dcc = loks.first { it.name == "80 030" }
        assertEquals(Proto.DCC, dcc.proto)
        assertEquals(0x50, dcc.adr)
    }

    @Test
    fun readsAllThirtyTwoFunctionsWithSymbolNumbers() {
        val f = loks.first().funcs
        assertEquals((0..31).toList(), f.map { it.nr })
        assertEquals(listOf(1, 7, 90, 8, 18, 23, 20, 140, 173, 133, 26, 220, 36, 12, 111, 106), f.take(16).map { it.typ })
        assertTrue(f.drop(16).all { it.typ == 0 })
        assertFalse(f.any { it.moment })
    }

    @Test
    fun desksShowOnlyFunctionsWithASymbolLikeTheCs3() {
        val l = loks.first()
        assertEquals((0..15).toList(), l.shownFuncs.map { it.nr })
        val mm = Lok(60, "MM", Proto.MM, funcs = (0..7).map { LokFn(it, 50 + it) })
        assertEquals((0..4).toList(), mm.shownFuncs.map { it.nr })
    }

    @Test
    fun mapsSymbolNumbersLikeTheCs3WebApp() {
        assertEquals("fct_001", cs3FunctionKey(1, 0))
        assertEquals("fct_220", cs3FunctionKey(220, 11))
        assertEquals("fct_055", cs3FunctionKey(51, 5))
        assertEquals("fct_001", cs3FunctionKey(0x8001, 0))
        assertEquals(null, cs3FunctionKey(0, 16))
    }
}
