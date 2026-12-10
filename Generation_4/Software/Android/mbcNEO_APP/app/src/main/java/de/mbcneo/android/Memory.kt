package de.mbcneo.android

import androidx.compose.animation.core.RepeatMode
import androidx.compose.animation.core.animateFloat
import androidx.compose.animation.core.infiniteRepeatable
import androidx.compose.animation.core.rememberInfiniteTransition
import androidx.compose.animation.core.tween
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.clickable
import androidx.compose.foundation.gestures.detectTapGestures
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.ExperimentalLayoutApi
import androidx.compose.foundation.layout.FlowRow
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.foundation.verticalScroll
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.input.pointer.pointerInput
import androidx.compose.ui.text.input.KeyboardType
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import de.mbcneo.android.core.LedState
import de.mbcneo.android.core.Mbc89Memory

private val TILE_SHAPE = RoundedCornerShape(10.dp)

// Memory-Fahrstraßen (concept 5.6): the Memory 6043 of the mbc89 core, four groups with 24 routes each; the
// tiles show its LEDs and every action is one of its key sequences (mbc89 app manual, chapter 7).
@Composable
fun Fahrstrassen(m: DemoModel, modifier: Modifier) {
    val p = LocalPal.current
    val g = m.memGroup
    val recording = m.recRoute
    if (recording != null && m.memRecording(g)) {
        val entries = m.memEntries(g, recording)
        // Switching from the Stellpult or the track layout without leaving the recording (user 18.11.2026).
        val layout = m.cs3 && m.shownPlans.isNotEmpty()
        val showLayout = layout && m.recLayout
        Column(modifier, verticalArrangement = Arrangement.spacedBy(8.dp)) {
            Row(verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.spacedBy(10.dp)) {
                T("Aufnahme ${m.routeName(g, recording)}", 16.sp, bold = true)
                T(
                    "Gruppe ${g + 1} · ${entries.size}/${Mbc89Memory.COMMANDS_PER_ROUTE} · " +
                        "${if (layout) "Stellpult oder ${m.layoutTitle}" else "Stellpult"} unten oder ein anderes Gerät schalten, " +
                        "andere Fahrstraße = Folgefahrstraße",
                    13.sp, p.muted, modifier = Modifier.weight(1f),
                )
                if (layout) {
                    Row(Modifier.clip(RoundedCornerShape(8.dp)).border(1.dp, p.line, RoundedCornerShape(8.dp))) {
                        listOf(false to "Stellpult", true to m.layoutTitle).forEach { (view, label) ->
                            val on = showLayout == view
                            Box(
                                Modifier.background(if (on) p.accent else p.surface).clickable { m.recLayout = view }
                                    .padding(horizontal = 10.dp, vertical = 6.dp),
                            ) { T(label, 13.sp, if (on) Color.White else p.text, bold = on) }
                        }
                    }
                }
                SmallBtn("Letzten Schritt entfernen") { m.removeLastStep() }
                SmallBtn("■ Ende", color = p.red) { m.endRec() }
            }
            Chips(entries.map { m.stepOf(it) })
            FollowRoutes(m, g, recording)
            if (showLayout) Gleisbild(m, Modifier.weight(1f)) else Stellpult(m, 8, Modifier.weight(1f))
        }
        return
    }
    Column(modifier.verticalScroll(rememberScrollState()), verticalArrangement = Arrangement.spacedBy(10.dp)) {
        Row(verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.spacedBy(10.dp)) {
            T("Fahrstraßen", 16.sp, bold = true)
            T("Memory-Fahrstraßen (in mbcNEO gespeichert)", 13.sp, p.muted, modifier = Modifier.weight(1f))
            (0 until Mbc89Memory.MEMORY_COUNT_MAX).forEach { i ->
                Box(
                    Modifier.clip(RoundedCornerShape(16.dp)).background(if (g == i) p.surface2 else Color.Transparent)
                        .clickable { m.memGroup = i; m.choosingRec = false }.padding(horizontal = 14.dp, vertical = 6.dp),
                ) { T("Gruppe ${i + 1}", 14.sp, if (g == i) p.text else p.muted, bold = g == i) }
            }
        }
        Row(verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.spacedBy(18.dp)) {
            Switch("Automatik (extern)", m.memAuto(g)) { m.toggleAuto() }
            Switch("Verriegelung", m.memInterlock.getOrElse(g) { false }) { m.toggleInterlock() }
            val s88 = m.memS88.getOrElse(g) { 0 }
            T(
                if (s88 == 0) "s88 Reihe A → –" else "s88 Reihe A → $s88 · Reihe B → ${s88 + 1} · Reihe C → ${s88 + 2}", 13.sp,
                modifier = Modifier.clickable { if (m.can()) m.dialog = Dlg.MemoryS88(g) },
            )
            Spacer(Modifier.weight(1f))
            SmallBtn(if (m.choosingRec) "Abbrechen" else "● Aufnehmen", color = p.red) {
                if (m.choosingRec) m.choosingRec = false
                else if (m.can()) m.choosingRec = true
            }
            SmallBtn("Gruppe leeren …") { if (m.can(silent = false)) m.dialog = Dlg.ClearGroup(g) }
        }
        val blinkAlpha by rememberInfiniteTransition(label = "blink")
            .animateFloat(0.15f, 0.6f, infiniteRepeatable(tween(500), RepeatMode.Reverse), label = "a")
        listOf("A", "B", "C").forEachIndexed { row, rowName ->
            Row(horizontalArrangement = Arrangement.spacedBy(8.dp), verticalAlignment = Alignment.CenterVertically) {
                T(rowName, 16.sp, p.muted, bold = true, modifier = Modifier.width(20.dp))
                for (n in 0 until 8) {
                    val route = row * 8 + n
                    val entries = m.memEntries(g, route)
                    val led = m.memLed(g, Mbc89Memory.FIRST_ROUTE_BUTTON + route)
                    val border = when {
                        m.choosingRec -> p.red
                        led == LedState.BLINK -> p.orange
                        led == LedState.ON -> p.green
                        else -> p.line
                    }
                    Box(
                        Modifier.weight(1f).height(80.dp).clip(TILE_SHAPE)
                            .background(if (led == LedState.BLINK) p.orange.copy(alpha = blinkAlpha) else p.surface)
                            .border(2.dp, border, TILE_SHAPE)
                            .pointerInput(g, route) {
                                detectTapGestures(
                                    onTap = { m.routeTap(route) },
                                    onLongPress = { m.dialog = Dlg.RouteInfo(g, route) },
                                )
                            },
                    ) {
                        Column(Modifier.align(Alignment.Center), horizontalAlignment = Alignment.CenterHorizontally) {
                            T(routeLabel(route), 16.sp, if (entries.isEmpty()) p.muted else p.text, bold = true)
                            T(if (entries.isEmpty()) "leer" else m.routeNameOnly(g, route) ?: "", 11.sp, p.muted)
                        }
                        val badge = listOfNotNull(
                            "✓".takeIf { led == LedState.ON },
                            "🕓".takeIf { m.memPending(g, route) },
                            "🔒".takeIf { m.memReleaseHeld(g, route) },
                        ).joinToString(" ")
                        if (badge.isNotEmpty()) T(badge, 13.sp, p.green, modifier = Modifier.align(Alignment.TopEnd).padding(4.dp))
                        if (entries.isNotEmpty()) {
                            T(
                                "ⓘ ${entries.size}", 12.sp, p.muted,
                                modifier = Modifier.align(Alignment.BottomStart).clickable { m.dialog = Dlg.RouteInfo(g, route) }.padding(6.dp),
                            )
                        }
                    }
                }
            }
        }
        if (m.choosingRec) {
            T("Aufnahme: Fahrstraße antippen, die aufgenommen oder erweitert werden soll", 12.sp, p.red)
        } else {
            T("Antippen = stellen · lange drücken oder ⓘ = Inhalt, Name, Auflösen, Löschen · ● Aufnehmen oben", 12.sp, p.muted)
            T("✓ gestellt · 🕓 wartet (Automatik) · 🔒 Freigabe-Kontakt belegt", 12.sp, p.muted)
            T("orange blinkend = Kreuzung (nochmal tippen stellt trotzdem)", 12.sp, p.muted)
        }
    }
}

// Routes of the group as follow-up route during a recording (manual 7.4); only recorded routes, not the own one.
@OptIn(ExperimentalLayoutApi::class)
@Composable
private fun FollowRoutes(m: DemoModel, g: Int, recording: Int) {
    val p = LocalPal.current
    FlowRow(horizontalArrangement = Arrangement.spacedBy(6.dp), verticalArrangement = Arrangement.spacedBy(6.dp)) {
        T("Folgefahrstraße:", 13.sp, p.muted, modifier = Modifier.padding(top = 6.dp))
        (0 until Mbc89Memory.ROUTES_PER_INSTANCE).forEach { route ->
            val usable = route != recording && m.memEntries(g, route).isNotEmpty()
            Box(
                Modifier.clip(RoundedCornerShape(8.dp)).background(p.surface).border(1.dp, if (usable) p.accent else p.line, RoundedCornerShape(8.dp))
                    .then(if (usable) Modifier.clickable { m.routeTap(route) } else Modifier)
                    .padding(horizontal = 10.dp, vertical = 6.dp),
            ) { T(routeLabel(route), 13.sp, if (usable) p.text else p.muted, bold = usable) }
        }
    }
}

fun routeLabel(route: Int): String = "${"ABC"[route / 8]}${route % 8 + 1}"

@Composable
fun RouteInfoDialog(m: DemoModel, g: Int, route: Int) {
    val p = LocalPal.current
    val entries = m.memEntries(g, route)
    var name by remember(g, route) { mutableStateOf(m.routeNameOnly(g, route).orEmpty()) }
    var confirmDelete by remember(g, route) { mutableStateOf(false) }
    T("Gruppe ${g + 1} · ${routeLabel(route)}", 18.sp, bold = true)
    Row(horizontalArrangement = Arrangement.spacedBy(8.dp), verticalAlignment = Alignment.CenterVertically) {
        T("Name", 14.sp)
        Field(name, { name = it.take(ROUTE_NAME_MAX) }, KeyboardType.Text, Modifier.weight(1f), enabled = true)
        SmallBtn("Übernehmen") { m.setRouteName(g, route, name) }
    }
    Chips(entries.map { m.stepOf(it) })
    if (confirmDelete) {
        T("${routeLabel(route)} mit ${entries.size} Schritten löschen?", 14.sp, p.red)
        Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
            Spacer(Modifier.weight(1f))
            SmallBtn("Nein") { confirmDelete = false }
            SmallBtn("Löschen", color = p.red) { m.deleteRoute(g, route); m.dialog = null }
        }
        return
    }
    Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
        if (m.memLed(g, Mbc89Memory.FIRST_ROUTE_BUTTON + route) == LedState.ON) {
            SmallBtn("Auflösen") { m.releaseRoute(g, route); m.dialog = null }
        }
        SmallBtn(if (entries.isEmpty()) "Aufnehmen" else "Erweitern") { m.dialog = null; m.startRec(g, route) }
        if (entries.isNotEmpty()) SmallBtn("Löschen …", color = p.red) { confirmDelete = true }
        Spacer(Modifier.weight(1f))
        SmallBtn("Schließen") { m.dialog = null }
    }
}

@Composable
fun ClearGroupDialog(m: DemoModel, g: Int) {
    val p = LocalPal.current
    T("Gruppe ${g + 1} leeren", 18.sp, bold = true)
    T("Alle Fahrstraßen der Gruppe ${g + 1} werden gelöscht.", 14.sp)
    Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
        Spacer(Modifier.weight(1f))
        SmallBtn("Abbrechen") { m.dialog = null }
        SmallBtn("Leeren", color = p.red) { m.clearGroup(g); m.dialog = null }
    }
}

@Composable
fun MemoryS88Dialog(m: DemoModel, g: Int) {
    val p = LocalPal.current
    var text by remember(g) { mutableStateOf(m.memS88.getOrElse(g) { 0 }.toString()) }
    val module = text.trim().toIntOrNull()
    val overlap = module != null &&
        Mbc89Memory.s88Overlaps(m.memS88, Mbc89Memory.MEMORY_COUNT_MAX, g, module)
    val valid = module != null && module in 0..Mbc89Memory.S88_MODULE_MAX && !overlap
    T("Gruppe ${g + 1}: s88-Modul Reihe A", 18.sp, bold = true)
    T("1–${Mbc89Memory.S88_MODULE_MAX}, 0 = keins. Reihe B und C liegen auf den beiden folgenden Modulen.", 12.sp, p.muted)
    Field(text, { text = it.filter(Char::isDigit).take(2) }, KeyboardType.Number, Modifier.fillMaxWidth(), enabled = true)
    if (overlap) T("Überschneidet sich mit einer anderen Gruppe.", 13.sp, p.red)
    else if (text.isNotEmpty() && !valid) T("Nur 0–${Mbc89Memory.S88_MODULE_MAX} möglich.", 13.sp, p.red)
    Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
        Spacer(Modifier.weight(1f))
        SmallBtn("Abbrechen") { m.dialog = null }
        SmallBtn("Übernehmen") { module?.takeIf { valid }?.let { m.setS88(g, it); m.dialog = null } }
    }
}

const val ROUTE_NAME_MAX = 16
