package de.mbcneo.android

import androidx.compose.ui.geometry.CornerRadius
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.geometry.Size
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.Path
import androidx.compose.ui.graphics.StrokeCap
import androidx.compose.ui.graphics.drawscope.DrawScope
import androidx.compose.ui.graphics.drawscope.Stroke
import androidx.compose.ui.graphics.drawscope.rotate
import androidx.compose.ui.graphics.drawscope.scale

// Own article symbols of mbcNEO (TODO 7.R1, draft 19.11.2026): drawn here, no Märklin graphics. Shown without CS3
// and as fallback; with a CS3 its own symbols are used (Cs3WebAssets, 7.R2).
// Box 70 x 70 like the CS3 symbols; the track ends lie where the CS3 type table has its connection points (point =
// centre - anchor), so labels and routes of the track layout fit unchanged. Colours as the Märklin keys: turnout
// red = diverging, green = straight; the set way in colour, the other one light.

private val OWN_TRACK = Color(0xFF7A7A7A)
private val OWN_LIGHT = Color(0xFFC8C8C8)
private val OWN_RED = Color(0xFFE53935)
private val OWN_GREEN = Color(0xFF43A047)
private val OWN_YELLOW = Color(0xFFFDD835)
private val OWN_WHITE = Color(0xFFFFFFFF)
private val OWN_ORANGE = Color(0xFFFB8C00)
private val OWN_HOUSING = Color(0xFF37474F)
private val OWN_OFF = Color(0xFF5F6B70)
private const val W = 7f

// Draws the own symbol of a CS3 article type in a square of side px; false when there is none (caller shows "?").
fun DrawScope.drawOwnArticle(typ: String, state: Int, side: Float): Boolean {
    var drawn = true
    scale(side / 70f, side / 70f, Offset.Zero) {
        drawn = when {
            typ == "rechtsweiche" -> { turnout(state, right = true); true }
            typ == "linksweiche" -> { turnout(state, right = false); true }
            typ == "y_weiche" -> { yTurnout(state); true }
            typ == "dreiwegweiche" -> { threeWay(state); true }
            typ.startsWith("dkw_1antrieb") -> { doubleSlipOneDrive(state); true }
            typ.startsWith("dkw") -> { doubleSlip(state); true }
            typ == "hosentraeger" -> { scissors(state); true }
            typ.startsWith("doppelweiche") -> { crossover(typ.endsWith("links")); true }
            typ == RocrailPlan.RIGHT || typ == RocrailPlan.LEFT -> { rocrailTurnout(state, typ == RocrailPlan.RIGHT); true }
            typ == RocrailPlan.DKW_RIGHT || typ == RocrailPlan.DKW_LEFT -> { rocrailSlip(state, typ == RocrailPlan.DKW_RIGHT); true }
            typ == RocrailPlan.LEVEL_CROSSING -> { levelCrossing(); true }
            typ == RocrailPlan.SIGNAL_2 || typ == RocrailPlan.SIGNAL_3 -> { rocrailSignal(state, typ == RocrailPlan.SIGNAL_3); true }
            typ == RocrailPlan.CS3_SIGNAL_2 || typ == RocrailPlan.CS3_SIGNAL_3 ->
                { rocrailSignal(state, typ == RocrailPlan.CS3_SIGNAL_3, lower = true); true }
            typ == RocrailPlan.CS3_SIGNAL_4 || typ == RocrailPlan.CS3_SIGNAL_4F -> { rasterSignal4(state, lower = true); true }
            typ == RocrailPlan.SIGNAL_4 || typ == RocrailPlan.SIGNAL_4F -> { rasterSignal4(state, lower = false); true }
            typ == RocrailPlan.TURNTABLE -> { turntable(0); true }
            typ == RocrailPlan.Y_TURNOUT -> { rasterY(state); true }
            typ == RocrailPlan.THREE_WAY -> { rasterThreeWay(state); true }
            typ == RocrailPlan.UNCOUPLER -> { rasterUncoupler(state); true }
            typ == RocrailPlan.SCISSORS -> { rasterScissors(state); true }
            typ == RocrailPlan.TUNNEL -> { rasterTunnel(); true }
            typ == RocrailPlan.BRIDGE -> { rasterBridge(); true }
            typ == RocrailPlan.LINK -> { rasterLink(); true }
            typ == RocrailPlan.TURNTABLE_EXIT -> { rasterTurntableExit(); true }
            typ == RocrailPlan.TEXT -> true
            typ == RocrailPlan.DKW2_RIGHT || typ == RocrailPlan.DKW2_LEFT -> { rasterSlip2(state, typ == RocrailPlan.DKW2_RIGHT); true }
            typ == RocrailPlan.BUFFER -> { rocrailBuffer(); true }
            typ.startsWith("entkupplungsgleis") -> { uncoupler(state); true }
            typ.contains("vorsignal") -> { distantSignal(state); true }
            typ.contains("formsignal") -> { semaphore(typ, state); true }
            typ == "abfahrtsignal" -> { singleLed(OWN_GREEN, state); true }
            typ == "wartesignal" -> { singleLed(OWN_ORANGE, state); true }
            typ == "ueberwachungs_signal" -> { singleLed(OWN_YELLOW, state); true }
            typ.contains("lichtsignal") -> {
                lightSignal(typ, state); true
            }
            typ.startsWith("signallampe") || typ == "profi_signallampe_4" -> { signalLamp(typ, state); true }
            typ.startsWith("licht") -> { lamp(state); true }
            typ == "std_rot" -> { button(OWN_RED, true); true }
            typ == "std_gruen" -> { button(OWN_GREEN, true); true }
            typ == "k84_doppelausgang" -> { doubleOutput(state); true }
            typ == "std_rot_gruen" || typ.startsWith("k84") || typ == "keyboard_16" -> { redGreen(state); true }
            typ.startsWith("s88") -> { contact(state); true }
            typ == "gleisverweis" -> { arrow(); true }
            typ == "gleisende" -> { bufferStop(); true }
            typ == "gleistunnel" || typ == "pulttunnel" -> { tunnel(); true }
            typ == "schranke" -> { barrier(state); true }
            typ == "andreas" -> { crossbuck(state); true }
            typ.contains("drehscheibe") || typ.startsWith("ds_") -> { turntable(state); true }
            typ == "schiebebuehne" -> { transferTable(state); true }
            typ.startsWith("sound") -> { speaker(typ, state); true }
            typ == "gleisdummy" -> { placeholder(); true }
            typ == "ereignisverweis" -> { eventLink(); true }
            typ == "freitext" -> { text(); true }
            typ.startsWith("andock") || typ == "handbetrieb_artikel" -> true
            typ == "uhrelement" -> { clock(); true }
            typ == "webcamelement" -> { camera(); true }
            typ == "gleisbruecke" -> { bridge(); true }
            typ == "gleisverlauf" -> { line(Offset(35f, 26f), Offset(35f, 44f), OWN_TRACK); true }
            typ == "gleisbruecke_mitte" -> { bridgeMiddle(); true }
            typ == "pultunterfuehrung" -> { deskArcs(vertical = false); true }
            typ == "pultbruecke" -> { deskArcs(vertical = true); true }
            typ == "decoder_m" -> { decoder(); true }
            typ == "adresse_unbelegt" -> { redGreen(state); true }
            typ == "adresse_unbelegt_rot" -> { button(OWN_RED, true); true }
            typ == "adresse_unbelegt_gruen" -> { button(OWN_GREEN, true); true }
            else -> false
        }
    }
    return drawn
}

private fun DrawScope.line(a: Offset, b: Offset, c: Color, w: Float = W) = drawLine(c, a, b, w, StrokeCap.Round)

private fun DrawScope.curve(a: Offset, ctrl: Offset, b: Offset, c: Color, w: Float = W) {
    drawPath(Path().apply { moveTo(a.x, a.y); quadraticBezierTo(ctrl.x, ctrl.y, b.x, b.y) }, c, style = Stroke(w, cap = StrokeCap.Round))
}

// Turnout: straight (35,62)-(35,8), branch from (35,46) to (49,12) right or (21,12) left (CS3 anchors (0,±28),
// (∓14,23)); state 0 = red = diverging, 1 = green = straight.
private fun DrawScope.turnout(state: Int, right: Boolean) {
    val end = if (right) Offset(49f, 12f) else Offset(21f, 12f)
    val straight = state == 1
    line(Offset(35f, 62f), Offset(35f, 8f), if (straight) OWN_GREEN else OWN_LIGHT)
    curve(Offset(35f, 46f), Offset(35f, 28f), end, if (straight) OWN_LIGHT else OWN_RED)
    line(Offset(35f, 62f), Offset(35f, 46f), if (straight) OWN_GREEN else OWN_RED)
}

private fun DrawScope.yTurnout(state: Int) {
    val left = state == 1
    curve(Offset(35f, 46f), Offset(35f, 28f), Offset(49f, 12f), if (left) OWN_LIGHT else OWN_RED)
    curve(Offset(35f, 46f), Offset(35f, 28f), Offset(21f, 12f), if (left) OWN_GREEN else OWN_LIGHT)
    line(Offset(35f, 62f), Offset(35f, 46f), if (left) OWN_GREEN else OWN_RED)
}

// three-way turnout as the CS3 positions (preview 19.11.2026): 0 left red, 1 straight green, 2 right red
private fun DrawScope.threeWay(state: Int) {
    line(Offset(35f, 62f), Offset(35f, 8f), if (state == 1) OWN_GREEN else OWN_LIGHT)
    curve(Offset(35f, 46f), Offset(35f, 28f), Offset(21f, 12f), if (state == 0) OWN_RED else OWN_LIGHT)
    curve(Offset(35f, 46f), Offset(35f, 28f), Offset(49f, 12f), if (state == 2) OWN_RED else OWN_LIGHT)
    line(Offset(35f, 62f), Offset(35f, 46f), if (state == 1) OWN_GREEN else OWN_RED)
}

// double slip, ends (28,60)/(28,10)/(42,60)/(42,10): the two diagonals are the straight ways (green), the two arcs
// the diverging ways (red). Two drives as the CS3 positions: 0 diagonal "/", 1 diagonal "\", 2 arc right, 3 arc left.
private fun DrawScope.doubleSlip(state: Int) {
    slipParts(
        listOf(
            { c: Color -> line(Offset(28f, 60f), Offset(42f, 10f), c) } to (if (state == 0) OWN_GREEN else null),
            { c: Color -> line(Offset(42f, 60f), Offset(28f, 10f), c) } to (if (state == 1) OWN_GREEN else null),
            { c: Color -> curve(Offset(42f, 60f), Offset(48f, 35f), Offset(42f, 10f), c) } to (if (state == 2) OWN_RED else null),
            { c: Color -> curve(Offset(28f, 60f), Offset(22f, 35f), Offset(28f, 10f), c) } to (if (state == 3) OWN_RED else null),
        )
    )
}

// double slip with one drive: 0 both arcs red, 1 both diagonals green (CS3 positions)
private fun DrawScope.doubleSlipOneDrive(state: Int) {
    val straight = state == 1
    slipParts(
        listOf(
            { c: Color -> line(Offset(28f, 60f), Offset(42f, 10f), c) } to (if (straight) OWN_GREEN else null),
            { c: Color -> line(Offset(42f, 60f), Offset(28f, 10f), c) } to (if (straight) OWN_GREEN else null),
            { c: Color -> curve(Offset(42f, 60f), Offset(36f, 35f), Offset(42f, 10f), c) } to (if (straight) null else OWN_RED),
            { c: Color -> curve(Offset(28f, 60f), Offset(34f, 35f), Offset(28f, 10f), c) } to (if (straight) null else OWN_RED),
        )
    )
}

// inactive parts first, the set route last so it lies on top and stays fully visible
private fun slipParts(parts: List<Pair<(Color) -> Unit, Color?>>) {
    for ((draw, c) in parts) if (c == null) draw(OWN_LIGHT)
    for ((draw, c) in parts) if (c != null) draw(c)
}

// uncoupler: horizontal track (14,35)-(56,35) (CS3 anchors ±21), magnet in the middle, yellow while active
private fun DrawScope.uncoupler(state: Int) {
    line(Offset(12f, 35f), Offset(58f, 35f), OWN_TRACK)
    drawRoundRect(if (state > 0) OWN_YELLOW else OWN_OFF, Offset(26f, 27f), Size(18f, 16f), CornerRadius(3f))
}

private fun DrawScope.head(x: Float, y: Float, w: Float, h: Float) {
    line(Offset(35f, y + h), Offset(35f, 64f), OWN_TRACK, 4f)
    drawRoundRect(OWN_HOUSING, Offset(x, y), Size(w, h), CornerRadius(6f))
}

private fun DrawScope.lamp(c: Offset, color: Color, on: Boolean, r: Float = 5f) =
    drawCircle(if (on) color else OWN_OFF, r, c)

// light signal: lamps red, green, yellow (bottom), white (Sh1, two small ones). Aspects by CS3 position order:
// HP012_SH01 0 Hp0, 1 Hp1, 2 Sh1, 3 Hp2; HP012 0 Hp0, 1 Hp1, 2 Hp2; HP01/HP02 0 Hp0, 1 Hp1/Hp2; SH01 0 Sh0, 1 Sh1.
private fun DrawScope.lightSignal(typ: String, state: Int) {
    if (typ.endsWith("SH01") && !typ.contains("HP")) {
        head(22f, 18f, 26f, 22f)
        lamp(Offset(29f, 25f), if (state == 1) OWN_WHITE else OWN_RED, true, 4f)
        lamp(Offset(41f, 33f), if (state == 1) OWN_WHITE else OWN_RED, true, 4f)
        return
    }
    val aspect = when {
        typ.contains("HP012_SH01") -> listOf("Hp0", "Hp1", "Sh1", "Hp2").getOrElse(state) { "Hp0" }
        typ.contains("HP012") -> listOf("Hp0", "Hp1", "Hp2").getOrElse(state) { "Hp0" }
        typ.contains("HP02") -> if (state == 1) "Hp2" else "Hp0"
        else -> if (state == 1) "Hp1" else "Hp0"
    }
    head(24f, 6f, 22f, 46f)
    lamp(Offset(35f, 15f), OWN_RED, aspect == "Hp0" || aspect == "Sh1")
    lamp(Offset(35f, 28f), OWN_GREEN, aspect == "Hp1" || aspect == "Hp2")
    lamp(Offset(35f, 41f), OWN_YELLOW, aspect == "Hp2")
    if (typ.contains("SH01")) {
        lamp(Offset(29f, 49f), OWN_WHITE, aspect == "Sh1", 2.5f)
        lamp(Offset(41f, 23f), OWN_WHITE, aspect == "Sh1", 2.5f)
    }
}

// distant signal: two yellow / two green lamps diagonal (Vr0 yellow-yellow, Vr1 green-green, Vr2 green-yellow)
private fun DrawScope.distantSignal(state: Int) {
    head(20f, 12f, 30f, 30f)
    val (a, b) = when (state) {
        1 -> OWN_GREEN to OWN_GREEN
        2 -> OWN_GREEN to OWN_YELLOW
        else -> OWN_YELLOW to OWN_YELLOW
    }
    lamp(Offset(41f, 20f), a, true)
    lamp(Offset(29f, 34f), b, true)
}

// semaphore: mast and arm(s); Hp0 arm horizontal, Hp1 raised, Hp2 second arm raised as well; Sh disc for SH01
private fun DrawScope.semaphore(typ: String, state: Int) {
    line(Offset(35f, 20f), Offset(35f, 60f), OWN_HOUSING, 4f)
    if (typ.endsWith("SH01") && !typ.contains("HP")) {
        drawCircle(OWN_WHITE, 9f, Offset(35f, 40f))
        line(Offset(28f, if (state == 1) 47f else 40f), Offset(42f, if (state == 1) 33f else 40f), OWN_HOUSING, 4f)
        return
    }
    // pivots low enough that a raised arm (45 degrees) stays inside the box (preview 19.11.2026)
    // HP012_SH01 positions 0 Hp0, 1 Hp1, 2 Sh1 (arm down), 3 Hp2
    val raised = if (typ.contains("HP012_SH01")) state == 1 || state == 3 else state >= 1
    rotate(if (raised) -45f else 0f, Offset(35f, 26f)) {
        line(Offset(35f, 26f), Offset(56f, 26f), OWN_RED, 6f)
        line(Offset(49f, 26f), Offset(54f, 26f), OWN_WHITE, 4f)
    }
    if (typ.contains("HP012") || typ.contains("HP02")) {
        val second = (typ.contains("HP012_SH01") && state == 3) || (!typ.contains("SH01") && state == 2) || (typ.contains("HP02") && state == 1)
        rotate(if (second) -45f else 0f, Offset(35f, 40f)) {
            line(Offset(35f, 40f), Offset(56f, 40f), OWN_RED, 6f)
            line(Offset(49f, 40f), Offset(54f, 40f), OWN_WHITE, 4f)
        }
    }
}

// abfahrtsignal, wartesignal, ueberwachungs_signal: one centred LED, position 1 lit
private fun DrawScope.singleLed(c: Color, state: Int) {
    head(25f, 20f, 20f, 22f)
    lamp(Offset(35f, 31f), c, state == 1, 6f)
}

private fun DrawScope.signalLamp(typ: String, state: Int) {
    val c = when {
        typ.endsWith("_rt") -> OWN_RED
        typ.endsWith("_gn") -> OWN_GREEN
        typ.endsWith("_bl") -> Color(0xFF1E88E5)
        typ.startsWith("profi") && state == 1 -> OWN_RED
        typ.startsWith("profi") && state == 2 -> OWN_GREEN
        else -> OWN_YELLOW
    }
    head(25f, 20f, 20f, 22f)
    lamp(Offset(35f, 31f), c, state > 0, 6f)
}

private fun DrawScope.lamp(state: Int) {
    line(Offset(35f, 28f), Offset(35f, 64f), OWN_HOUSING, 4f)
    line(Offset(35f, 16f), Offset(35f, 28f), OWN_HOUSING, 3f)
    drawCircle(if (state > 0) OWN_YELLOW else OWN_OFF, 10f, Offset(35f, 16f))
}

private fun DrawScope.button(c: Color, on: Boolean) {
    drawCircle(OWN_HOUSING, 18f, Offset(35f, 35f))
    drawCircle(if (on) c else OWN_OFF, 13f, Offset(35f, 35f))
}

private fun DrawScope.redGreen(state: Int) {
    drawRoundRect(OWN_HOUSING, Offset(10f, 20f), Size(50f, 30f), CornerRadius(6f))
    drawRoundRect(if (state == 0) OWN_RED else OWN_OFF, Offset(14f, 24f), Size(19f, 22f), CornerRadius(4f))
    drawRoundRect(if (state == 1) OWN_GREEN else OWN_OFF, Offset(37f, 24f), Size(19f, 22f), CornerRadius(4f))
}

// k84 double output (CS3 positions 0 stop, 1 left, 2 stop, 3 right): red bar on stop, green arrow on the way
private fun DrawScope.doubleOutput(state: Int) {
    if (state % 2 == 0) {
        drawRoundRect(OWN_RED, Offset(14f, 27f), Size(42f, 16f), CornerRadius(4f))
        return
    }
    val left = state == 1
    val tip = if (left) 12f else 58f
    val base = if (left) 30f else 40f
    line(Offset(if (left) 58f else 12f, 35f), Offset(base, 35f), OWN_GREEN, 8f)
    drawPath(Path().apply { moveTo(tip, 35f); lineTo(base, 21f); lineTo(base, 49f); close() }, OWN_GREEN)
}

// s88 contact: horizontal track with a contact plate, orange while occupied
private fun DrawScope.contact(state: Int) {
    line(Offset(10f, 35f), Offset(60f, 35f), OWN_TRACK)
    drawRoundRect(if (state > 0) Color(0xFFFB8C00) else OWN_OFF, Offset(27f, 28f), Size(16f, 14f), CornerRadius(2f))
}

private fun DrawScope.arrow() {
    line(Offset(14f, 35f), Offset(50f, 35f), OWN_TRACK)
    drawPath(Path().apply { moveTo(46f, 22f); lineTo(60f, 35f); lineTo(46f, 48f); close() }, OWN_TRACK)
}

private fun DrawScope.bufferStop() {
    line(Offset(35f, 64f), Offset(35f, 26f), OWN_TRACK)
    line(Offset(22f, 24f), Offset(48f, 24f), OWN_RED, 6f)
}

private fun DrawScope.tunnel() {
    line(Offset(35f, 64f), Offset(35f, 6f), OWN_TRACK)
    drawArc(OWN_HOUSING, 180f, 180f, false, Offset(18f, 22f), Size(34f, 30f), style = Stroke(5f))
}

private fun DrawScope.barrier(state: Int) {
    drawRect(OWN_HOUSING, Offset(12f, 44f), Size(8f, 18f))
    val closed = state == 0
    rotate(if (closed) 0f else -70f, Offset(16f, 44f)) {
        line(Offset(16f, 44f), Offset(62f, 44f), OWN_RED, 6f)
        line(Offset(30f, 44f), Offset(36f, 44f), OWN_WHITE, 4f)
        line(Offset(46f, 44f), Offset(52f, 44f), OWN_WHITE, 4f)
    }
}

// crossbuck with warning light: position 0 light on (red), position 1 off
private fun DrawScope.crossbuck(state: Int) {
    line(Offset(35f, 30f), Offset(35f, 64f), OWN_HOUSING, 4f)
    line(Offset(18f, 12f), Offset(52f, 34f), OWN_RED, 6f)
    line(Offset(52f, 12f), Offset(18f, 34f), OWN_RED, 6f)
    drawCircle(OWN_HOUSING, 8f, Offset(35f, 46f))
    lamp(Offset(35f, 46f), OWN_RED, state == 0, 5.5f)
}

private fun DrawScope.turntable(state: Int) {
    drawCircle(OWN_HOUSING, 26f, Offset(35f, 35f), style = Stroke(4f))
    rotate(state * 15f, Offset(35f, 35f)) { line(Offset(35f, 11f), Offset(35f, 59f), OWN_TRACK) }
}

private fun DrawScope.transferTable(state: Int) {
    drawRect(OWN_HOUSING, Offset(12f, 10f), Size(46f, 50f), style = Stroke(4f))
    val y = 18f + state * 11f
    line(Offset(12f, y), Offset(58f, y), OWN_TRACK)
}

// scissors crossing (hosentraeger): tracks at x 22 and 48 (CS3 anchors (±13,±27)); 0 crossing set (red), 1 straight
// (green)
private fun DrawScope.scissors(state: Int) {
    val straight = state == 1
    slipParts(
        listOf(
            { c: Color -> line(Offset(22f, 62f), Offset(22f, 8f), c) } to (if (straight) OWN_GREEN else null),
            { c: Color -> line(Offset(48f, 62f), Offset(48f, 8f), c) } to (if (straight) OWN_GREEN else null),
            { c: Color -> line(Offset(22f, 62f), Offset(48f, 8f), c) } to (if (straight) null else OWN_RED),
            { c: Color -> line(Offset(48f, 62f), Offset(22f, 8f), c) } to (if (straight) null else OWN_RED),
        )
    )
}

// double crossover (doppelweiche, one position): two parallel tracks joined by a red S, top-left to bottom-right
// for links, mirrored for rechts
private fun DrawScope.crossover(left: Boolean) {
    line(Offset(24f, 62f), Offset(24f, 8f), OWN_LIGHT)
    line(Offset(46f, 62f), Offset(46f, 8f), OWN_LIGHT)
    val top = if (left) 24f else 46f
    val bottom = if (left) 46f else 24f
    drawPath(
        Path().apply { moveTo(top, 10f); cubicTo(top, 35f, bottom, 35f, bottom, 60f) },
        OWN_RED, style = Stroke(W, cap = StrokeCap.Round),
    )
}

// sound: loudspeaker; sound_betrieb with waves while on, sound_warn as horn
private fun DrawScope.speaker(typ: String, state: Int) {
    if (typ == "sound_warn") {
        drawRect(OWN_HOUSING, Offset(14f, 30f), Size(12f, 12f))
        drawPath(Path().apply { moveTo(26f, 32f); lineTo(56f, 22f); lineTo(56f, 50f); lineTo(26f, 40f); close() }, OWN_HOUSING)
        return
    }
    drawRect(OWN_HOUSING, Offset(14f, 28f), Size(10f, 14f))
    drawPath(Path().apply { moveTo(24f, 28f); lineTo(38f, 16f); lineTo(38f, 54f); lineTo(24f, 42f); close() }, OWN_HOUSING)
    if (typ == "sound_betrieb" && state > 0) {
        drawArc(OWN_GREEN, -45f, 90f, false, Offset(34f, 25f), Size(16f, 20f), style = Stroke(4f, cap = StrokeCap.Round))
        drawArc(OWN_GREEN, -45f, 90f, false, Offset(34f, 17f), Size(26f, 36f), style = Stroke(4f, cap = StrokeCap.Round))
    }
}

private fun DrawScope.placeholder() {
    drawRoundRect(
        OWN_LIGHT, Offset(14f, 14f), Size(42f, 42f), CornerRadius(6f),
        style = Stroke(3f, pathEffect = androidx.compose.ui.graphics.PathEffect.dashPathEffect(floatArrayOf(6f, 5f))),
    )
}

// event link: track bending to a raised end with a bar, like a jump to an event
private fun DrawScope.eventLink() {
    drawPath(
        Path().apply { moveTo(12f, 52f); lineTo(26f, 52f); cubicTo(36f, 52f, 34f, 18f, 46f, 18f); lineTo(56f, 18f) },
        OWN_TRACK, style = Stroke(5f, cap = StrokeCap.Round),
    )
    line(Offset(58f, 10f), Offset(58f, 26f), OWN_TRACK, 5f)
}

private fun DrawScope.text() {
    for (y in listOf(20f, 30f, 40f, 50f)) line(Offset(14f, y), Offset(if (y == 50f) 40f else 56f, y), OWN_TRACK, 4f)
}

private fun DrawScope.clock() {
    drawCircle(OWN_TRACK, 22f, Offset(35f, 35f), style = Stroke(5f))
    line(Offset(35f, 35f), Offset(35f, 21f), OWN_TRACK, 4f)
    line(Offset(35f, 35f), Offset(45f, 40f), OWN_TRACK, 4f)
}

private fun DrawScope.camera() {
    drawRoundRect(OWN_TRACK, Offset(12f, 24f), Size(34f, 24f), CornerRadius(4f))
    drawPath(Path().apply { moveTo(46f, 30f); lineTo(60f, 22f); lineTo(60f, 50f); lineTo(46f, 42f); close() }, OWN_TRACK)
    drawCircle(OWN_WHITE, 5f, Offset(22f, 36f))
}

// bridge: track (CS3 anchors (0,28)/(0,-27)) with railings that open out at both ends
private fun DrawScope.bridge() {
    line(Offset(35f, 63f), Offset(35f, 8f), OWN_TRACK)
    for (x in listOf(24f, 46f)) {
        val out = if (x < 35f) -6f else 6f
        drawPath(
            Path().apply { moveTo(x + out, 10f); lineTo(x, 20f); lineTo(x, 50f); lineTo(x + out, 60f) },
            OWN_HOUSING, style = Stroke(3f, cap = StrokeCap.Round),
        )
    }
}

private fun DrawScope.bridgeMiddle() {
    line(Offset(35f, 64f), Offset(35f, 6f), OWN_TRACK)
    line(Offset(24f, 64f), Offset(24f, 6f), OWN_HOUSING, 3f)
    line(Offset(46f, 64f), Offset(46f, 6f), OWN_HOUSING, 3f)
}

// desk underpass / bridge: two facing arcs, horizontal (underpass) or vertical (bridge)
private fun DrawScope.deskArcs(vertical: Boolean) {
    val st = Stroke(5f, cap = StrokeCap.Round)
    if (vertical) {
        drawArc(OWN_TRACK, -60f, 120f, false, Offset(-4f, 12f), Size(36f, 46f), style = st)
        drawArc(OWN_TRACK, 120f, 120f, false, Offset(38f, 12f), Size(36f, 46f), style = st)
    } else {
        drawArc(OWN_TRACK, 30f, 120f, false, Offset(12f, -4f), Size(46f, 36f), style = st)
        drawArc(OWN_TRACK, 210f, 120f, false, Offset(12f, 38f), Size(46f, 36f), style = st)
    }
}

// decoder module: housing with a green label strip and a row of terminals
private fun DrawScope.decoder() {
    drawRoundRect(OWN_LIGHT, Offset(8f, 18f), Size(54f, 34f), CornerRadius(3f))
    drawRect(OWN_GREEN, Offset(8f, 18f), Size(54f, 9f))
    for (i in 0 until 6) drawRect(OWN_HOUSING, Offset(12f + i * 8.5f, 44f), Size(5f, 5f))
}

// Rocrail turnout (RocrailPlan): straight left-right through the grid cell (track ends at 7 and 63), the branch from
// the entry end (right turnout: left, left turnout: right) straight to the middle of the bottom edge (user 23.11.2026:
// slopes as Y and three-way turnout instead of curves); 0 red = branch, 1 green = straight; the set way drawn last.
private fun DrawScope.rocrailTurnout(state: Int, right: Boolean) {
    val straight = state == 1
    val entry = if (right) 7f else 63f
    slipParts(
        listOf(
            { c: Color -> line(Offset(7f, 35f), Offset(63f, 35f), c) } to (if (straight) OWN_GREEN else null),
            { c: Color -> line(Offset(entry, 35f), Offset(35f, 63f), c) } to (if (straight) null else OWN_RED),
        )
    )
}

// Rocrail double slip over two grid cells (centre between them, cells at x 7 and 63): straight through both and the
// diagonal (right "/" from the first cell's bottom to the second cell's top, left "\\" the other way); 1 green =
// straight ways, 0 red = slip curves.
private fun DrawScope.rocrailSlip(state: Int, right: Boolean) {
    val straight = state == 1
    val (d1, d2) = if (right) Offset(7f, 63f) to Offset(63f, 7f) else Offset(7f, 7f) to Offset(63f, 63f)
    slipParts(
        listOf(
            { c: Color -> line(Offset(-21f, 35f), Offset(91f, 35f), c) } to (if (straight) OWN_GREEN else null),
            { c: Color -> line(d1, d2, c) } to (if (straight) OWN_GREEN else null),
            { c: Color -> curve(Offset(-21f, 35f), Offset(35f, 35f), d2, c) } to (if (straight) null else OWN_RED),
            { c: Color -> curve(d1, Offset(35f, 35f), Offset(91f, 35f), c) } to (if (straight) null else OWN_RED),
        )
    )
}

// Raster Y turnout (CS3 Gleisraster, as the CS3 draws it 23.11.2026): from the middle of the bottom edge straight to the
// middle of the left and the right edge ("V"); as the Gleisbild symbol 1 green = left, 0 red = right.
private fun DrawScope.rasterY(state: Int) {
    val left = state == 1
    slipParts(
        listOf(
            { c: Color -> line(Offset(35f, 63f), Offset(7f, 35f), c) } to (if (left) OWN_GREEN else null),
            { c: Color -> line(Offset(35f, 63f), Offset(63f, 35f), c) } to (if (left) null else OWN_RED),
        )
    )
}

// Raster three-way turnout: from the middle of the bottom edge straight to the top and to the middle of the left and
// the right edge; as the Gleisbild symbol 0 red = left, 1 green = straight, 2 red = right.
private fun DrawScope.rasterThreeWay(state: Int) {
    slipParts(
        listOf(
            { c: Color -> line(Offset(35f, 63f), Offset(35f, 7f), c) } to (if (state == 1) OWN_GREEN else null),
            { c: Color -> line(Offset(35f, 63f), Offset(7f, 35f), c) } to (if (state == 0) OWN_RED else null),
            { c: Color -> line(Offset(35f, 63f), Offset(63f, 35f), c) } to (if (state == 2) OWN_RED else null),
        )
    )
}

// Exit of a turntable in the raster: a small box for the turntable name (number below as its own text element).
private fun DrawScope.rasterTurntableExit() {
    drawRoundRect(Color.White, Offset(12f, 24f), Size(46f, 22f), CornerRadius(3f))
    drawRoundRect(OWN_HOUSING, Offset(12f, 24f), Size(46f, 22f), CornerRadius(3f), style = Stroke(2f))
}

// Raster uncoupler: straight track through the cell, magnet in the middle, yellow while active.
private fun DrawScope.rasterUncoupler(state: Int) {
    line(Offset(7f, 35f), Offset(63f, 35f), OWN_TRACK)
    drawRoundRect(if (state > 0) OWN_YELLOW else OWN_OFF, Offset(26f, 27f), Size(18f, 16f), CornerRadius(3f))
}

// Raster scissors crossing over two cells (centre between them): two straight tracks at the cell edges 7 and 63,
// crossed by two diagonals; as the Gleisbild symbol 1 green = straight, 0 red = crossing.
private fun DrawScope.rasterScissors(state: Int) {
    val straight = state == 1
    slipParts(
        listOf(
            { c: Color -> line(Offset(7f, 7f), Offset(63f, 7f), c) } to (if (straight) OWN_GREEN else null),
            { c: Color -> line(Offset(7f, 63f), Offset(63f, 63f), c) } to (if (straight) OWN_GREEN else null),
            { c: Color -> line(Offset(7f, 63f), Offset(63f, 7f), c) } to (if (straight) null else OWN_RED),
            { c: Color -> line(Offset(7f, 7f), Offset(63f, 63f), c) } to (if (straight) null else OWN_RED),
        )
    )
}

// Raster tunnel: the track is a plan line, the tube drawn around it.
private fun DrawScope.rasterTunnel() {
    drawRoundRect(OWN_HOUSING, Offset(12f, 22f), Size(46f, 26f), CornerRadius(8f), style = Stroke(3f))
}

// Raster bridge: the track is a plan line, railings on both sides with the ends turned outwards.
private fun DrawScope.rasterBridge() {
    line(Offset(14f, 24f), Offset(56f, 24f), OWN_HOUSING, 3f)
    line(Offset(14f, 46f), Offset(56f, 46f), OWN_HOUSING, 3f)
    line(Offset(14f, 24f), Offset(8f, 18f), OWN_HOUSING, 3f)
    line(Offset(56f, 24f), Offset(62f, 18f), OWN_HOUSING, 3f)
    line(Offset(14f, 46f), Offset(8f, 52f), OWN_HOUSING, 3f)
    line(Offset(56f, 46f), Offset(62f, 52f), OWN_HOUSING, 3f)
}

// Raster link to another plan (Gleisverweis, or a track leading into another plan): a box for the plan name.
private fun DrawScope.rasterLink() {
    drawRoundRect(Color.White, Offset(-14f, 22f), Size(98f, 26f), CornerRadius(4f))
    drawRoundRect(OWN_HOUSING, Offset(-14f, 22f), Size(98f, 26f), CornerRadius(4f), style = Stroke(2.5f))
}

// Raster double slip with two drives (geometry as rocrailSlip), CS3 positions (01.12.2026, W 5): 0 green = diagonal,
// 1 green = straight, 2 red = from the left end of the straight to the right end of the diagonal (rechts abbiegend),
// 3 red = from the left end of the diagonal to the right end of the straight (links abbiegend).
private fun DrawScope.rasterSlip2(state: Int, right: Boolean) {
    val (d1, d2) = if (right) Offset(7f, 63f) to Offset(63f, 7f) else Offset(7f, 7f) to Offset(63f, 63f)
    slipParts(
        listOf(
            { c: Color -> line(Offset(-21f, 35f), Offset(91f, 35f), c) } to (if (state == 1) OWN_GREEN else null),
            { c: Color -> line(d1, d2, c) } to (if (state == 0) OWN_GREEN else null),
            { c: Color -> curve(Offset(-21f, 35f), Offset(35f, 35f), d2, c) } to (if (state == 2) OWN_RED else null),
            { c: Color -> curve(d1, Offset(35f, 35f), Offset(91f, 35f), c) } to (if (state == 3) OWN_RED else null),
        )
    )
}

// Level crossing (Rocrail accessory 10): road across the track, edged by two lines
private fun DrawScope.levelCrossing() {
    drawRect(OWN_LIGHT, Offset(21f, 7f), Size(28f, 56f))
    line(Offset(21f, 7f), Offset(21f, 63f), OWN_HOUSING, 3f)
    line(Offset(49f, 7f), Offset(49f, 63f), OWN_HOUSING, 3f)
    line(Offset(7f, 35f), Offset(63f, 35f), OWN_TRACK)
}

// Rocrail light signal (svg signalmain-2-r): lying beside the track (drawn by the plan) above it at 0 degrees, head with the lamps at the
// left, mast to the right; 0 red, 1 green, 2 (three aspects) green and yellow. lower: in the lower half of the cell
// (CS3 Gleisraster).
private fun DrawScope.rocrailSignal(state: Int, threeAspects: Boolean, lower: Boolean = false) {
    val top = if (lower) 46f else 11f
    val mid = top + 6.5f
    drawRoundRect(OWN_HOUSING, Offset(9f, top), Size(if (threeAspects) 32f else 24f, 13f), CornerRadius(5f))
    line(Offset(if (threeAspects) 41f else 33f, mid), Offset(58f, mid), OWN_HOUSING, 3f)
    line(Offset(58f, top), Offset(58f, top + 13f), OWN_HOUSING, 3f)
    lamp(Offset(16f, mid), OWN_RED, state == 0, 4f)
    lamp(Offset(26f, mid), OWN_GREEN, state == 1 || state == 2, 4f)
    if (threeAspects) lamp(Offset(35f, mid), OWN_YELLOW, state == 2, 4f)
}

// Multi-aspect signal of a CS3 Gleisraster (lower half of the cell like CS3_SIGNAL_2/3) or Rocrail plan (upper half): lamps red, green, yellow,
// white; CS3 positions 0 Hp0 red, 1 Hp1 green, 2 Sh1 red and white, 3 Hp2 green and yellow.
private fun DrawScope.rasterSignal4(state: Int, lower: Boolean) {
    val top = if (lower) 46f else 11f
    val mid = top + 6.5f
    drawRoundRect(OWN_HOUSING, Offset(8f, top), Size(42f, 13f), CornerRadius(5f))
    line(Offset(50f, mid), Offset(58f, mid), OWN_HOUSING, 3f)
    line(Offset(58f, top), Offset(58f, top + 13f), OWN_HOUSING, 3f)
    lamp(Offset(15f, mid), OWN_RED, state == 0 || state == 2, 4f)
    lamp(Offset(24f, mid), OWN_GREEN, state == 1 || state == 3, 4f)
    lamp(Offset(33f, mid), OWN_YELLOW, state == 3, 4f)
    lamp(Offset(42f, mid), Color.White, state == 2, 4f)
}

// Rocrail buffer stop (svg buffer): open to the left at 0 degrees, only the bar near the right edge (the track is a
// plan line, RocrailPlan.bufferTrack)
private fun DrawScope.rocrailBuffer() {
    line(Offset(58f, 23f), Offset(58f, 47f), OWN_HOUSING, 5f)
}
