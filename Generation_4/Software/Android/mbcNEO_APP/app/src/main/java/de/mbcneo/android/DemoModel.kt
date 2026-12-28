package de.mbcneo.android

import de.mbcneo.android.core.LedState
import de.mbcneo.android.core.Mbc89Memory
import de.mbcneo.android.core.MemoryCommand
import de.mbcneo.android.core.MemoryEntry
import de.mbcneo.android.core.MemoryRouteCall
import de.mbcneo.android.core.MemoryRouteView
import de.mbcneo.android.core.AccessoryStates
import de.mbcneo.android.core.S88States
import androidx.compose.runtime.derivedStateOf
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableFloatStateOf
import androidx.compose.runtime.mutableIntStateOf
import androidx.compose.runtime.mutableStateListOf
import androidx.compose.runtime.mutableStateMapOf
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.setValue
import de.mbcneo.android.core.DirectLocoState
import de.mbcneo.android.core.LocomotiveCommand
import de.mbcneo.android.core.LocomotiveState

enum class Proto { MM, DCC, MFX }

// One loco function: number, CS symbol number (`..typ`, 0 = none) and momentary flag.
data class LokFn(val nr: Int, val typ: Int, val moment: Boolean = false)

private fun funcs(vararg typ: Int, moment: Set<Int> = emptySet()) =
    typ.mapIndexed { nr, t -> LokFn(nr, t, nr in moment) }

private val MM_DEMO = funcs(1, 0, 10, 0, 0)

private val MFX16 = funcs(1, 5, 10, 7, 2, 8, 9, 0, 0, 5, 10, 2, 0, 0, 0, 0, moment = setOf(2))

// key: unique within the list (two entries of the CS list may share an address).
data class Lok(
    val adr: Int,
    val name: String,
    val proto: Proto,
    val tmax: Int = 0,
    val funcs: List<LokFn> = MM_DEMO,
    val key: Int = adr,
    val uid: Int = adr,
    val icon: String = "",
) {
    val fine: Boolean get() = proto != Proto.MM
    // DCC/mfx: only functions with a symbol, as on the CS3; MM: always f0-f4.
    val shownFuncs: List<LokFn> get() = if (fine) funcs.filter { it.typ != 0 } else (0..4).map { nr -> funcs.find { it.nr == nr } ?: LokFn(nr, 0) }
}

val LOKS = listOf(
    Lok(24, "BR 216", Proto.MFX, 140, MFX16),
    Lok(12, "V 200", Proto.MM),
    Lok(3, "Köf III", Proto.DCC, 45, funcs(1, 5, 10, 9, 8, 2, 0, 0, 0, 0, moment = setOf(2))),
    Lok(45, "ICE 3", Proto.MFX, 330, MFX16.take(12)),
    Lok(8, "BR 01", Proto.MM),
    Lok(31, "E 10", Proto.DCC, 150, funcs(1, 5, 10, 2, 0, 0, 0, 0, moment = setOf(2))),
)

class Slot(val name: String, lok: Int?) {
    var lok by mutableStateOf(lok)
    var v by mutableIntStateOf(0)
    var fwd by mutableStateOf(true)
    val fn = mutableStateMapOf<Int, Boolean>()
    var page by mutableIntStateOf(0)
}

enum class ArtTyp { WL, WR, SIG, SIGM, SIGM2, ENT, LICHT, SONST }

val ASPECTS = listOf("Hp0", "Hp1", "Hp2", "Sh1")

// Position order of a multi-aspect signal in the CS3 (`magstat` .stellung, user 13.11.2026).
val CS_ASPECTS = listOf("Hp0", "Hp1", "Sh1", "Hp2")
val LAMP_ASPECTS = listOf("Aus", "Rot", "Grün", "Gelb")

// csTyp: CS type name, for types without own ArtTyp (double slip) to draw the own symbol
// partOf: second address of a two-address article (three-way turnout, double slip with two drives): own red/green
// keys, "belegt durch <name>" instead of the symbol
data class Artikel(
    val typ: ArtTyp,
    val name: String,
    val greenOutput: Boolean = false,
    val taster: Boolean = false,
    val csTyp: String = "",
    val partOf: Boolean = false,
)

// Stellpult pages (concept 5.4, user 17.11.2026, CS2 manual "Keyboard": MM 320 = 20 Keyboards, DCC 2048 = 128
// Keyboards; MS2 manual: Keyboard 1-320). At a CS the Stellpult shows either MM or DCC addresses; the MS2 has MM.
const val KEYBOARD_KEYS = 16
const val MM_KEYBOARDS = 20
const val DCC_KEYBOARDS = 128

// One chip of a route: article and position, or a follow-up route.
data class Step(val adr: String, val green: Boolean, val presses: Int, val follow: Boolean = false)

enum class Conn { OK, WAIT, LOST, OFF, FAIL }

enum class Tab { GLEISBILD, STELLPULT, FAHRSTRASSEN, LOKPULT }

sealed interface Dlg {
    data class Pick(val slot: Int) : Dlg
    data object Settings : Dlg
    data class RouteInfo(val group: Int, val route: Int) : Dlg
    data class ClearGroup(val group: Int) : Dlg
    data class MemoryS88(val group: Int) : Dlg
    data class Aspect(val key: Int, val name: String, val adrBase: Int) : Dlg
    data object Messages : Dlg
    data object SystemArray : Dlg
    data object Manual : Dlg
    data object GoToAddress : Dlg
    data class LayoutSignal(val article: LayoutArticle) : Dlg
    data class LayoutThreeWay(val article: LayoutArticle) : Dlg
    data class LayoutKeys(val article: LayoutArticle) : Dlg
    data class LayoutInfo(val article: LayoutArticle) : Dlg
    data object LayoutFiles : Dlg
    data object SymbolPreview : Dlg
    data class LokPicture(val lok: Int) : Dlg
    data class ArticleType(val address: Int, val dcc: Boolean) : Dlg
}

class DemoModel {
    var toast: (String) -> Unit = {}
    var sendStopGo: ((Boolean) -> Unit)? = null
    var toggleConnection: (() -> Unit)? = null
    var connText by mutableStateOf("")

    var dark by mutableStateOf(true)
    // colour scheme (6.2, user 22.11.2026): "system" follows the device, "light", "dark"; kept in the settings
    var themeMode by mutableStateOf(THEME_SYSTEM)
    var saveTheme: (String) -> Unit = {}
    // feedback (concept 6.4, user 22.11.2026): short vibration on every switching touch, long one on STOP;
    // can be switched off in the settings
    var vibration by mutableStateOf(true)
    var saveVibration: (Boolean) -> Unit = {}
    var vibrate: (Boolean) -> Unit = {}

    fun buzz(long: Boolean = false) {
        if (vibration) vibrate(long)
    }

    // Commands waiting for their echo from the bus (concept 6.4): accessory locId -> (echo counter at sending, time).
    // A tile shows a running border until accessoryEcho of the address changes or PENDING_MS passed.
    val accPending = mutableStateMapOf<Int, Pair<Long, Long>>()

    fun markPending(locId: Int) {
        accPending[locId] = (accessoryEcho[locId] ?: -1L) to System.currentTimeMillis()
    }

    // Send time of the oldest command of tile i still without echo, null when none.
    fun artPending(i: Int): Long? =
        pendingIds(i).mapNotNull { id ->
            accPending[id]?.takeIf { (accessoryEcho[id] ?: -1L) == it.first }?.second
        }.minOrNull()

    fun clearPending(i: Int) {
        pendingIds(i).forEach { accPending.remove(it) }
    }

    // addresses whose switching marks this tile: both addresses of an article on two (multi-aspect signal, three-way
    // turnout, double slip with two drives), else only its own (user 01.12.2026: S 2 on 30 also marked W 5 on 29)
    private fun pendingIds(i: Int): Set<Int> {
        val id = accLocId(i)
        val a = csArticle(accAddress(i)) ?: return setOf(id)
        val first = AccessoryStates.locId(a.address, accDcc)
        val count = when {
            a.csTyp == AccessoryList.FORM_SIGNAL_FOUR -> 3
            a.typ == ArtTyp.SIGM || twoAddresses(a.csTyp) -> 2
            else -> 1
        }
        return (first until first + count).toSet()
    }

    // Form signal on three addresses (S 5, 01.12.2026): the last command of the three counts - first red Hp0, second
    // green Hp1, third green Sh1, first green Hp2 (second or third red: Hp0)
    fun formFourPosition(first: Int): Int? {
        val newest = (0..2).filter { accessoryOrder[first + it] != null }.maxByOrNull { accessoryOrder[first + it]!! } ?: return null
        val green = accessoryStates[first + newest] == true
        return when (newest) {
            0 -> if (green) 3 else 0
            1 -> if (green) 1 else 0
            else -> if (green) 2 else 0
        }
    }

    private fun formFourSteps(first: Int, aspect: Int): List<Pair<Int, Boolean>> = when (aspect) {
        0 -> listOf(first to false)
        1 -> listOf(first to false, first + 1 to true)
        2 -> listOf(first to false, first + 2 to true)
        else -> listOf(first to false, first + 2 to true, first to true)
    }

    // Light signal on two addresses (S 3, 04.12.2026): the last command counts - first red Hp0, second green Hp1,
    // second red Sh1, first green Hp2
    fun lightFourPosition(first: Int): Int? {
        val oa = accessoryOrder[first]
        val ob = accessoryOrder[first + 1]
        if (oa == null && ob == null) return null
        return if (ob != null && (oa == null || ob > oa)) {
            if (accessoryStates[first + 1] == true) 1 else 2
        } else {
            if (accessoryStates[first] == true) 3 else 0
        }
    }

    private fun lightFourSteps(first: Int, aspect: Int): List<Pair<Int, Boolean>> = when (aspect) {
        0 -> listOf(first to false)
        1 -> listOf(first to false, first + 1 to false, first + 1 to true)
        2 -> listOf(first to false, first + 1 to false)
        else -> listOf(first to false, first + 1 to false, first to true)
    }
    var cs3 by mutableStateOf(true)
    var loks by mutableStateOf(LOKS)
    var loksFromCs by mutableStateOf(false)
    // Shown loco list: only when connected and the central unit (CS or MS2) is recognised (user 18.11.2026: the
    // stored list would look like a current one, labelled with the wrong central unit).
    var ms2Central by mutableStateOf(false)
    // mbcNEO is for CS3, CS3+ and MS2 (user 23.11.2026): a CS that is no CS3 (a CS2) only gets the hint
    // CS2_HINT, nothing is operated
    val cs2Unsupported: Boolean get() = conn == Conn.OK && cs3 && !centralCs3
    val centralKnown: Boolean get() = conn == Conn.OK && (centralCs3 || (!cs3 && ms2Central))
    val shownLoks get() = if (centralKnown) loks else emptyList()
    // Connect6021 slots (index = address 1-80): Loc-ID, assigned by the CS, state from the core.
    var slotLocIds by mutableStateOf(List(81) { it })
    var slotAssigned by mutableStateOf(List(81) { false })
    var locoStates by mutableStateOf<List<LocomotiveState>>(emptyList())
    var sendLoco: ((LocomotiveCommand) -> Unit)? = null
    // Locos without a slot (concept 4.0): state per Loc-ID, commands with the Loc-ID as address.
    var directStates by mutableStateOf<Map<Int, DirectLocoState>>(emptyMap())
    var sendDirect: ((LocomotiveCommand) -> Unit)? = null
    var mappingDirect by mutableStateOf(false)
    var csHost by mutableStateOf("")
    var csHttps by mutableStateOf(false)
    var csPort by mutableStateOf("")
    // web address of the CS (lok pictures, track layout): scheme, IP, port
    val csBase: String get() = webBase(csHttps, csHost, csPort)
    // Track layout folder on the device (G3, user 18.11.2026: no web server): its .gbs files, the shown one.
    var layoutTree by mutableStateOf("")
    var lokTree by mutableStateOf("")
    // loco pictures chosen in the app (LokPicture.kt): "cs:Name"/"ms2:Name" -> "ordner:..."/"cs:..."
    var lokPictures by mutableStateOf<Map<String, String>>(emptyMap())
    var saveLokPictures: (Map<String, String>) -> Unit = {}

    fun lokPictureKey(l: Lok) = (if (cs3) "cs:" else "ms2:") + l.name

    fun setLokPicture(key: String, choice: String?) {
        lokPictures = if (choice == null) lokPictures - key else lokPictures + (key to choice)
        saveLokPictures(lokPictures)
    }
    var layoutFiles by mutableStateOf<List<WebLayout.Entry>>(emptyList())
    // file chosen by the user, kept per source (CS3 not reachable, CS2, MS2): a choice made at the MS2 does not change
    // the default at the CS3 (user 22.11.2026); "" = the default of that source
    var layoutChoices by mutableStateOf<Map<LayoutSource, String>>(emptyMap())
    var saveLayoutChoices: (Map<LayoutSource, String>) -> Unit = {}
    val layoutActive: String get() = layoutChoices[layoutSource].orEmpty()

    fun chooseLayout(name: String) {
        val source = layoutSource
        layoutChoices = if (name.isEmpty()) layoutChoices - source else layoutChoices + (source to name)
        saveLayoutChoices(layoutChoices)
    }
    // name of the file shown now (the chosen one or the newest)
    var layoutShown by mutableStateOf("")
    // modification time of the shown file when it was read: a file replaced under the same name is read again
    // (user 23.11.2026)
    var layoutShownModified = 0L
    var layoutRefresh by mutableIntStateOf(0)
    var layoutError by mutableStateOf("")

    // File list of the Gleisplan-Ordner. Android can report a folder as empty for a while although its files are there
    // (user 28.12.2026): an empty list after files were known is no result, the shown plan stays. False = read again.
    fun layoutFolderRead(files: List<WebLayout.Entry>): Boolean {
        if (files.isEmpty() && (layoutFiles.isNotEmpty() || layoutShown.isNotBlank())) {
            layoutFolderFailed("Gleisplan-Ordner meldet keine Dateien")
            return false
        }
        layoutKinds = files.associate { it.name to WebLayout.kind(it.name) }
        layoutFiles = files
        layoutError = ""
        return true
    }

    // The known files stay; after a start the last shown file stands for them (its plan is the copy in the app).
    fun layoutFolderFailed(reason: String) {
        if (layoutFiles.isEmpty() && layoutShown.isNotBlank()) {
            layoutKinds = mapOf(layoutShown to WebLayout.kind(layoutShown))
            layoutFiles = listOf(WebLayout.Entry(layoutShown, layoutShownModified))
        }
        layoutError = "$reason – wird erneut versucht"
    }

    // Another folder: nothing of the old one is known any more.
    fun chooseLayoutFolder(tree: String) {
        if (tree != layoutTree) {
            layoutFiles = emptyList()
            layoutKinds = emptyMap()
            layoutShown = ""
            layoutShownModified = 0L
            layoutError = ""
        }
        layoutTree = tree
        layoutRefresh++
    }
    var accessoryStates by mutableStateOf<Map<Int, Boolean>>(emptyMap())
    var articles by mutableStateOf<Map<Int, CsArticle>>(emptyMap())
    var accessoryActive by mutableStateOf<Set<Int>>(emptySet())
    var accessoryOrder by mutableStateOf<Map<Int, Long>>(emptyMap())
    // last switch seen on the bus per locId (AccessoryStates.echoSnapshot): echo of an own command
    var accessoryEcho by mutableStateOf<Map<Int, Long>>(emptyMap())
    var sendAccessory: ((Int, Boolean) -> Unit)? = null
    var sendAccessorySequence: ((List<Pair<Int, Boolean>>) -> Unit)? = null
    var pulseAccessory: ((Int, Boolean, Boolean) -> Unit)? = null
    var conn by mutableStateOf(Conn.OK)
    var stopped by mutableStateOf(false)
    var stream by mutableStateOf(false)
    var tab by mutableStateOf(Tab.STELLPULT)
    var phTab by mutableIntStateOf(0)

    // Two driving desks, left and right (concept 4.0); `lok` = key of the loco in the loco list.
    val slots = listOf(Slot("Fahrpult links", null), Slot("Fahrpult rechts", null))
    var rightSlot by mutableIntStateOf(1)
    // Lokpult (concept 4.0): one desk per active loco, four per page (phone: one).
    val deskSlots = HashMap<Int, Slot>()
    var lokpultPage by mutableIntStateOf(0)
    var phSlot by mutableIntStateOf(0)
    var lastPult by mutableIntStateOf(0)
    val collapsed = mutableStateListOf(false, false)

    var kb by mutableIntStateOf(1)
    var entPressed by mutableIntStateOf(-1)
    val aspect = mutableStateMapOf(14 to 0, 103 to 0)

    var accDccView by mutableStateOf(false)

    // Accessory protocol of the MS2 as seen from its own switch commands; MM until then (MS2 default).
    var ms2Dcc by mutableStateOf(false)

    val accDcc: Boolean get() = if (cs3) accDccView else ms2Dcc

    val kbPages: Int get() = if (cs3 && accDcc) DCC_KEYBOARDS else MM_KEYBOARDS

    fun accAddress(i: Int): Int = (kb - 1) * KEYBOARD_KEYS + i + 1

    fun showProtocol(dcc: Boolean) {
        accDccView = dcc
        showKeyboard(kb)
    }

    // Own article types of the user by Loc-ID, only used at the MS2 (concept 5.4.1, ArticleTypes.kt)
    var ownArticles by mutableStateOf<Map<Int, CsArticle>>(emptyMap())
    var saveOwnArticles: (Map<Int, CsArticle>) -> Unit = {}

    private val rocrailShown: Boolean get() = WebLayout.kind(layoutShown) == FILE_ROCRAIL

    // CS3 state before own types, own types before the Rocrail plan
    private val ms2Articles: Map<Int, CsArticle> by derivedStateOf {
        when {
            !chosenFileRead -> ownArticles
            rocrailShown -> AccessoryList.merge(ownArticles, fileArticles)
            else -> AccessoryList.merge(fileArticles, ownArticles)
        }
    }

    // plans of the shown file; a Rocrail plan with the article types of the Stellpult
    private val ms2Plans: List<LayoutPlan> by derivedStateOf {
        if (rocrailShown) RocrailPlan.typed(webPlans, ms2Articles) else webPlans
    }

    // Article list in use: at a CS its own list, at the MS2 that of the shown file with the own types.
    val shownArticles: Map<Int, CsArticle> get() = when {
        cs3 -> articles
        layoutSource == LayoutSource.MS2 -> ms2Articles
        else -> emptyMap()
    }

    private fun fromCs3File(locId: Int): Boolean = chosenFileRead && !rocrailShown && locId in fileArticles

    val typesEditable: Boolean get() = layoutSource == LayoutSource.MS2

    // Long press on a Stellpult tile: type choice for its article, from a following address for the article it belongs to.
    fun editArticle(i: Int) {
        if (!typesEditable) return
        val address = csArticle(accAddress(i))?.address ?: accAddress(i)
        if (fromCs3File(AccessoryStates.locId(address, accDcc))) toast("Name und Typ kommen aus dem CS3-Stand")
        else dialog = Dlg.ArticleType(address, accDcc)
    }

    // Articles beginning on or reaching into the addresses a new type would take, without the edited one.
    fun ownArticleConflicts(address: Int, dcc: Boolean, typ: String): List<CsArticle> {
        val first = AccessoryStates.locId(address, dcc)
        val span = first until first + AccessoryList.addressCount(typ)
        return shownArticles.filter { (id, a) -> id != first && AccessoryList.span(a).any { it in span } }.values.sortedBy { it.address }
    }

    // Reason why a type cannot be saved here, null if it can.
    fun ownArticleBlocked(address: Int, dcc: Boolean, typ: String): String? {
        val last = address + AccessoryList.addressCount(typ) - 1
        if (last > MM_KEYBOARDS * KEYBOARD_KEYS) return "Adresse $last gibt es an der MS2 nicht"
        return ownArticleConflicts(address, dcc, typ).firstOrNull { fromCs3File(AccessoryStates.locId(it.address, it.dcc)) }
            ?.let { "Adresse ${it.address} gehört im CS3-Stand zu ${it.name}" }
    }

    fun setOwnArticle(address: Int, dcc: Boolean, typ: String, name: String): Boolean {
        if (ownArticleBlocked(address, dcc, typ) != null) return false
        val article = CsArticle(address, name.trim(), AccessoryList.typ(typ), dcc, typ)
        val span = AccessoryList.span(article)
        ownArticles = ownArticles.filterValues { a -> AccessoryList.span(a).none { it in span } } + (span.first to article)
        saveOwnArticles(ownArticles)
        return true
    }

    fun clearOwnArticle(address: Int, dcc: Boolean) {
        ownArticles = ownArticles - AccessoryStates.locId(address, dcc)
        saveOwnArticles(ownArticles)
    }

    // Article for this address (3.2); a multi-aspect signal also covers the following address.
    private fun csArticle(address: Int): CsArticle? {
        val list = shownArticles
        val locId = AccessoryStates.locId(address, accDcc)
        list[locId]?.let { return it }
        list[locId - 1]?.takeIf { it.typ == ArtTyp.SIGM || twoAddresses(it.csTyp) }?.let { return it }
        return list[locId - 2]?.takeIf { it.csTyp == AccessoryList.FORM_SIGNAL_FOUR }
    }

    fun accLocId(i: Int): Int = AccessoryStates.locId(accAddress(i), accDcc)

    fun artikel(i: Int): Artikel {
        val address = accAddress(i)
        val a = csArticle(address) ?: return Artikel(ArtTyp.SONST, "")
        val second = a.address != address
        return when (a.typ) {
            ArtTyp.SIGM -> when (address - a.address) {
                0 -> Artikel(ArtTyp.SIGM, a.name, csTyp = a.csTyp)
                1 -> Artikel(ArtTyp.SIGM2, a.name, csTyp = a.csTyp)
                else -> Artikel(ArtTyp.SONST, a.name, csTyp = a.csTyp, partOf = true)
            }
            // second address of a three-way turnout or a double slip with two drives: "belegt durch" as the signal
            else -> if (second) Artikel(ArtTyp.SONST, a.name, csTyp = a.csTyp, partOf = true) else when (a.typ) {
                ArtTyp.ENT -> Artikel(ArtTyp.ENT, a.name, greenOutput = a.green, taster = true, csTyp = a.csTyp)
                else -> Artikel(a.typ, a.name, csTyp = a.csTyp)
            }
        }
    }

    // CS3 types on two addresses besides the multi-aspect signal (CS3 plus 23.11.2026: W 2 on 21/22, W 5 on 30/31)
    private val TWO_ADDRESSES = setOf("dreiwegweiche", "dkw_2antriebe")

    private fun twoAddresses(csTyp: String) = csTyp in TWO_ADDRESSES || AccessoryList.threeAspects(csTyp)

    // Signal with three aspects (S 4, 01.12.2026): the last command counts - first red 0 Hp0, second green 1 Hp1, first
    // green 2 Hp2 (second red: Hp0); one command per aspect (04.12.2026): first green 1 Hp1, second green 2 Hp2
    fun signal3Position(first: Int, single: Boolean = false): Int? {
        val oa = accessoryOrder[first]
        val ob = accessoryOrder[first + 1]
        if (oa == null && ob == null) return null
        return if (ob != null && (oa == null || ob > oa)) {
            if (accessoryStates[first + 1] == true) (if (single) 2 else 1) else 0
        } else {
            if (accessoryStates[first] == true) (if (single) 1 else 2) else 0
        }
    }

    // in the Gleisraster the article carries the raster type, so the CS3 type comes from the article list
    private fun singleCommandSignal3(typ: String, first: Int): Boolean =
        AccessoryList.singleCommandThreeAspects(typ) || AccessoryList.singleCommandThreeAspects(shownArticles[first]?.csTyp)


    // without connection no positions are shown (user 22.11.2026: nothing can be seen or switched then)
    fun artState(i: Int): Boolean? = if (conn != Conn.OK) null else accessoryStates[accLocId(i)]

    // At a CS only addresses with an article in its list can be switched (user 17.11.2026); the MS2 has no list.
    fun artLocked(i: Int): Boolean = cs3 && csArticle(accAddress(i)) == null

    // Uncoupler taster held here or at another device.
    fun tasterHeld(i: Int): Boolean = entPressed == i || accLocId(i) in accessoryActive

    // Multi-aspect signal of the CS3 (G0.13, user 13.11. and 17.11.2026, urc_lichtsignal_HP012_SH01): outputs as
    // Viessmann 5229 (Hp0 = first address red, Hp1 = first green, Sh1 = second red, Hp2 = second green), but the
    // CS3 position order is Hp0, Hp1, Sh1, Hp2 = index 0-3 here. The newer address gives the aspect.
    // Loc-ID of the first address of a multi-aspect signal; its second address has the keys Sh1 and Hp2.
    private fun signalFirst(i: Int): Int = if (artikel(i).typ == ArtTyp.SIGM2) accLocId(i) - 1 else accLocId(i)

    // Three-way turnout on two addresses (CS3 plus, W 2 on 21/22): as the CS3 the last command counts (01.12.2026:
    // 21 red + 22 red, then 21 green -> CS3 "gerade"): first address red = 0 links, green = 1 gerade; second address
    // red = 2 rechts, green = 1 gerade. Without a known order (e.g. positions from magstat) the pair of both
    // addresses (23.11.2026): first red + second green = links, both green = gerade, first green + second red = rechts.
    fun threeWayPosition(first: Int): Int? {
        val a = accessoryStates[first]
        val b = accessoryStates[first + 1]
        val oa = accessoryOrder[first]
        val ob = accessoryOrder[first + 1]
        if (oa != null || ob != null) {
            val secondLast = ob != null && (oa == null || ob > oa)
            return if (secondLast) b?.let { if (it) 1 else 2 } else a?.let { if (it) 1 else 0 }
        }
        return when {
            a == false && b == true -> 0
            a == true && b == true -> 1
            a == true && b == false -> 2
            else -> null
        }
    }

    fun artAspect(i: Int): Int? {
        val art = artikel(i)
        if (art.csTyp == AccessoryList.THREE_WAY && !art.partOf) return threeWayPosition(accLocId(i))
        if (AccessoryList.threeAspects(art.csTyp) && !art.partOf) {
            return signal3Position(accLocId(i), AccessoryList.singleCommandThreeAspects(art.csTyp))
        }
        if (art.csTyp == AccessoryList.FORM_SIGNAL_FOUR && !art.partOf) return formFourPosition(signalFirst(i))
        if (art.csTyp == AccessoryList.LIGHT_SIGNAL_FOUR) return lightFourPosition(signalFirst(i))
        val first = signalFirst(i)
        val a = accessoryOrder[first] ?: -1L
        val b = accessoryOrder[first + 1] ?: -1L
        if (a < 0 && b < 0) return null
        return if (b > a) (if (accessoryStates[first + 1] == true) 3 else 2) else (if (accessoryStates[first] == true) 1 else 0)
    }

    fun setSignal(i: Int, aspect: Int) {
        if (artikel(i).csTyp == AccessoryList.FORM_SIGNAL_FOUR) {
            sendAccessorySequence?.invoke(formFourSteps(signalFirst(i), aspect))
            return
        }
        if (artikel(i).csTyp == AccessoryList.LIGHT_SIGNAL_FOUR) {
            sendAccessorySequence?.invoke(lightFourSteps(signalFirst(i), aspect))
            return
        }
        sendAccessory?.invoke(signalFirst(i) + aspect / 2, aspect % 2 == 1)
    }

    fun pulseArt(i: Int, green: Boolean, on: Boolean) {
        pulseAccessory?.invoke(accLocId(i), green, on)
    }

    fun showKeyboard(page: Int) {
        kb = page.coerceIn(1, kbPages)
    }

    // Track layout of the CS3 (concept 5.5, CsLayout): plans, s88 occupancy, reload request.
    var gbPage by mutableIntStateOf(0)
    var layoutPlans by mutableStateOf<List<LayoutPlan>>(emptyList())
    var centralCs3 by mutableStateOf(false)
    // Web server layout (G3): only without a CS; a CS has priority (concept 5.5).
    var webPlans by mutableStateOf<List<LayoutPlan>>(emptyList())
    // article list of the same file
    var fileArticles by mutableStateOf<Map<Int, CsArticle>>(emptyMap())

    fun showContent(content: WebLayout.Content) {
        webPlans = content.plans
        fileArticles = content.articles
    }

    // the file due for the current source is the one read
    private val chosenFileRead: Boolean get() = chosenFile != null && layoutShown == chosenFile?.name
    // Source of the track layout tab (user 22.11.2026, table "Bereitstellung"):
    // no connection / central still searched -> nothing; CS3 reachable over the network -> its Gleisbild and
    // Gleisraster; CS3 not reachable -> newest stored CS3 state from the Gleisplan-Ordner, older states and Rocrail
    // imports choosable; MS2 -> any file of the folder; a CS2 is not supported (user 23.11.2026).
    // The CAN grid of a CS3 is never used (its converted Gleisbild cannot be told from a Stellpult).
    val layoutSource: LayoutSource get() = when {
        conn != Conn.OK -> LayoutSource.OFFLINE
        cs2Unsupported -> LayoutSource.CS2_UNSUPPORTED
        !centralKnown -> LayoutSource.SEARCH
        centralCs3 && cs3Web == true -> LayoutSource.CS3_WEB
        // address entered, the CS3 not asked yet: wait instead of showing a file for a moment
        centralCs3 && cs3Web == null && csHost.isNotBlank() -> LayoutSource.SEARCH
        centralCs3 -> LayoutSource.CS3_FILE
        else -> LayoutSource.MS2
    }
    // the CS3 answered over the network (last fetch of /app/api/gbs succeeded); null = not asked yet
    var cs3Web by mutableStateOf<Boolean?>(null)
    // kind of every file in the Gleisplan-Ordner: FILE_CS3, FILE_ROCRAIL
    var layoutKinds by mutableStateOf<Map<String, String>>(emptyMap())
    val choosableFiles: List<WebLayout.Entry> get() {
        val kinds = when (layoutSource) {
            LayoutSource.CS3_FILE -> setOf(FILE_CS3, FILE_ROCRAIL)
            LayoutSource.MS2 -> setOf(FILE_CS3, FILE_ROCRAIL)
            else -> emptySet()
        }
        return layoutFiles.filter { layoutKinds[it.name] in kinds }
    }
    // the default without own choice: CS3 -> newest CS3 state, MS2 -> newest file
    val defaultFile: WebLayout.Entry? get() = when (layoutSource) {
        LayoutSource.CS3_FILE -> choosableFiles.firstOrNull { layoutKinds[it.name] == FILE_CS3 }
        LayoutSource.MS2 -> choosableFiles.firstOrNull()
        else -> null
    }
    val chosenFile: WebLayout.Entry? get() = choosableFiles.firstOrNull { it.name == layoutActive } ?: defaultFile
    private val sourcePlans: List<LayoutPlan> get() = when (layoutSource) {
        LayoutSource.OFFLINE, LayoutSource.SEARCH, LayoutSource.CS2_UNSUPPORTED -> emptyList()
        LayoutSource.CS3_WEB -> layoutPlans
        LayoutSource.CS3_FILE -> if (chosenFileRead) webPlans else emptyList()
        LayoutSource.MS2 -> if (chosenFileRead) ms2Plans else emptyList()
    }

    // Gleisbild = the free plan of the CS3, Gleisraster = raster (CS3 "stellpult", CS2, Rocrail); "Stellpult" is only
    // the key tab (user 22.11.2026). With both in the data the track layout tab switches between them (rasterView).
    var rasterView by mutableStateOf(false)
    var saveRasterView: (Boolean) -> Unit = {}
    val hasGleisbild: Boolean get() = sourcePlans.any { !it.raster }
    val hasGleisraster: Boolean get() = sourcePlans.any { it.raster }
    val layoutChoice: Boolean get() = hasGleisbild && hasGleisraster
    val shownPlans: List<LayoutPlan> get() {
        val raster = if (layoutChoice) rasterView else !hasGleisbild
        return sourcePlans.filter { it.raster == raster }
    }
    // name of the track layout tab and title: Gleisbild only for the free plan of a CS3
    val layoutTitle: String get() = when {
        hasGleisbild && (!layoutChoice || !rasterView) -> "Gleisbild"
        hasGleisraster -> "Gleisraster"
        centralCs3 -> "Gleisbild"
        else -> "Gleisraster"
    }

    fun chooseRasterView(raster: Boolean) {
        rasterView = raster
        gbPage = 0
        saveRasterView(raster)
    }
    // the track layout tab is always there; without data it says why (Gleisbild.kt)
    val layoutArea: Boolean get() = true
    val fileShown: Boolean get() = layoutSource != LayoutSource.CS3_WEB && chosenFile != null
    var s88Occupied by mutableStateOf<Set<Int>>(emptySet())
    var layoutReload by mutableIntStateOf(0)

    // Memory-Fahrstraßen (concept 5.6): state of the Memory 6043 in the mbc89 core (4 groups x 24 routes),
    // operated by its key sequences (mbc89 app manual, chapter 7).
    var memGroup by mutableIntStateOf(0)
    var choosingRec by mutableStateOf(false)
    var recRoute by mutableStateOf<Int?>(null)
    // Recording view: Stellpult (false) or track layout (true), switched inside the recording (user 18.11.2026).
    var recLayout by mutableStateOf(false)
    var memLeds by mutableStateOf<List<List<LedState>>>(emptyList())
    var memRoutes by mutableStateOf<List<MemoryRouteView>>(emptyList())
    var memInterlock by mutableStateOf<List<Boolean>>(emptyList())
    var memS88 by mutableStateOf(List(Mbc89Memory.MEMORY_COUNT_MAX) { 0 })
    var routeNames by mutableStateOf<Map<String, String>>(emptyMap())
    var pressMemory: ((Int, List<Int>) -> Unit)? = null
    var clearMemory: ((Int) -> Unit)? = null
    var setMemoryInterlock: ((Int, Boolean) -> Unit)? = null
    var setMemoryS88: ((Int, Int) -> Unit)? = null
    var saveRouteNames: ((Map<String, String>) -> Unit)? = null
    var dialog by mutableStateOf<Dlg?>(null)

    fun lok(key: Int?): Lok? = loks.find { it.key == key }

    fun activeLoks(): List<Lok> = loks.filter { isActive(it) }

    fun deskSlot(l: Lok): Slot = deskSlots.getOrPut(l.key) { Slot(l.name, l.key).also { showState(it) } }

    fun allSlots(): List<Slot> = slots + deskSlots.values

    // Connect6021 address the core holds for this loco: the slot the CS assigned it to, or with
    // "Mapping & Direkt" the free slot n of MM address n. null = no slot, the loco is driven directly.
    fun slotOf(l: Lok): Int? =
        (1..80).firstOrNull { slotAssigned[it] && slotLocIds[it] == l.uid }
            ?: l.uid.takeIf { mappingDirect && it in 1..80 && !slotAssigned[it] }

    // concept 4.0: with the CS and "Mapping" only mapped locos are active, otherwise all.
    fun isActive(l: Lok): Boolean = !cs3 || mappingDirect || slotOf(l) != null

    // A loco that is no longer active (e.g. switched to "Mapping", unmapped by the CS) leaves its desk;
    // nothing is sent.
    fun dropInactive() {
        slots.forEachIndexed { i, s ->
            val l = lok(s.lok)
            if (s.lok != null && (l == null || !isActive(l))) pick(i, null)
        }
    }

    private fun send(l: Lok, command: (Int) -> LocomotiveCommand) {
        val a = slotOf(l)
        if (a != null) sendLoco?.invoke(command(a)) else sendDirect?.invoke(command(l.uid))
    }

    fun setSpeed(s: Slot, value: Int) {
        s.v = value
        val l = lok(s.lok) ?: return
        send(l) { if (l.fine) LocomotiveCommand.FineSpeed(it, value) else LocomotiveCommand.Speed(it, value) }
    }

    fun setDir(s: Slot, forward: Boolean) {
        buzz()
        s.fwd = forward
        val l = lok(s.lok) ?: return
        send(l) { LocomotiveCommand.Direction(it, forward) }
    }

    // release = end of a momentary function (no vibration, the press already vibrated)
    fun setFn(s: Slot, nr: Int, on: Boolean, release: Boolean = false) {
        if (!release) buzz()
        s.fn[nr] = on
        val l = lok(s.lok) ?: return
        send(l) { LocomotiveCommand.Function(it, nr, on) }
    }

    fun showState(s: Slot) {
        val l = lok(s.lok) ?: return
        val a = slotOf(l)
        val value: Int
        val forward: Boolean
        val bits: Int
        if (a != null) {
            val st = locoStates.getOrNull(a - 1) ?: return
            value = if (l.fine) st.fineSpeed else st.speed
            forward = st.forward
            bits = st.functions32
        } else {
            val st = directStates[l.uid] ?: DirectLocoState()
            value = if (l.fine) st.value else ((st.value + 34) / 68).coerceIn(if (st.value > 0) 1 else 0, 15)
            forward = st.forward
            bits = st.functions
        }
        s.v = value
        s.fwd = forward
        for (nr in 0..31) {
            val on = bits and (1 shl nr) != 0
            if ((s.fn[nr] == true) != on) s.fn[nr] = on
        }
    }

    fun can(isStop: Boolean = false, silent: Boolean = false): Boolean {
        val msg = when {
            conn != Conn.OK -> "Keine Verbindung – Bedienung gesperrt"
            isStop -> null
            stopped -> "Anlage steht – erst GO"
            stream -> "Nicht gesendet – Datenübertragung läuft"
            else -> null
        }
        if (msg != null && !silent) toast(msg)
        return msg == null
    }

    fun stopTap() {
        if (!can(isStop = true)) return
        buzz(long = true)
        sendStopGo?.let { send ->
            if (stream) toast(if (stopped) "GO wird nach der Datenübertragung gesendet" else "STOP wird nach der Datenübertragung gesendet")
            send(stopped)
            return
        }
        if (stream) toast(if (stopped) "GO wird nach der Datenübertragung gesendet" else "STOP wird nach der Datenübertragung gesendet")
        stopped = !stopped
    }

    fun cycleConn() {
        toggleConnection?.let { it(); return }
        conn = when (conn) {
            Conn.OK -> Conn.WAIT
            Conn.WAIT -> Conn.LOST
            Conn.LOST -> Conn.OFF
            Conn.OFF, Conn.FAIL -> Conn.OK
        }
    }

    // Kind of the connected central (CS3, MS2), null without a supported one; the last chosen locos of the
    // Fahrpulte are kept per kind (user 23.11.2026: another CS or MS is settled by its loco list and the mapping).
    val centralKind: String? get() = when {
        !centralKnown -> null
        centralCs3 -> "CS3"
        else -> "MS2"
    }
    // kind of the central whose loco list is in loks (null = demo list / none loaded)
    var loksOf by mutableStateOf<String?>(null)
    // last chosen loco name per kind and Fahrpult, and the ones still to be set after this connection
    var deskLoks by mutableStateOf<Map<String, Map<Int, String>>>(emptyMap())
    var saveDeskLoks: (Map<String, Map<Int, String>>) -> Unit = {}
    var deskPending by mutableStateOf<Map<Int, String>>(emptyMap())

    // The user's choice in a Fahrpult (loco or empty): shown and kept for this kind of central.
    fun choose(slot: Int, key: Int?) {
        pick(slot, key)
        deskPending = deskPending - slot
        val kind = centralKind ?: return
        val name = lok(key)?.name
        val desks = deskLoks[kind].orEmpty()
        deskLoks = deskLoks + (kind to if (name == null) desks - slot else desks + (slot to name))
        saveDeskLoks(deskLoks)
    }

    // A new central kind: its kept locos are to be set again.
    fun startDeskRestore() {
        deskPending = centralKind?.let { deskLoks[it] }.orEmpty()
    }

    // After connecting: an empty Fahrpult takes its kept loco once the list of this central is loaded, the loco is in
    // it and active (mapped at a CS); a missing loco leaves it empty. Nothing is sent.
    fun restoreDesks() {
        val kind = centralKind ?: return
        if (loksOf != kind || deskPending.isEmpty()) return
        val left = deskPending.toMutableMap()
        for ((slot, name) in deskPending) {
            val s = slots.getOrNull(slot)
            if (s == null || s.lok != null) {
                left -= slot
                continue
            }
            val l = loks.firstOrNull { it.name == name }
            if (l == null) {
                left -= slot
                continue
            }
            if (isActive(l)) {
                pick(slot, l.key)
                left -= slot
            }
        }
        deskPending = left
    }

    fun pick(slot: Int, key: Int?) {
        val s = slots[slot]
        s.lok = key
        s.v = 0
        s.fn.clear()
        s.page = 0
        lastPult = slot
        showState(s)
    }

    fun setAspect(key: Int, a: Int, adrBase: Int, name: String) {
        aspect[key] = a
        val adr = if (a < 2) adrBase else adrBase + 1
        val green = a == 1 || a == 2
        toast("$name ${ASPECTS[a]} = Adresse $adr ${if (green) "grün" else "rot"}")
    }

    fun switchArt(i: Int, green: Boolean) {
        if (artLocked(i)) return
        sendAccessory?.invoke(accLocId(i), green)
    }

    // Symbol position of a layout article: s88 occupied; two positions from the bus; signals and other articles
    // with two addresses from the newer one (CS3 positions 0-3 as in the Stellpult); unknown = 0.
    fun layoutState(a: LayoutArticle): Int {
        if (conn != Conn.OK) return 0
        if (a.typ.startsWith("s88")) return if (S88States.key(a.s88Device, a.s88Contact) in s88Occupied) 1 else 0
        if (a.address <= 0) return 0
        val first = AccessoryStates.locId(a.address, a.dcc)
        if (a.states <= 1) return if (first in accessoryActive) 1 else 0
        if (layoutThreeWay(a)) return threeWayPosition(first) ?: 0
        if (layoutSignal3(a)) return signal3Position(first, singleCommandSignal3(a.typ, first)) ?: 0
        if (layoutFormFour(a)) return formFourPosition(first) ?: 0
        if (layoutLightFour(a, first)) return lightFourPosition(first) ?: 0
        if (layoutDoubleOutput(a)) return doubleOutputPosition(first)
        if (a.states == 2) return if (accessoryStates[first] == true) 1 else 0
        val o1 = accessoryOrder[first] ?: -1L
        val o2 = accessoryOrder[first + 1] ?: -1L
        if (o1 < 0 && o2 < 0) return 0
        val index = if (o2 > o1) (if (accessoryStates[first + 1] == true) 3 else 2) else (if (accessoryStates[first] == true) 1 else 0)
        return index.coerceAtMost(a.states - 1)
    }

    // Operating the track layout (concept 5.5, G2.1, user 18.11.2026): two positions toggle, the multi-aspect
    // signal opens its choice, a one-output article (uncoupler) is a taster (layoutPress), s88 only shows.
    // Three-way turnout, turntable and transfer table wait until one was seen on the CS3.
    fun layoutTap(a: LayoutArticle) {
        a.link?.let { target ->
            val index = shownPlans.indexOfFirst { it.name == target }
            // a link from the Gleisraster into the Gleisbild (or back) switches the view
            val other = if (index < 0) sourcePlans.firstOrNull { it.name == target } else null
            when {
                index >= 0 -> gbPage = index
                other != null -> {
                    chooseRasterView(other.raster)
                    gbPage = shownPlans.indexOfFirst { it.name == target }.coerceAtLeast(0)
                }
                else -> toast("Plan „$target“ nicht gefunden")
            }
            return
        }
        if (a.typ.startsWith("s88") || a.address <= 0 || a.states <= 1) return
        val first = AccessoryStates.locId(a.address, a.dcc)
        when {
            a.states == 2 && layoutRecording() -> dialog = Dlg.LayoutKeys(a)
            a.states == 2 -> if (can()) sendAccessory?.invoke(first, accessoryStates[first] != true)
            layoutSignal(a) -> dialog = Dlg.LayoutSignal(a)
            layoutThreeWay(a) || layoutSlip(a) || layoutSignal3(a) || layoutDoubleOutput(a) -> dialog = Dlg.LayoutThreeWay(a)
            else -> toast("${a.name}: Bedienung im Gleisbild noch nicht unterstützt")
        }
    }

    // During a Memory recording the track layout offers red/green keys, so a repeated press lengthens the switching
    // time as in the Stellpult (user 18.11.2026).
    fun layoutRecording(): Boolean = recRoute != null && memRecording(memGroup)

    fun layoutKey(a: LayoutArticle, green: Boolean) {
        if (can()) sendAccessory?.invoke(AccessoryStates.locId(a.address, a.dcc), green)
    }

    // multi-aspect signal: in the Gleisbild by its CS3 type, in the Gleisraster the raster symbol (user 23.11.2026: W 1)
    fun layoutSignal(a: LayoutArticle): Boolean =
        a.states == 4 && (AccessoryList.typ(a.typ) == ArtTyp.SIGM || a.typ == RocrailPlan.CS3_SIGNAL_4 || a.typ == RocrailPlan.SIGNAL_4 || layoutFormFour(a) ||
            a.typ == AccessoryList.PROFI_LAMP_FOUR)

    fun layoutFormFour(a: LayoutArticle): Boolean = a.typ == AccessoryList.FORM_SIGNAL_FOUR || a.typ == RocrailPlan.CS3_SIGNAL_4F ||
        a.typ == RocrailPlan.SIGNAL_4F

    // in the Gleisraster the article carries the raster type, so the CS3 type comes from the article list
    private fun layoutLightFour(a: LayoutArticle, first: Int): Boolean = a.typ == AccessoryList.LIGHT_SIGNAL_FOUR ||
        ((a.typ == RocrailPlan.CS3_SIGNAL_4 || a.typ == RocrailPlan.SIGNAL_4) && shownArticles[first]?.csTyp == AccessoryList.LIGHT_SIGNAL_FOUR)

    fun layoutThreeWay(a: LayoutArticle): Boolean = a.typ == AccessoryList.THREE_WAY || a.typ == RocrailPlan.THREE_WAY

    fun layoutSignal3(a: LayoutArticle): Boolean =
        a.states == 3 && (AccessoryList.threeAspects(a.typ) || a.typ == RocrailPlan.CS3_SIGNAL_3 ||
            (a.typ == RocrailPlan.SIGNAL_3 && AccessoryList.threeAspects(layoutCsTyp(a))))

    // CS3 type of an article shown with a raster symbol, from the article list; else its own type
    fun layoutCsTyp(a: LayoutArticle): String =
        if (a.typ.startsWith("rr_")) shownArticles[AccessoryStates.locId(a.address, a.dcc)]?.csTyp ?: a.typ else a.typ

    // Sets a signal with three aspects as the CS3 does (CAN log 01.12.2026, S 4 on 32/33): Hp0 = first red; Hp1 = first
    // red, then second green; Hp2 = first green. One command per aspect (04.12.2026): Hp0 = first red, Hp1 = first
    // green, Hp2 = second green.
    fun layoutSetSignal3(a: LayoutArticle, position: Int) {
        if (!can()) return
        val first = AccessoryStates.locId(a.address, a.dcc)
        val steps = if (singleCommandSignal3(a.typ, first)) when (position) {
            0 -> listOf(first to false)
            1 -> listOf(first to true)
            else -> listOf(first + 1 to true)
        } else when (position) {
            0 -> listOf(first to false)
            1 -> listOf(first to false, first + 1 to true)
            else -> listOf(first to true)
        }
        sendAccessorySequence?.invoke(steps)
    }

    // double slip with two drives: four positions, shown as the newer of its two addresses (as the signal)
    fun layoutSlip(a: LayoutArticle): Boolean =
        a.states == 4 && (a.typ == AccessoryList.SLIP_TWO_DRIVES || a.typ == RocrailPlan.DKW2_RIGHT || a.typ == RocrailPlan.DKW2_LEFT)

    // Sets a double slip with two drives as the CS3 does (CAN log 01.12.2026, W 5 on 28/29): 0 = second red, first red;
    // 1 = second green, first green; 2 = first green, second red; 3 = first red, second green.
    fun layoutSetSlip(a: LayoutArticle, position: Int) {
        if (!can()) return
        val first = AccessoryStates.locId(a.address, a.dcc)
        val steps = when (position) {
            0 -> listOf(first + 1 to false, first to false)
            1 -> listOf(first + 1 to true, first to true)
            2 -> listOf(first to true, first + 1 to false)
            else -> listOf(first to false, first + 1 to true)
        }
        sendAccessorySequence?.invoke(steps)
    }

    fun layoutDoubleOutput(a: LayoutArticle): Boolean = a.states == 4 && a.typ == AccessoryList.DOUBLE_OUTPUT

    // K84 double output (X 4, 10.12.2026): the last command counts - first green = 1 links, second green = 3 rechts,
    // else 0 (positions 0 and 2 send the same)
    fun doubleOutputPosition(first: Int): Int {
        val oa = accessoryOrder[first] ?: -1L
        val ob = accessoryOrder[first + 1] ?: -1L
        return if (ob > oa) (if (accessoryStates[first + 1] == true) 3 else 0) else (if (accessoryStates[first] == true) 1 else 0)
    }

    // Sets a K84 double output as the CS3 does (CAN log 10.12.2026, X 4 on 21/22).
    fun layoutSetDoubleOutput(a: LayoutArticle, position: Int) {
        if (!can()) return
        val first = AccessoryStates.locId(a.address, a.dcc)
        val steps = when (position) {
            1 -> listOf(first + 1 to false, first to true)
            3 -> listOf(first to false, first + 1 to true)
            else -> listOf(first + 1 to false, first to false)
        }
        sendAccessorySequence?.invoke(steps)
    }

    // Sets a three-way turnout as the CS3 does (CAN log 23.11.2026): links = second green, then first red; gerade =
    // second green, then first green; rechts = first green, then second red.
    fun layoutSetThreeWay(a: LayoutArticle, position: Int) {
        if (!can()) return
        val first = AccessoryStates.locId(a.address, a.dcc)
        val steps = when (position) {
            0 -> listOf(first + 1 to true, first to false)
            1 -> listOf(first + 1 to true, first to true)
            else -> listOf(first to true, first + 1 to false)
        }
        sendAccessorySequence?.invoke(steps)
    }

    // The taster press: on while the finger is down, on the output of the CS3 article.
    fun layoutTaster(a: LayoutArticle): Boolean = !a.typ.startsWith("s88") && a.address > 0 && a.states == 1

    fun layoutPress(a: LayoutArticle, on: Boolean) {
        if (on && !can()) return
        pulseAccessory?.invoke(AccessoryStates.locId(a.address, a.dcc), a.green, on)
    }

    // CS3 positions 0-3 = Hp0, Hp1, Sh1, Hp2 on the first (red/green) and the second address (red/green).
    fun layoutSetSignal(a: LayoutArticle, aspect: Int) {
        if (!can()) return
        if (layoutFormFour(a)) {
            sendAccessorySequence?.invoke(formFourSteps(AccessoryStates.locId(a.address, a.dcc), aspect))
            return
        }
        val first = AccessoryStates.locId(a.address, a.dcc)
        if (layoutLightFour(a, first)) {
            sendAccessorySequence?.invoke(lightFourSteps(first, aspect))
            return
        }
        sendAccessory?.invoke(first + aspect / 2, aspect % 2 == 1)
    }

    fun memLed(g: Int, index: Int): LedState = memLeds.getOrNull(g)?.getOrNull(index) ?: LedState.OFF

    fun memEntries(g: Int, route: Int): List<MemoryEntry> =
        memRoutes.find { it.instance == g && it.localRoute == route }?.entries.orEmpty()

    // Automatic mode: request waiting for a free way (interlock) / release contact of the route occupied.
    fun memPending(g: Int, route: Int): Boolean = memRoutes.any { it.instance == g && it.localRoute == route && it.pending }

    fun memReleaseHeld(g: Int, route: Int): Boolean = memRoutes.any { it.instance == g && it.localRoute == route && it.releaseHeld }

    fun memAuto(g: Int): Boolean = memLed(g, Mbc89Memory.BUTTON_EX) == LedState.ON

    fun memRecording(g: Int): Boolean = memLed(g, Mbc89Memory.BUTTON_IN) == LedState.ON

    fun routeNameOnly(g: Int, route: Int): String? = routeNames["$g:$route"]?.takeIf { it.isNotBlank() }

    fun routeName(g: Int, route: Int): String = routeNameOnly(g, route)?.let { "${routeLabel(route)} $it" } ?: routeLabel(route)

    fun setRouteName(g: Int, route: Int, name: String) {
        val clean = name.replace('\n', ' ').trim()
        routeNames = if (clean.isEmpty()) routeNames - "$g:$route" else routeNames + ("$g:$route" to clean)
        saveRouteNames?.invoke(routeNames)
    }

    private fun press(g: Int, vararg keys: Int) {
        pressMemory?.invoke(g, keys.toList())
    }

    // Tap = route key: sets the route, during a recording it is recorded as follow-up route.
    fun routeTap(route: Int) {
        if (!can()) return
        if (choosingRec) {
            startRec(memGroup, route)
            return
        }
        press(memGroup, Mbc89Memory.FIRST_ROUTE_BUTTON + route)
    }

    // input + route: records a new route or appends to an existing one (manual 7.1, 7.3).
    fun startRec(g: Int, route: Int) {
        if (!can()) return
        choosingRec = false
        memGroup = g
        recRoute = route
        press(g, Mbc89Memory.BUTTON_IN, Mbc89Memory.FIRST_ROUTE_BUTTON + route)
        tab = Tab.FAHRSTRASSEN
        phTab = 3
    }

    fun endRec() {
        press(memGroup, Mbc89Memory.BUTTON_END)
        recRoute = null
    }

    fun removeLastStep() {
        press(memGroup, Mbc89Memory.BUTTON_CLR)
    }

    // clear + route: the route is released, its content stays (manual 7.5).
    fun releaseRoute(g: Int, route: Int) {
        if (can()) press(g, Mbc89Memory.BUTTON_CLR, Mbc89Memory.FIRST_ROUTE_BUTTON + route)
    }

    // input + clear + route deletes the whole route (manual 7.3).
    fun deleteRoute(g: Int, route: Int) {
        if (!can()) return
        press(g, Mbc89Memory.BUTTON_IN, Mbc89Memory.BUTTON_CLR, Mbc89Memory.FIRST_ROUTE_BUTTON + route)
        setRouteName(g, route, "")
    }

    fun toggleAuto() {
        if (can()) press(memGroup, if (memAuto(memGroup)) Mbc89Memory.BUTTON_OFF else Mbc89Memory.BUTTON_EX)
    }

    fun toggleInterlock() {
        if (can(isStop = true)) setMemoryInterlock?.invoke(memGroup, !memInterlock.getOrElse(memGroup) { false })
    }

    fun clearGroup(g: Int) {
        clearMemory?.invoke(g)
        routeNames = routeNames.filterKeys { !it.startsWith("$g:") }
        saveRouteNames?.invoke(routeNames)
    }

    fun setS88(g: Int, module: Int) {
        setMemoryS88?.invoke(g, module)
    }

    fun stepOf(entry: MemoryEntry): Step = when (entry) {
        is MemoryCommand -> {
            val dcc = entry.address >= AccessoryStates.DCC_BASE
            val address = entry.address - (if (dcc) AccessoryStates.DCC_BASE else AccessoryStates.MM_BASE) + 1
            val list = shownArticles.ifEmpty { articles }
            val article = list[entry.address] ?: list[entry.address - 1]?.takeIf { it.typ == ArtTyp.SIGM }
            Step((article?.name?.let { "$it · " } ?: "") + (if (dcc) "DCC" else "MM") + " $address", entry.green, entry.presses)
        }
        is MemoryRouteCall -> Step("→ ${routeLabel(entry.localRoute)}", green = true, presses = 1, follow = true)
        else -> Step("?", green = false, presses = 1)
    }
}

enum class LayoutSource { OFFLINE, SEARCH, CS3_WEB, CS3_FILE, MS2, CS2_UNSUPPORTED }

const val CS2_HINT = "CS2 wird nicht unterstützt – mbcNEO ist für CS3, CS3+ und MS2"

const val FILE_CS3 = "cs3"
const val FILE_ROCRAIL = "rocrail"
