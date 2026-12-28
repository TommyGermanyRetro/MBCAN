package de.mbcneo.android

import androidx.compose.foundation.Canvas
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.clickable
import androidx.compose.foundation.gestures.detectTapGestures
import androidx.compose.foundation.gestures.detectTransformGestures
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableFloatStateOf
import androidx.compose.runtime.mutableLongStateOf
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.Path
import androidx.compose.ui.graphics.drawscope.DrawScope
import androidx.compose.ui.graphics.drawscope.Stroke
import androidx.compose.ui.graphics.drawscope.rotate
import androidx.compose.ui.graphics.drawscope.translate
import androidx.compose.ui.graphics.drawscope.withTransform
import androidx.compose.ui.input.pointer.pointerInput
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import kotlin.math.abs
import kotlinx.coroutines.delay
import kotlinx.coroutines.launch

// Colours of the CS WebApp track layout (GleisbildRoute.jsx): route 8 px #C8C8C8; decoration 1 = 24 px #7A7A7A,
// 12 px white, 8 px #C8C8C8; decoration 2 = 8 px #7A7A7A. Plan background as the web app page #F5F5F5.
private val ROUTE = Color(0xFFC8C8C8)
private val ROUTE_DARK = Color(0xFF7A7A7A)
private val PLAN_BG = Color(0xFFF5F5F5)
private val LABEL = Color(0xFF000000)
private const val BOX = 70f
private const val MARGIN = 70f

@Composable
fun Gleisbild(m: DemoModel, modifier: Modifier) {
    val p = LocalPal.current
    val plans = m.shownPlans
    val index = m.gbPage.coerceIn(0, (plans.size - 1).coerceAtLeast(0))
    Column(modifier, verticalArrangement = Arrangement.spacedBy(8.dp)) {
        Row(verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.spacedBy(10.dp)) {
            T(m.layoutTitle, 16.sp, bold = true)
            // Gleisbild (free CS3 plan) or Gleisraster (CS3 "stellpult"), when the data hold both (user 22.11.2026)
            if (m.layoutChoice) {
                Row(Modifier.clip(RoundedCornerShape(8.dp)).border(1.dp, p.line, RoundedCornerShape(8.dp))) {
                    listOf(false to "Gleisbild", true to "Gleisraster").forEach { (raster, label) ->
                        val on = m.rasterView == raster
                        Box(
                            Modifier.background(if (on) p.accent else p.surface).clickable { m.chooseRasterView(raster) }
                                .padding(horizontal = 10.dp, vertical = 6.dp),
                        ) { T(label, 13.sp, if (on) Color.White else p.text, bold = on) }
                    }
                }
            }
            T(
                if (plans.isEmpty()) emptyHint(m)
                else "${sourceText(m)} · zwei Finger zoomen und verschieben · Doppeltippen passt ein",
                13.sp, p.muted, modifier = Modifier.weight(1f),
            )
            LayoutSourceBar(m)
            plans.forEachIndexed { i, plan ->
                Box(
                    Modifier.clip(RoundedCornerShape(16.dp)).background(if (index == i) p.surface2 else Color.Transparent)
                        .clickable { m.gbPage = i }.padding(horizontal = 14.dp, vertical = 6.dp),
                ) { T(plan.name, 14.sp, if (index == i) p.text else p.muted, bold = index == i) }
            }
        }
        val plan = plans.getOrNull(index)
        Box(
            Modifier.weight(1f).fillMaxWidth().clip(RoundedCornerShape(12.dp)).background(PLAN_BG)
                .border(1.dp, p.line, RoundedCornerShape(12.dp)),
        ) {
            if (plan != null) PlanView(m, plan)
        }
    }
}

@Composable
private fun PlanView(m: DemoModel, plan: LayoutPlan) {
    // scale 0 = fitted to the view (start and double tap)
    var scale by remember(plan) { mutableFloatStateOf(0f) }
    var offset by remember(plan) { mutableStateOf(Offset.Zero) }
    // a clock element shows the time of the device, ticking each second (CS3 plus 10.12.2026)
    val clock = plan.articles.any { it.typ == CLOCK }
    var now by remember { mutableLongStateOf(System.currentTimeMillis()) }
    LaunchedEffect(clock) {
        while (clock) {
            now = System.currentTimeMillis()
            delay(1000 - now % 1000)
        }
    }
    Canvas(
        Modifier.fillMaxSize()
            .pointerInput(plan) {
                detectTransformGestures { centroid, pan, zoom, _ ->
                    val fit = fit(plan, size.width.toFloat(), size.height.toFloat())
                    val current = if (scale == 0f) fit else scale
                    val next = (current * zoom).coerceIn(fit * 0.5f, fit * 8f)
                    offset = (offset - centroid) * (next / current) + centroid + pan
                    scale = next
                }
            }
            .pointerInput(plan) {
                // Plan point under a touch: inverse of the drawing transform below.
                fun hit(o: Offset): LayoutArticle? {
                    val s = if (scale == 0f) fit(plan, size.width.toFloat(), size.height.toFloat()) else scale
                    val x = (o.x - offset.x) / s - MARGIN / 2
                    val y = (o.y - offset.y) / s - MARGIN / 2
                    return plan.articles.filter { abs(it.x - x) <= BOX / 2 && abs(it.y - y) <= BOX / 2 }
                        .minByOrNull { (it.x - x) * (it.x - x) + (it.y - y) * (it.y - y) }
                }
                detectTapGestures(
                    onDoubleTap = {
                        scale = 0f
                        offset = Offset.Zero
                    },
                    onTap = { o -> hit(o)?.let { m.layoutTap(it) } },
                    // a taster is held as long as needed, so no info for it (user 18.11.2026)
                    // track constructions (no address, no link) have no info
                    onLongPress = { o ->
                        hit(o)?.takeIf { !m.layoutTaster(it) && (it.address > 0 || it.link != null || it.typ.startsWith("s88")) }
                            ?.let { m.dialog = Dlg.LayoutInfo(it) }
                    },
                    onPress = { o ->
                        val a = hit(o)?.takeIf { m.layoutTaster(it) }
                        if (a != null) {
                            m.layoutPress(a, true)
                            tryAwaitRelease()
                            m.layoutPress(a, false)
                        }
                    },
                )
            },
    ) {
        val s = if (scale == 0f) fit(plan, size.width, size.height) else scale
        withTransform({
            translate(offset.x, offset.y)
            scale(s, s, Offset.Zero)
            translate(MARGIN / 2, MARGIN / 2)
        }) {
            plan.routes.forEach { drawRoute(it) }
            plan.articles.forEach {
                when (it.typ) {
                    CLOCK -> drawClock(it, now)
                    FREE_TEXT -> drawFreeText(it)
                    else -> drawArticle(it, m.layoutState(it))
                }
            }
        }
    }
}

// Choice of the three-way turnout: links, gerade, rechts with the symbol of its type in that position (CS3 symbol
// when there, else the own one), the current position framed.
@Composable
fun LayoutThreeWayDialog(m: DemoModel, a: LayoutArticle) {
    val p = LocalPal.current
    val current = m.layoutState(a)
    T("${a.name} – Stellung wählen", 18.sp, bold = true)
    T("Adressen ${a.address} und ${a.address + 1} ${if (a.dcc) "DCC" else "MM"}", 12.sp, p.muted)
    // also the double slip with two drives and the signal with three aspects (01.12.2026): their CS3 positions
    val slip = m.layoutSlip(a)
    val signal3 = m.layoutSignal3(a)
    val double = m.layoutDoubleOutput(a)
    val csTyp = when {
        double -> AccessoryList.DOUBLE_OUTPUT
        slip -> AccessoryList.SLIP_TWO_DRIVES
        signal3 -> m.layoutCsTyp(a)
        else -> AccessoryList.THREE_WAY
    }
    val icon = (if (signal3) a.icon else "").ifEmpty { CsLayout.types[csTyp]?.icon.orEmpty() }
    val names = when {
        double -> listOf("aus", "links", "aus", "rechts")
        slip -> listOf("gerade /", "gerade \\", "rechts abbiegend", "links abbiegend")
        signal3 && (csTyp.contains("vorsignal") ||
            icon.isNotEmpty() && CsLayout.types.any { (t, v) -> t.contains("vorsignal") && v.icon == icon }) ->
            listOf("Vr0", "Vr1", "Vr2")
        signal3 -> listOf("Hp0", "Hp1", "Hp2")
        else -> listOf("links", "gerade", "rechts")
    }
    Row(horizontalArrangement = Arrangement.spacedBy(10.dp)) {
        names.forEachIndexed { k, name ->
            val lit = current == k
            val shape = RoundedCornerShape(12.dp)
            Column(
                Modifier.weight(1f).clip(shape).border(if (lit) 3.dp else 1.dp, if (lit) p.text else p.line, shape)
                    .clickable {
                        when {
                            double -> m.layoutSetDoubleOutput(a, k)
                            slip -> m.layoutSetSlip(a, k)
                            signal3 -> m.layoutSetSignal3(a, k)
                            else -> m.layoutSetThreeWay(a, k)
                        }
                        if (!m.layoutRecording()) m.dialog = null
                    },
                horizontalAlignment = Alignment.CenterHorizontally,
            ) {
                val key = "mag_%s_%02d".format(icon, k)
                if (Cs3Symbols[key] != null) Cs3Icon(key, p.text, Modifier.size(56.dp))
                else Canvas(Modifier.size(56.dp)) { drawOwnArticle(csTyp, k, size.width) }
                T(name, 15.sp, bold = true, modifier = Modifier.padding(6.dp))
            }
        }
    }
    Row { Box(Modifier.weight(1f)); SmallBtn("Schließen") { m.dialog = null } }
}

// Choice of the multi-aspect signal: colours as the Stellpult keys (Hp0 red, Hp1 green, Sh1 red/white, Hp2
// green/yellow), the current aspect framed.
@Composable
fun LayoutSignalDialog(m: DemoModel, a: LayoutArticle) {
    val p = LocalPal.current
    val current = m.layoutState(a)
    val lamp = a.typ == AccessoryList.PROFI_LAMP_FOUR
    T("${a.name} – ${if (lamp) "Stellung" else "Signalbild"} wählen", 18.sp, bold = true)
    T("Adressen ${a.address} und ${a.address + 1} ${if (a.dcc) "DCC" else "MM"}", 12.sp, p.muted)
    Row(horizontalArrangement = Arrangement.spacedBy(10.dp)) {
        (if (lamp) LAMP_ASPECTS else CS_ASPECTS).forEachIndexed { k, name ->
            val colors = when {
                lamp -> listOf(listOf(Color(0xFFB3B3B3), p.red, p.green, p.yellow)[k])
                k == 0 -> listOf(p.red)
                k == 1 -> listOf(p.green)
                k == 2 -> listOf(p.red, Color.White)
                else -> listOf(p.green, p.yellow)
            }
            val lit = current == k
            val shape = RoundedCornerShape(12.dp)
            Column(
                Modifier.weight(1f).clip(shape).border(if (lit) 3.dp else 1.dp, if (lit) p.text else p.line, shape)
                    .clickable {
                        m.layoutSetSignal(a, k)
                        if (!m.layoutRecording()) m.dialog = null
                    },
                horizontalAlignment = Alignment.CenterHorizontally,
            ) {
                Row(Modifier.fillMaxWidth().height(56.dp)) {
                    colors.forEach { c -> Box(Modifier.weight(1f).fillMaxSize().background(c)) }
                }
                T(name, 15.sp, bold = true, modifier = Modifier.padding(6.dp))
            }
        }
    }
    Row { Box(Modifier.weight(1f)); SmallBtn("Schließen") { m.dialog = null } }
}

// Red/green keys of an article during a Memory recording: every press is one step, the same key again lengthens
// the switching time as in the Stellpult; the steps of the recording are shown above.
@Composable
fun LayoutKeysDialog(m: DemoModel, a: LayoutArticle) {
    val p = LocalPal.current
    T("${a.name} – Aufnahme", 18.sp, bold = true)
    T("Adresse ${a.address} ${if (a.dcc) "DCC" else "MM"} · dieselbe Taste mehrmals = längere Schaltzeit", 12.sp, p.muted)
    m.recRoute?.let { Chips(m.memEntries(m.memGroup, it).map { e -> m.stepOf(e) }) }
    Row(horizontalArrangement = Arrangement.spacedBy(10.dp)) {
        listOf(false to p.red, true to p.green).forEach { (green, c) ->
            Box(
                Modifier.weight(1f).height(64.dp).clip(RoundedCornerShape(12.dp)).background(c)
                    .clickable { m.layoutKey(a, green) },
            )
        }
    }
    Row { Box(Modifier.weight(1f)); SmallBtn("Fertig") { m.dialog = null } }
}

@Composable
fun LayoutInfoDialog(m: DemoModel, a: LayoutArticle) {
    val p = LocalPal.current
    T(a.name, 18.sp, bold = true)
    T(a.typ, 13.sp, p.muted)
    if (a.link != null) {
        T("Verweis auf Plan „${a.link}“", 15.sp)
    } else if (a.typ.startsWith("s88")) {
        T("s88: Gerät ${a.s88Device} → Kontakt ${a.s88Contact}", 15.sp)
    } else if (a.address > 0) {
        val adr = if (m.layoutSignal(a)) "Adressen ${a.address} und ${a.address + 1}" else "Adresse ${a.address}"
        val output = if (a.states == 1) (if (a.green) " · grüner Ausgang" else " · roter Ausgang") else ""
        T("$adr · ${if (a.dcc) "DCC" else "MM"}$output", 15.sp)
    } else {
        T("ohne Adresse", 15.sp)
    }
    Row { Box(Modifier.weight(1f)); SmallBtn("Schließen") { m.dialog = null } }
}

private fun fit(plan: LayoutPlan, width: Float, height: Float): Float =
    minOf(width / (plan.width + MARGIN), height / (plan.height + MARGIN)).coerceAtLeast(0.05f)

private fun DrawScope.drawRoute(route: LayoutRoute) {
    val q = route.points
    val path = Path().apply {
        moveTo(q[0], q[1])
        cubicTo(q[2], q[3], q[4], q[5], q[6], q[7])
    }
    when (route.decoration) {
        1 -> {
            drawPath(path, ROUTE_DARK, style = Stroke(24f))
            drawPath(path, Color.White, style = Stroke(12f))
            drawPath(path, ROUTE, style = Stroke(8f))
        }
        2 -> drawPath(path, ROUTE_DARK, style = Stroke(8f))
        else -> drawPath(path, ROUTE, style = Stroke(8f))
    }
}

// Article: magicon (own symbol when the CS3 one is missing, TODO 7.R1) in a 70 x 70 box centred on x, y and rotated; label Arial 10 at the place the CS3 screen
// shows it (CsLayout.labelPlacement).
private fun DrawScope.drawArticle(a: LayoutArticle, state: Int) {
    val key = "mag_%s_%02d".format(a.icon, state).takeIf { Cs3Symbols[it] != null } ?: "mag_%s_00".format(a.icon)
    val cs3 = Cs3Symbols[key] != null
    // a Gleisraster signal with its CS3 symbol: own rotation, name beside it
    val icon = cs3 && a.iconRotation != null
    withTransform({
        translate(a.x, a.y)
        rotate(if (icon) a.iconRotation!! else a.rotation, Offset.Zero)
    }) {
        // in the Gleisraster the CS3 signal fits its cell as in the web app
        val side = if (icon) CsGrid.CELL else BOX
        translate(-side / 2, -side / 2) {
            if (cs3) drawCs3Symbol(key, ROUTE_DARK, side) else drawOwnArticle(a.typ, state, BOX)
        }
    }
    val (dx, dy, angle) = if (icon) floatArrayOf(a.iconLabel?.get(0) ?: 0f, a.iconLabel?.get(1) ?: 0f, 0f)
    else CsLayout.labelPlacement(a.typ, a.rotation)
    withTransform({
        translate(a.x + dx, a.y + dy)
        rotate(angle, Offset.Zero)
    }) {
        label(a.name, 0f, 3.5f, LABEL, 10f, center = true)
    }
}

const val CLOCK = "uhrelement"
const val FREE_TEXT = "freitext"

// Free text (CS3 plus 10.12.2026: only the text, no frame, always horizontal, also when placed at 270): centred on its
// place.
private fun DrawScope.drawFreeText(a: LayoutArticle) {
    translate(a.x, a.y) {
        label(a.name, 0f, 3.5f, LABEL, 10f, center = true)
    }
}

// Hand angles in degrees clockwise from 12 for hour, minute, second.
fun clockHands(hour: Int, minute: Int, second: Int): FloatArray = floatArrayOf(
    (hour % 12) * 30f + minute * 0.5f + second / 120f,
    minute * 6f + second * 0.1f,
    second * 6f,
)

// Clock element (CS3 plus 10.12.2026): dial without numbers, a stroke per minute, thicker at the hours, red second
// hand; upright, filling its cell in the Gleisraster and its box in the Gleisbild.
private fun DrawScope.drawClock(a: LayoutArticle, now: Long) {
    val side = if (a.iconRotation != null) CsGrid.CELL else BOX
    val r = side * 0.4f
    val c = Offset(a.x, a.y)
    val t = java.util.Calendar.getInstance().apply { timeInMillis = now }
    val (h, mi, se) = clockHands(t.get(java.util.Calendar.HOUR_OF_DAY), t.get(java.util.Calendar.MINUTE), t.get(java.util.Calendar.SECOND))
    fun at(deg: Float, len: Float) = Offset(
        c.x + len * kotlin.math.sin(Math.toRadians(deg.toDouble())).toFloat(),
        c.y - len * kotlin.math.cos(Math.toRadians(deg.toDouble())).toFloat(),
    )
    drawCircle(ROUTE_DARK, r, c)
    drawCircle(Color.White, r * 0.86f, c)
    for (i in 0 until 60) {
        val hourMark = i % 5 == 0
        drawLine(LABEL, at(i * 6f, r * (if (hourMark) 0.62f else 0.72f)), at(i * 6f, r * 0.8f), if (hourMark) r * 0.07f else r * 0.025f)
    }
    drawLine(LABEL, c, at(h, r * 0.45f), r * 0.08f)
    drawLine(LABEL, c, at(mi, r * 0.7f), r * 0.06f)
    drawLine(Color(0xFFFF0025), at(se + 180f, r * 0.15f), at(se, r * 0.75f), r * 0.025f)
    drawCircle(Color(0xFFFF0025), r * 0.05f, c)
}

// Why the tab is empty (user 22.11.2026, table "Bereitstellung").
private fun emptyHint(m: DemoModel): String = when (m.layoutSource) {
    LayoutSource.OFFLINE -> "Keine Verbindung"
    LayoutSource.SEARCH -> "Zentrale wird gesucht"
    LayoutSource.CS3_WEB -> "Die CS3 hat kein Gleisbild und kein Stellpult"
    LayoutSource.CS2_UNSUPPORTED -> CS2_HINT
    LayoutSource.CS3_FILE, LayoutSource.MS2 -> m.layoutError.ifEmpty { "Kein Gleisplan / Gleisraster ausgewählt" }
}

// Where the shown plans come from.
private fun sourceText(m: DemoModel): String = when (m.layoutSource) {
    LayoutSource.CS3_WEB -> "${m.layoutTitle} der CS3"
    LayoutSource.CS3_FILE -> "${m.layoutTitle} aus Datei – CS3 nicht übers Netz erreichbar"
    else -> "${m.layoutTitle} aus Datei"
}

// The file choice where the source allows one (CS3 not reachable, CS2, MS2); tapping opens the list.
@Composable
private fun LayoutSourceBar(m: DemoModel) {
    val p = LocalPal.current
    if (m.layoutSource in setOf(LayoutSource.CS3_FILE, LayoutSource.MS2)) {
        val shown = m.chosenFile?.name?.removeSuffix(WebLayout.EXT)
            ?: "keiner"
        Box(
            Modifier.clip(RoundedCornerShape(8.dp)).border(1.dp, p.line, RoundedCornerShape(8.dp)).clickable {
                m.layoutRefresh++
                m.dialog = Dlg.LayoutFiles
            }.padding(horizontal = 10.dp, vertical = 6.dp),
        ) { T("Stand: $shown ▾", 13.sp) }
    }
}

@Composable
fun LayoutFilesDialog(m: DemoModel) {
    val p = LocalPal.current
    val context = androidx.compose.ui.platform.LocalContext.current
    val scope = androidx.compose.runtime.rememberCoroutineScope()
    T("Stand im Gleisplan-Ordner", 18.sp, bold = true)
    when {
        layoutLocation(context, m) == null -> T("Kein Gleisplan-Ordner gewählt – unter ⚙", 14.sp, p.red)
        m.layoutError.isNotEmpty() -> T(m.layoutError, 14.sp, p.red)
        m.choosableFiles.isEmpty() -> T("keine passende Datei im Gleisplan-Ordner", 14.sp, p.muted)
    }
    m.choosableFiles.forEach { f ->
        val on = f.name == m.chosenFile?.name
        Row(
            Modifier.fillMaxWidth().clip(RoundedCornerShape(8.dp)).background(if (on) p.surface2 else Color.Transparent)
                .clickable {
                    scope.launch {
                        chooseLayoutFile(context, m, f.name)
                        m.dialog = null
                    }
                }.padding(horizontal = 10.dp, vertical = 8.dp),
            verticalAlignment = Alignment.CenterVertically,
        ) {
            T(
                (if (on) "● " else "○ ") + f.name.removeSuffix(WebLayout.EXT),
                15.sp, if (on) p.text else p.muted, bold = on,
            )
        }
    }
    Row { Box(Modifier.weight(1f)); SmallBtn("Schließen") { m.dialog = null } }
}
