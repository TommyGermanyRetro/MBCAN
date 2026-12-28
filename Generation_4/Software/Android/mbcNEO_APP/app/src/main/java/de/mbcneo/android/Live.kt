package de.mbcneo.android

import android.Manifest
import android.content.pm.PackageManager
import android.os.Build
import androidx.activity.compose.rememberLauncherForActivityResult
import androidx.activity.result.contract.ActivityResultContracts
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.clickable
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.shape.CircleShape
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.foundation.text.BasicTextField
import androidx.compose.foundation.text.KeyboardOptions
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Surface
import androidx.compose.material3.darkColorScheme
import androidx.compose.material3.lightColorScheme
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.saveable.rememberSaveable
import androidx.compose.runtime.setValue
import androidx.compose.runtime.staticCompositionLocalOf
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.SolidColor
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.text.TextStyle
import androidx.compose.ui.text.input.KeyboardType
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import androidx.lifecycle.compose.collectAsStateWithLifecycle
import de.mbcneo.android.core.Mbc89Memory
import de.mbcneo.android.core.Mbc89SystemArrayLayout
import de.mbcneo.android.transport.ConnectionState
import kotlinx.coroutines.delay
import kotlinx.coroutines.launch
import androidx.compose.runtime.rememberCoroutineScope
import java.io.File
import kotlinx.coroutines.withContext
import kotlinx.coroutines.Dispatchers

val LocalVm = staticCompositionLocalOf<ConnectionViewModel?> { null }

private const val SLOT_SETTLE_MS = 1_500L
private const val LAYOUT_FIRST_FETCH_MS = 3_000L
private const val LAYOUT_NEXT_FETCH_MS = 5_000L
private const val LAYOUT_FETCHES = 3

// waiting times before the Gleisplan-Ordner is read again after a failure, the last one repeats
private val FOLDER_RETRY_MS = longArrayOf(1_000, 2_000, 5_000, 15_000)

// concept §5.7 "Daten neu laden": from the CS the layout, articles and locos; from the master MS2 its loco list.
// The CS3 layout comes over the network (CsLayout.fetch), not over CAN.
private val CS_DATA = listOf("mags", "magstat", "loks")
private val MS2_DATA = listOf("lokliste")


// Feeds connection, stop/go, CS presence and data stream from the service into the screen model.
@Composable
fun LiveSync(m: DemoModel, vm: ConnectionViewModel) {
    val state by vm.state.collectAsStateWithLifecycle()
    val stopped by vm.systemStopped.collectAsStateWithLifecycle()
    val cs by vm.csPresent.collectAsStateWithLifecycle()
    val ms2Here by vm.ms2Present.collectAsStateWithLifecycle()
    LaunchedEffect(ms2Here) { m.ms2Central = ms2Here }
    val stream by vm.dataStreaming.collectAsStateWithLifecycle()
    LaunchedEffect(state, stopped, cs, stream) {
        m.conn = when (state) {
            is ConnectionState.Connected -> Conn.OK
            ConnectionState.Connecting -> Conn.WAIT
            is ConnectionState.Reconnecting -> Conn.LOST
            is ConnectionState.Failed -> Conn.FAIL
            ConnectionState.Disconnected -> Conn.OFF
        }
        m.connText = (state as? ConnectionState.Failed)?.reason ?: ""
        m.stopped = stopped
        m.cs3 = cs
        // a new connection asks the CS3 again over the network
        if (state !is ConnectionState.Connected) m.cs3Web = null
        m.stream = stream
        if (!m.layoutArea && m.tab == Tab.GLEISBILD) m.tab = Tab.STELLPULT
    }
    val guids by vm.locomotiveGuids.collectAsStateWithLifecycle()
    // Every assignment block of the CS (0x44, every 10 s while the CS shows this module's details) first
    // clears all slots; the slot use is taken over only after it has been stable for SLOT_SETTLE_MS.
    LaunchedEffect(guids) {
        if (guids.size != 80) return@LaunchedEffect
        delay(SLOT_SETTLE_MS)
        m.slotLocIds = List(81) { if (it == 0) 0 else guids[it - 1].first }
        m.slotAssigned = List(81) { it != 0 && guids[it - 1].second && guids[it - 1].first != it }
    }
    val locoStates by vm.locomotiveStates.collectAsStateWithLifecycle()
    LaunchedEffect(locoStates) {
        m.locoStates = locoStates
        m.allSlots().forEach { m.showState(it) }
    }
    val accessories by vm.accessoryStates.collectAsStateWithLifecycle()
    val magsText by vm.accessoryListText.collectAsStateWithLifecycle()
    LaunchedEffect(magsText) { magsText?.let { m.articles = AccessoryList.parse(it) } }
    LaunchedEffect(accessories) { m.accessoryStates = accessories }
    val memLeds by vm.memoryLeds.collectAsStateWithLifecycle()
    val memRoutes by vm.memoryRoutes.collectAsStateWithLifecycle()
    val memInterlock by vm.memoryInterlock.collectAsStateWithLifecycle()
    val memS88 by vm.memoryS88.collectAsStateWithLifecycle()
    val memCount by vm.memoryCount.collectAsStateWithLifecycle()
    LaunchedEffect(memLeds) {
        m.memLeds = memLeds
        if (m.recRoute != null && !m.memRecording(m.memGroup)) m.recRoute = null
    }
    LaunchedEffect(memRoutes) { m.memRoutes = memRoutes }
    LaunchedEffect(memInterlock) { m.memInterlock = memInterlock }
    LaunchedEffect(memS88) { m.memS88 = memS88 }
    // Always four groups (user 17.11.2026, maximum of the core).
    LaunchedEffect(memCount, state) {
        if (state is ConnectionState.Connected && memCount != Mbc89Memory.MEMORY_COUNT_MAX) vm.setMemoryCount(Mbc89Memory.MEMORY_COUNT_MAX)
    }
    val context = LocalContext.current
    // Without stored data of the central unit (new installation) it is loaded once as with "Daten neu laden".
    val ownGuid by vm.registeredGuid.collectAsStateWithLifecycle()
    LaunchedEffect(state is ConnectionState.Connected, cs, ms2Here, ownGuid != null) {
        if (state !is ConnectionState.Connected || ownGuid == null || !(cs || ms2Here)) return@LaunchedEffect
        val stored = if (cs) {
            listOf(Mbc89Service.ACCESSORY_LIST_FILE, Mbc89Service.LOCO_LIST_FILE)
        } else {
            listOf(Mbc89Service.LOCO_LIST_MS2_FILE)
        }
        if (stored.any { !java.io.File(context.filesDir, it).exists() }) {
            vm.readConfig(if (cs) CS_DATA else MS2_DATA)
            m.layoutReload++
            if (!cs) m.layoutRefresh++
        }
    }
    // Track layout of the CS3 (CsLayout): stored state at once, fresh from the CS3 web interface when the CS is
    // recognised, on "Daten neu laden" and when the CS reports changed data.
    val s88 by vm.s88Occupied.collectAsStateWithLifecycle()
    LaunchedEffect(s88) { m.s88Occupied = s88 }
    val broadcasts by vm.configBroadcasts.collectAsStateWithLifecycle()
    // Track layout without CS (G3): the copy of the chosen .gbs file at once; the file list of the storage location
    // on a change of location and on "Daten neu laden" without CS; the chosen file read again then.
    LaunchedEffect(Unit) { withContext(Dispatchers.IO) { WebLayout.cached(context) }?.let { m.showContent(it) } }
    // Files of the Gleisplan-Ordner with their kind (CS3 state, Rocrail); the file for the current source
    // (DemoModel.chosenFile) is read when another one is due.
    LaunchedEffect(m.layoutTree, m.layoutRefresh) {
        val location = layoutLocation(context, m) ?: run {
            m.layoutFiles = emptyList()
            m.layoutKinds = emptyMap()
            return@LaunchedEffect
        }
        var attempt = 0
        while (true) {
            val failedBefore = m.layoutError.isNotEmpty()
            val read = try {
                m.layoutFolderRead(location.list())
            } catch (exception: java.io.IOException) {
                m.layoutFolderFailed("Gleisplan-Ordner nicht lesbar: ${exception.message}")
                false
            }
            if (read) {
                if (attempt > 0) MessageLog.add("Gleisplan-Ordner wieder lesbar: ${m.layoutFiles.size} Dateien")
                break
            }
            if (!failedBefore) MessageLog.add(m.layoutError)
            delay(FOLDER_RETRY_MS[minOf(attempt++, FOLDER_RETRY_MS.lastIndex)])
        }
    }
    LaunchedEffect(m.layoutFiles, m.layoutKinds, m.layoutSource, m.layoutActive) {
        val location = layoutLocation(context, m) ?: return@LaunchedEffect
        val chosen = m.chosenFile ?: return@LaunchedEffect
        if (chosen.name == m.layoutShown && chosen.modified == m.layoutShownModified && m.webPlans.isNotEmpty()) return@LaunchedEffect
        try {
            val text = location.read(chosen.name)
            m.showContent(WebLayout.content(text))
            m.layoutShown = chosen.name
            m.layoutShownModified = chosen.modified
            context.getSharedPreferences(PREFS, android.content.Context.MODE_PRIVATE).edit().putString(PREF_LAYOUT_SHOWN, chosen.name).apply()
            withContext(Dispatchers.IO) { WebLayout.cache(context, text) }
        } catch (exception: java.io.IOException) {
            m.layoutError = "${chosen.name}: ${exception.message}"
        }
    }
    // Without an address the CS3 is not reachable over the network (its layout then from the folder).
    LaunchedEffect(m.csHost.isBlank()) {
        if (m.csHost.isBlank()) {
            m.layoutPlans = emptyList()
            m.cs3Web = false
        }
    }
    val cs3Central by vm.cs3Present.collectAsStateWithLifecycle()
    LaunchedEffect(cs3Central) { m.centralCs3 = cs3Central }
    // Märklin symbols and layout types from the CS3 itself (TODO 7.R2), only when its web app changed
    LaunchedEffect(cs3Central, m.csBase) {
        if (!cs3Central || m.csBase.isBlank()) return@LaunchedEffect
        Cs3WebAssets.refresh(context, m.csBase)?.let {
            MessageLog.add(it)
            if (it.startsWith("CS3-Symbole geladen")) m.layoutReload++
        }
    }
    LaunchedEffect(m.cs3, m.csHost, m.layoutReload) {
        if (!m.cs3 || m.csHost.isBlank()) return@LaunchedEffect
        val fetched = CsLayout.fetch(context, m.csBase)
        // reachable over the network only when the CS3 answered (user 22.11.2026)
        m.cs3Web = fetched != null
        fetched?.let { (gbs, mags) ->
            m.layoutPlans = parseLayout(gbs, mags)
            storeLayout(context, m, WebLayout.currentCs3(context))
        }
    }
    // The CS3 reports a change before its web interface has it (18.11.2026: broadcast 10:20:43, /app/api/mags
    // still with the old name): fetch after 3 s, twice more 5 s apart while the data is unchanged.
    LaunchedEffect(broadcasts) {
        // the CS changed its data: also the article list and positions of the Stellpult (user 23.11.2026: new articles
        // appeared only after "Daten neu laden")
        if (broadcasts > 0 && m.cs3) {
            delay(LAYOUT_FIRST_FETCH_MS)
            vm.readConfig(listOf("mags", "magstat"))
        }
        if (broadcasts == 0 || !m.cs3 || m.csHost.isBlank()) return@LaunchedEffect
        val before = CsLayout.stored(context)
        delay(LAYOUT_FIRST_FETCH_MS)
        repeat(LAYOUT_FETCHES) { attempt ->
            val fetched = CsLayout.fetch(context, m.csBase)
            if (fetched != null && (fetched != before || attempt == LAYOUT_FETCHES - 1)) {
                m.cs3Web = true
                m.layoutPlans = parseLayout(fetched.first, fetched.second)
                storeLayout(context, m, WebLayout.currentCs3(context))
                return@LaunchedEffect
            }
            if (attempt < LAYOUT_FETCHES - 1) delay(LAYOUT_NEXT_FETCH_MS)
        }
    }
    val active by vm.accessoryActive.collectAsStateWithLifecycle()
    val order by vm.accessoryOrder.collectAsStateWithLifecycle()
    LaunchedEffect(order) { m.accessoryOrder = order }
    val echo by vm.accessoryEcho.collectAsStateWithLifecycle()
    LaunchedEffect(echo) { m.accessoryEcho = echo }
    val ms2Dcc by vm.ms2AccessoryDcc.collectAsStateWithLifecycle()
    LaunchedEffect(ms2Dcc) {
        val dcc = ms2Dcc ?: return@LaunchedEffect
        m.ms2Dcc = dcc
        context.getSharedPreferences(PREFS, android.content.Context.MODE_PRIVATE).edit().putBoolean(PREF_MS2_DCC, dcc).apply()
    }
    LaunchedEffect(active) { m.accessoryActive = active }
    val direct by vm.directStates.collectAsStateWithLifecycle()
    val array by vm.systemArray.collectAsStateWithLifecycle()
    LaunchedEffect(direct, array) {
        m.directStates = direct
        if (array.size == Mbc89SystemArrayLayout.SIZE) m.mappingDirect = array[Mbc89SystemArrayLayout.MAPPING_OFFSET].toInt() != 0
        m.allSlots().forEach { m.showState(it) }
    }
    val locoText by vm.locoListText.collectAsStateWithLifecycle()
    val locoMs2Text by vm.locoListMs2Text.collectAsStateWithLifecycle()
    LaunchedEffect(m.cs3, m.mappingDirect, m.slotAssigned, m.slotLocIds, m.loks) { m.dropInactive() }
    // last chosen locos of this kind of central back into the Fahrpulte (user 23.11.2026)
    LaunchedEffect(m.centralKind) { m.startDeskRestore() }
    LaunchedEffect(m.centralKind, m.loksOf, m.loks, m.mappingDirect, m.slotAssigned, m.slotLocIds, m.deskPending) { m.restoreDesks() }
    // the list of the recognised central unit: CS or master MS2; none loaded yet = empty
    LaunchedEffect(locoText, locoMs2Text, m.cs3, m.ms2Central) {
        val text = when {
            m.cs3 -> locoText
            m.ms2Central -> locoMs2Text
            else -> return@LaunchedEffect
        }
        val list = text?.let { LocoList.parse(it) }.orEmpty()
        m.loksOf = if (text != null) m.centralKind else null
        if (list == m.loks) return@LaunchedEffect
        m.deskSlots.clear()
        m.loks = list
        m.loksFromCs = m.cs3
    }
}

// Connection switch in the header as in the mbc89 app (PanelConnectionControl): connects to the stored
// bridge address; tapping the status line opens the settings.
@Composable
fun HeaderConnection(m: DemoModel, compact: Boolean) {
    val vm = LocalVm.current ?: return
    val p = LocalPal.current
    val context = LocalContext.current
    val state by vm.state.collectAsStateWithLifecycle()
    val saved by vm.savedEndpoint.collectAsStateWithLifecycle()
    var missing by remember { mutableStateOf(false) }
    val connectStored = {
        val endpoint = saved
        if (endpoint == null) {
            missing = true
        } else {
            missing = false
            vm.connect(endpoint.first, endpoint.second)
        }
    }
    val permission = rememberLauncherForActivityResult(ActivityResultContracts.RequestPermission()) { granted ->
        if (granted) connectStored() else vm.showInputError("Zum Starten des CAN-Dienstes wird die Benachrichtigungsberechtigung benötigt.")
    }
    val on = state is ConnectionState.Connected || state is ConnectionState.Connecting || state is ConnectionState.Reconnecting
    val address = saved?.let { "${it.first}:${it.second}" } ?: ""
    val (dot, text) = when {
        missing && !on -> p.red to "Keine Adresse – unter ⚙ eintragen"
        else -> when (state) {
            is ConnectionState.Connected -> p.green to "Verbunden $address"
            ConnectionState.Connecting -> p.yellow to "Verbinde mit $address"
            is ConnectionState.Reconnecting -> p.orange to "Verbindung verloren – neuer Versuch …"
            is ConnectionState.Failed -> p.red to "Nicht erreichbar: $address"
            ConnectionState.Disconnected -> p.grey to "Getrennt"
        }
    }
    var blinkOn by remember { mutableStateOf(true) }
    val blinking = state is ConnectionState.Reconnecting || state is ConnectionState.Connecting
    LaunchedEffect(blinking) {
        blinkOn = true
        while (blinking) {
            delay(500)
            blinkOn = !blinkOn
        }
    }
    Row(verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.spacedBy(10.dp)) {
        Switch(if (compact) "" else "Verbindung", on) {
            if (on) {
                vm.disconnect()
            } else if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.TIRAMISU &&
                context.checkSelfPermission(Manifest.permission.POST_NOTIFICATIONS) != PackageManager.PERMISSION_GRANTED
            ) {
                permission.launch(Manifest.permission.POST_NOTIFICATIONS)
            } else {
                connectStored()
            }
        }
        Row(Modifier.clickable { m.dialog = Dlg.Settings }.padding(4.dp), verticalAlignment = Alignment.CenterVertically) {
            Box(Modifier.size(10.dp).clip(CircleShape).background(if (!blinking || blinkOn) dot else Color.Transparent))
            if (!compact) {
                Spacer(Modifier.width(6.dp))
                T(text, 13.sp, p.muted)
            }
        }
    }
}

@Composable
fun LiveSettingsDialog(m: DemoModel) {
    val vm = LocalVm.current ?: return
    val p = LocalPal.current
    val context = LocalContext.current
    val state by vm.state.collectAsStateWithLifecycle()
    val saved by vm.savedEndpoint.collectAsStateWithLifecycle()
    val inputError by vm.inputError.collectAsStateWithLifecycle()
    val guid by vm.registeredGuid.collectAsStateWithLifecycle()
    val registered by vm.moduleRegistered.collectAsStateWithLifecycle()
    val pcStep by vm.paraCenterRegistrationStep.collectAsStateWithLifecycle()
    val pcValid by vm.paraCenterDatabaseValid.collectAsStateWithLifecycle()
    val cs by vm.csPresent.collectAsStateWithLifecycle()
    val ms2 by vm.ms2Present.collectAsStateWithLifecycle()
    val stopped by vm.systemStopped.collectAsStateWithLifecycle()
    val received by vm.receivedCount.collectAsStateWithLifecycle()
    val messages by vm.messages.collectAsStateWithLifecycle()
    val lastRead by vm.lastReadMessage.collectAsStateWithLifecycle()
    val config by vm.configStatus.collectAsStateWithLifecycle()

    var host by rememberSaveable { mutableStateOf("") }
    var portText by rememberSaveable { mutableStateOf("15731") }
    var filled by remember { mutableStateOf(false) }
    LaunchedEffect(saved) {
        val endpoint = saved
        if (!filled && endpoint != null) {
            host = endpoint.first
            portText = endpoint.second.toString()
            filled = true
        }
    }
    val connect = { vm.connect(host.trim(), portText.toIntOrNull() ?: -1) }
    val permission = rememberLauncherForActivityResult(ActivityResultContracts.RequestPermission()) { granted ->
        if (granted) connect() else vm.showInputError("Zum Starten des CAN-Dienstes wird die Benachrichtigungsberechtigung benötigt.")
    }
    val active = state is ConnectionState.Connected || state is ConnectionState.Connecting || state is ConnectionState.Reconnecting

    T("Einstellungen", 18.sp, bold = true)
    Row(horizontalArrangement = Arrangement.spacedBy(8.dp), verticalAlignment = Alignment.CenterVertically) {
        T("Bridge", 14.sp)
        Field(host, { host = it }, KeyboardType.Uri, Modifier.weight(1f), enabled = !active)
        T(":", 14.sp)
        Field(portText, { portText = it.filter(Char::isDigit).take(5) }, KeyboardType.Number, Modifier.width(90.dp), enabled = !active)
        if (active) {
            SmallBtn("Trennen") { vm.disconnect() }
        } else {
            SmallBtn("Verbinden") {
                if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.TIRAMISU &&
                    context.checkSelfPermission(Manifest.permission.POST_NOTIFICATIONS) != PackageManager.PERMISSION_GRANTED
                ) {
                    permission.launch(Manifest.permission.POST_NOTIFICATIONS)
                } else {
                    connect()
                }
            }
        }
    }
    val addressPrefs = context.getSharedPreferences(PREFS, android.content.Context.MODE_PRIVATE)
    AddressRow(
        "CS3/CS3+", m.csHttps, { m.csHttps = it; addressPrefs.edit().putBoolean(PREF_CS_HTTPS, it).apply() },
        m.csHost, { m.csHost = it.trim(); addressPrefs.edit().putString(PREF_CS_HOST, m.csHost).apply() },
        null, {},
        m.csPort, { m.csPort = it.trim(); addressPrefs.edit().putString(PREF_CS_PORT, m.csPort).apply() },
    )
    LayoutStorageSettings(m)
    LokImageSettings(m)
    inputError?.let { T(it, 13.sp, p.red) }
    T(
        when (val s = state) {
            ConnectionState.Disconnected -> "Getrennt"
            ConnectionState.Connecting -> "Verbindung wird aufgebaut …"
            is ConnectionState.Connected -> "Verbunden mit ${s.host}:${s.port}"
            is ConnectionState.Failed -> "Nicht erreichbar: ${s.reason}"
            is ConnectionState.Reconnecting -> "Verbindung verloren – neuer Versuch … (${s.reason})"
        },
        14.sp,
    )
    T(guid?.let { g -> "GUiD: " + g.joinToString(" ") { "%02X".format(it) } } ?: "GUiD: nicht registriert", 14.sp)
    T(
        when {
            pcStep > 0 -> "ParaCenter-Anmeldung: Schritt $pcStep/42"
            registered -> "ParaCenter-Anmeldung: abgeschlossen"
            pcValid -> "ParaCenter-Anmeldung: wartet auf PC_NEU"
            else -> "ParaCenter-Anmeldung: wartet auf gültige Datenbank"
        },
        14.sp,
    )
    var searchSeconds by remember { mutableStateOf(0) }
    val searching = state is ConnectionState.Connected && !cs && !ms2
    LaunchedEffect(searching) {
        searchSeconds = 0
        while (searching) {
            delay(1_000)
            searchSeconds++
        }
    }
    T(
        when {
            cs && !m.centralCs3 -> "Zentrale: $CS2_HINT"
            cs -> "Zentrale: CS3 erkannt"
            ms2 -> "Zentrale: MS2 erkannt"
            searching -> "Zentrale wird gesucht" + ".".repeat(searchSeconds)
            else -> "Zentrale: –"
        },
        14.sp,
    )
    T(if (stopped) "Anlage: Stopp" else "Anlage: Go", 14.sp)
    T("Empfangene CAN-Nachrichten: $received", 13.sp, p.muted)
    // wraps into a second line on a phone (S23 22.11.2026)
    @OptIn(androidx.compose.foundation.layout.ExperimentalLayoutApi::class)
    androidx.compose.foundation.layout.FlowRow(
        horizontalArrangement = Arrangement.spacedBy(8.dp),
        verticalArrangement = Arrangement.spacedBy(8.dp),
    ) {
        val unread = messages.count { it.seq > lastRead }
        SmallBtn(if (unread > 0) "Meldungen ($unread)" else "Meldungen") { m.dialog = Dlg.Messages }
        SmallBtn("Systemarray") { m.dialog = Dlg.SystemArray }
        SmallBtn("Anleitung") { m.dialog = Dlg.Manual }
        val central = state is ConnectionState.Connected && (cs || ms2)
        SmallBtn(if (config.running) "Lädt …" else "Daten neu laden", color = if (config.running || !central) p.muted else p.text) {
            if (!config.running && central) {
                vm.readConfig(if (cs) CS_DATA else MS2_DATA)
                m.layoutReload++
                if (!cs) m.layoutRefresh++
            }
        }
        // colour scheme (6.2): one key steps System -> Hell -> Dunkel (user 22.11.2026)
        val themes = listOf(THEME_SYSTEM to "System", THEME_LIGHT to "Hell", THEME_DARK to "Dunkel")
        val current = themes.indexOfFirst { it.first == m.themeMode }.coerceAtLeast(0)
        SmallBtn("Darstellung: ${themes[current].second}") {
            val next = themes[(current + 1) % themes.size].first
            m.themeMode = next
            m.saveTheme(next)
        }
        SmallBtn(if (m.vibration) "Vibration: an" else "Vibration: aus") {
            m.vibration = !m.vibration
            m.saveVibration(m.vibration)
        }
        // review of the own symbols (7.R1), only in the test build (user 22.11.2026)
        val debuggable = LocalContext.current.applicationInfo.flags and android.content.pm.ApplicationInfo.FLAG_DEBUGGABLE != 0
        if (debuggable) SmallBtn("Symbolvorschau") { m.dialog = Dlg.SymbolPreview }
    }
    if (config.running) T(config.progress, 13.sp, p.muted)
    config.lines.forEach { T(it.text, 13.sp, if (it.error) p.red else if (it.success) p.green else p.text) }
    Row { Spacer(Modifier.weight(1f)); SmallBtn("Schließen") { m.dialog = null } }
}

@Composable
fun LiveMessagesDialog(m: DemoModel) {
    val vm = LocalVm.current ?: return
    val messages by vm.messages.collectAsStateWithLifecycle()
    LaunchedEffect(messages) { vm.markMessagesRead() }
    ServicePane(m) { MessagesScreen(messages, vm::clearMessages) }
    Row { Spacer(Modifier.weight(1f)); SmallBtn("Zurück") { m.dialog = Dlg.Settings } }
}

// The user manual (assets/anleitung.md, TODO 7.1).
@Composable
fun ManualDialog(m: DemoModel) {
    ServicePane(m) { ManualScreen() }
    Row { Spacer(Modifier.weight(1f)); SmallBtn("Zurück") { m.dialog = Dlg.Settings } }
}

@Composable
fun LiveSystemArrayDialog(m: DemoModel) {
    val vm = LocalVm.current ?: return
    val current by vm.systemArray.collectAsStateWithLifecycle()
    val persisted by vm.persistedSystemArray.collectAsStateWithLifecycle()
    ServicePane(m) { SystemArrayScreen(current, persisted) }
    Row { Spacer(Modifier.weight(1f)); SmallBtn("Zurück") { m.dialog = Dlg.Settings } }
}

// The service screens come from the mbc89 app and use Material colours.
@Composable
private fun ServicePane(m: DemoModel, content: @Composable () -> Unit) {
    MaterialTheme(colorScheme = if (m.dark) darkColorScheme() else lightColorScheme()) {
        Surface(Modifier.height(420.dp)) { content() }
    }
}

@Composable
fun Field(value: String, onChange: (String) -> Unit, type: KeyboardType, modifier: Modifier, enabled: Boolean) {
    val p = LocalPal.current
    BasicTextField(
        value = value,
        onValueChange = onChange,
        enabled = enabled,
        singleLine = true,
        textStyle = TextStyle(color = if (enabled) p.text else p.muted, fontSize = 15.sp),
        cursorBrush = SolidColor(p.text),
        keyboardOptions = KeyboardOptions(keyboardType = type),
        modifier = modifier.border(1.dp, p.line, RoundedCornerShape(6.dp)).padding(horizontal = 8.dp, vertical = 8.dp),
    )
}

private fun parseLayout(gbs: String, mags: String): List<LayoutPlan> =
    try {
        CsLayout.parse(gbs, mags)
    } catch (exception: RuntimeException) {
        MessageLog.add("Gleisbild der CS3 nicht lesbar: ${exception.message}")
        emptyList()
    }

// Track layout folder on the device (user 18.11.2026: no web server, a PC or NAS must not be needed; other versions
// the user puts into this folder himself).
fun layoutLocation(context: android.content.Context, m: DemoModel): WebLayout.Location? =
    m.layoutTree.takeIf { it.isNotBlank() }?.let { WebLayout.TabletFolder(context, android.net.Uri.parse(it)) }

// The folder for the track layout files; which file is shown is chosen in the track layout header (Gleisbild.kt).
@Composable
private fun LayoutStorageSettings(m: DemoModel) {
    val p = LocalPal.current
    val context = LocalContext.current
    val prefs = remember { context.getSharedPreferences(PREFS, android.content.Context.MODE_PRIVATE) }
    val folderPicker = rememberLauncherForActivityResult(ActivityResultContracts.OpenDocumentTree()) { tree ->
        if (tree != null) {
            context.contentResolver.takePersistableUriPermission(
                tree,
                android.content.Intent.FLAG_GRANT_READ_URI_PERMISSION or android.content.Intent.FLAG_GRANT_WRITE_URI_PERMISSION,
            )
            m.chooseLayoutFolder(tree.toString())
            prefs.edit().putString(PREF_LAYOUT_TREE, m.layoutTree).putString(PREF_LAYOUT_SHOWN, m.layoutShown).apply()
        }
    }
    // the folder is read again when the settings open, the number is then current
    LaunchedEffect(Unit) { m.layoutRefresh++ }
    Row(horizontalArrangement = Arrangement.spacedBy(8.dp), verticalAlignment = Alignment.CenterVertically) {
        val folder = m.layoutTree.takeIf { it.isNotBlank() }?.let {
            android.net.Uri.decode(it).substringAfterLast(':').ifEmpty { "Ordner" }
        } ?: "kein Ordner gewählt"
        // folder of the track plans: Gleisbild and Gleisraster of the CS3, Rocrail plans (user 22.11.2026)
        T("Gleisplan-Ordner", 14.sp, modifier = Modifier.width(120.dp))
        // number of track plan files, as the loco picture folder (user 23.11.2026)
        val count = if (m.layoutTree.isNotBlank() && m.layoutError.isEmpty()) " · ${m.layoutFiles.size} Gleispläne" else ""
        T(folder + count, 14.sp, modifier = Modifier.weight(1f))
        SmallBtn("Ordner wählen …") { folderPicker.launch(null) }
    }
    if (m.cs3 && layoutLocation(context, m) == null) T("Kein Gleisplan-Ordner – Gleisbild wird nicht abgelegt", 13.sp, p.red)
    if (m.layoutError.isNotEmpty()) T(m.layoutError, 13.sp, p.red)
}

// The user's loco picture folder (22.11.2026): pictures named "<.icon>.png" or "<loco name>.png", e.g. a collection
// the user copied there himself; nothing of it is shipped with the app.
@Composable
private fun LokImageSettings(m: DemoModel) {
    val p = LocalPal.current
    val context = LocalContext.current
    val prefs = remember { context.getSharedPreferences(PREFS, android.content.Context.MODE_PRIVATE) }
    var count by remember { mutableStateOf<Int?>(null) }
    val folderPicker = rememberLauncherForActivityResult(ActivityResultContracts.OpenDocumentTree()) { tree ->
        if (tree != null) {
            context.contentResolver.takePersistableUriPermission(tree, android.content.Intent.FLAG_GRANT_READ_URI_PERMISSION)
            LokImages.resetFolder()
            m.lokTree = tree.toString()
            prefs.edit().putString(PREF_LOK_TREE, m.lokTree).apply()
        }
    }
    LaunchedEffect(m.lokTree) {
        count = if (m.lokTree.isBlank()) null else withContext(Dispatchers.IO) { LokImages.folderCount(context, m.lokTree) }
    }
    Row(horizontalArrangement = Arrangement.spacedBy(8.dp), verticalAlignment = Alignment.CenterVertically) {
        val folder = m.lokTree.takeIf { it.isNotBlank() }?.let {
            android.net.Uri.decode(it).substringAfterLast(':').ifEmpty { "Ordner" }
        } ?: "kein Ordner gewählt"
        T("Lokbilder-Ordner", 14.sp, modifier = Modifier.width(120.dp))
        T(folder + (count?.let { " · $it Bilder" } ?: ""), 14.sp, modifier = Modifier.weight(1f))
        SmallBtn("Ordner wählen …") { folderPicker.launch(null) }
    }
    if (count == 0) T("Keine PNG-Bilder im Lokbilder-Ordner", 13.sp, p.red)
}

// Shows one stored file (chosen in the track layout); the newest chosen means "always the newest".
suspend fun chooseLayoutFile(context: android.content.Context, m: DemoModel, name: String) {
    val location = layoutLocation(context, m) ?: return
    try {
        val text = location.read(name)
        m.showContent(WebLayout.content(text))
        withContext(Dispatchers.IO) { WebLayout.cache(context, text) }
        m.layoutShown = name
        // the default of the current source (newest state) is kept as "" = always the newest
        m.chooseLayout(if (name == m.defaultFile?.name) "" else name)
        context.getSharedPreferences(PREFS, android.content.Context.MODE_PRIVATE).edit()
            .putString(PREF_LAYOUT_SHOWN, name).apply()
    } catch (exception: java.io.IOException) {
        MessageLog.add("$name: ${exception.message}")
        m.toast("$name: ${exception.message}")
    }
}

// Stores a layout just read from the CS at the storage location (WebLayout.autoSave); messages only, no pop-up.
private suspend fun storeLayout(context: android.content.Context, m: DemoModel, layout: Pair<String, String>?) {
    val location = layoutLocation(context, m) ?: return
    layout ?: return
    try {
        WebLayout.autoSave(location, layout.first, layout.second)?.let {
            MessageLog.add("Gleisbild abgelegt: $it")
            m.layoutRefresh++
        }
    } catch (exception: java.io.IOException) {
        MessageLog.add("Gleisbild nicht abgelegt: ${exception.message}")
    }
}

// One address row as the user wants it (18.11.2026): http/https, IP, sub folder (only where it makes sense), port.
@Composable
private fun AddressRow(
    label: String,
    https: Boolean, onHttps: (Boolean) -> Unit,
    host: String, onHost: (String) -> Unit,
    folder: String?, onFolder: (String) -> Unit,
    port: String, onPort: (String) -> Unit,
) {
    val p = LocalPal.current
    Row(horizontalArrangement = Arrangement.spacedBy(8.dp), verticalAlignment = Alignment.CenterVertically) {
        T(label, 14.sp, modifier = Modifier.width(120.dp))
        Row(Modifier.clip(RoundedCornerShape(8.dp)).border(1.dp, p.line, RoundedCornerShape(8.dp))) {
            listOf(false to "http", true to "https").forEach { (value, text) ->
                val on = https == value
                Box(
                    Modifier.background(if (on) p.accent else p.surface).clickable { onHttps(value) }
                        .padding(horizontal = 10.dp, vertical = 6.dp),
                ) { T(text, 13.sp, if (on) Color.White else p.text, bold = on) }
            }
        }
        Field(host, onHost, KeyboardType.Uri, Modifier.weight(1f), enabled = true)
        if (folder != null) {
            T("/", 14.sp, p.muted)
            Field(folder, onFolder, KeyboardType.Uri, Modifier.weight(1f), enabled = true)
        }
        T(":", 14.sp, p.muted)
        Field(port, onPort, KeyboardType.Number, Modifier.width(110.dp), enabled = true)
    }
}
