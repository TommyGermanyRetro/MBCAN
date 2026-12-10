package de.mbcneo.android

import androidx.compose.foundation.Image
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.clickable
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.ExperimentalLayoutApi
import androidx.compose.foundation.layout.FlowRow
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.runtime.staticCompositionLocalOf
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.graphics.ImageBitmap
import androidx.compose.ui.layout.ContentScale
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.text.input.KeyboardType
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.withContext

// Picture chosen by the user for a loco (user 22.11.2026): long press on a loco opens the choice of all pictures in
// the loco picture folder and all pictures a CS delivered. Order of the pictures shown (user 22.11.2026): the
// picture of the CS that comes with the loco data (".icon") always first, even when a choice was made in the app;
// then the choice; then the folder by "<.icon>.png" / "<loco name>.png". Choices are kept per central (CS / MS2)
// and loco name: "cs:Name" or "ms2:Name" -> "ordner:<file name without .png>" or "cs:<.icon>".

const val PREF_LOK_PICTURES = "lokPictures"
// last chosen loco per kind of central and Fahrpult, "KIND<TAB>slot<TAB>name" per line (DemoModel.deskLoks)
const val PREF_DESK_LOKS = "deskLoks"

// Choice of the shown loco (null = automatic); provided by MainActivity from DemoModel.
val LocalLokChoice = staticCompositionLocalOf<(Lok) -> String?> { { null } }

fun encodeLokPictures(map: Map<String, String>): String = map.entries.joinToString("\n") { "${it.key}\t${it.value}" }

fun decodeLokPictures(text: String): Map<String, String> =
    text.lineSequence().mapNotNull { line ->
        val i = line.indexOf('\t')
        if (i <= 0) null else line.substring(0, i) to line.substring(i + 1)
    }.toMap()

// Loads the picture of a choice ("ordner:..." or "cs:...").
suspend fun loadLokChoice(context: android.content.Context, tree: String, choice: String): ImageBitmap? = when {
    choice.startsWith("ordner:") ->
        if (tree.isBlank()) null else LokImages.fromFolder(context, tree, listOf(choice.removePrefix("ordner:")))
    choice.startsWith("cs:") -> LokImages.stored(context, "", choice.removePrefix("cs:"))
    else -> null
}

private const val MAX_SHOWN = 60

@OptIn(ExperimentalLayoutApi::class)
@Composable
fun LokPictureDialog(m: DemoModel, lokKey: Int) {
    val p = LocalPal.current
    val context = LocalContext.current
    val lok = m.lok(lokKey) ?: run { m.dialog = null; return }
    val key = m.lokPictureKey(lok)
    // search preset: first word, with the second one when the first is short ("BR 101 047-9" -> "BR 101")
    var search by remember {
        val words = lok.name.trim().split(' ').filter { it.isNotEmpty() }
        mutableStateOf(if (words.size > 1 && words[0].length <= 3) "${words[0]} ${words[1]}" else words.firstOrNull() ?: "")
    }
    var names by remember { mutableStateOf<List<String>>(emptyList()) }
    LaunchedEffect(m.lokTree) {
        names = withContext(Dispatchers.IO) {
            val folder = if (m.lokTree.isBlank()) emptyList() else LokImages.folderNames(context, m.lokTree).map { "ordner:$it" }
            LokImages.csNames(context).map { "cs:$it" } + folder
        }
    }
    T("Lokbild für ${lok.name}", 18.sp, bold = true)
    T(
        (if (lok.icon.isNotBlank()) "Das Bild der Zentrale (${lok.icon}) hat immer Vorrang; die Wahl gilt nur, solange sie keins liefert. "
        else "") + "Bilder aus dem Lokbilder-Ordner und von der CS geholte Bilder. Die Dateien bleiben unverändert.",
        12.sp, p.muted,
    )
    if (m.lokTree.isBlank()) T("Kein Lokbilder-Ordner gewählt (⚙ Einstellungen)", 13.sp, p.red)
    Row(verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.spacedBy(8.dp)) {
        T("Suche", 14.sp, modifier = Modifier.width(60.dp))
        Field(search, { search = it }, KeyboardType.Text, Modifier.weight(1f), enabled = true)
    }
    val words = search.trim().lowercase().split(' ').filter { it.isNotEmpty() }
    val hits = names.filter { n -> val l = n.substringAfter(':').lowercase(); words.all { it in l } }
    val current = m.lokPictures[key]
    T(
        "${hits.size} Treffer" + (if (hits.size > MAX_SHOWN) " – die ersten $MAX_SHOWN, Suche verfeinern" else "") +
            (current?.let { " · gewählt: ${it.substringAfter(':')}" } ?: " · automatisch"),
        12.sp, p.muted,
    )
    FlowRow(horizontalArrangement = Arrangement.spacedBy(8.dp), verticalArrangement = Arrangement.spacedBy(8.dp)) {
        for (choice in hits.take(MAX_SHOWN)) {
            val chosen = choice == current
            Column(
                Modifier.width(140.dp).clip(RoundedCornerShape(8.dp)).background(p.surface)
                    .border(if (chosen) 2.dp else 1.dp, if (chosen) p.accent else p.line, RoundedCornerShape(8.dp))
                    .clickable { m.setLokPicture(key, choice); m.dialog = null }.padding(6.dp),
                horizontalAlignment = Alignment.CenterHorizontally,
            ) {
                var image by remember(choice) { mutableStateOf<ImageBitmap?>(null) }
                LaunchedEffect(choice) { image = loadLokChoice(context, m.lokTree, choice) }
                Box(Modifier.size(width = 128.dp, height = 48.dp).background(p.bg), contentAlignment = Alignment.Center) {
                    image?.let { Image(it, choice, Modifier.fillMaxWidth(), contentScale = ContentScale.Fit) }
                }
                T(choice.substringAfter(':'), 10.sp, p.muted)
                if (choice.startsWith("cs:")) T("von der CS", 9.sp, p.muted)
            }
        }
    }
    Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
        SmallBtn("Automatisch") { m.setLokPicture(key, null); m.dialog = null }
        Box(Modifier.weight(1f))
        SmallBtn("Schließen") { m.dialog = null }
    }
}
