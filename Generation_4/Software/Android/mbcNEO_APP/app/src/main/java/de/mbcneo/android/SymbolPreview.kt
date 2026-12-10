package de.mbcneo.android

import androidx.compose.foundation.Canvas
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.ExperimentalLayoutApi
import androidx.compose.foundation.layout.FlowRow
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.runtime.Composable
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp

// Review of the own article symbols (TODO 7.R1, draft 19.11.2026): every CS3 article type with all positions,
// own symbol left, the CS3 symbol right for comparison. Temporary, opened from the settings.
@OptIn(ExperimentalLayoutApi::class)
@Composable
fun SymbolPreviewDialog(m: DemoModel) {
    val p = LocalPal.current
    T("Eigene Artikel-Symbole (Entwurf) – links eigen, rechts CS3", 18.sp, bold = true)
    val types = CsLayout.types.entries.sortedBy { it.value.icon.ifEmpty { "999" } }
    val missing = ArrayList<String>()
    FlowRow(horizontalArrangement = Arrangement.spacedBy(10.dp), verticalArrangement = Arrangement.spacedBy(10.dp)) {
        for ((typ, type) in types) {
            val states = type.states.coerceAtLeast(1).coerceAtMost(6)
            val probe = androidx.compose.ui.graphics.ImageBitmap(1, 1)
            var has = true
            androidx.compose.ui.graphics.drawscope.CanvasDrawScope().draw(
                androidx.compose.ui.unit.Density(1f), androidx.compose.ui.unit.LayoutDirection.Ltr,
                androidx.compose.ui.graphics.Canvas(probe), androidx.compose.ui.geometry.Size(1f, 1f),
            ) { has = drawOwnArticle(typ, 0, 1f) }
            if (!has) missing += typ
            Column(
                Modifier.clip(RoundedCornerShape(10.dp)).background(p.surface).border(1.dp, p.line, RoundedCornerShape(10.dp))
                    .padding(8.dp),
                horizontalAlignment = Alignment.CenterHorizontally,
            ) {
                T(if (has) typ else "$typ (fehlt)", 11.sp, if (has) p.muted else Color(0xFFE53935))
                Row(horizontalArrangement = Arrangement.spacedBy(6.dp)) {
                    for (s in 0 until states) {
                        Column(horizontalAlignment = Alignment.CenterHorizontally) {
                            Row {
                                Box(Modifier.size(56.dp).background(Color(0xFFF5F5F5))) {
                                    if (has) Canvas(Modifier.size(56.dp)) { drawOwnArticle(typ, s, size.width) }
                                }
                                Spacer(Modifier.width(2.dp))
                                Box(Modifier.size(56.dp).background(Color(0xFFF5F5F5))) {
                                    val key = "mag_%s_%02d".format(type.icon, s)
                                    Canvas(Modifier.size(56.dp)) { drawCs3Symbol(key, Color(0xFF7A7A7A), size.width) }
                                }
                            }
                            T("Stellung $s", 10.sp, p.muted)
                        }
                    }
                }
            }
        }
    }
    if (missing.isNotEmpty()) T("Noch ohne eigenes Symbol: ${missing.joinToString(", ")}", 12.sp, p.muted)
    T("Eigene Funktions-Symbole (Entwurf) – links eigen, rechts CS3", 18.sp, bold = true)
    FlowRow(horizontalArrangement = Arrangement.spacedBy(8.dp), verticalArrangement = Arrangement.spacedBy(8.dp)) {
        for ((nr, kind) in OwnFunctions.KINDS) {
            Column(
                Modifier.clip(RoundedCornerShape(8.dp)).background(p.surface).padding(4.dp),
                horizontalAlignment = Alignment.CenterHorizontally,
            ) {
                Row {
                    Box(Modifier.size(44.dp).background(Color(0xFF3C4043))) {
                        Canvas(Modifier.size(44.dp)) { drawOwnFunction(nr, Color(0xFFE8EAED), size.width) }
                    }
                    Spacer(Modifier.width(2.dp))
                    Box(Modifier.size(44.dp).background(Color(0xFF3C4043))) {
                        Canvas(Modifier.size(44.dp)) { drawCs3Symbol("fct_%03d".format(nr), Color(0xFFE8EAED), size.width) }
                    }
                }
                T("$nr ${kind.name.lowercase()}", 9.sp, p.muted)
            }
        }
    }
    Row { Box(Modifier.weight(1f)); SmallBtn("Schließen") { m.dialog = null } }
}
