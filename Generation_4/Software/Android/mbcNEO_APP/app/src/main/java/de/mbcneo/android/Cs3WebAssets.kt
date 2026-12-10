package de.mbcneo.android

import android.content.Context
import java.io.File
import java.io.IOException
import java.math.BigDecimal
import java.math.MathContext
import java.net.HttpURLConnection
import java.net.URL
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.withContext

// Märklin symbols and the track layout type table loaded at runtime from the user's CS3 (TODO 7.R2, user
// 18.11.2026: nothing of Märklin in the app package; with a real CS3 its own symbols may be used). Nothing of it
// is shipped; the result is kept only on the device (CACHE_*).
// Chain (CS3 plus 19.11.2026): /app/ (index.html) -> script "/assets/app.<hash>.js" -> in it the module names
// "LoadingStateWrapper.<hash>.js" (SVG sprites magicons.svg, fcticons.svg as JS strings) and
// "EnhancedErrorBoundary.<hash>.js" (type table {std_rot_gruen:{icon:"000",stateNr:2,anPunkte:[{x,y,w:ne.top}]}},
// direction constants {top:2*Math.PI,...}, label table {std_rot_gruen:{x:35,y:-20,yO?,w?}}). Loaded again only
// when these names change (CS3 update).
object Cs3WebAssets {
    private const val CACHE_SYMBOLS = "cs3web_symbols.txt"
    private const val CACHE_TYPES = "cs3web_types.json"
    private const val CACHE_VERSION = "cs3web_version.txt"
    private const val FORMAT = "f5"
    private const val TIMEOUT_MS = 10_000

    // ---- start: cache of the last CS3, else no Märklin symbols and the own type table (7.R1/7.R3) ----

    fun load(context: Context) {
        val symbols = File(context.filesDir, CACHE_SYMBOLS)
        val types = File(context.filesDir, CACHE_TYPES)
        if (symbols.exists() && types.exists()) {
            try {
                Cs3Symbols.set(Cs3Symbols.parse(symbols.readLines().asSequence()))
                CsLayout.loadTypes(types.readText())
                return
            } catch (exception: RuntimeException) {
                symbols.delete()
                types.delete()
            }
        }
        File(context.filesDir, CACHE_VERSION).delete()
        Cs3Symbols.set(emptyMap())
        CsLayout.useOwnTypes()
    }

    // Fetches from the CS3 when its web app changed. Returns a message for the log, null when nothing changed.
    suspend fun refresh(context: Context, base: String): String? = withContext(Dispatchers.IO) {
        try {
            val index = get("$base/app/")
            val main = Regex("""src="(/assets/app\.[\w-]+\.js)"""").find(index)?.groupValues?.get(1)
                ?: return@withContext "CS3-Symbole: Startskript der WebApp nicht gefunden"
            val mainJs = get(base + main)
            val sprites = Regex("""LoadingStateWrapper\.[\w-]+\.js""").find(mainJs)?.value
            val tables = Regex("""EnhancedErrorBoundary\.[\w-]+\.js""").find(mainJs)?.value
            if (sprites == null || tables == null) return@withContext "CS3-Symbole: Module der WebApp nicht gefunden"
            // format suffix: a cache written before the Gleisraster values (22.11.2026) is loaded again
            val version = "$sprites $tables $FORMAT"
            val versionFile = File(context.filesDir, CACHE_VERSION)
            if (versionFile.exists() && versionFile.readText() == version) return@withContext null
            val lines = symbolLines(get("$base/assets/$sprites"))
            val types = typesJson(get("$base/assets/$tables"))
            val symbols = Cs3Symbols.parse(lines.asSequence())
            if (symbols.keys.none { it.startsWith("mag_") } || symbols.keys.none { it.startsWith("fct_") }) {
                return@withContext "CS3-Symbole: keine Symbole in der WebApp gefunden"
            }
            CsLayout.loadTypes(types)
            Cs3Symbols.set(symbols)
            File(context.filesDir, CACHE_SYMBOLS).writeText(lines.joinToString("\n", postfix = "\n"))
            File(context.filesDir, CACHE_TYPES).writeText(types)
            versionFile.writeText(version)
            "CS3-Symbole geladen: ${symbols.size} Symbole, ${CsLayout.types.size} Gleisbild-Typen ($version)"
        } catch (exception: IOException) {
            "CS3-Symbole nicht geladen: ${exception.message}"
        } catch (exception: RuntimeException) {
            "CS3-Symbole nicht lesbar: ${exception.message}"
        }
    }

    private fun get(url: String): String {
        val connection = URL(url).openConnection() as HttpURLConnection
        connection.connectTimeout = TIMEOUT_MS
        connection.readTimeout = TIMEOUT_MS
        try {
            if (connection.responseCode != HttpURLConnection.HTTP_OK) throw IOException("$url: HTTP ${connection.responseCode}")
            return connection.inputStream.use { String(it.readBytes(), Charsets.UTF_8) }
        } finally {
            connection.disconnect()
        }
    }

    // ---- SVG sprites -> symbol lines (format of Cs3Symbols) ----

    private val IDENT = doubleArrayOf(1.0, 0.0, 0.0, 1.0, 0.0, 0.0)

    fun symbolLines(js: String): List<String> {
        val lines = ArrayList<String>()
        val blocks = Regex("""='(<svg xmlns="http://www\.w3\.org/2000/svg" style="display: none;">.*?</svg>)'""", RegexOption.DOT_MATCHES_ALL)
            .findAll(js).map { it.groupValues[1].replace("\\n", "\n").replace("\\'", "'") }
        // one sprite holds all icon sets one after the other ("<!-- fcticons.svg -->", "<!-- magicons.svg -->" ...), so
        // the symbols are taken by their id: "mag_magicon_a_005_00" (active article symbols, in colour) and
        // "fct_fkticon_i_001" (function symbols, drawn in the tint colour) (CS3 plus 19.11.2026)
        val symbols = blocks.flatMap { block ->
            Regex("""<symbol id="([^"]+)" viewBox="([^"]+)">(.*?)</symbol>""", RegexOption.DOT_MATCHES_ALL).findAll(block)
                .map { Triple(it.groupValues[1], it.groupValues[2], it.groupValues[3]) }
        }.mapNotNull { (id, box, body) ->
            val mag = Regex("""(?:mag_)?magicon_a_(\d{3}_\d{2})""").matchEntire(id)?.let { "mag_" + it.groupValues[1] }
            val fct = Regex("""(?:fct_)?fkticon_i_(\d+)""").matchEntire(id)?.let { "fct_%03d".format(it.groupValues[1].toInt()) }
            (mag ?: fct)?.let { key -> Triple(key, box.trim().split(Regex("\\s+"))[2], body) }
        }.distinctBy { it.first }.sortedBy { it.first }.toList()
        for ((key, box, body) in symbols) {
            lines.add("#$key;$box")
            lines.addAll(shapes(body, key.startsWith("mag_")))
        }
        return lines
    }

    private fun shapes(body: String, mag: Boolean): List<String> {
        val res = ArrayList<String>()
        val fills = ArrayList<String?>().apply { add(null) }
        val transforms = ArrayList<DoubleArray>().apply { add(IDENT) }
        // colours as CSS classes in the symbol's own <style> block (CS WebApp 064 Wartesignal, 04.12.2026: .st4 orange)
        val classFills = Regex("""\.([\w-]+)\s*\{[^}]*?fill:\s*([^;}\s]+)""").findAll(body)
            .associate { it.groupValues[1] to it.groupValues[2] }
        val tag = Regex("""<(/?)(g|path|rect|circle|polygon|ellipse)\b([^>]*?)(/?)>""", RegexOption.DOT_MATCHES_ALL)
        for (m in tag.findAll(body)) {
            val closing = m.groupValues[1] == "/"
            val name = m.groupValues[2]
            val attrs = m.groupValues[3]
            fun attr(n: String) = Regex("""\b$n="([^"]+)"""", RegexOption.DOT_MATCHES_ALL).find(attrs)?.groupValues?.get(1)
            // the colour also as style="fill:#..." (CS WebApp 070 scissors crossing, 01.12.2026)
            fun fillOf() = attr("fill") ?: attr("style")?.let { Regex("""fill:\s*([^;]+)""").find(it)?.groupValues?.get(1)?.trim() }
                ?: attr("class")?.split(Regex("\\s+"))?.firstNotNullOfOrNull { classFills[it] }
            if (name == "g") {
                if (closing) {
                    if (fills.size > 1) fills.removeAt(fills.size - 1)
                    if (transforms.size > 1) transforms.removeAt(transforms.size - 1)
                } else if (m.groupValues[4] != "/") {
                    fills.add(fillOf() ?: fills.last())
                    transforms.add(mul(transforms.last(), parseTransform(attr("transform"))))
                }
                continue
            }
            if (closing) continue
            val fillAttr = fillOf() ?: fills.last()
            // "none" draws nothing (CS WebApp 114_00/200_00); no fill (063 body) and an unreadable fill ("#st4" in
            // 023_00) are black there
            if (mag && fillAttr == "none") continue
            val fill = if (mag) color(fillAttr ?: "#000000") else "0"
            val matrix = mul(transforms.last(), parseTransform(attr("transform")))
            val tail = if (matrix.contentEquals(IDENT)) "" else ";" + matrix.joinToString(",") { g5(it) }
            val line = when (name) {
                "path" -> attr("d")?.let { "0;$fill;" + it.replace(Regex("\\s+"), " ").trim() }
                "rect" -> "1;$fill;" + listOf("x", "y", "width", "height", "rx").joinToString(",") { attr(it) ?: "0" }
                "circle" -> "2;$fill;" + listOf("cx", "cy", "r").joinToString(",") { attr(it) ?: "0" }
                "polygon" -> attr("points")?.let { "3;$fill;" + numbers(it).joinToString(",") }
                "ellipse" -> "4;$fill;" + listOf("cx", "cy", "rx", "ry").joinToString(",") { attr(it) ?: "0" }
                else -> null
            }
            if (line != null) res.add(line + tail)
        }
        return res
    }

    private fun color(c: String?): String {
        if (c == null) return "0"
        var h = c.removePrefix("#")
        if (h.length == 3) h = h.map { "$it$it" }.joinToString("")
        return if (h.length == 6 && h.all { it.isDigit() || it.lowercaseChar() in 'a'..'f' }) "FF" + h.uppercase() else "FF000000"
    }

    private fun numbers(s: String) = Regex("""-?\d*\.?\d+(?:e-?\d+)?""").findAll(s).map { it.value }.toList()

    private fun g5(v: Double): String = BigDecimal(v).round(MathContext(5)).stripTrailingZeros().toPlainString()

    private fun mul(m: DoubleArray, n: DoubleArray): DoubleArray {
        val (a, b, c, d, e) = m
        val f = m[5]
        val (a2, b2, c2, d2, e2) = n
        val f2 = n[5]
        return doubleArrayOf(a * a2 + c * b2, b * a2 + d * b2, a * c2 + c * d2, b * c2 + d * d2, a * e2 + c * f2 + e, b * e2 + d * f2 + f)
    }

    private fun parseTransform(t: String?): DoubleArray {
        var m = IDENT
        if (t == null) return m
        for (f in Regex("""(matrix|translate|rotate|scale)\(([^)]*)\)""").findAll(t)) {
            val v = numbers(f.groupValues[2]).map { it.toDouble() }
            val n = when (f.groupValues[1]) {
                "matrix" -> v.toDoubleArray()
                "translate" -> doubleArrayOf(1.0, 0.0, 0.0, 1.0, v[0], v.getOrElse(1) { 0.0 })
                "scale" -> doubleArrayOf(v[0], 0.0, 0.0, v.getOrElse(1) { v[0] }, 0.0, 0.0)
                else -> {
                    val r = Math.toRadians(v[0])
                    var rot = doubleArrayOf(Math.cos(r), Math.sin(r), -Math.sin(r), Math.cos(r), 0.0, 0.0)
                    if (v.size == 3) {
                        rot = mul(mul(doubleArrayOf(1.0, 0.0, 0.0, 1.0, v[1], v[2]), rot), doubleArrayOf(1.0, 0.0, 0.0, 1.0, -v[1], -v[2]))
                    }
                    rot
                }
            }
            m = mul(m, n)
        }
        return m
    }

    // ---- JS tables -> type table JSON (format of CsLayout.loadTypes) ----

    fun typesJson(js: String): String {
        val constants = table(js, "top:")?.mapValues { (_, v) -> eval(v, emptyMap()) }
            ?: throw IllegalStateException("Richtungskonstanten nicht gefunden")
        val types = table(js, "std_rot_gruen:{icon:") ?: throw IllegalStateException("Typtabelle nicht gefunden")
        val labels = table(js, "std_rot_gruen:{x:") ?: emptyMap()
        val out = StringBuilder("{")
        var first = true
        for ((typ, v) in types) {
            val t = v as? Map<*, *> ?: continue
            // types without symbol (adresse_unbelegt, handbetrieb_artikel, s88_unbelegt) are kept with icon null
            val icon = (t["icon"] as? String)?.let { "\"$it\"" } ?: "null"
            if (!first) out.append(',')
            first = false
            out.append('"').append(typ).append("\":{\"icon\":").append(icon).append(",\"states\":")
                .append(num((t["stateNr"] as? Double) ?: 0.0)).append(",\"an\":[")
            out.append((t["anPunkte"] as? List<*>).orEmpty().mapNotNull { it as? Map<*, *> }.joinToString(",") { p ->
                "[" + num(eval(p["x"], constants)) + "," + num(eval(p["y"], constants)) + "," + num(round6(eval(p["w"], constants))) + "]"
            })
            out.append(']')
            // Gleisraster (CS3 "stellpult") values
            (t["anPunkteStellpult"] as? List<*>)?.mapNotNull { it as? Map<*, *> }?.let { list ->
                out.append(",\"anS\":[").append(list.joinToString(",") { p ->
                    "[" + num(eval(p["x"], constants)) + "," + num(eval(p["y"], constants)) + "," + num(round6(eval(p["w"], constants))) + "]"
                }).append(']')
            }
            t["stellpultRotationOffset"]?.let { out.append(",\"rotS\":").append(num(eval(it, constants))) }
            (t["stellpultSize"] as? Map<*, *>)?.let { s ->
                out.append(",\"sizeS\":[").append(num(eval(s["width"], constants))).append(',')
                    .append(num(eval(s["height"], constants))).append(']')
            }
            (labels[typ] as? Map<*, *>)?.let { l ->
                out.append(",\"label\":[").append(num(eval(l["x"], constants))).append(',').append(num(eval(l["y"], constants)))
                    .append(',').append(num(l["yO"]?.let { eval(it, constants) } ?: 0.0))
                    .append(',').append(num(l["w"]?.let { eval(it, constants) } ?: 0.0)).append(']')
            }
            out.append('}')
        }
        return out.append('}').toString()
    }

    private fun round6(v: Double) = BigDecimal(v).setScale(6, java.math.RoundingMode.HALF_UP).toDouble()

    private fun num(v: Double): String = if (v == Math.rint(v) && Math.abs(v) < 1e15) v.toLong().toString() else v.toString()

    // The object literal assigned as "<name>={<start>..." (minified names change with every build, the content not).
    @Suppress("UNCHECKED_CAST")
    private fun table(js: String, start: String): Map<String, Any?>? {
        val at = Regex("""[\w$]=\{""" + Regex.escape(start)).find(js) ?: return null
        val open = at.range.first + 2
        return JsLiteral(js, open).parse() as? Map<String, Any?>
    }

    // Arithmetic of the tables: numbers, Math.PI, "<name>.<key>" (direction constant), + - * /, brackets, unary minus.
    private fun eval(v: Any?, constants: Map<String, Double>): Double = when (v) {
        is Double -> v
        is JsLiteral.Expr -> Arith(v.text.replace(" ", ""), constants).value()
        else -> throw IllegalStateException("kein Zahlenwert: $v")
    }

    private class Arith(private val s: String, private val constants: Map<String, Double>) {
        private var i = 0

        fun value(): Double {
            val v = sum()
            if (i != s.length) throw IllegalStateException("unbekannt: $s")
            return v
        }

        private fun sum(): Double {
            var v = product()
            while (i < s.length && (s[i] == '+' || s[i] == '-')) {
                val op = s[i++]
                val r = product()
                v = if (op == '+') v + r else v - r
            }
            return v
        }

        private fun product(): Double {
            var v = factor()
            while (i < s.length && (s[i] == '*' || s[i] == '/')) {
                val op = s[i++]
                val r = factor()
                v = if (op == '*') v * r else v / r
            }
            return v
        }

        private fun factor(): Double {
            if (s[i] == '-') {
                i++
                return -factor()
            }
            if (s[i] == '(') {
                i++
                val v = sum()
                i++
                return v
            }
            val b = i
            while (i < s.length && (s[i].isLetterOrDigit() || s[i] == '.' || s[i] == '_' || s[i] == '$')) i++
            val t = s.substring(b, i)
            return when {
                t == "Math.PI" -> Math.PI
                t.toDoubleOrNull() != null -> t.toDouble()
                t.contains('.') -> constants[t.substringAfter('.')] ?: throw IllegalStateException("unbekannt: $t in $s")
                else -> throw IllegalStateException("unbekannt: $t in $s")
            }
        }
    }

    // Minimal reader for JS object/array literals of the minified web app: keys with or without quotes, strings,
    // numbers; any other value (expressions, functions) is kept as text up to the next top-level , } ].
    private class JsLiteral(private val s: String, private var i: Int) {
        class Expr(val text: String)

        fun parse(): Any? {
            skip()
            return when (s[i]) {
                '{' -> obj()
                '[' -> arr()
                '"', '\'' -> str()
                else -> expr()
            }
        }

        private fun skip() {
            while (i < s.length && s[i].isWhitespace()) i++
        }

        private fun obj(): Map<String, Any?> {
            val m = LinkedHashMap<String, Any?>()
            i++
            skip()
            while (s[i] != '}') {
                val key = if (s[i] == '"' || s[i] == '\'') str() else {
                    val b = i
                    while (s[i] != ':' && s[i] != ',' && s[i] != '}' && s[i] != '(') i++
                    s.substring(b, i).trim()
                }
                skip()
                if (s[i] == ':') {
                    i++
                    m[key] = parse()
                } else {
                    // shorthand or method: skip to the end of this entry
                    m[key] = expr()
                }
                skip()
                if (s[i] == ',') i++
                skip()
            }
            i++
            return m
        }

        private fun arr(): List<Any?> {
            val l = ArrayList<Any?>()
            i++
            skip()
            while (s[i] != ']') {
                l.add(parse())
                skip()
                if (s[i] == ',') i++
                skip()
            }
            i++
            return l
        }

        private fun str(): String {
            val q = s[i++]
            val b = StringBuilder()
            while (s[i] != q) {
                if (s[i] == '\\') i++
                b.append(s[i++])
            }
            i++
            return b.toString()
        }

        private fun expr(): Any? {
            val b = i
            var depth = 0
            while (i < s.length) {
                val c = s[i]
                if (c == '"' || c == '\'' || c == '`') {
                    i++
                    while (i < s.length && s[i] != c) {
                        if (s[i] == '\\') i++
                        i++
                    }
                } else if (c == '(' || c == '{' || c == '[') {
                    depth++
                } else if (c == ')' || c == '}' || c == ']') {
                    if (depth == 0) break
                    depth--
                } else if (c == ',' && depth == 0) {
                    break
                }
                i++
            }
            val text = s.substring(b, i).trim()
            return text.toDoubleOrNull() ?: Expr(text)
        }
    }
}
