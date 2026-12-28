package de.mbcneo.android

import de.mbcneo.android.core.AccessoryStates

// Accessory list of the CS (`mags`, magnetartikel.cs2, G0.2 13.11.2026): one block per "artikel" with " .id"
// (address), " .name", " .typ" (CS3 article type) and " .dectyp" (mm2 or dcc, protocol of this address).
// MM and DCC are separate address ranges (MM 1 and DCC 1 can both exist), so the list is keyed by the
// accessory Loc-ID. The CS3 allows several articles on one Loc-ID; the first one is shown.
// " .ungerade=1": a one-output article (uncoupler) is on the green output (CS3 plus 18.11.2026, W 17 on green;
// /app/api/mags gives the address as 9.5).
data class CsArticle(
    val address: Int,
    val name: String,
    val typ: ArtTyp,
    val dcc: Boolean,
    val csTyp: String,
    val green: Boolean = false,
)

object AccessoryList {
    const val THREE_WAY = "dreiwegweiche"
    const val SLIP_TWO_DRIVES = "dkw_2antriebe"

    // signal with three aspects on two addresses (CS3 plus 01.12. and 04.12.2026: formsignal_HP012 S 4 on 32/33,
    // lichtsignal_HP012 S 1 on 21/22, lichtvorsignal_VR012 S 8 on 32/33): 0 Hp0 = first red, 1 Hp1 = first red then
    // second green, 2 Hp2 = first green
    fun threeAspects(csTyp: String): Boolean = csTyp.endsWith("HP012") || csTyp == "lichtvorsignal_VR012"

    // signals with three aspects and one command per aspect (CS3 plus 04.12.2026, CAN logs of each type): Hp0/Vr0 =
    // first red, Hp1/Vr1 = first green, Hp2/Vr2 = second green
    private val SINGLE_COMMAND_THREE = setOf(
        "profi_formsignal_HP012", "profi_vorsignal_HP012", "urc_lichtsignal_HP012", "urc_lichtvorsignal_HP012",
    )

    fun singleCommandThreeAspects(csTyp: String?): Boolean = csTyp in SINGLE_COMMAND_THREE

    // form signal Hp0/Hp1/Sh1/Hp2 on three addresses (CS3 plus 01.12.2026, S 5 on 34-36, magstat 0-3): Hp0 = first red;
    // Hp1 = first red, second green; Sh1 = first red, third green; Hp2 = first red, third green, first green
    const val FORM_SIGNAL_FOUR = "formsignal_HP012_SH01"

    // light signal Hp0/Hp1/Sh1/Hp2 on two addresses (CS3 plus 04.12.2026, S 3 on 24/25): Hp0 = first red; Hp1 = first
    // red, second red, second green; Sh1 = first red, second red; Hp2 = first red, second red, first green
    const val LIGHT_SIGNAL_FOUR = "lichtsignal_HP012_SH01"

    // signal lamp Aus/Rot/Grün/Gelb on two addresses, one command per position (CS3 plus 10.12.2026, L 11 on 29/30,
    // magstat 0-3): Aus = first red, Rot = first green, Grün = second red, Gelb = second green
    const val PROFI_LAMP_FOUR = "profi_signallampe_4"

    // K84 double output on two addresses (CS3 plus 10.12.2026, X 4 on 21/22, magstat 0-3): 0 and 2 = second red, first
    // red (red square); 1 = second red, first green (arrow left); 3 = first red, second green (arrow right)
    const val DOUBLE_OUTPUT = "k84_doppelausgang"

    // number of consecutive addresses of a type
    fun addressCount(csTyp: String): Int = when {
        csTyp == FORM_SIGNAL_FOUR -> 3
        typ(csTyp) == ArtTyp.SIGM || threeAspects(csTyp) -> 2
        csTyp == THREE_WAY || csTyp == SLIP_TWO_DRIVES || csTyp == PROFI_LAMP_FOUR || csTyp == DOUBLE_OUTPUT -> 2
        else -> 1
    }

    // Loc-IDs of an article with all its addresses
    fun span(a: CsArticle): IntRange = AccessoryStates.locId(a.address, a.dcc).let { it until it + addressCount(a.csTyp) }

    // Two lists in one: an article of the second list only where the first one leaves all its addresses free.
    fun merge(first: Map<Int, CsArticle>, second: Map<Int, CsArticle>): Map<Int, CsArticle> {
        val taken = first.values.flatMapTo(HashSet()) { span(it) }
        return first + second.filterValues { a -> span(a).none { it in taken } }
    }

    fun parse(text: String): Map<Int, CsArticle> {
        val result = HashMap<Int, CsArticle>()
        var block: MutableMap<String, String>? = null

        fun close() {
            val b = block ?: return
            block = null
            val address = b["id"]?.trim()?.toIntOrNull() ?: return
            val csTyp = b["typ"].orEmpty()
            val dcc = b["dectyp"] == "dcc"
            val green = b["ungerade"]?.trim() == "1"
            result.putIfAbsent(AccessoryStates.locId(address, dcc), CsArticle(address, b["name"].orEmpty(), typ(csTyp), dcc, csTyp, green))
        }

        for (raw in text.lineSequence()) {
            val line = raw.trimEnd()
            when {
                line == "artikel" -> {
                    close()
                    block = HashMap()
                }
                line.startsWith(" .") && !line.startsWith(" ..") -> {
                    val i = line.indexOf('=')
                    if (i > 2) block?.put(line.substring(2, i), line.substring(i + 1))
                }
                line.isNotEmpty() && !line.startsWith(" ") -> close()
            }
        }
        close()
        return result
    }

    // The same list from /app/api/mags (part "mags" of a .gbs file): address 9.5 = green output of a one-output article,
    // names with special characters as #xx; track contacts have no protocol and are no articles.
    fun fromWeb(mags: Any?): Map<Int, CsArticle> {
        val result = HashMap<Int, CsArticle>()
        for (entry in mags as? List<*> ?: return result) {
            val a = entry as? Map<*, *> ?: continue
            val csTyp = a["typ"] as? String ?: continue
            val prot = a["prot"] as? String ?: continue
            val number = a["address"] as? Double ?: continue
            val address = number.toInt()
            if (address <= 0) continue
            val dcc = prot == "dcc"
            val name = CsLayout.decodeName(a["internname"] as? String ?: "")
            result.putIfAbsent(
                AccessoryStates.locId(address, dcc), CsArticle(address, name, typ(csTyp), dcc, csTyp, number % 1.0 != 0.0),
            )
        }
        return result
    }

    // Current positions (`magstat`): "artikel" blocks in the order of `mags`, only " .id" and " .stellung" (missing =
    // 0). Each article takes the next block with its address, so MM n and DCC n stay apart; blocks without an
    // article are skipped (CS3 plus 01.12.2026: light and sound of turntable W 6 only in magstat). Only articles with two
    // positions (Weiche, Signal Hp0/Hp1, Licht, Sonstiges) and multi-aspect signals are returned: Loc-ID -> green.
    // A multi-aspect signal has position 0-3 = Hp0, Hp1, Sh1, Hp2 on its first (0/1) or second address (2/3).
    fun positions(mags: String, magstat: String): Map<Int, Boolean> {
        val articles = blocks(mags)
        val states = blocks(magstat)
        // in insertion order: the service marks them in this order, the last one counts for a three-way turnout
        val result = LinkedHashMap<Int, Boolean>()
        var next = 0
        for (a in articles) {
            val address = a["id"]?.trim()?.toIntOrNull() ?: continue
            val k = (next until states.size).firstOrNull { states[it]["id"]?.trim()?.toIntOrNull() == address } ?: continue
            next = k + 1
            val st = states[k]
            val typ = typ(a["typ"].orEmpty())
            if (typ == ArtTyp.ENT) continue
            // Bit 7 is an additional flag: S 1 in Hp0 reported 128 (CS3 plus, observed 17.11.2026).
            val position = (st["stellung"]?.trim()?.toIntOrNull() ?: 0) and 0x7F
            val locId = AccessoryStates.locId(address, a["dectyp"] == "dcc")
            when {
                a["typ"] == LIGHT_SIGNAL_FOUR && position in 0..3 -> when (position) {
                    0 -> result.putIfAbsent(locId, false)
                    1 -> { result.putIfAbsent(locId, false); result.putIfAbsent(locId + 1, true) }
                    2 -> { result.putIfAbsent(locId, false); result.putIfAbsent(locId + 1, false) }
                    else -> { result.putIfAbsent(locId + 1, false); result.putIfAbsent(locId, true) }
                }
                a["typ"] == FORM_SIGNAL_FOUR && position in 0..3 -> when (position) {
                    0 -> result.putIfAbsent(locId, false)
                    1 -> { result.putIfAbsent(locId, false); result.putIfAbsent(locId + 1, true) }
                    2 -> { result.putIfAbsent(locId, false); result.putIfAbsent(locId + 2, true) }
                    else -> { result.putIfAbsent(locId + 2, true); result.putIfAbsent(locId, true) }
                }
                a["typ"] == DOUBLE_OUTPUT && position in 0..3 -> when (position) {
                    1 -> { result.putIfAbsent(locId + 1, false); result.putIfAbsent(locId, true) }
                    3 -> { result.putIfAbsent(locId, false); result.putIfAbsent(locId + 1, true) }
                    else -> { result.putIfAbsent(locId + 1, false); result.putIfAbsent(locId, false) }
                }
                (typ == ArtTyp.SIGM || a["typ"] == PROFI_LAMP_FOUR) && position in 0..3 -> result.putIfAbsent(locId + position / 2, position % 2 == 1)
                // double slip with two drives (CS3 plus 01.12.2026, W 5 on 28/29): 0 = both red, 1 = both green, 2 =
                // first green + second red, 3 = first red + second green; the last switched address decides
                singleCommandThreeAspects(a["typ"]) && position in 0..2 -> when (position) {
                    0 -> result.putIfAbsent(locId, false)
                    1 -> result.putIfAbsent(locId, true)
                    else -> result.putIfAbsent(locId + 1, true)
                }
                threeAspects(a["typ"].orEmpty()) && position in 0..2 -> when (position) {
                    0 -> result.putIfAbsent(locId, false)
                    1 -> { result.putIfAbsent(locId, false); result.putIfAbsent(locId + 1, true) }
                    else -> result.putIfAbsent(locId, true)
                }
                a["typ"] == SLIP_TWO_DRIVES && position in 0..3 -> when (position) {
                    0 -> { result.putIfAbsent(locId + 1, false); result.putIfAbsent(locId, false) }
                    1 -> { result.putIfAbsent(locId + 1, true); result.putIfAbsent(locId, true) }
                    2 -> { result.putIfAbsent(locId, true); result.putIfAbsent(locId + 1, false) }
                    else -> { result.putIfAbsent(locId, false); result.putIfAbsent(locId + 1, true) }
                }
                // three-way turnout (CS3 plus 23.11.2026): 0 links, 1 gerade, 2 rechts on both addresses, set in the
                // order the CS3 switches them (links/gerade second address first, rechts first address first)
                a["typ"] == THREE_WAY && position in 0..2 -> if (position == 2) {
                    result.putIfAbsent(locId, true)
                    result.putIfAbsent(locId + 1, false)
                } else {
                    result.putIfAbsent(locId + 1, true)
                    result.putIfAbsent(locId, position == 1)
                }
                position in 0..1 -> result.putIfAbsent(locId, position == 1)
            }
        }
        return result
    }

    private fun blocks(text: String): List<Map<String, String>> {
        val result = ArrayList<Map<String, String>>()
        var block: MutableMap<String, String>? = null
        for (raw in text.lineSequence()) {
            val line = raw.trimEnd()
            when {
                line == "artikel" -> block = HashMap<String, String>().also { result += it }
                line.startsWith(" .") && !line.startsWith(" ..") -> {
                    val i = line.indexOf('=')
                    if (i > 2) block?.put(line.substring(2, i), line.substring(i + 1))
                }
                line.isNotEmpty() && !line.startsWith(" ") -> block = null
            }
        }
        return result
    }

    // CS3 article types (G0.2/G0.13): linksweiche, rechtsweiche, lichtsignal_HP01, urc_lichtsignal_HP012_SH01,
    // entkupplungsgleis; the other signal and light names follow the same pattern.
    fun typ(csTyp: String): ArtTyp = when {
        csTyp == "linksweiche" -> ArtTyp.WL
        csTyp == "rechtsweiche" -> ArtTyp.WR
        csTyp.startsWith("entkupplungsgleis") -> ArtTyp.ENT
        csTyp.contains("HP012_SH01") -> ArtTyp.SIGM
        csTyp.contains("signal") -> ArtTyp.SIG
        csTyp.startsWith("licht") || csTyp.contains("lampe") -> ArtTyp.LICHT
        else -> ArtTyp.SONST
    }
}
