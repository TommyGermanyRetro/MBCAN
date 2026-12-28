package de.mbcneo.android

import androidx.compose.foundation.Canvas
import androidx.compose.foundation.Image
import androidx.compose.foundation.background
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.setValue
import androidx.compose.ui.draw.clip
import androidx.compose.ui.graphics.ImageBitmap
import androidx.compose.ui.layout.ContentScale
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.unit.dp
import androidx.compose.runtime.Composable
import androidx.compose.runtime.remember
import androidx.compose.runtime.staticCompositionLocalOf
import androidx.compose.ui.Modifier
import androidx.compose.ui.geometry.CornerRadius
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.geometry.Size
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.Matrix
import androidx.compose.ui.graphics.Path
import androidx.compose.ui.graphics.StrokeCap
import androidx.compose.ui.graphics.StrokeJoin
import androidx.compose.ui.graphics.drawscope.DrawScope
import androidx.compose.ui.graphics.drawscope.Stroke
import androidx.compose.ui.graphics.drawscope.scale
import androidx.compose.ui.graphics.drawscope.withTransform
import androidx.compose.ui.graphics.nativeCanvas
import androidx.compose.ui.graphics.vector.PathParser
import androidx.compose.ui.graphics.toArgb

data class Pal(
    val bg: Color, val surface: Color, val surface2: Color, val text: Color, val muted: Color,
    val red: Color, val green: Color, val yellow: Color, val orange: Color, val grey: Color,
    val line: Color, val track: Color, val accent: Color,
    val pult: Color, val center: Color,
)

val DarkPal = Pal(
    Color(0xFF1E2124), Color(0xFF2B2F33), Color(0xFF353A3F), Color(0xFFE8EAED), Color(0xFF9AA0A6),
    Color(0xFFE53935), Color(0xFF43A047), Color(0xFFFBC02D), Color(0xFFFB8C00), Color(0xFF6B7075),
    Color(0xFF4A5056), Color(0xFFC9CDD2), Color(0xFF5C9CE6),
    Color(0xFFC8C8C8), Color(0xFFE6E6E6),
)

private val Cs3Pal = DarkPal.copy(
    bg = Color(0xFFF5F5F5), surface = Color(0xFFFFFFFF), surface2 = Color(0xFFFFFFFF),
    text = Color(0xFF000000), muted = Color(0xFF444444), grey = Color(0xFF969696),
    line = Color(0xFFB5B5B5), track = Color(0xFF4B4B4B), accent = Color(0xFF5179A6),
)

val DarkPultPal = Cs3Pal

val DarkCenterPal = Cs3Pal.copy(surface2 = Color(0xFFDADADA))

val LightPal = Pal(
    Color(0xFFF2F3F5), Color(0xFFFFFFFF), Color(0xFFE7E9EC), Color(0xFF202124), Color(0xFF5F6368),
    Color(0xFFD32F2F), Color(0xFF2E7D32), Color(0xFFF9A825), Color(0xFFEF6C00), Color(0xFF9AA0A6),
    Color(0xFFC9CDD2), Color(0xFF4A5056), Color(0xFF1A73E8),
    Color(0xFFFFFFFF), Color(0xFFF2F3F5),
)

val LocalPal = staticCompositionLocalOf { DarkPal }

fun DrawScope.label(text: String, x: Float, y: Float, color: Color, sizePx: Float, center: Boolean = false, bold: Boolean = false) {
    val paint = android.graphics.Paint().apply {
        this.color = color.toArgb()
        textSize = sizePx
        isAntiAlias = true
        isFakeBoldText = bold
        textAlign = if (center) android.graphics.Paint.Align.CENTER else android.graphics.Paint.Align.LEFT
    }
    drawContext.canvas.nativeCanvas.drawText(text, x, y, paint)
}

@Composable
fun Cs3Icon(key: String, tint: Color, modifier: Modifier) {
    if (Cs3Symbols[key] == null) return
    Canvas(modifier) { drawCs3Symbol(key, tint, size.width) }
}

// A CS3 symbol in a square of side px at the current origin; also used inside the track layout canvas.
fun DrawScope.drawCs3Symbol(key: String, tint: Color, side: Float) {
    val symbol = Cs3Symbols[key] ?: return
    val paths = symbol.paths
    val matrices = symbol.matrices
    val k = side / symbol.box
    scale(k, k, Offset.Zero) {
        symbol.shapes.forEachIndexed { i, s ->
            val c = if (s.fill == 0L) tint else Color(s.fill)
            withTransform({ matrices[i]?.let { transform(it) } }) {
                when (s.kind) {
                    0, 3 -> drawPath(paths[i]!!, c)
                    1 -> drawRoundRect(c, Offset(s.f[0], s.f[1]), Size(s.f[2], s.f[3]), CornerRadius(s.f[4]))
                    2 -> drawCircle(c, s.f[2], Offset(s.f[0], s.f[1]))
                    else -> drawOval(c, Offset(s.f[0] - s.f[2], s.f[1] - s.f[3]), Size(2 * s.f[2], 2 * s.f[3]))
                }
            }
        }
    }
}

@Composable
fun FnIcon(f: LokFn, tint: Color, modifier: Modifier) {
    val key = cs3FunctionKey(f.typ, f.nr) ?: "fct_%03d".format(50 + f.nr)
    if (Cs3Symbols[key] != null) {
        Cs3Icon(key, tint, modifier)
        return
    }
    // without CS3 symbols the own ones (TODO 7.R1); 0 and 50-81 as "F" + function number
    Canvas(modifier) {
        if (!drawOwnFunction(f.typ, tint, size.width)) {
            val k = size.width / 48f
            label("F${f.nr}", 24f * k, 30f * k, tint, 17f * k, center = true, bold = true)
        }
    }
}

fun DrawScope.multiSignal(pal: Pal, aspect: Int?, cx: Float, top: Float, k: Float) {
    val red = aspect == 0 || aspect == 3
    val green = aspect == 1 || aspect == 2
    val yellow = aspect == 2
    val white = aspect == 3
    drawRoundRect(pal.bg, Offset(cx - 10f * k, top), Size(20f * k, 40f * k), CornerRadius(8f * k))
    drawCircle(if (red) pal.red else pal.grey, 4f * k, Offset(cx, top + 7f * k))
    drawCircle(if (green) pal.green else pal.grey, 4f * k, Offset(cx, top + 16f * k))
    drawCircle(if (yellow) pal.yellow else pal.grey, 4f * k, Offset(cx, top + 25f * k))
    drawCircle(if (white) Color.White else pal.grey, 3f * k, Offset(cx - 4f * k, top + 34f * k))
    drawCircle(if (white) Color.White else pal.grey, 3f * k, Offset(cx + 4f * k, top + 34f * k))
}

@Composable
fun ArtSymbol(typ: ArtTyp, state: Boolean?, pal: Pal, modifier: Modifier, aspect: Int? = null, csTyp: String = "") {
    val on = if (state == true) "01" else "00"
    // with CS3 symbols the symbol of the article's own CS3 type (user 23.11.2026: "wieder nicht die originalen
    // Symbole"; W 1 urc_lichtsignal_HP012_SH01 = 027, not the plain multi-aspect signal 018); unknown position = basic
    val icon = CsLayout.types[csTyp]?.icon?.takeIf { it.isNotEmpty() }
    val position = when (typ) {
        ArtTyp.SIGM -> (aspect ?: 0).coerceIn(0, 3)
        ArtTyp.ENT -> if (state == false) 1 else 0
        // three-way turnout: position 0-2 from both addresses (DemoModel.artAspect)
        else -> if (csTyp == AccessoryList.THREE_WAY || csTyp == AccessoryList.SLIP_TWO_DRIVES ||
            AccessoryList.threeAspects(csTyp)
        ) (aspect ?: 0) else if (state == true) 1 else 0
    }
    val typed = icon?.let { "mag_%s_%02d".format(it, position) }?.takeIf { Cs3Symbols[it] != null }
        ?: icon?.let { "mag_%s_00".format(it) }?.takeIf { Cs3Symbols[it] != null }
    if (typed != null && typ != ArtTyp.SIGM2) {
        Cs3Icon(typed, pal.text, modifier)
        return
    }
    val key = when (typ) {
        ArtTyp.WL -> "mag_006_$on"
        ArtTyp.WR -> "mag_005_$on"
        ArtTyp.SIG -> "mag_015_$on"
        ArtTyp.SIGM -> aspect?.let { "mag_018_%02d".format(it.coerceIn(0, 3)) }
        ArtTyp.ENT -> if (state == false) "mag_003_01" else "mag_003_00"
        ArtTyp.LICHT -> "mag_036_$on"
        // other types (double slip ...): the symbol number of the CS3 type table (only with CS3 symbols, user
        // 22.11.2026: once a CS3 was connected its symbols are used, the own ones only without)
        ArtTyp.SONST -> CsLayout.types[csTyp]?.icon?.takeIf { it.isNotEmpty() }?.let { "mag_${it}_$on" }
        ArtTyp.SIGM2 -> null
    }
    if (key != null && Cs3Symbols[key] != null) {
        Cs3Icon(key, pal.text, modifier)
        return
    }
    // without CS3 symbols the own one of the article's type; a multi-aspect signal without known aspect stays grey below
    if (csTyp in OwnTypes.TABLE && typ != ArtTyp.SIGM2 && (typ != ArtTyp.SIGM || aspect != null)) {
        Canvas(modifier) { drawOwnArticle(csTyp, position, size.width) }
        return
    }
    // article without type: same type and position as the CS3 key above
    val own = when (typ) {
        ArtTyp.WL -> "linksweiche" to if (state == true) 1 else 0
        ArtTyp.WR -> "rechtsweiche" to if (state == true) 1 else 0
        ArtTyp.SIG -> "lichtsignal_HP01" to if (state == true) 1 else 0
        ArtTyp.SIGM -> aspect?.let { "lichtsignal_HP012_SH01" to it.coerceIn(0, 3) }
        ArtTyp.ENT -> "entkupplungsgleis_1" to if (state == false) 1 else 0
        ArtTyp.LICHT -> "licht_lampe" to if (state == true) 1 else 0
        // single-address types without own ArtTyp: double slip with one drive, Y turnout, scissors (CS3 positions)
        ArtTyp.SONST -> when (csTyp) {
            "dkw_1antrieb", "y_weiche", "hosentraeger" -> csTyp to if (state == true) 1 else 0
            AccessoryList.THREE_WAY, AccessoryList.SLIP_TWO_DRIVES -> csTyp to (aspect ?: 0)
            else -> null
        }
        ArtTyp.SIGM2 -> null
    }
    if (own != null) {
        Canvas(modifier) { drawOwnArticle(own.first, own.second, size.width) }
        return
    }
    Canvas(modifier) {
        val k = size.width / 48f
        fun p(x: Float, y: Float) = Offset(x * k, y * k)
        val g = pal.green; val r = pal.red; val m = pal.grey
        when (typ) {
            ArtTyp.SIGM -> multiSignal(pal, aspect, 24f * k, 2f * k, k)
            ArtTyp.SIGM2 -> label("→ 15", 24f * k, 28f * k, pal.muted, 12f * k, center = true)
            ArtTyp.WL, ArtTyp.WR -> {
                val dx = if (typ == ArtTyp.WL) -12f else 12f
                drawLine(if (state == true) g else m, p(24f, 44f), p(24f, 4f), 5f * k, StrokeCap.Round)
                drawLine(if (state == false) r else m, p(24f, 30f), p(24f + dx, 8f), 5f * k, StrokeCap.Round)
            }
            ArtTyp.SIG -> {
                drawRoundRect(pal.bg, p(16f, 4f), Size(16f * k, 30f * k), CornerRadius(8f * k))
                drawCircle(if (state == false) r else m, 5f * k, p(24f, 12f))
                drawCircle(if (state == true) g else m, 5f * k, p(24f, 26f))
                drawLine(pal.muted, p(24f, 34f), p(24f, 44f), 3f * k)
            }
            ArtTyp.ENT -> {
                drawLine(pal.muted, p(6f, 30f), p(42f, 30f), 3f * k)
                drawLine(pal.muted, p(6f, 38f), p(42f, 38f), 3f * k)
                drawRoundRect(if (state == false) r else if (state == true) g else m, p(18f, if (state == false) 18f else 24f), Size(12f * k, 8f * k), CornerRadius(2f * k))
            }
            ArtTyp.SONST -> {
                drawCircle(when (state) { true -> g; false -> r; null -> m }, 14f * k, p(24f, 24f))
                drawCircle(pal.muted, 14f * k, p(24f, 24f), style = Stroke(2f * k))
            }
            ArtTyp.LICHT -> {
                if (state == true) drawCircle(pal.yellow, 10f * k, p(24f, 20f))
                drawCircle(if (state == null) m else pal.yellow, 10f * k, p(24f, 20f), style = Stroke(3f * k))
                drawLine(pal.muted, p(19f, 34f), p(29f, 34f), 3f * k)
                drawLine(pal.muted, p(20f, 39f), p(28f, 39f), 3f * k)
            }
        }
    }
}

@Composable
fun LokImg(lok: Lok?, withPicture: Boolean, pal: Pal, modifier: Modifier) {
    val host = LocalCsHost.current
    val tree = LocalLokTree.current
    val choice = lok?.let { LocalLokChoice.current(it) }
    // 1. picture of the CS from the loco data (kept on the device, also without connection; always first, user
    // 22.11.2026), 2. picture chosen in the app (LokPicture.kt), 3. loco picture folder by name
    if (lok != null && (lok.icon.isNotBlank() || tree.isNotBlank() || choice != null)) {
        val context = LocalContext.current
        var image by remember(host, tree, lok.icon, lok.name, choice) {
            mutableStateOf(if (lok.icon.isNotBlank()) LokImages.cached(host, lok.icon) else null)
        }
        LaunchedEffect(host, tree, lok.icon, lok.name, choice, withPicture) {
            if (lok.icon.isNotBlank()) {
                if (image == null) image = LokImages.stored(context, host, lok.icon)
                if (host.isNotBlank() && LokImages.refresh(context, host, lok.icon)) {
                    image = LokImages.stored(context, host, lok.icon)
                }
            }
            if (image == null && choice != null) image = loadLokChoice(context, tree, choice)
            if (image == null && tree.isNotBlank()) {
                image = LokImages.fromFolder(context, tree, listOf(lok.icon, lok.name))
            }
        }
        image?.let {
            Image(it, lok.name, modifier.clip(RoundedCornerShape(6.dp)).background(pal.bg), contentScale = ContentScale.Fit)
            return
        }
    }
    Canvas(modifier) {
        val k = size.width / 56f
        fun p(x: Float, y: Float) = Offset(x * k, y * k)
        drawRoundRect(pal.bg, Offset.Zero, size, CornerRadius(6f * k))
        if (lok == null || !withPicture) {
            val st = Stroke(2f * k)
            drawLine(pal.muted, p(10f, 22f), p(46f, 22f), 2f * k)
            drawRect(pal.muted, p(14f, 12f), Size(18f * k, 10f * k), style = st)
            drawRect(pal.muted, p(32f, 15f), Size(10f * k, 7f * k), style = st)
            return@Canvas
        }
        val c = when (lok.proto) { Proto.MFX -> Color(0xFF5C9CE6); Proto.DCC -> Color(0xFF43A047); Proto.MM -> Color(0xFFFB8C00) }
        drawRoundRect(c, p(6f, 10f), Size(44f * k, 12f * k), CornerRadius(3f * k))
        drawRect(c.copy(alpha = 0.7f), p(10f, 5f), Size(16f * k, 6f * k))
        drawCircle(pal.muted, 3f * k, p(14f, 24f))
        drawCircle(pal.muted, 3f * k, p(42f, 24f))
    }
}
