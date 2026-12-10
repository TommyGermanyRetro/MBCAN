package de.mbcneo.android.core

// Small JSON reader for the CS3 web interface (/app/api/gbs, /app/api/mags): objects become Map<String, Any?>,
// arrays List<Any?>, numbers Double, plus String, Boolean and null. The project has no JSON library, and
// android's org.json is not available in local unit tests.
object MiniJson {

    fun parse(text: String): Any? {
        val reader = Reader(text)
        val value = reader.value()
        reader.skipSpace()
        require(reader.end()) { "Unexpected data after JSON value at ${reader.pos}." }
        return value
    }

    private class Reader(val s: String) {
        var pos = 0

        fun end() = pos >= s.length

        fun skipSpace() {
            while (pos < s.length && s[pos].isWhitespace()) pos++
        }

        fun value(): Any? {
            skipSpace()
            require(pos < s.length) { "Unexpected end of JSON." }
            return when (val c = s[pos]) {
                '{' -> obj()
                '[' -> array()
                '"' -> string()
                't' -> word("true", true)
                'f' -> word("false", false)
                'n' -> word("null", null)
                else -> if (c == '-' || c.isDigit()) number() else error("Unexpected '$c' at $pos.")
            }
        }

        private fun word(w: String, v: Any?): Any? {
            require(s.startsWith(w, pos)) { "Unexpected token at $pos." }
            pos += w.length
            return v
        }

        private fun number(): Double {
            val start = pos
            while (pos < s.length && (s[pos].isDigit() || s[pos] in "+-.eE")) pos++
            return s.substring(start, pos).toDouble()
        }

        private fun string(): String {
            pos++
            val out = StringBuilder()
            while (true) {
                require(pos < s.length) { "Unterminated string." }
                val c = s[pos++]
                when (c) {
                    '"' -> return out.toString()
                    '\\' -> {
                        when (val e = s[pos++]) {
                            'n' -> out.append('\n')
                            't' -> out.append('\t')
                            'r' -> out.append('\r')
                            'b' -> out.append('\b')
                            'f' -> out.append('\u000c')
                            'u' -> {
                                out.append(s.substring(pos, pos + 4).toInt(16).toChar())
                                pos += 4
                            }
                            else -> out.append(e)
                        }
                    }
                    else -> out.append(c)
                }
            }
        }

        private fun array(): List<Any?> {
            pos++
            val list = ArrayList<Any?>()
            skipSpace()
            if (s[pos] == ']') {
                pos++
                return list
            }
            while (true) {
                list += value()
                skipSpace()
                when (s[pos++]) {
                    ',' -> continue
                    ']' -> return list
                    else -> error("Expected ',' or ']' at ${pos - 1}.")
                }
            }
        }

        private fun obj(): Map<String, Any?> {
            pos++
            val map = LinkedHashMap<String, Any?>()
            skipSpace()
            if (s[pos] == '}') {
                pos++
                return map
            }
            while (true) {
                skipSpace()
                val key = string()
                skipSpace()
                require(s[pos++] == ':') { "Expected ':' at ${pos - 1}." }
                map[key] = value()
                skipSpace()
                when (s[pos++]) {
                    ',' -> continue
                    '}' -> return map
                    else -> error("Expected ',' or '}' at ${pos - 1}.")
                }
            }
        }
    }
}
