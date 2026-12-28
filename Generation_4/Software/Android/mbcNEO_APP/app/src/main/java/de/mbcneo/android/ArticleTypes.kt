package de.mbcneo.android

import androidx.compose.foundation.Canvas
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.clickable
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.ExperimentalLayoutApi
import androidx.compose.foundation.layout.FlowRow
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.text.input.KeyboardType
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import de.mbcneo.android.core.AccessoryStates

// Own article types of the Stellpult at the MS2 (concept 5.4.1, TODO 3.7/3.8): the CS3 type is chosen, symbol, number of
// addresses, keys and switching sequence follow from it.
class ArticleChoice(val typ: String, val label: String)

val ARTICLE_CHOICES: List<Pair<String, List<ArticleChoice>>> = listOf(
    "Weichen" to listOf(
        ArticleChoice("linksweiche", "Weiche links"),
        ArticleChoice("rechtsweiche", "Weiche rechts"),
        ArticleChoice("y_weiche", "Y-Weiche"),
        ArticleChoice("dreiwegweiche", "Dreiwegweiche"),
        ArticleChoice("dkw_1antrieb", "DKW, 1 Antrieb"),
        ArticleChoice("dkw_2antriebe", "DKW, 2 Antriebe"),
        ArticleChoice("hosentraeger", "Hosenträger"),
    ),
    "Lichtsignale" to listOf(
        ArticleChoice("lichtsignal_HP01", "Hp0/Hp1"),
        ArticleChoice("lichtsignal_HP02", "Hp0/Hp2"),
        ArticleChoice("lichtsignal_SH01", "Sh0/Sh1"),
        ArticleChoice("lichtsignal_HP012", "Hp0/Hp1/Hp2"),
        ArticleChoice("urc_lichtsignal_HP012", "Hp0/Hp1/Hp2 (urc)"),
        ArticleChoice("lichtsignal_HP012_SH01", "Hp0/Hp1/Hp2/Sh1"),
        ArticleChoice("urc_lichtsignal_HP012_SH01", "Hp0/Hp1/Hp2/Sh1 (urc)"),
        ArticleChoice("lichtvorsignal_VR012", "Vr0/Vr1/Vr2"),
        ArticleChoice("urc_lichtvorsignal_HP012", "Vr0/Vr1/Vr2 (urc)"),
    ),
    "Formsignale" to listOf(
        ArticleChoice("formsignal_HP01", "Hp0/Hp1"),
        ArticleChoice("formsignal_HP02", "Hp0/Hp2"),
        ArticleChoice("formsignal_SH01", "Sh0/Sh1"),
        ArticleChoice("formsignal_HP012", "Hp0/Hp1/Hp2"),
        ArticleChoice("profi_formsignal_HP012", "Hp0/Hp1/Hp2 (profi)"),
        ArticleChoice("formsignal_HP012_SH01", "Hp0/Hp1/Hp2/Sh1"),
        ArticleChoice("profi_vorsignal_HP01", "Vr0/Vr1 (profi)"),
        ArticleChoice("profi_vorsignal_HP012", "Vr0/Vr1/Vr2 (profi)"),
    ),
    "Entkuppler" to listOf(
        ArticleChoice("entkupplungsgleis", "Taster"),
        ArticleChoice("entkupplungsgleis_1", "zwei Tasten"),
    ),
    "Licht" to listOf(
        ArticleChoice("licht_lampe", "Lampe"),
        ArticleChoice("licht_str_lampe", "Straßenlampe"),
        ArticleChoice("licht_neon", "Neonlicht"),
        ArticleChoice("signallampe_rt", "Signallampe rot"),
        ArticleChoice("signallampe_gn", "Signallampe grün"),
        ArticleChoice("signallampe_ge", "Signallampe gelb"),
    ),
    "Sonstiges" to listOf(
        ArticleChoice("std_rot_gruen", "rot/grün"),
        ArticleChoice("k84_ausgang", "Schaltausgang"),
        ArticleChoice("schranke", "Schranke"),
        ArticleChoice("andreas", "Andreaskreuz"),
        ArticleChoice("sound_betrieb", "Geräusch"),
    ),
)

// Positions of a type on several addresses with their commands (address offset, green), as DemoModel sends them.
fun articleSteps(typ: String): List<Pair<String, List<Pair<Int, Boolean>>>> = when {
    typ == AccessoryList.THREE_WAY -> listOf(
        "links" to listOf(1 to true, 0 to false), "gerade" to listOf(1 to true, 0 to true), "rechts" to listOf(0 to true, 1 to false),
    )
    typ == AccessoryList.SLIP_TWO_DRIVES -> listOf(
        "gerade /" to listOf(1 to false, 0 to false), "gerade \\" to listOf(1 to true, 0 to true),
        "rechts" to listOf(0 to true, 1 to false), "links" to listOf(0 to false, 1 to true),
    )
    typ == AccessoryList.FORM_SIGNAL_FOUR -> listOf(
        "Hp0" to listOf(0 to false), "Hp1" to listOf(0 to false, 1 to true),
        "Sh1" to listOf(0 to false, 2 to true), "Hp2" to listOf(0 to false, 2 to true, 0 to true),
    )
    typ == AccessoryList.LIGHT_SIGNAL_FOUR -> listOf(
        "Hp0" to listOf(0 to false), "Hp1" to listOf(0 to false, 1 to false, 1 to true),
        "Sh1" to listOf(0 to false, 1 to false), "Hp2" to listOf(0 to false, 1 to false, 0 to true),
    )
    AccessoryList.typ(typ) == ArtTyp.SIGM -> listOf(
        "Hp0" to listOf(0 to false), "Hp1" to listOf(0 to true), "Sh1" to listOf(1 to false), "Hp2" to listOf(1 to true),
    )
    AccessoryList.threeAspects(typ) -> {
        val n = if (typ.contains("vorsignal")) "Vr" else "Hp"
        if (AccessoryList.singleCommandThreeAspects(typ)) {
            listOf("${n}0" to listOf(0 to false), "${n}1" to listOf(0 to true), "${n}2" to listOf(1 to true))
        } else {
            listOf("${n}0" to listOf(0 to false), "${n}1" to listOf(0 to false, 1 to true), "${n}2" to listOf(0 to true))
        }
    }
    else -> emptyList()
}

// One line per article: "MM|DCC <tab> address <tab> type <tab> name".
fun encodeOwnArticles(map: Map<Int, CsArticle>): String =
    map.toSortedMap().values.joinToString("\n") { "${if (it.dcc) "DCC" else "MM"}\t${it.address}\t${it.csTyp}\t${it.name}" }

fun decodeOwnArticles(text: String): Map<Int, CsArticle> = text.lineSequence().mapNotNull { line ->
    val parts = line.split('\t', limit = 4)
    val address = parts.getOrNull(1)?.toIntOrNull() ?: return@mapNotNull null
    if (parts.size < 4 || address <= 0 || parts[2].isEmpty()) return@mapNotNull null
    val dcc = parts[0] == "DCC"
    AccessoryStates.locId(address, dcc) to CsArticle(address, parts[3], AccessoryList.typ(parts[2]), dcc, parts[2])
}.toMap()

@OptIn(ExperimentalLayoutApi::class)
@Composable
fun ArticleTypeDialog(m: DemoModel, d: Dlg.ArticleType) {
    val p = LocalPal.current
    val locId = AccessoryStates.locId(d.address, d.dcc)
    val current = m.shownArticles[locId]
    var typ by remember(d) { mutableStateOf(current?.csTyp.orEmpty()) }
    var name by remember(d) { mutableStateOf(current?.name.orEmpty()) }
    val count = AccessoryList.addressCount(typ)
    val blocked = if (typ.isEmpty()) null else m.ownArticleBlocked(d.address, d.dcc, typ)
    T("Artikel ${if (d.dcc) "DCC" else "MM"} ${d.address}", 18.sp, bold = true)
    Row(verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.spacedBy(8.dp)) {
        T("Name", 14.sp, modifier = Modifier.width(60.dp))
        Field(name, { text -> name = text.filter { it >= ' ' }.take(OWN_NAME_LENGTH) }, KeyboardType.Text, Modifier.weight(1f), enabled = true)
        if (locId in m.ownArticles) SmallBtn("Zurücksetzen") {
            m.clearOwnArticle(d.address, d.dcc)
            m.dialog = null
        }
        SmallBtn("Speichern", color = if (typ.isEmpty() || blocked != null) p.muted else p.text) {
            if (typ.isNotEmpty() && m.setOwnArticle(d.address, d.dcc, typ, name)) m.dialog = null
        }
    }
    if (typ.isEmpty()) T("Artikeltyp wählen", 13.sp, p.muted)
    if (count > 1) T("Belegt die Adressen ${d.address} bis ${d.address + count - 1}", 13.sp, p.muted)
    if (blocked != null) T(blocked, 13.sp, p.red)
    else if (typ.isNotEmpty()) m.ownArticleConflicts(d.address, d.dcc, typ).forEach {
        T("Adresse ${it.address} gehört bisher zu ${it.name.ifEmpty { "einem anderen Artikel" }} und wird mitbelegt", 13.sp, p.red)
    }
    articleSteps(typ).forEach { (position, steps) ->
        T("$position: " + steps.joinToString(", dann ") { (offset, green) -> "${d.address + offset} ${if (green) "grün" else "rot"}" }, 13.sp, p.muted)
    }
    ARTICLE_CHOICES.forEach { (group, choices) ->
        T(group, 15.sp, bold = true)
        FlowRow(horizontalArrangement = Arrangement.spacedBy(8.dp), verticalArrangement = Arrangement.spacedBy(8.dp)) {
            choices.forEach { c ->
                val on = c.typ == typ
                val shape = RoundedCornerShape(10.dp)
                Column(
                    Modifier.width(150.dp).clip(shape).background(if (on) p.surface2 else p.surface)
                        .border(if (on) 3.dp else 1.dp, if (on) p.accent else p.line, shape).clickable { typ = c.typ }.padding(6.dp),
                    horizontalAlignment = Alignment.CenterHorizontally,
                ) {
                    ArticleTypeIcon(c.typ, Modifier.size(52.dp))
                    T(c.label, 12.sp, bold = on)
                }
            }
        }
    }
    Row(Modifier.fillMaxWidth()) { Spacer(Modifier.weight(1f)); SmallBtn("Abbrechen") { m.dialog = null } }
}

// CS3 symbol of the type when there, else the own one.
@Composable
private fun ArticleTypeIcon(typ: String, modifier: Modifier) {
    val p = LocalPal.current
    val key = "mag_%s_00".format(CsLayout.types[typ]?.icon.orEmpty())
    if (Cs3Symbols[key] != null) Cs3Icon(key, p.text, modifier)
    else Canvas(modifier) { drawOwnArticle(typ, 0, size.width) }
}

const val OWN_NAME_LENGTH = 20
const val PREF_OWN_ARTICLES = "ownArticles"
