package de.mbcneo.android

// Loco list of the CS (`loks`, lokomotive.cs2 format): one block per "lokomotive" with fields " .name",
// " .uid", " .adresse", " .typ", " .tachomax", " .icon" and function entries " .funktionen" /
// " .funktionen_2" with "..nr" and "..typ" (symbol number, bit 0x8000 = momentary, as in the CS3 web app).
// The MS2 (`lokinfo`) writes "lok", " .fkt" / " .fkt2" and "..typ2" from F16 on; a function without
// "..nr" follows the one before (GBert/railroad read-cs2-config.c, read_loco_data / print_loco).
object LocoList {

    fun parse(text: String): List<Lok> {
        val result = ArrayList<Lok>()
        var block: MutableMap<String, String>? = null
        var funcs = ArrayList<LokFn>()
        var fnNr: Int? = null
        var fnTyp = 0
        var fnNext = 0

        fun closeFunction() {
            fnNr?.let { nr -> if (nr in 0..31) funcs.add(LokFn(nr, fnTyp and 0x7FFF, fnTyp and 0x8000 != 0)) }
            fnNr = null
            fnTyp = 0
        }

        fun closeBlock() {
            closeFunction()
            val b = block ?: return
            block = null
            val name = b["name"] ?: return
            val uid = number(b["uid"]) ?: return
            val adr = number(b["adresse"]) ?: (uid and 0x3FF)
            val proto = when (b["typ"]) {
                "mfx" -> Proto.MFX
                "dcc" -> Proto.DCC
                else -> Proto.MM
            }
            result.add(
                Lok(
                    adr = adr,
                    name = name,
                    proto = proto,
                    tmax = number(b["tachomax"]) ?: 0,
                    funcs = funcs.sortedBy { it.nr }.distinctBy { it.nr },
                    key = result.size,
                    uid = uid,
                    icon = b["icon"] ?: "",
                ),
            )
            funcs = ArrayList()
            fnNext = 0
        }

        for (raw in text.lineSequence()) {
            val line = raw.trimEnd()
            when {
                line == "lokomotive" || line == "lok" -> {
                    closeBlock()
                    block = HashMap()
                }
                block == null -> Unit
                line in FUNCTION_LINES -> {
                    closeFunction()
                    fnNr = fnNext++
                }
                line.startsWith(" ..") -> {
                    val (key, value) = split(line.substring(3)) ?: continue
                    when (key) {
                        "nr" -> fnNr = number(value)?.also { fnNext = it + 1 }
                        "typ", "typ2" -> fnTyp = number(value) ?: 0
                    }
                }
                line.startsWith(" .") -> {
                    closeFunction()
                    val (key, value) = split(line.substring(2)) ?: continue
                    block!![key] = value
                }
                line.isNotEmpty() && !line.startsWith(" ") -> closeBlock()
            }
        }
        closeBlock()
        return result
    }

    private val FUNCTION_LINES = setOf(" .funktionen", " .funktionen_2", " .fkt", " .fkt2")

    private fun split(s: String): Pair<String, String>? {
        val i = s.indexOf('=')
        return if (i <= 0) null else s.substring(0, i) to s.substring(i + 1)
    }

    internal fun number(s: String?): Int? {
        val v = s?.trim() ?: return null
        return if (v.startsWith("0x") || v.startsWith("0X")) v.substring(2).toLongOrNull(16)?.toInt() else v.toIntOrNull()
    }
}

// Loco list of a master MS2 without CS (concept 5.2.2, G0.10): `lokliste` names every loco with " .name"
// and " .uid"; the details come from `lokinfo` per name. A loco whose `lokinfo` is missing keeps name and
// UID, the protocol follows from the UID range (cs2CAN 2.0, chapter 1.4).
object Ms2LocoList {
    data class Entry(val name: String, val uid: Int)

    fun entries(lokliste: String): List<Entry> {
        val result = ArrayList<Entry>()
        var name: String? = null
        var uid: Int? = null
        for (raw in lokliste.lineSequence()) {
            val line = raw.trim()
            when {
                line.startsWith(".name=") -> name = line.substring(6)
                line.startsWith(".uid=") -> uid = LocoList.number(line.substring(5))
                else -> continue
            }
            val n = name
            val u = uid
            if (n != null && u != null) {
                result += Entry(n, u)
                name = null
                uid = null
            }
        }
        return result
    }

    fun combine(entries: List<Entry>, infos: Map<String, String>): String = buildString {
        append("[lokomotive]\n")
        for (e in entries) {
            val info = infos[e.name]
            if (info != null && LocoList.parse(info).isNotEmpty()) {
                append(info.trimEnd()).append('\n')
            } else {
                append("lokomotive\n .name=").append(e.name).append('\n')
                append(" .uid=0x").append(Integer.toHexString(e.uid)).append('\n')
                append(" .typ=").append(protocol(e.uid)).append('\n')
            }
        }
    }

    private fun protocol(uid: Int) = when (uid) {
        in 0x4000..0x7FFF -> "mfx"
        in 0xC000..0xFFFF -> "dcc"
        else -> "mm2_prg"
    }
}
