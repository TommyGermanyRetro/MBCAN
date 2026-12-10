package de.mbcneo.android

import androidx.compose.ui.geometry.CornerRadius
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.geometry.Size
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.Path
import androidx.compose.ui.graphics.StrokeCap
import androidx.compose.ui.graphics.StrokeJoin
import androidx.compose.ui.graphics.drawscope.DrawScope
import androidx.compose.ui.graphics.drawscope.Stroke
import androidx.compose.ui.graphics.drawscope.rotate
import androidx.compose.ui.graphics.drawscope.scale

// Own loco function symbols of mbcNEO (TODO 7.R1, 22.11.2026): drawn here, no Märklin graphics. Used when no CS3
// symbols are loaded (MS2, CS2, CS3 without address). The symbol number of a function (lokomotive.cs2 "..typ",
// typ & 0x7FFF) is mapped to its meaning; the meanings follow the function symbol groups of the CS3
// (/app/api/locos/functionIconGroups: light, sound, mechanics). 0 and 50-81 have no symbol (caller shows "F" + nr).

enum class FnKind {
    LIGHT, HIGH_BEAM, INTERIOR, WARN, BLINK, FIRE, SOUND, HORN, WHISTLE, BELL, SPEECH, ENGINE, BRAKE, ABV, PUMP, FAN,
    COUPLING, BUFFER, PANTO, SMOKE, SHUNT, CRANE, DOOR, WINDOW, COAL, SAND, FUEL, PLAY, PAUSE, NEXT, PREVIOUS, LOUDER,
    QUIETER, STOP, MUTE, MUSIC, TOOL, SWITCH, EMERGENCY, CROSSING, CV_PLUS, CV_MINUS, SEQUENCE, WIPER, COG, PERSON,
    HEAT, SHIFT,
}

object OwnFunctions {
    fun kind(typ: Int): FnKind? = KINDS[typ and 0x7FFF]

    val KINDS: Map<Int, FnKind> = mapOf(
        1 to FnKind.LIGHT, 2 to FnKind.INTERIOR, 3 to FnKind.LIGHT, 4 to FnKind.HIGH_BEAM, 5 to FnKind.ENGINE,
        6 to FnKind.PANTO, 7 to FnKind.SMOKE, 8 to FnKind.SHUNT, 9 to FnKind.COUPLING, 10 to FnKind.HORN,
        11 to FnKind.WHISTLE, 12 to FnKind.WHISTLE, 13 to FnKind.BELL, 14 to FnKind.CRANE, 15 to FnKind.CRANE,
        16 to FnKind.CRANE, 17 to FnKind.CRANE, 18 to FnKind.ABV, 19 to FnKind.PUMP, 20 to FnKind.BRAKE,
        21 to FnKind.ENGINE, 22 to FnKind.ENGINE, 23 to FnKind.ENGINE, 24 to FnKind.ENGINE, 25 to FnKind.SPEECH,
        26 to FnKind.COAL, 27 to FnKind.DOOR, 28 to FnKind.DOOR, 29 to FnKind.FAN, 30 to FnKind.FAN,
        31 to FnKind.FIRE, 32 to FnKind.INTERIOR, 33 to FnKind.INTERIOR, 34 to FnKind.INTERIOR, 35 to FnKind.INTERIOR,
        36 to FnKind.COAL, 37 to FnKind.BUFFER, 38 to FnKind.INTERIOR, 39 to FnKind.MUSIC, 40 to FnKind.LIGHT,
        41 to FnKind.LIGHT, 42 to FnKind.LIGHT, 43 to FnKind.COUPLING, 44 to FnKind.BUFFER, 45 to FnKind.SPEECH,
        46 to FnKind.CRANE, 47 to FnKind.WARN, 48 to FnKind.INTERIOR, 49 to FnKind.PUMP, 82 to FnKind.COUPLING,
        83 to FnKind.COUPLING, 84 to FnKind.PANTO, 85 to FnKind.PANTO, 86 to FnKind.HIGH_BEAM, 87 to FnKind.HIGH_BEAM,
        88 to FnKind.SHIFT, 89 to FnKind.PUMP, 90 to FnKind.FIRE, 91 to FnKind.SMOKE, 92 to FnKind.PUMP,
        93 to FnKind.CRANE, 94 to FnKind.CRANE, 95 to FnKind.CRANE, 96 to FnKind.CRANE, 97 to FnKind.CRANE,
        98 to FnKind.CRANE, 99 to FnKind.CRANE, 100 to FnKind.SHUNT, 101 to FnKind.PANTO, 102 to FnKind.ABV,
        103 to FnKind.SPEECH, 104 to FnKind.SPEECH, 105 to FnKind.LIGHT, 106 to FnKind.PUMP, 107 to FnKind.SPEECH,
        108 to FnKind.SAND, 109 to FnKind.MUTE, 110 to FnKind.INTERIOR, 111 to FnKind.PUMP, 112 to FnKind.BRAKE,
        113 to FnKind.PUMP, 114 to FnKind.PUMP, 115 to FnKind.PUMP, 116 to FnKind.PUMP, 117 to FnKind.LIGHT,
        118 to FnKind.LIGHT, 119 to FnKind.MUSIC, 120 to FnKind.SPEECH, 121 to FnKind.SPEECH, 122 to FnKind.SPEECH,
        123 to FnKind.PUMP, 124 to FnKind.HEAT, 125 to FnKind.ENGINE, 126 to FnKind.LIGHT, 128 to FnKind.MUSIC,
        129 to FnKind.BRAKE, 130 to FnKind.BLINK, 131 to FnKind.PUMP, 132 to FnKind.SPEECH, 133 to FnKind.SPEECH,
        134 to FnKind.SPEECH, 135 to FnKind.PUMP, 136 to FnKind.COAL, 137 to FnKind.PERSON, 138 to FnKind.WINDOW,
        139 to FnKind.WINDOW, 140 to FnKind.DOOR, 141 to FnKind.MUSIC, 142 to FnKind.MUSIC, 143 to FnKind.MUSIC,
        144 to FnKind.MUSIC, 145 to FnKind.DOOR, 146 to FnKind.DOOR, 147 to FnKind.DOOR, 148 to FnKind.DOOR,
        149 to FnKind.DOOR, 201 to FnKind.ENGINE, 202 to FnKind.HEAT, 203 to FnKind.HEAT, 204 to FnKind.ENGINE,
        205 to FnKind.SPEECH, 206 to FnKind.SPEECH, 207 to FnKind.SPEECH, 208 to FnKind.SHUNT, 209 to FnKind.DOOR,
        210 to FnKind.SHIFT, 211 to FnKind.SPEECH, 212 to FnKind.BLINK, 213 to FnKind.PLAY, 214 to FnKind.PAUSE,
        215 to FnKind.NEXT, 216 to FnKind.PREVIOUS, 217 to FnKind.LOUDER, 218 to FnKind.QUIETER,
        221 to FnKind.INTERIOR, 222 to FnKind.INTERIOR, 223 to FnKind.INTERIOR, 224 to FnKind.INTERIOR,
        225 to FnKind.INTERIOR, 226 to FnKind.FUEL, 227 to FnKind.FUEL, 228 to FnKind.FUEL, 229 to FnKind.COAL,
        230 to FnKind.COAL, 231 to FnKind.FUEL, 232 to FnKind.SAND, 233 to FnKind.SHIFT, 234 to FnKind.HORN,
        235 to FnKind.MUTE, 236 to FnKind.SWITCH, 237 to FnKind.EMERGENCY, 238 to FnKind.SWITCH, 239 to FnKind.SWITCH,
        240 to FnKind.SWITCH, 241 to FnKind.EMERGENCY, 242 to FnKind.COG, 243 to FnKind.ABV, 244 to FnKind.WIPER,
        245 to FnKind.COG, 246 to FnKind.WIPER, 247 to FnKind.COAL, 248 to FnKind.BELL, 249 to FnKind.BELL,
        250 to FnKind.HORN, 251 to FnKind.HORN, 252 to FnKind.WHISTLE, 253 to FnKind.WHISTLE, 254 to FnKind.CRANE,
        255 to FnKind.CRANE, 256 to FnKind.CRANE, 257 to FnKind.TOOL, 258 to FnKind.TOOL, 259 to FnKind.TOOL,
        260 to FnKind.TOOL, 261 to FnKind.TOOL, 262 to FnKind.TOOL, 263 to FnKind.TOOL, 264 to FnKind.TOOL,
        265 to FnKind.TOOL, 266 to FnKind.TOOL, 267 to FnKind.TOOL, 268 to FnKind.STOP, 269 to FnKind.NEXT,
        270 to FnKind.PREVIOUS, 271 to FnKind.CROSSING, 272 to FnKind.BELL, 273 to FnKind.FAN, 274 to FnKind.FAN,
        275 to FnKind.CV_PLUS, 276 to FnKind.CV_MINUS, 277 to FnKind.COUPLING, 278 to FnKind.LIGHT,
        279 to FnKind.SMOKE, 280 to FnKind.COAL, 281 to FnKind.HIGH_BEAM, 282 to FnKind.LIGHT, 283 to FnKind.SEQUENCE,
        284 to FnKind.SEQUENCE, 285 to FnKind.SEQUENCE, 286 to FnKind.SEQUENCE, 287 to FnKind.SEQUENCE,
        288 to FnKind.EMERGENCY, 289 to FnKind.SEQUENCE, 290 to FnKind.SEQUENCE, 291 to FnKind.LIGHT,
        292 to FnKind.COUPLING, 293 to FnKind.COUPLING, 294 to FnKind.LIGHT, 295 to FnKind.COG, 296 to FnKind.MUSIC,
    )
}

private const val FW = 3f

// light functions for one direction only (arrow below the symbol): -1 left, 1 right, 0 both
private val FN_DIRECTION = mapOf(41 to -1, 42 to 1, 86 to -1, 87 to 1, 281 to 0, 282 to 0, 291 to -1, 294 to 1)
private val FN_HOLE = Color(0xFF202124)

// Draws the own symbol of a function symbol number in a square of side px; false when there is none.
fun DrawScope.drawOwnFunction(typ: Int, tint: Color, side: Float): Boolean {
    val kind = OwnFunctions.kind(typ) ?: return false
    val nr = typ and 0x7FFF
    val dir = FN_DIRECTION[nr]
    scale(side / 48f, side / 48f, Offset.Zero) {
        when {
            kind == FnKind.CRANE -> crane(nr, tint)
            dir != null -> {
                scale(0.72f, 0.72f, Offset(24f, 2f)) { fnSymbol(kind, tint) }
                if (dir <= 0) { ln(tint, 18f, 41f, 10f, 41f); tip(tint, 4f, 41f, 180f) }
                if (dir >= 0) { ln(tint, 30f, 41f, 38f, 41f); tip(tint, 44f, 41f, 0f) }
            }
            else -> fnSymbol(kind, tint)
        }
    }
    return true
}

private fun DrawScope.ln(c: Color, x1: Float, y1: Float, x2: Float, y2: Float, w: Float = FW) =
    drawLine(c, Offset(x1, y1), Offset(x2, y2), w, StrokeCap.Round)

private fun DrawScope.ring(c: Color, x: Float, y: Float, r: Float, w: Float = FW) =
    drawCircle(c, r, Offset(x, y), style = Stroke(w))

private fun DrawScope.poly(c: Color, fill: Boolean, vararg p: Float) {
    val path = Path().apply {
        moveTo(p[0], p[1])
        for (i in 2 until p.size step 2) lineTo(p[i], p[i + 1])
        if (fill) close()
    }
    if (fill) drawPath(path, c) else drawPath(path, c, style = Stroke(FW, cap = StrokeCap.Round, join = StrokeJoin.Round))
}

private fun DrawScope.arc(c: Color, x: Float, y: Float, r: Float, start: Float, sweep: Float, w: Float = FW) =
    drawArc(c, start, sweep, false, Offset(x - r, y - r), Size(2 * r, 2 * r), style = Stroke(w, cap = StrokeCap.Round))

private fun DrawScope.speaker(c: Color, x: Float) {
    drawRect(c, Offset(x, 19f), Size(6f, 10f))
    poly(c, true, x + 6f, 19f, x + 15f, 11f, x + 15f, 37f, x + 6f, 29f)
}

// Crane functions by symbol number: 93 crane, 99 crane with magnet, 46/256 hook; the others a small crane with the
// direction: 94 up, 95 down, 96 left, 97 right, 14 left/right, 15 up/down, 16 turn clockwise, 98 counter-clockwise,
// 17 curved down-left, 254 turn both ways, 255 reset (0 in a circle)
private fun DrawScope.crane(nr: Int, c: Color) {
    when (nr) {
        93, 99 -> {
            ln(c, 12f, 42f, 12f, 8f); ln(c, 6f, 42f, 20f, 42f)
            ln(c, 12f, 8f, 40f, 8f); ln(c, 12f, 18f, 22f, 8f)
            ln(c, 34f, 8f, 34f, 24f, 2f)
            if (nr == 99) drawRect(c, Offset(27f, 24f), Size(14f, 6f)) else arc(c, 32f, 28f, 4f, -30f, 210f)
            return
        }
        46, 256 -> {
            ring(c, 24f, 8f, 3f, 2f)
            ln(c, 24f, 11f, 24f, 24f)
            arc(c, 21f, 30f, 7f, -20f, 220f, 4f)
            return
        }
    }
    ln(c, 7f, 44f, 7f, 12f); ln(c, 2f, 44f, 12f, 44f)
    ln(c, 7f, 12f, 25f, 12f); ln(c, 7f, 20f, 15f, 12f)
    ln(c, 21f, 12f, 21f, 22f, 2f)
    arc(c, 20f, 25f, 3f, -30f, 210f, 2f)
    val up = { poly(c, true, 36f, 9f, 30f, 17f, 42f, 17f) }
    val down = { poly(c, true, 36f, 47f, 30f, 39f, 42f, 39f) }
    val left = { poly(c, true, 25f, 28f, 33f, 22f, 33f, 34f) }
    val right = { poly(c, true, 47f, 28f, 39f, 22f, 39f, 34f) }
    when (nr) {
        94 -> { ln(c, 36f, 42f, 36f, 16f); up() }
        95 -> { ln(c, 36f, 14f, 36f, 40f); down() }
        96 -> { ln(c, 45f, 28f, 32f, 28f); left() }
        97 -> { ln(c, 27f, 28f, 40f, 28f); right() }
        14 -> { ln(c, 32f, 28f, 40f, 28f); left(); right() }
        15 -> { ln(c, 36f, 16f, 36f, 40f); up(); down() }
        16 -> { arc(c, 36f, 28f, 8f, 0f, 270f); tip(c, 40f, 20f, 0f) }
        98 -> { arc(c, 36f, 28f, 8f, 270f, 270f); tip(c, 32f, 20f, 180f) }
        17 -> { arc(c, 46f, 40f, 14f, 180f, 90f); tip(c, 32f, 45f, 90f) }
        254 -> { arc(c, 36f, 28f, 8f, -40f, 260f); tip(c, 32f, 20f, 310f); tip(c, 40f, 20f, 230f) }
        255 -> {
            arc(c, 36f, 28f, 9f, 0f, 300f, 2f)
            label("0", 36f, 33f, c, 13f, center = true, bold = true)
        }
    }
}

// filled arrow head with its point at x, y, pointing in direction deg (0 = right, clockwise)
private fun DrawScope.tip(c: Color, x: Float, y: Float, deg: Float) =
    rotate(deg, Offset(x, y)) { poly(c, true, x, y, x - 8f, y - 5f, x - 8f, y + 5f) }

private fun DrawScope.text(c: Color, text: String, size: Float = 15f) =
    label(text, 24f, 24f + size * 0.35f, c, size, center = true, bold = true)

private fun DrawScope.fnSymbol(k: FnKind, c: Color) {
    when (k) {
        FnKind.LIGHT -> {
            ring(c, 24f, 19f, 10f)
            drawRoundRect(c, Offset(19f, 31f), Size(10f, 7f), CornerRadius(2f))
            ln(c, 20f, 42f, 28f, 42f)
        }
        FnKind.HIGH_BEAM -> {
            arc(c, 18f, 24f, 10f, 90f, 180f)
            ln(c, 18f, 14f, 18f, 34f)
            for (y in listOf(14f, 24f, 34f)) ln(c, 25f, y, 42f, y)
        }
        FnKind.INTERIOR -> {
            ln(c, 24f, 6f, 24f, 14f)
            poly(c, true, 12f, 26f, 36f, 26f, 28f, 14f, 20f, 14f)
            ln(c, 16f, 32f, 13f, 38f); ln(c, 24f, 32f, 24f, 40f); ln(c, 32f, 32f, 35f, 38f)
        }
        FnKind.WARN -> {
            poly(c, true, 24f, 6f, 6f, 40f, 42f, 40f)
            ln(FN_HOLE, 24f, 18f, 24f, 29f)
            drawCircle(FN_HOLE, 2f, Offset(24f, 35f))
        }
        FnKind.BLINK -> {
            drawCircle(c, 7f, Offset(24f, 24f))
            for (i in 0 until 8) rotate(i * 45f, Offset(24f, 24f)) { ln(c, 24f, 6f, 24f, 11f) }
        }
        FnKind.FIRE -> poly(c, true, 24f, 6f, 34f, 22f, 33f, 34f, 24f, 42f, 15f, 34f, 14f, 24f, 19f, 28f, 20f, 18f)
        FnKind.SOUND -> {
            speaker(c, 8f)
            arc(c, 24f, 24f, 8f, -50f, 100f); arc(c, 24f, 24f, 15f, -50f, 100f)
        }
        FnKind.HORN -> {
            drawRect(c, Offset(6f, 20f), Size(8f, 8f))
            poly(c, true, 14f, 21f, 38f, 12f, 38f, 36f, 14f, 27f)
            ln(c, 43f, 16f, 43f, 32f)
        }
        FnKind.WHISTLE -> {
            drawRoundRect(c, Offset(14f, 22f), Size(20f, 18f), CornerRadius(3f))
            drawRect(c, Offset(21f, 16f), Size(6f, 6f))
            ln(c, 19f, 12f, 17f, 6f); ln(c, 24f, 12f, 24f, 5f); ln(c, 29f, 12f, 31f, 6f)
        }
        FnKind.BELL -> {
            val p = Path().apply {
                moveTo(10f, 36f); lineTo(38f, 36f); lineTo(34f, 30f)
                cubicTo(34f, 14f, 30f, 9f, 24f, 9f); cubicTo(18f, 9f, 14f, 14f, 14f, 30f); close()
            }
            drawPath(p, c)
            drawCircle(c, 4f, Offset(24f, 40f))
        }
        FnKind.SPEECH -> {
            drawRoundRect(c, Offset(6f, 8f), Size(36f, 24f), CornerRadius(8f), style = Stroke(FW))
            poly(c, true, 14f, 30f, 22f, 30f, 12f, 41f)
            for (x in listOf(16f, 24f, 32f)) drawCircle(c, 2.5f, Offset(x, 20f))
        }
        FnKind.ENGINE -> {
            drawRoundRect(c, Offset(6f, 14f), Size(36f, 16f), CornerRadius(3f))
            drawRect(c, Offset(30f, 8f), Size(10f, 6f))
            ring(c, 15f, 36f, 5f); ring(c, 33f, 36f, 5f)
        }
        FnKind.BRAKE -> {
            ring(c, 26f, 24f, 12f)
            drawCircle(c, 3f, Offset(26f, 24f))
            arc(c, 26f, 24f, 18f, 140f, 80f, 5f)
        }
        FnKind.ABV -> {
            arc(c, 24f, 28f, 16f, 160f, 220f)
            ln(c, 24f, 28f, 33f, 17f)
            drawCircle(c, 3f, Offset(24f, 28f))
        }
        FnKind.PUMP -> {
            drawRoundRect(c, Offset(14f, 16f), Size(20f, 24f), CornerRadius(3f), style = Stroke(FW))
            ln(c, 24f, 16f, 24f, 8f); ln(c, 16f, 8f, 32f, 8f)
            ln(c, 20f, 28f, 28f, 28f)
        }
        FnKind.FAN -> {
            ring(c, 24f, 24f, 18f)
            for (i in 0 until 3) rotate(i * 120f, Offset(24f, 24f)) { drawOval(c, Offset(20f, 9f), Size(8f, 15f)) }
        }
        FnKind.COUPLING -> {
            drawRect(c, Offset(4f, 21f), Size(12f, 6f))
            drawRect(c, Offset(32f, 21f), Size(12f, 6f))
            arc(c, 20f, 24f, 5f, 90f, 270f); arc(c, 28f, 24f, 5f, -90f, 270f)
        }
        FnKind.BUFFER -> {
            ln(c, 8f, 12f, 8f, 36f, 4f); ln(c, 40f, 12f, 40f, 36f, 4f)
            ln(c, 8f, 24f, 19f, 24f, 5f); ln(c, 29f, 24f, 40f, 24f, 5f)
            ln(c, 21f, 14f, 21f, 34f); ln(c, 27f, 14f, 27f, 34f)
        }
        FnKind.PANTO -> {
            ln(c, 10f, 40f, 38f, 40f, 4f)
            poly(c, false, 18f, 40f, 30f, 26f, 18f, 12f)
            ln(c, 10f, 12f, 38f, 12f)
        }
        FnKind.SMOKE -> { ring(c, 15f, 35f, 6f); ring(c, 24f, 23f, 7f); ring(c, 34f, 12f, 6f) }
        FnKind.SHUNT -> {
            ln(c, 10f, 22f, 38f, 22f)
            poly(c, true, 5f, 22f, 13f, 15f, 13f, 29f)
            poly(c, true, 43f, 22f, 35f, 15f, 35f, 29f)
            ln(c, 12f, 37f, 36f, 37f)
        }
        FnKind.CRANE -> crane(93, c)
        FnKind.DOOR -> {
            drawRoundRect(c, Offset(13f, 6f), Size(22f, 36f), CornerRadius(2f), style = Stroke(FW))
            drawCircle(c, 2.5f, Offset(30f, 25f))
        }
        FnKind.WINDOW -> {
            drawRoundRect(c, Offset(8f, 10f), Size(32f, 28f), CornerRadius(2f), style = Stroke(FW))
            ln(c, 24f, 10f, 24f, 38f); ln(c, 8f, 24f, 40f, 24f)
        }
        FnKind.COAL -> {
            ln(c, 8f, 8f, 24f, 26f)
            poly(c, true, 20f, 24f, 32f, 20f, 41f, 33f, 31f, 42f, 19f, 33f)
        }
        FnKind.SAND -> {
            poly(c, true, 8f, 40f, 40f, 40f, 24f, 28f)
            for ((x, y) in listOf(24f to 8f, 20f to 14f, 28f to 14f, 24f to 20f)) drawCircle(c, 2f, Offset(x, y))
        }
        FnKind.FUEL -> {
            val p = Path().apply {
                moveTo(24f, 6f); cubicTo(24f, 6f, 12f, 22f, 12f, 30f)
                cubicTo(12f, 37f, 17f, 42f, 24f, 42f); cubicTo(31f, 42f, 36f, 37f, 36f, 30f)
                cubicTo(36f, 22f, 24f, 6f, 24f, 6f); close()
            }
            drawPath(p, c)
        }
        FnKind.PLAY -> poly(c, true, 14f, 8f, 38f, 24f, 14f, 40f)
        FnKind.PAUSE -> { drawRect(c, Offset(13f, 10f), Size(7f, 28f)); drawRect(c, Offset(28f, 10f), Size(7f, 28f)) }
        FnKind.NEXT -> { poly(c, true, 10f, 10f, 30f, 24f, 10f, 38f); drawRect(c, Offset(32f, 10f), Size(5f, 28f)) }
        FnKind.PREVIOUS -> { poly(c, true, 38f, 10f, 18f, 24f, 38f, 38f); drawRect(c, Offset(11f, 10f), Size(5f, 28f)) }
        FnKind.LOUDER -> { speaker(c, 4f); ln(c, 30f, 24f, 42f, 24f); ln(c, 36f, 18f, 36f, 30f) }
        FnKind.QUIETER -> { speaker(c, 4f); ln(c, 30f, 24f, 42f, 24f) }
        FnKind.STOP -> drawRect(c, Offset(12f, 12f), Size(24f, 24f))
        FnKind.MUTE -> { speaker(c, 4f); ln(c, 30f, 18f, 42f, 30f); ln(c, 42f, 18f, 30f, 30f) }
        FnKind.MUSIC -> {
            drawOval(c, Offset(10f, 31f), Size(11f, 8f)); drawOval(c, Offset(26f, 27f), Size(11f, 8f))
            ln(c, 20f, 35f, 20f, 10f); ln(c, 36f, 31f, 36f, 6f)
            poly(c, true, 18.5f, 8f, 37.5f, 4f, 37.5f, 10f, 18.5f, 14f)
        }
        FnKind.TOOL -> {
            ln(c, 12f, 40f, 30f, 22f, 4f)
            rotate(-45f, Offset(32f, 16f)) { drawRect(c, Offset(22f, 11f), Size(20f, 10f)) }
        }
        FnKind.SWITCH -> {
            drawRoundRect(c, Offset(6f, 15f), Size(36f, 18f), CornerRadius(9f), style = Stroke(FW))
            drawCircle(c, 6f, Offset(33f, 24f))
        }
        FnKind.EMERGENCY -> {
            ring(c, 24f, 24f, 17f)
            ln(c, 24f, 14f, 24f, 27f, 4f)
            drawCircle(c, 2.5f, Offset(24f, 34f))
        }
        FnKind.CROSSING -> { ln(c, 8f, 10f, 40f, 38f, 5f); ln(c, 40f, 10f, 8f, 38f, 5f) }
        FnKind.CV_PLUS -> text(c, "CV+")
        FnKind.CV_MINUS -> text(c, "CV−")
        FnKind.SEQUENCE -> {
            arc(c, 24f, 24f, 14f, -60f, 300f)
            poly(c, true, 36f, 6f, 38f, 20f, 26f, 14f)
        }
        FnKind.WIPER -> {
            arc(c, 24f, 38f, 26f, 210f, 120f)
            ln(c, 24f, 38f, 34f, 14f)
            drawCircle(c, 3f, Offset(24f, 38f))
        }
        FnKind.COG -> {
            for (i in 0 until 8) rotate(i * 45f, Offset(24f, 24f)) { drawRect(c, Offset(21f, 5f), Size(6f, 8f)) }
            ring(c, 24f, 24f, 11f, 5f)
        }
        FnKind.PERSON -> {
            drawCircle(c, 7f, Offset(24f, 13f))
            drawPath(Path().apply { moveTo(10f, 42f); cubicTo(10f, 26f, 38f, 26f, 38f, 42f); close() }, c)
        }
        FnKind.HEAT -> for (x in listOf(14f, 24f, 34f)) {
            val p = Path().apply { moveTo(x, 40f); cubicTo(x - 6f, 32f, x + 6f, 24f, x, 16f); lineTo(x, 8f) }
            drawPath(p, c, style = Stroke(FW, cap = StrokeCap.Round))
        }
        FnKind.SHIFT -> poly(c, false, 24f, 8f, 40f, 24f, 31f, 24f, 31f, 40f, 17f, 40f, 17f, 24f, 8f, 24f, 24f, 8f)
    }
}
