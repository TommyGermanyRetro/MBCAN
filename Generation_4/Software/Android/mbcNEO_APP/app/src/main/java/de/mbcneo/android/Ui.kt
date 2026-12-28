@file:OptIn(androidx.compose.foundation.ExperimentalFoundationApi::class)

package de.mbcneo.android

import androidx.compose.runtime.setValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.ui.text.input.KeyboardType
import androidx.compose.animation.core.RepeatMode
import androidx.compose.animation.core.animateFloat
import androidx.compose.animation.core.infiniteRepeatable
import androidx.compose.animation.core.rememberInfiniteTransition
import androidx.compose.animation.core.tween
import androidx.compose.foundation.Canvas
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.clickable
import androidx.compose.foundation.combinedClickable
import androidx.compose.foundation.gestures.detectDragGestures
import androidx.compose.foundation.gestures.detectTapGestures
import androidx.compose.foundation.gestures.detectVerticalDragGestures
import androidx.compose.foundation.horizontalScroll
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.gestures.detectHorizontalDragGestures
import androidx.compose.ui.unit.Dp
import androidx.compose.foundation.layout.BoxWithConstraints
import androidx.compose.foundation.layout.aspectRatio
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.ColumnScope
import androidx.compose.foundation.layout.ExperimentalLayoutApi
import androidx.compose.foundation.layout.FlowRow
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.WindowInsets
import androidx.compose.foundation.layout.heightIn
import androidx.compose.foundation.layout.safeDrawing
import androidx.compose.foundation.layout.fillMaxHeight
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.safeDrawingPadding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.shape.CircleShape
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.foundation.verticalScroll
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.CompositionLocalProvider
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.getValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.alpha
import androidx.compose.ui.draw.clip
import androidx.compose.ui.draw.drawWithContent
import androidx.compose.ui.geometry.CornerRadius
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.geometry.Size
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.StrokeCap
import androidx.compose.ui.graphics.drawscope.Stroke
import androidx.compose.ui.input.pointer.pointerInput
import androidx.compose.ui.platform.LocalConfiguration
import androidx.compose.ui.platform.LocalDensity
import androidx.compose.ui.platform.LocalView
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.TextUnit
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import androidx.compose.ui.window.Dialog
import androidx.compose.ui.window.DialogProperties
import kotlinx.coroutines.coroutineScope
import kotlinx.coroutines.launch
import kotlinx.coroutines.delay
import kotlin.math.atan2
import kotlin.math.hypot
import kotlin.math.roundToInt

private val R8 = RoundedCornerShape(8.dp)
private val R10 = RoundedCornerShape(10.dp)
private val R12 = RoundedCornerShape(12.dp)

@Composable
fun T(text: String, size: TextUnit = 14.sp, color: Color = LocalPal.current.text, bold: Boolean = false, modifier: Modifier = Modifier) {
    Text(text, modifier, color = color, fontSize = size, fontWeight = if (bold) FontWeight.Bold else FontWeight.Normal, maxLines = 1, overflow = TextOverflow.Ellipsis)
}

@Composable
fun SmallBtn(text: String, modifier: Modifier = Modifier, color: Color = LocalPal.current.text, onClick: () -> Unit) {
    val p = LocalPal.current
    Box(
        modifier.clip(R8).border(1.dp, p.line, R8).background(p.surface).clickable(onClick = onClick).padding(horizontal = 12.dp, vertical = 8.dp),
        contentAlignment = Alignment.Center,
    ) { T(text, 14.sp, color) }
}

@Composable
fun Dots(count: Int, active: Int, onPick: (Int) -> Unit) {
    val p = LocalPal.current
    Row(horizontalArrangement = Arrangement.spacedBy(6.dp), verticalAlignment = Alignment.CenterVertically) {
        repeat(count) { i ->
            Box(Modifier.size(width = 22.dp, height = 8.dp).clip(CircleShape).background(if (i == active) p.text else p.grey).clickable { onPick(i) })
        }
    }
}

@Composable
fun App(m: DemoModel) {
    val p = LocalPal.current
    val phone = LocalConfiguration.current.smallestScreenWidthDp < 600
    Box(
        Modifier.fillMaxSize().background(p.bg).safeDrawingPadding()
            .then(if (m.stopped) Modifier.border(4.dp, p.red) else Modifier),
    ) {
        if (phone) PhoneLayout(m) else TabletLayout(m)
        if (m.stream) {
            Box(Modifier.align(Alignment.TopCenter).padding(top = 60.dp).clip(RoundedCornerShape(16.dp)).background(p.accent).padding(horizontal = 16.dp, vertical = 6.dp)) {
                T("Daten werden übertragen … (nur STOP/GO werden zurückgehalten und danach gesendet)", 13.sp, Color.White)
            }
        }
        m.dialog?.let { Dialogs(m, it) }
    }
}

@Composable
fun Header(m: DemoModel, compact: Boolean) {
    val p = LocalPal.current
    Row(
        Modifier.fillMaxWidth().height(if (compact) 52.dp else 60.dp).background(p.surface).padding(horizontal = 12.dp),
        verticalAlignment = Alignment.CenterVertically,
        horizontalArrangement = Arrangement.spacedBy(12.dp),
    ) {
        Box(
            Modifier.size(width = 100.dp, height = 42.dp).clip(R8).background(if (m.stopped) p.red else Color.Transparent).border(2.dp, p.red, R8).clickable { m.stopTap() },
            contentAlignment = Alignment.Center,
        ) { T(if (m.stopped) "GO" else "STOP", 17.sp, if (m.stopped) Color.White else p.red, bold = true) }
        if (compact) {
            val l = m.lok(m.slots[m.phSlot].lok)
            if (l != null) {
                LokImg(
                    l, m.cs3, p,
                    Modifier.size(width = 64.dp, height = 34.dp)
                        .combinedClickable(onLongClick = { m.dialog = Dlg.LokPicture(l.key) }) {},
                )
            }
            T(l?.let { "${it.name} · Lok ${it.adr.toString().padStart(2, '0')}" } ?: "keine Lok", 16.sp, bold = true)
            Spacer(Modifier.weight(1f))
            Dots(2, m.phSlot) { m.phSlot = it }
            Spacer(Modifier.weight(1f))
        } else {
            T("mbcNEO", 19.sp, bold = true)
            Spacer(Modifier.weight(1f))
            val tabs = buildList { if (m.layoutArea) add(Tab.GLEISBILD to m.layoutTitle); add(Tab.STELLPULT to "Stellpult"); add(Tab.FAHRSTRASSEN to "Fahrstraßen"); add(Tab.LOKPULT to "Lokpult") }
            tabs.forEach { (t, name) ->
                Box(
                    Modifier.clip(RoundedCornerShape(20.dp)).background(if (m.tab == t) p.surface2 else Color.Transparent).clickable { m.tab = t }.padding(horizontal = 18.dp, vertical = 9.dp),
                ) { T(name, 16.sp, if (m.tab == t) p.text else p.muted, bold = m.tab == t) }
            }
            Spacer(Modifier.weight(1f))
        }
        HeaderConnection(m, compact)
        Box(Modifier.size(44.dp).clip(CircleShape).clickable { m.dialog = Dlg.Settings }, contentAlignment = Alignment.Center) { T("⚙", 24.sp) }
    }
}

@Composable
fun TabletLayout(m: DemoModel) {
    val p = LocalPal.current
    Column(Modifier.fillMaxSize()) {
        Header(m, compact = false)
        if (m.tab == Tab.LOKPULT) {
            Box(Modifier.weight(1f).fillMaxWidth().background(p.pult).alpha(if (m.conn != Conn.OK) 0.45f else 1f)) {
                CompositionLocalProvider(LocalPal provides if (m.dark) DarkPultPal else p) { Lokpult(m, perPage = 4) }
            }
        } else Row(Modifier.weight(1f).fillMaxWidth().alpha(if (m.conn != Conn.OK) 0.45f else 1f)) {
            CompositionLocalProvider(LocalPal provides if (m.dark) DarkPultPal else p) { Pult(m, 0, right = false) }
            Column(Modifier.weight(1f).fillMaxHeight().background(p.center).padding(12.dp)) {
                CompositionLocalProvider(LocalPal provides if (m.dark) DarkCenterPal else p) {
                    when (if (!m.layoutArea && m.tab == Tab.GLEISBILD) Tab.STELLPULT else m.tab) {
                        Tab.STELLPULT -> Stellpult(m, 8, Modifier.weight(1f))
                        Tab.GLEISBILD -> Gleisbild(m, Modifier.weight(1f))
                        Tab.FAHRSTRASSEN, Tab.LOKPULT -> Fahrstrassen(m, Modifier.weight(1f))
                    }
                }
            }
            CompositionLocalProvider(LocalPal provides if (m.dark) DarkPultPal else p) { Pult(m, m.rightSlot, right = true) }
        }
        Row(
            Modifier.fillMaxWidth().height(68.dp).background(p.surface).horizontalScroll(rememberScrollState()).padding(horizontal = 12.dp),
            verticalAlignment = Alignment.CenterVertically,
            horizontalArrangement = Arrangement.spacedBy(8.dp),
        ) {
            T(
                if (m.conn != Conn.OK) "Loks: nicht verbunden" else if (m.cs2Unsupported) "Loks: $CS2_HINT" else if (!m.centralKnown) "Loks: Zentrale wird gesucht"
                else if (m.loks.isEmpty()) "Loks: Lokliste ${if (m.cs3) "der CS" else "der Master-MS2"} noch nicht geladen – „Daten neu laden“ unter ⚙"
                else if (m.cs3) "Loks (Lokliste der CS3):" else "Loks (Lokliste der Master-MS2):",
                12.sp, p.muted,
            )
            m.shownLoks.forEach { l ->
                val active = m.isActive(l)
                Row(
                    Modifier.clip(R10).background(p.surface2).alpha(if (active) 1f else 0.5f).combinedClickable(
                        onLongClick = { m.dialog = Dlg.LokPicture(l.key) },
                    ) {
                        if (active) m.choose(m.lastPult, l.key) else m.toast("${l.name} ist nicht gemappt")
                    }.padding(horizontal = 10.dp, vertical = 6.dp),
                    verticalAlignment = Alignment.CenterVertically,
                ) {
                    LokImg(l, m.cs3, p, Modifier.size(width = 56.dp, height = 30.dp))
                    Spacer(Modifier.width(8.dp))
                    Column {
                        T(l.name, 13.sp, bold = true)
                        T("Adresse ${l.adr}" + if (active) "" else " · nicht gemappt", 11.sp, p.muted)
                    }
                }
            }
        }
    }
}

@Composable
fun Pult(m: DemoModel, si: Int, right: Boolean) {
    val p = LocalPal.current
    val side = if (right) 1 else 0
    val col = m.collapsed[side]
    Column(
        Modifier.width(if (col) 48.dp else 240.dp).fillMaxHeight().background(p.pult).padding(8.dp),
        verticalArrangement = Arrangement.spacedBy(8.dp),
    ) {
        val s = m.slots[si]
        Row(verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.spacedBy(8.dp)) {
            SmallBtn(if (col == right) "◀" else "▶") { m.collapsed[side] = !col }
            if (!col) {
                T(s.name, 13.sp, p.muted, modifier = Modifier.weight(1f))
                SmallBtn("⋯") { if (m.can(silent = true)) m.dialog = Dlg.Pick(si) else m.toast("Keine Verbindung") }
            }
        }
        if (col) return@Column
        val l = m.lok(s.lok)
        if (l == null) {
            Box(
                Modifier.weight(1f).fillMaxWidth().clip(R12).border(2.dp, p.line, R12),
                contentAlignment = Alignment.Center,
            ) { T("Lok wählen über ⋯", 16.sp, p.muted) }
            return@Column
        }
        PultBody(m, s, l)
    }
}

// Loco card, speed bar and function keys of a desk.
@Composable
fun ColumnScope.PultBody(m: DemoModel, s: Slot, l: Lok) {
    val p = LocalPal.current
    Row(
        Modifier.fillMaxWidth().clip(R10).background(p.surface2)
            .combinedClickable(onLongClick = { m.dialog = Dlg.LokPicture(l.key) }) {}.padding(8.dp),
        verticalAlignment = Alignment.CenterVertically,
    ) {
        LokImg(l, m.cs3, p, Modifier.size(width = 72.dp, height = 38.dp))
        Spacer(Modifier.width(8.dp))
        Column {
            T(l.name, 17.sp, bold = true)
            T("Adresse ${l.adr} · ${l.proto}", 12.sp, p.muted)
        }
    }
    Row(Modifier.weight(1f)) {
        Tacho(m, s, l, Modifier.width(66.dp).fillMaxHeight())
        Spacer(Modifier.width(8.dp))
        Funcs(m, s, l, rows = 8, cols = 2, modifier = Modifier.weight(1f))
    }
}

// Reiter Lokpult (concept 4.0): the active locos in their own desks, `perPage` at a time, paged.
@Composable
fun Lokpult(m: DemoModel, perPage: Int) {
    val p = LocalPal.current
    val active = m.activeLoks()
    val pages = maxOf(1, (active.size + perPage - 1) / perPage)
    val page = m.lokpultPage.coerceIn(0, pages - 1)
    Column(Modifier.fillMaxSize().padding(8.dp), verticalArrangement = Arrangement.spacedBy(8.dp)) {
        Row(verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.spacedBy(10.dp)) {
            T("Lokpult", 16.sp, bold = true)
            val current = if (perPage == 1) active.getOrNull(page) else null
            if (current != null) {
                // phone: loco picture before the name like on the tablet desk (user 22.11.2026)
                LokImg(
                    current, m.cs3, p,
                    Modifier.size(width = 64.dp, height = 34.dp)
                        .combinedClickable(onLongClick = { m.dialog = Dlg.LokPicture(current.key) }) {},
                )
                Column(Modifier.weight(1f)) {
                    T(current.name, 15.sp, bold = true)
                    T("Adresse ${current.adr} · ${current.proto}", 11.sp, p.muted)
                }
            } else {
                T(if (m.cs3 && !m.mappingDirect) "gemappte Loks" else "alle Loks der Lokliste", 13.sp, p.muted, modifier = Modifier.weight(1f))
            }
            Pager(page, pages) { m.lokpultPage = it }
        }
        if (active.isEmpty()) {
            Box(Modifier.weight(1f).fillMaxWidth(), contentAlignment = Alignment.Center) { T("Keine aktive Lok", 16.sp, p.muted) }
            return@Column
        }
        Row(
            Modifier.weight(1f).fillMaxWidth().pointerInput(pages) {
                var dx = 0f
                detectHorizontalDragGestures(onDragEnd = {
                    if (dx < -80f) m.lokpultPage = (page + 1) % pages else if (dx > 80f) m.lokpultPage = (page - 1 + pages) % pages
                    dx = 0f
                }) { _, amount -> dx += amount }
            },
            horizontalArrangement = Arrangement.spacedBy(8.dp),
        ) {
            val shown = active.drop(page * perPage).take(perPage)
            shown.forEach { l ->
                // phone: the desk directly on the desk background like the Fahrpult (the knob ring is white)
                Column(
                    Modifier.weight(1f).fillMaxHeight().clip(R12).background(if (perPage == 1) Color.Transparent else p.surface)
                        .padding(8.dp),
                    verticalArrangement = Arrangement.spacedBy(8.dp),
                ) {
                    if (perPage == 1) PhoneDesk(m, m.deskSlot(l), l, Modifier.weight(1f), pick = false)
                    else PultBody(m, m.deskSlot(l), l)
                }
            }
            repeat(perPage - shown.size) { Spacer(Modifier.weight(1f)) }
        }
    }
}

// Page through: ◀ n/count ▶.
@Composable
fun Pager(index: Int, count: Int, onChange: (Int) -> Unit) {
    Row(verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.spacedBy(6.dp)) {
        SmallBtn("◀") { if (count > 0) onChange((index - 1 + count) % count) }
        T(if (count > 0) "${index + 1}/$count" else "–", 13.sp, LocalPal.current.muted)
        SmallBtn("▶") { if (count > 0) onChange((index + 1) % count) }
    }
}

@Composable
fun Tacho(m: DemoModel, s: Slot, l: Lok, modifier: Modifier) {
    val p = LocalPal.current
    Column(modifier, horizontalAlignment = Alignment.CenterHorizontally, verticalArrangement = Arrangement.spacedBy(4.dp)) {
        T(if (!l.fine) "${s.v}" else if (l.tmax > 0) "${s.v * l.tmax / 1000}" else "${s.v / 10}", 22.sp, bold = true)
        T(if (!l.fine) "Stufe" else if (l.tmax > 0) "km/h" else "%", 11.sp, p.muted)
        val fill = if (m.stopped) p.red else p.green
        fun setFrom(y: Float, h: Int) {
            val f = (1f - y / h).coerceIn(0f, 1f)
            m.setSpeed(s, if (l.fine) (f * 1000).roundToInt() else (f * 15).roundToInt())
        }
        Canvas(
            Modifier.weight(1f).width(46.dp).clip(R8).background(p.bg)
                .pointerInput(s, l.adr) { detectTapGestures { o -> if (m.can()) setFrom(o.y, size.height) } }
                .pointerInput(s, l.adr, "drag") {
                    detectVerticalDragGestures(onDragStart = { m.can() }) { change, _ -> if (m.can(silent = true)) setFrom(change.position.y, size.height) }
                }
                .padding(3.dp),
        ) {
            if (l.fine) {
                val h = size.height * s.v / 1000f
                drawRoundRect(fill, Offset(0f, size.height - h), Size(size.width, h), CornerRadius(10f))
            } else {
                val n = 15
                val gap = 4f
                val sh = (size.height - gap * (n - 1)) / n
                for (i in 0 until n) {
                    val y = size.height - (i + 1) * sh - i * gap
                    drawRoundRect(if (i < s.v) fill else p.surface2, Offset(0f, y), Size(size.width, sh), CornerRadius(6f))
                }
            }
        }
        Row(horizontalArrangement = Arrangement.spacedBy(4.dp)) {
            listOf(false to "◀", true to "▶").forEach { (fwd, sym) ->
                val on = s.fwd == fwd
                Box(
                    Modifier.size(width = 30.dp, height = 34.dp).clip(R8).background(if (on) p.text else Color.Transparent).border(1.dp, p.line, R8).clickable { if (m.can()) m.setDir(s, fwd) },
                    contentAlignment = Alignment.Center,
                ) { T(sym, 15.sp, if (on) p.bg else p.muted) }
            }
        }
    }
}

@Composable
// Function keys column by column: `rows` below each other, the next ones in the next column.
fun Funcs(m: DemoModel, s: Slot, l: Lok, rows: Int, cols: Int, modifier: Modifier) {
    val list = l.shownFuncs
    val per = rows * cols
    val pages = (list.size + per - 1) / per
    val page = s.page.coerceIn(0, pages - 1)
    Column(modifier, verticalArrangement = Arrangement.spacedBy(6.dp)) {
        Row(Modifier.weight(1f), horizontalArrangement = Arrangement.spacedBy(6.dp)) {
            for (c in 0 until cols) {
                Column(Modifier.weight(1f).fillMaxHeight(), verticalArrangement = Arrangement.spacedBy(6.dp)) {
                    for (r in 0 until rows) {
                        val fn = list.getOrNull(page * per + c * rows + r)
                        if (fn != null) FnButton(m, s, l, fn, Modifier.fillMaxWidth().weight(1f)) else Spacer(Modifier.weight(1f))
                    }
                }
            }
        }
        Box(Modifier.fillMaxWidth().height(12.dp), contentAlignment = Alignment.Center) { if (pages > 1) Dots(pages, page) { s.page = it } }
    }
}

@Composable
fun FnButton(m: DemoModel, s: Slot, l: Lok, fn: LokFn, modifier: Modifier) {
    val p = LocalPal.current
    val n = fn.nr
    val on = s.fn[n] == true
    val moment = fn.moment
    Box(
        modifier.clip(R10).background(FN_BUTTON).border(1.dp, if (on) p.yellow else FN_BUTTON, R10)
            .pointerInput(n, l.adr, moment) {
                if (moment) {
                    detectTapGestures(onPress = { if (m.can()) { m.setFn(s, n, true); tryAwaitRelease(); m.setFn(s, n, false, release = true) } })
                } else {
                    detectTapGestures(onTap = { if (m.can()) m.setFn(s, n, !(s.fn[n] ?: false)) })
                }
            },
    ) {
        val tint = if (on) FN_ACTIVE else FN_SYMBOL
        SymbolWithText(Modifier.fillMaxSize().padding(3.dp), 96.dp, 14.dp, { FnIcon(fn, tint, it) }) {
            T((if (l.fine) "F$n" else "f$n") + if (moment) " ⌁" else "", 10.sp, tint)
        }
    }
}

// Symbol and text centred together; the symbol takes the room left by the text, at most `maxSymbol`.
@Composable
fun SymbolWithText(
    modifier: Modifier,
    maxSymbol: Dp,
    textHeight: Dp,
    symbol: @Composable (Modifier) -> Unit,
    text: @Composable () -> Unit,
) {
    BoxWithConstraints(modifier, contentAlignment = Alignment.Center) {
        val side = minOf(maxSymbol, maxWidth, maxHeight - textHeight).coerceAtLeast(12.dp)
        Column(horizontalAlignment = Alignment.CenterHorizontally) {
            symbol(Modifier.size(side))
            text()
        }
    }
}

// Function keys as on the CS3: dark grey key, light grey symbol, yellow when on.
private val FN_BUTTON = Color(0xFF4B4B4B)
private val FN_SYMBOL = Color(0xFFDADADA)
private val FN_ACTIVE = Color(0xFFFFC107)

@Composable
fun Stellpult(m: DemoModel, cols: Int, modifier: Modifier) {
    val p = LocalPal.current
    Column(modifier, verticalArrangement = Arrangement.spacedBy(8.dp)) {
        if (m.kb > m.kbPages) m.showKeyboard(m.kbPages)
        Row(verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.spacedBy(10.dp)) {
            if (cols > 4) T("Stellpult", 16.sp, bold = true)
            Row(Modifier.clip(R8).border(1.dp, p.line, R8)) {
                listOf(false to "MM", true to "DCC").forEach { (dcc, label) ->
                    val on = m.accDcc == dcc
                    Box(
                        Modifier.background(if (on) p.accent else p.surface)
                            .then(if (m.cs3) Modifier.clickable { m.showProtocol(dcc) } else Modifier)
                            .padding(horizontal = 10.dp, vertical = 6.dp),
                    ) { T(label, 13.sp, if (on) Color.White else if (m.cs3) p.text else p.muted, bold = on) }
                }
            }
            T("Keyboard ${m.kb} · ${if (m.accDcc) "DCC" else "MM"} ${m.accAddress(0)}–${m.accAddress(KEYBOARD_KEYS - 1)}", 13.sp, p.muted)
            if (cols > 4 && m.typesEditable) T("lange drücken: Artikeltyp", 13.sp, p.muted)
            Spacer(Modifier.weight(1f))
            SmallBtn("◀") { m.showKeyboard(m.kb - 1) }
            T("${m.kb}/${m.kbPages}", 13.sp, p.muted)
            SmallBtn("▶") { m.showKeyboard(m.kb + 1) }
            SmallBtn("Adresse …") { m.dialog = Dlg.GoToAddress }
        }
        val rows = 16 / cols
        for (r in 0 until rows) {
            Row(Modifier.weight(1f).fillMaxWidth(), horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                for (c in 0 until cols) {
                    val i = r * cols + c
                    ArtTile(m, i, Modifier.weight(1f).fillMaxHeight(), compact = cols <= 4)
                }
            }
        }
    }
}

@Composable
fun ArtTile(m: DemoModel, i: Int, modifier: Modifier, compact: Boolean = false) {
    val p = LocalPal.current
    val a = m.artikel(i)
    val taster = a.taster
    val st = if (taster) (if (m.tasterHeld(i)) false else null) else m.artState(i)
    // running border until the bus echo (concept 6.4); given up after PENDING_MS
    val sent = m.artPending(i)
    if (sent != null) {
        LaunchedEffect(sent) {
            kotlinx.coroutines.delay((PENDING_MS - (System.currentTimeMillis() - sent)).coerceAtLeast(0))
            m.clearPending(i)
        }
    }
    val shell = modifier.clip(R12).background(p.surface).border(1.dp, p.line, R12)
        .then(if (sent != null) Modifier.pendingBorder(p.accent) else Modifier)
        .then(if (m.typesEditable) Modifier.combinedClickable(onLongClick = { m.editArticle(i) }) {} else Modifier)
        .padding(if (compact) 4.dp else 6.dp)
    if (compact) {
        Row(shell, horizontalArrangement = Arrangement.spacedBy(4.dp), verticalAlignment = Alignment.CenterVertically) {
            Column(Modifier.width(24.dp).fillMaxHeight(), verticalArrangement = Arrangement.spacedBy(3.dp)) { SideControls(m, i, left = true) }
            if (a.typ == ArtTyp.SIGM2 || a.partOf) {
                Box(Modifier.fillMaxHeight().aspectRatio(1f), contentAlignment = Alignment.Center) { T("belegt durch ${a.name}", 9.sp, p.muted) }
            } else {
                ArtSymbol(a.typ, st, p, Modifier.fillMaxHeight().aspectRatio(1f), m.artAspect(i), a.csTyp)
            }
            Column(Modifier.weight(1f).fillMaxHeight(), verticalArrangement = Arrangement.Center) {
                ArtLines(m, i, 10.sp)
            }
            Column(Modifier.width(24.dp).fillMaxHeight(), verticalArrangement = Arrangement.spacedBy(3.dp)) { SideControls(m, i, left = false) }
        }
        return
    }
    Column(shell, horizontalAlignment = Alignment.CenterHorizontally) {
        SymbolWithText(Modifier.weight(1f).fillMaxWidth(), 80.dp, 66.dp, {
            if (a.typ == ArtTyp.SIGM2 || a.partOf) Box(it, contentAlignment = Alignment.Center) { T("belegt durch ${a.name}", 11.sp, p.muted) }
            else ArtSymbol(a.typ, st, p, it, m.artAspect(i), a.csTyp)
        }) {
            Column(horizontalAlignment = Alignment.CenterHorizontally) { ArtLines(m, i, 12.sp) }
        }
        when {
            a.typ == ArtTyp.SIGM || a.typ == ArtTyp.SIGM2 -> Row(Modifier.fillMaxWidth().height(40.dp), horizontalArrangement = Arrangement.spacedBy(6.dp)) {
                (if (a.typ == ArtTyp.SIGM) listOf(0, 1) else listOf(2, 3)).forEach { k -> AspectButton(m, i, k, Modifier.weight(1f).fillMaxHeight()) }
            }
            taster -> TasterButton(m, i, Modifier.fillMaxWidth().height(40.dp))
            else -> Row(Modifier.fillMaxWidth().height(40.dp), horizontalArrangement = Arrangement.spacedBy(6.dp)) {
                listOf(false, true).forEach { green -> SwitchButton(m, i, green, Modifier.weight(1f).fillMaxHeight()) }
            }
        }
    }
}

const val PENDING_MS = 2_000L

// Thin border segment running round the tile while a command waits for its echo (concept 6.4).
@Composable
fun Modifier.pendingBorder(color: Color): Modifier {
    val transition = rememberInfiniteTransition(label = "pending")
    val phase by transition.animateFloat(0f, 1f, infiniteRepeatable(tween(900)), label = "phase")
    return drawWithContent {
        drawContent()
        val w = 3.dp.toPx()
        val r = 12.dp.toPx()
        val outline = androidx.compose.ui.graphics.Path().apply {
            addRoundRect(androidx.compose.ui.geometry.RoundRect(
                w / 2, w / 2, size.width - w / 2, size.height - w / 2, CornerRadius(r, r),
            ))
        }
        val measure = androidx.compose.ui.graphics.PathMeasure().apply { setPath(outline, true) }
        val length = measure.length
        val start = phase * length
        val part = length * 0.3f
        val segment = androidx.compose.ui.graphics.Path()
        measure.getSegment(start, minOf(start + part, length), segment, true)
        if (start + part > length) measure.getSegment(0f, start + part - length, segment, true)
        drawPath(segment, color, style = Stroke(w, cap = StrokeCap.Round))
    }
}

// Address and name of an article, one below the other.
@Composable
private fun ArtLines(m: DemoModel, i: Int, size: TextUnit) {
    val p = LocalPal.current
    val a = m.artikel(i)
    val address = m.accAddress(i)
    T("Adresse $address", size, p.muted)
    if (a.name.isNotEmpty()) T(a.name, size, bold = true)
}

@Composable
private fun ColumnScope.SideControls(m: DemoModel, i: Int, left: Boolean) {
    val a = m.artikel(i)
    when (a.typ) {
        ArtTyp.SIGM -> AspectButton(m, i, if (left) 0 else 1, Modifier.fillMaxWidth().weight(1f))
        ArtTyp.SIGM2 -> AspectButton(m, i, if (left) 2 else 3, Modifier.fillMaxWidth().weight(1f))
        else -> if (a.taster) {
            if (a.greenOutput != left) TasterButton(m, i, Modifier.fillMaxWidth().weight(1f))
        } else {
            SwitchButton(m, i, !left, Modifier.fillMaxWidth().weight(1f))
        }
    }
}

@Composable
private fun SwitchButton(m: DemoModel, i: Int, green: Boolean, modifier: Modifier) {
    val p = LocalPal.current
    if (m.artLocked(i)) {
        Box(modifier.clip(R8).background(p.surface2).border(1.dp, p.line, R8))
        return
    }
    val c = if (green) p.green else p.red
    val lit = m.artState(i) == green
    Box(modifier.clip(R8).background(if (lit) c else p.surface2).border(1.dp, c, R8).clickable { if (m.can()) m.switchArt(i, green) })
}

// The CS3 repeats "power on" about every 150 ms while an uncoupler key is held (G0.13).
private const val TASTER_REPEAT_MS = 150L

@Composable
private fun TasterButton(m: DemoModel, i: Int, modifier: Modifier) {
    val p = LocalPal.current
    val a = m.artikel(i)
    val c = if (a.greenOutput) p.green else p.red
    Box(
        modifier.clip(R8).background(if (m.tasterHeld(i)) c else c.copy(alpha = 0.25f)).border(1.dp, c, R8)
            .pointerInput(i) {
                detectTapGestures(onPress = {
                    if (m.can()) {
                        m.entPressed = i
                        m.switchArt(i, a.greenOutput)
                        coroutineScope {
                            val repeat = launch {
                                while (true) {
                                    delay(TASTER_REPEAT_MS)
                                    m.pulseArt(i, a.greenOutput, on = true)
                                }
                            }
                            tryAwaitRelease()
                            repeat.cancel()
                        }
                        m.pulseArt(i, a.greenOutput, on = false)
                        m.entPressed = -1
                    }
                })
            },
    )
}

@Composable
private fun AspectButton(m: DemoModel, i: Int, k: Int, modifier: Modifier) {
    val p = LocalPal.current
    val lit = m.artAspect(i) == k
    val colors = when (k) {
        0 -> listOf(p.red)
        1 -> listOf(p.green)
        2 -> listOf(p.red, Color.White)
        else -> listOf(p.green, p.yellow)
    }
    Row(
        modifier.clip(R8).border(if (lit) 3.dp else 1.dp, if (lit) p.text else p.line, R8)
            .clickable { if (m.can()) m.setSignal(i, k) },
    ) {
        colors.forEach { c -> Box(Modifier.weight(1f).fillMaxHeight().background(if (lit) c else c.copy(alpha = 0.35f))) }
    }
}

@OptIn(ExperimentalLayoutApi::class)
@Composable
fun Chips(steps: List<Step>) {
    val p = LocalPal.current
    FlowRow(
        Modifier.fillMaxWidth().clip(R10).background(p.surface).border(1.dp, p.line, R10).padding(8.dp),
        horizontalArrangement = Arrangement.spacedBy(6.dp),
        verticalArrangement = Arrangement.spacedBy(6.dp),
    ) {
        if (steps.isEmpty()) T("noch keine Schritte", 12.sp, p.muted)
        steps.forEach { st ->
            Row(Modifier.clip(RoundedCornerShape(14.dp)).background(p.surface2), verticalAlignment = Alignment.CenterVertically) {
                Box(Modifier.width(4.dp).height(26.dp).background(if (st.follow) p.accent else if (st.green) p.green else p.red))
                val position = if (st.follow) "" else if (st.green) " grün" else " rot"
                T(" ${st.adr}$position" + (if (st.presses > 1) " · ${"%.1f".format(st.presses * 0.3)} s" else "") + "  ", 12.sp)
            }
        }
    }
}

@Composable
fun Switch(label: String, on: Boolean, onClick: () -> Unit) {
    val p = LocalPal.current
    Row(Modifier.clickable(onClick = onClick), verticalAlignment = Alignment.CenterVertically) {
        Box(Modifier.size(width = 38.dp, height = 22.dp).clip(CircleShape).background(if (on) p.green else p.grey).padding(3.dp)) {
            Box(Modifier.align(if (on) Alignment.CenterEnd else Alignment.CenterStart).size(16.dp).clip(CircleShape).background(Color.White))
        }
        Spacer(Modifier.width(6.dp))
        T(label, 13.sp)
    }
}

@Composable
fun PhoneLayout(m: DemoModel) {
    val p = LocalPal.current
    Column(Modifier.fillMaxSize()) {
        Header(m, compact = true)
        val tab = if (!m.layoutArea && m.phTab == 1) 0 else m.phTab
        val desk = tab == 0 || tab == 4
        Box(Modifier.weight(1f).fillMaxWidth().background(if (desk) p.pult else p.center).alpha(if (m.conn != Conn.OK) 0.45f else 1f)) {
            CompositionLocalProvider(LocalPal provides if (!m.dark) p else if (desk) DarkPultPal else DarkCenterPal) {
                when (tab) {
                    0 -> PhoneFahrpult(m)
                    4 -> Lokpult(m, perPage = 1)
                    1 -> Gleisbild(m, Modifier.fillMaxSize().padding(8.dp))
                    2 -> Stellpult(m, 4, Modifier.fillMaxSize().padding(8.dp))
                    else -> Fahrstrassen(m, Modifier.fillMaxSize().padding(8.dp))
                }
            }
        }
        Row(Modifier.fillMaxWidth().height(48.dp).background(p.surface)) {
            listOf(0 to "Fahrpult", 1 to m.layoutTitle, 2 to "Stellpult", 3 to "Fahrstraßen", 4 to "Lokpult").filter { it.first != 1 || m.layoutArea }.forEach { (i, name) ->
                Box(
                    Modifier.weight(1f).fillMaxHeight().clickable { m.phTab = i }.background(if (m.phTab == i) p.surface2 else Color.Transparent),
                    contentAlignment = Alignment.Center,
                ) { T(name, 14.sp, if (m.phTab == i) p.text else p.muted, bold = m.phTab == i) }
            }
        }
    }
}

@Composable
fun PhoneFahrpult(m: DemoModel) {
    val p = LocalPal.current
    val s = m.slots[m.phSlot]
    val l = m.lok(s.lok)
    // swipe left/right changes between the two desks (concept 4.2); the knob consumes its own drags first
    val swipe = Modifier.fillMaxSize().pointerInput(Unit) {
        var dx = 0f
        detectHorizontalDragGestures(onDragEnd = {
            if (dx < -80f || dx > 80f) m.phSlot = 1 - m.phSlot
            dx = 0f
        }) { _, amount -> dx += amount }
    }
    Box(swipe) {
        if (l == null) {
            Box(Modifier.fillMaxSize().padding(24.dp).clip(R12).border(2.dp, p.line, R12).clickable { m.dialog = Dlg.Pick(m.phSlot) }, contentAlignment = Alignment.Center) {
                T("Lok wählen ⋯", 18.sp, p.muted)
            }
        } else {
            PhoneDesk(m, s, l, Modifier.fillMaxSize(), pick = true)
        }
    }
}

// Phone desk: four function keys left and right, speed knob in the middle; `pick` shows the ⋯ key.
@Composable
fun PhoneDesk(m: DemoModel, s: Slot, l: Lok, modifier: Modifier, pick: Boolean) {
    val list = l.shownFuncs
    val pages = (list.size + 7) / 8
    val page = s.page.coerceIn(0, pages - 1)
    Row(modifier) {
        Column(Modifier.width(118.dp).fillMaxHeight().padding(8.dp), verticalArrangement = Arrangement.spacedBy(6.dp)) {
            for (k in 0 until 4) {
                val fn = list.getOrNull(page * 8 + k)
                if (fn != null) FnButton(m, s, l, fn, Modifier.fillMaxWidth().weight(1f)) else Spacer(Modifier.weight(1f))
            }
        }
        Column(Modifier.weight(1f).fillMaxHeight(), horizontalAlignment = Alignment.CenterHorizontally) {
            BoxWithConstraints(Modifier.weight(1f).fillMaxWidth(), contentAlignment = Alignment.Center) {
                Knob(m, s, l, minOf(240.dp, maxWidth, maxHeight))
            }
            Box(Modifier.fillMaxWidth().height(20.dp), contentAlignment = Alignment.Center) { if (pages > 1) Dots(pages, page) { s.page = it } }
        }
        Column(Modifier.width(118.dp).fillMaxHeight().padding(8.dp), verticalArrangement = Arrangement.spacedBy(6.dp)) {
            for (k in 4 until 8) {
                val fn = list.getOrNull(page * 8 + k)
                if (fn != null) FnButton(m, s, l, fn, Modifier.fillMaxWidth().weight(1f)) else Spacer(Modifier.weight(1f))
            }
            if (pick) SmallBtn("⋯", Modifier.fillMaxWidth()) { m.dialog = Dlg.Pick(m.phSlot) }
        }
    }
}

@Composable
fun Knob(m: DemoModel, s: Slot, l: Lok, diameter: Dp = 240.dp) {
    val p = LocalPal.current
    val max = if (l.fine) 1000 else 15
    fun setFrom(o: Offset, w: Float, h: Float) {
        var deg = Math.toDegrees(atan2((o.y - h / 2).toDouble(), (o.x - w / 2).toDouble())).toFloat()
        deg = ((deg - 135f) % 360f + 360f) % 360f
        if (deg > 270f) deg = if (deg > 315f) 0f else 270f
        m.setSpeed(s, (deg / 270f * max).roundToInt())
    }
    Box(contentAlignment = Alignment.Center) {
        Canvas(
            Modifier.size(diameter)
                .pointerInput(s, l.adr) {
                    detectTapGestures { o ->
                        val w = size.width.toFloat(); val h = size.height.toFloat()
                        val inner = hypot(o.x - w / 2, o.y - h / 2) < w * 0.27f
                        if (m.can()) { if (inner) m.setDir(s, !s.fwd) else setFrom(o, w, h) }
                    }
                }
                .pointerInput(s, l.adr, "drag") {
                    detectDragGestures(onDragStart = { m.can() }) { change, _ ->
                        if (m.can(silent = true)) setFrom(change.position, size.width.toFloat(), size.height.toFloat())
                    }
                },
        ) {
            val sw = 18.dp.toPx()
            val r = size.width / 2 - sw
            val tl = Offset(center.x - r, center.y - r)
            drawArc(p.surface2, 135f, 270f, false, tl, Size(r * 2, r * 2), style = Stroke(sw, cap = StrokeCap.Round))
            val frac = s.v.toFloat() / max
            if (frac > 0f) drawArc(if (m.stopped) p.red else p.green, 135f, 270f * frac, false, tl, Size(r * 2, r * 2), style = Stroke(sw, cap = StrokeCap.Round))
            drawCircle(p.surface, size.width * 0.27f, center)
        }
        Column(horizontalAlignment = Alignment.CenterHorizontally) {
            T(if (!l.fine) "Stufe ${s.v}" else if (l.tmax > 0) "${s.v * l.tmax / 1000} km/h" else "${s.v / 10} %", 20.sp, bold = true)
            T(if (s.fwd) "▶" else "◀", 22.sp)
            T("Mitte tippen = Richtung", 10.sp, p.muted)
        }
    }
}

@Composable
fun Dialogs(m: DemoModel, d: Dlg) {
    val p = LocalPal.current
    // The dialog window is placed below the status bar: the card is at most as high as the screen without the
    // system bars, less a margin; centred there it keeps the same distance at top and bottom. The close key stays
    // at the top while the content scrolls.
    val density = LocalDensity.current
    val bars = WindowInsets.safeDrawing
    val visible = LocalView.current.height - bars.getTop(density) - bars.getBottom(density)
    val maxHeight = with(density) { visible.toDp() } - 32.dp
    Dialog(onDismissRequest = { m.dialog = null }, properties = DialogProperties(usePlatformDefaultWidth = false)) {
        Column(
            Modifier.heightIn(max = maxHeight).fillMaxWidth(0.85f).clip(RoundedCornerShape(16.dp))
                .background(p.bg).border(1.dp, p.line, RoundedCornerShape(16.dp)),
        ) {
            Row(Modifier.fillMaxWidth().padding(top = 8.dp, end = 8.dp)) {
                Spacer(Modifier.weight(1f))
                SmallBtn("✕") { m.dialog = null }
            }
            Column(
                Modifier.weight(1f, fill = false).verticalScroll(rememberScrollState()).padding(start = 18.dp, end = 18.dp, bottom = 18.dp),
                verticalArrangement = Arrangement.spacedBy(10.dp),
            ) {
                when (d) {
                    is Dlg.Pick -> PickDialog(m, d.slot)
                    Dlg.Settings -> if (LocalVm.current != null) LiveSettingsDialog(m) else SettingsDialog(m)
                    Dlg.Messages -> LiveMessagesDialog(m)
                    Dlg.SystemArray -> LiveSystemArrayDialog(m)
                    Dlg.Manual -> ManualDialog(m)
                    is Dlg.RouteInfo -> RouteInfoDialog(m, d.group, d.route)
                    is Dlg.ClearGroup -> ClearGroupDialog(m, d.group)
                    is Dlg.MemoryS88 -> MemoryS88Dialog(m, d.group)
                    is Dlg.Aspect -> AspectDialog(m, d)
                    Dlg.GoToAddress -> GoToAddressDialog(m)
                    is Dlg.LayoutSignal -> LayoutSignalDialog(m, d.article)
                    is Dlg.LayoutThreeWay -> LayoutThreeWayDialog(m, d.article)
                    is Dlg.LayoutKeys -> LayoutKeysDialog(m, d.article)
                    is Dlg.LayoutInfo -> LayoutInfoDialog(m, d.article)
                    Dlg.LayoutFiles -> LayoutFilesDialog(m)
                    Dlg.SymbolPreview -> SymbolPreviewDialog(m)
                    is Dlg.LokPicture -> LokPictureDialog(m, d.lok)
                    is Dlg.ArticleType -> ArticleTypeDialog(m, d)
                }
            }
        }
    }
}

@Composable
fun GoToAddressDialog(m: DemoModel) {
    val p = LocalPal.current
    var text by remember { mutableStateOf("") }
    val last = m.kbPages * KEYBOARD_KEYS
    val address = text.trim().toIntOrNull()
    T("Adresse anzeigen", 18.sp, bold = true)
    T("Adresse 1–$last; das Stellpult springt zum Keyboard mit dieser Adresse.", 12.sp, p.muted)
    Field(text, { text = it.filter(Char::isDigit).take(4) }, KeyboardType.Number, Modifier.fillMaxWidth(), enabled = true)
    if (text.isNotEmpty() && (address == null || address !in 1..last)) T("Nur 1–$last möglich.", 13.sp, p.red)
    Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
        Spacer(Modifier.weight(1f))
        SmallBtn("Abbrechen") { m.dialog = null }
        SmallBtn("Anzeigen") {
            if (address != null && address in 1..last) {
                m.showKeyboard((address - 1) / KEYBOARD_KEYS + 1)
                m.dialog = null
            }
        }
    }
}

@Composable
fun PickDialog(m: DemoModel, slot: Int) {
    val p = LocalPal.current
    T("Lok wählen für ${m.slots[slot].name}", 18.sp, bold = true)
    T(
        (if (m.cs3) "Lokliste der CS3" + (if (m.mappingDirect) " · Mapping & Direkt: alle Loks" else " · Mapping: nur gemappte Loks") else "Lokliste der Master-MS2") +
            " · mbcNEO legt keine Loks an und löscht keine.",
        12.sp, p.muted,
    )
    if (!m.centralKnown) T(
        if (m.conn != Conn.OK) "Nicht verbunden – keine Lokliste" else if (m.cs2Unsupported) CS2_HINT else "Zentrale wird gesucht – noch keine Lokliste",
        14.sp, p.muted,
    )
    else if (m.loks.isEmpty()) {
        T("Lokliste ${if (m.cs3) "der CS" else "der Master-MS2"} noch nicht geladen – „Daten neu laden“ unter ⚙", 14.sp, p.muted)
    }
    m.shownLoks.chunked(4).forEach { row ->
        Row(horizontalArrangement = Arrangement.spacedBy(10.dp)) {
            row.forEach { l ->
                val active = m.isActive(l)
                Column(
                    Modifier.weight(1f).clip(R12).background(p.surface).border(1.dp, p.line, R12).alpha(if (active) 1f else 0.5f)
                        .combinedClickable(onLongClick = { m.dialog = Dlg.LokPicture(l.key) }) {
                            if (active) { m.choose(slot, l.key); m.dialog = null } else m.toast("${l.name} ist nicht gemappt")
                        }.padding(10.dp),
                    verticalArrangement = Arrangement.spacedBy(4.dp),
                ) {
                    LokImg(l, m.cs3, p, Modifier.size(width = 72.dp, height = 38.dp))
                    T(l.name, 15.sp, bold = true)
                    T("Adresse ${l.adr} · ${l.proto}" + if (active) "" else " · nicht gemappt", 12.sp, p.muted)
                    SmallBtn("Bild …") { m.dialog = Dlg.LokPicture(l.key) }
                }
            }
            repeat(4 - row.size) { Spacer(Modifier.weight(1f)) }
        }
    }
    Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
        SmallBtn("Fahrpult leeren") { m.choose(slot, null); m.dialog = null }
        Spacer(Modifier.weight(1f))
        SmallBtn("Schließen") { m.dialog = null }
    }
}

@Composable
fun SettingsDialog(m: DemoModel) {
    val p = LocalPal.current
    T("Einstellungen", 18.sp, bold = true)
    T("Nur Entwurf: Werte sind Beispiele, es wird nichts gesendet.", 12.sp, p.muted)
    T("Bridge 192.168.202.221 : 15731 · CS-Adresse (Lokbilder) 192.168.202.10 · Gleisbild-Webserver (ohne CS) http://nas/anlage/", 13.sp)
    Row(horizontalArrangement = Arrangement.spacedBy(8.dp), verticalAlignment = Alignment.CenterVertically) {
        SmallBtn("Daten neu laden") { m.toast("Gleisbild, Artikel und Lokliste neu geladen (Beispiel)") }
        T("Quelle: ${if (m.cs3) "CS3" else "Master-MS2"}", 12.sp, p.muted)
        if (m.cs3) SmallBtn("Gleisbild als Dateien exportieren") { m.toast("Export (Entwurf)") }
    }
    T("Anzahl: Stellpult-Seiten 4 · Fahrpult-Plätze CU + 2 · Fahrstraßen-Gruppen 2 (nur verbunden änderbar)", 13.sp)
    T("Service: Systemarray · Meldungen · Anleitung", 13.sp, p.muted)
    T("Vorführung (nur im Entwurf):", 14.sp, bold = true)
    Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
        SmallBtn(if (m.dark) "Hell" else "Dunkel") { m.dark = !m.dark }
        SmallBtn(if (m.cs3) "Zentrale: nur MS2" else "Zentrale: CS3") { m.cs3 = !m.cs3 }
        SmallBtn(if (m.stream) "Datenstrom beenden" else "Datenstrom simulieren") { m.stream = !m.stream }
        SmallBtn("Verbindungszustand wechseln") { m.cycleConn() }
    }
    Row { Spacer(Modifier.weight(1f)); SmallBtn("Schließen") { m.dialog = null } }
}

@Composable
fun AspectDialog(m: DemoModel, d: Dlg.Aspect) {
    val p = LocalPal.current
    T("${d.name} – Signalbild wählen", 18.sp, bold = true)
    T("Mehrbegriffiges Signal, Adressen ${d.adrBase} und ${d.adrBase + 1}", 12.sp, p.muted)
    Row(horizontalArrangement = Arrangement.spacedBy(10.dp)) {
        ASPECTS.forEachIndexed { k, name ->
            val lit = m.aspect[d.key] == k
            Column(
                Modifier.weight(1f).height(120.dp).clip(R12).background(if (lit) p.surface2 else p.surface).border(2.dp, if (lit) p.accent else p.line, R12)
                    .clickable { if (m.can()) { m.setAspect(d.key, k, d.adrBase, d.name); m.dialog = null } }.padding(8.dp),
                horizontalAlignment = Alignment.CenterHorizontally,
            ) {
                ArtSymbol(ArtTyp.SIGM, null, p, Modifier.size(56.dp), k)
                T(name, 15.sp, bold = true)
                T(if (k < 2) "Adr. ${d.adrBase} ${if (k == 1) "grün" else "rot"}" else "Adr. ${d.adrBase + 1} ${if (k == 2) "grün" else "rot"}", 11.sp, p.muted)
            }
        }
    }
    Row { Spacer(Modifier.weight(1f)); SmallBtn("Schließen") { m.dialog = null } }
}
