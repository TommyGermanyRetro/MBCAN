package de.mbcneo.android

import androidx.compose.ui.graphics.Matrix
import androidx.compose.ui.graphics.Path
import androidx.compose.ui.graphics.vector.PathParser

// Symbols of the CS3 web app (magicons and fcticons), read from the user's CS3 at runtime and kept only on the
// device (Cs3WebAssets, TODO 7.R2/7.R3; nothing of it in the app package). A line "#key;box" starts a symbol, each further line is one shape:
// "kind;fill;data[;a,b,c,d,e,f]" with kind 0 path, 1 rect (x, y, w, h, rx), 2 circle (cx, cy, r),
// 3 polygon (points), 4 ellipse (cx, cy, rx, ry); fill 0 = tint; optional SVG transform matrix.

class Cs3Shape(val kind: Int, val fill: Long, val d: String, val f: FloatArray, val matrix: FloatArray?)

class Cs3Symbol(val box: Float, val shapes: List<Cs3Shape>) {
    val paths: List<Path?> by lazy {
        shapes.map { s ->
            when (s.kind) {
                0 -> PathParser().parsePathString(s.d).toPath()
                3 -> Path().apply {
                    moveTo(s.f[0], s.f[1])
                    for (j in 2 until s.f.size step 2) lineTo(s.f[j], s.f[j + 1])
                    close()
                }
                else -> null
            }
        }
    }

    val matrices: List<Matrix?> by lazy {
        shapes.map { s ->
            s.matrix?.let { m ->
                Matrix().apply {
                    values[Matrix.ScaleX] = m[0]; values[Matrix.SkewY] = m[1]
                    values[Matrix.SkewX] = m[2]; values[Matrix.ScaleY] = m[3]
                    values[Matrix.TranslateX] = m[4]; values[Matrix.TranslateY] = m[5]
                }
            }
        }
    }
}

object Cs3Symbols {
    private var symbols: Map<String, Cs3Symbol> = emptyMap()

    operator fun get(key: String): Cs3Symbol? = symbols[key]

    // Symbols read from the user's CS3 at runtime (Cs3WebAssets, TODO 7.R2).
    fun set(loaded: Map<String, Cs3Symbol>) {
        symbols = loaded
    }

    fun parse(lines: Sequence<String>): Map<String, Cs3Symbol> {
        val result = HashMap<String, Cs3Symbol>()
        var key: String? = null
        var box = 0f
        var shapes = ArrayList<Cs3Shape>()
        fun finish() {
            key?.let { result[it] = Cs3Symbol(box, shapes) }
        }
        run {
            for (line in lines) {
                if (line.isEmpty()) continue
                if (line.startsWith("#")) {
                    finish()
                    val parts = line.substring(1).split(';')
                    key = parts[0]
                    box = parts[1].toFloat()
                    shapes = ArrayList()
                    continue
                }
                val parts = line.split(';')
                val kind = parts[0].toInt()
                val fill = if (parts[1] == "0") 0L else parts[1].toLongOrNull(16) ?: continue
                val matrix = parts.getOrNull(3)?.split(',')?.map { it.toFloat() }?.toFloatArray()
                if (kind == 0) {
                    shapes.add(Cs3Shape(kind, fill, parts[2], FloatArray(0), matrix))
                } else {
                    shapes.add(Cs3Shape(kind, fill, "", parts[2].split(',').map { it.toFloat() }.toFloatArray(), matrix))
                }
            }
        }
        finish()
        return result
    }
}

// Symbol key of a loco function as in the CS3 web app (locoFunctions.js): the symbol number is
// typ & 0x7FFF, bit 0x8000 marks a momentary function; numbers 50-81 show "F" + the function number.
fun cs3FunctionKey(typ: Int, nr: Int): String? {
    val icon = typ and 0x7FFF
    if (icon == 0) return null
    return if (icon in 50..81) "fct_%03d".format(50 + nr) else "fct_%03d".format(icon)
}
