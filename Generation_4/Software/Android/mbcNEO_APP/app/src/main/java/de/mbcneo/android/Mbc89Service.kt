package de.mbcneo.android

import android.annotation.SuppressLint
import android.app.Notification
import android.app.NotificationChannel
import android.app.NotificationManager
import android.app.PendingIntent
import android.app.Service
import android.content.BroadcastReceiver
import android.content.Context
import android.content.Intent
import android.content.IntentFilter
import android.content.pm.ApplicationInfo
import android.net.wifi.WifiManager
import android.os.BatteryManager
import android.os.Binder
import android.os.Build
import android.os.IBinder
import android.os.PowerManager
import android.provider.Settings
import android.util.Log
import de.mbcneo.android.core.AccessoryStates
import de.mbcneo.android.core.DirectLocoState
import de.mbcneo.android.core.DirectLocos
import de.mbcneo.android.core.LocomotiveCommand
import de.mbcneo.android.core.LocomotiveState
import de.mbcneo.android.core.LedState
import de.mbcneo.android.core.Mbc89CanProtocol
import de.mbcneo.android.core.Mbc89Core
import de.mbcneo.android.core.Mbc89Locomotives
import de.mbcneo.android.core.Mbc89SystemArrayLayout
import de.mbcneo.android.core.S88Debounce
import de.mbcneo.android.core.S88States
import de.mbcneo.android.core.Mbc89Memory
import de.mbcneo.android.core.MemoryCommand
import de.mbcneo.android.core.MemoryRoutePlay
import de.mbcneo.android.core.MemoryRouteView
import de.mbcneo.android.core.Cs2Text
import de.mbcneo.android.core.CsConfigReader
import de.mbcneo.android.transport.CanPacket
import de.mbcneo.android.transport.CanTransport
import de.mbcneo.android.transport.CanTcpTransport
import de.mbcneo.android.transport.ConnectionState
import de.mbcneo.android.storage.Mbc89IdentityStore
import java.io.File
import java.io.IOException
import java.text.SimpleDateFormat
import java.util.Date
import java.util.Locale
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.CompletableDeferred
import kotlinx.coroutines.Job
import kotlinx.coroutines.SupervisorJob
import kotlinx.coroutines.cancel
import kotlinx.coroutines.delay
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.asStateFlow
import kotlinx.coroutines.flow.collect
import kotlinx.coroutines.isActive
import kotlinx.coroutines.launch
import kotlinx.coroutines.sync.Mutex
import kotlinx.coroutines.sync.withLock
import kotlinx.coroutines.withContext

class Mbc89Service : Service() {
    private val serviceScope = CoroutineScope(SupervisorJob() + Dispatchers.IO)
    private lateinit var transport: CanTransport
    private lateinit var core: Mbc89Core
    private var packetCollector: Job? = null
    private var wifiLock: WifiManager.WifiLock? = null
    private var lowLatencyLock: WifiManager.WifiLock? = null
    private var wakeLock: PowerManager.WakeLock? = null
    private var transportStateCollector: Job? = null
    private var busWatchTicker: Job? = null
    private val busWatch = BusWatch()
    private val configReader = CsConfigReader()
    @Volatile
    private var configWaiter: CompletableDeferred<CsConfigReader.Received>? = null
    @Volatile
    private var configAckWaiter: CompletableDeferred<Unit>? = null
    @Volatile private var configLastStreamAt = 0L
    private var configJob: Job? = null
    @Volatile
    private var pendingStopGo: Boolean? = null
    private var identityInitialization: Job? = null
    private lateinit var identityStore: Mbc89IdentityStore
    private var identityLoadError: String? = null
    private var persistedGuid: List<Int>? = null
    private var persistedSystemArray: ByteArray? = null
    private lateinit var syntheticSerial: ByteArray
    private var configuredKeyboardCount = 1
    @Volatile
    private var persistenceFailure: String? = null
    private val coreMutex = Mutex()
    // battery of the device as measurements (TODO 7.M): voltage mV, temperature 0.1 °C, charging
    @Volatile
    private var battery = Triple(0, 0, false)
    private val batteryReceiver = object : BroadcastReceiver() {
        override fun onReceive(context: Context, intent: Intent) = readBattery(intent)
    }
    private val binder = LocalBinder()
    private val _state = MutableStateFlow<ConnectionState>(ConnectionState.Disconnected)
    private val _receivedCount = MutableStateFlow(0L)
    private val _protocolError = MutableStateFlow<String?>(null)
    private val _moduleRegistered = MutableStateFlow(false)
    private val _cs2Connected = MutableStateFlow(false)
    private val _paraCenterDatabaseValid = MutableStateFlow(false)
    private val _paraCenterRegistrationStep = MutableStateFlow(0)
    private val _registeredGuid = MutableStateFlow<List<Int>?>(null)
    private val _systemArray = MutableStateFlow(ByteArray(0))
    private val _savedSystemArray = MutableStateFlow(ByteArray(0))
    private val _systemStopped = MutableStateFlow(false)
    private val _keyboardCount = MutableStateFlow(1)
    private val _keyboardStates = MutableStateFlow<List<Int>>(emptyList())
    private val _control80fCount = MutableStateFlow(0)
    private val _memoryCount = MutableStateFlow(0)
    private val _memoryInterlock = MutableStateFlow(List(Mbc89Memory.MEMORY_COUNT_MAX) { false })
    private val _memoryS88 = MutableStateFlow(List(Mbc89Memory.MEMORY_COUNT_MAX) { 0 })
    private val _memoryLeds = MutableStateFlow<List<List<LedState>>>(emptyList())
    private val _memoryOccupied = MutableStateFlow(List(Mbc89Memory.MEMORY_COUNT_MAX) { false })
    private val _memoryRoutes = MutableStateFlow<List<MemoryRouteView>>(emptyList())
    private val _csPresent = MutableStateFlow(false)
    private val _cs3Present = MutableStateFlow(false)
    private val _ms2Present = MutableStateFlow(false)
    private val _ms2AccessoryDcc = MutableStateFlow<Boolean?>(null)
    private val _dataStreaming = MutableStateFlow(false)
    private val _configStatus = MutableStateFlow(ConfigStatus())
    private val _locoListText = MutableStateFlow<String?>(null)
    private val _locoListMs2Text = MutableStateFlow<String?>(null)
    private val _accessoryListText = MutableStateFlow<String?>(null)
    private val _locomotiveStates = MutableStateFlow<List<LocomotiveState>>(emptyList())
    private val _locomotiveGuids = MutableStateFlow<List<Pair<Int, Boolean>>>(emptyList())
    private val directLocos = DirectLocos()
    private val accessories = AccessoryStates()
    private val s88States = S88States()
    private val s88Debounce = S88Debounce()
    private val tasterJobs = java.util.concurrent.ConcurrentHashMap<Int, Job>()
    private val _directStates = MutableStateFlow<Map<Int, DirectLocoState>>(emptyMap())
    private val _accessoryStates = MutableStateFlow<Map<Int, Boolean>>(emptyMap())
    private val _accessoryActive = MutableStateFlow<Set<Int>>(emptySet())
    private val _s88Occupied = MutableStateFlow<Set<Int>>(emptySet())
    private val _configBroadcasts = MutableStateFlow(0)
    private val _accessoryOrder = MutableStateFlow<Map<Int, Long>>(emptyMap())
    private val _accessoryEcho = MutableStateFlow<Map<Int, Long>>(emptyMap())
    private var memory = Mbc89Memory()
    private var savedMemoryState = ""
    @Volatile
    private var reconnectTarget: Pair<String, Int>? = null
    @Volatile
    private var connectionLossReason: String? = null
    private var reconnectJob: Job? = null

    val state: StateFlow<ConnectionState> = _state.asStateFlow()
    val receivedCount: StateFlow<Long> = _receivedCount.asStateFlow()
    val protocolError: StateFlow<String?> = _protocolError.asStateFlow()
    val moduleRegistered: StateFlow<Boolean> = _moduleRegistered.asStateFlow()
    val cs2Connected: StateFlow<Boolean> = _cs2Connected.asStateFlow()
    val paraCenterDatabaseValid: StateFlow<Boolean> = _paraCenterDatabaseValid.asStateFlow()
    val paraCenterRegistrationStep: StateFlow<Int> = _paraCenterRegistrationStep.asStateFlow()
    val registeredGuid: StateFlow<List<Int>?> = _registeredGuid.asStateFlow()
    val systemArray: StateFlow<ByteArray> = _systemArray.asStateFlow()
    val savedSystemArray: StateFlow<ByteArray> = _savedSystemArray.asStateFlow()
    val systemStopped: StateFlow<Boolean> = _systemStopped.asStateFlow()
    val keyboardCount: StateFlow<Int> = _keyboardCount.asStateFlow()
    val keyboardStates: StateFlow<List<Int>> = _keyboardStates.asStateFlow()
    val control80fCount: StateFlow<Int> = _control80fCount.asStateFlow()
    val memoryCount: StateFlow<Int> = _memoryCount.asStateFlow()
    val memoryInterlock: StateFlow<List<Boolean>> = _memoryInterlock.asStateFlow()
    val memoryS88: StateFlow<List<Int>> = _memoryS88.asStateFlow()
    val memoryLeds: StateFlow<List<List<LedState>>> = _memoryLeds.asStateFlow()
    val memoryOccupied: StateFlow<List<Boolean>> = _memoryOccupied.asStateFlow()
    val memoryRoutes: StateFlow<List<MemoryRouteView>> = _memoryRoutes.asStateFlow()
    val csPresent: StateFlow<Boolean> = _csPresent.asStateFlow()
    val cs3Present: StateFlow<Boolean> = _cs3Present.asStateFlow()
    val ms2Present: StateFlow<Boolean> = _ms2Present.asStateFlow()
    val ms2AccessoryDcc: StateFlow<Boolean?> = _ms2AccessoryDcc.asStateFlow()
    val dataStreaming: StateFlow<Boolean> = _dataStreaming.asStateFlow()
    val configStatus: StateFlow<ConfigStatus> = _configStatus.asStateFlow()
    // Loco lists kept apart by central unit (user 18.11.2026: after recognising the MS2 the list of the CS was shown).
    val locoListText: StateFlow<String?> = _locoListText.asStateFlow()
    val locoListMs2Text: StateFlow<String?> = _locoListMs2Text.asStateFlow()
    val accessoryListText: StateFlow<String?> = _accessoryListText.asStateFlow()
    val locomotiveStates: StateFlow<List<LocomotiveState>> = _locomotiveStates.asStateFlow()
    val locomotiveGuids: StateFlow<List<Pair<Int, Boolean>>> = _locomotiveGuids.asStateFlow()
    val directStates: StateFlow<Map<Int, DirectLocoState>> = _directStates.asStateFlow()
    val accessoryStates: StateFlow<Map<Int, Boolean>> = _accessoryStates.asStateFlow()
    val accessoryActive: StateFlow<Set<Int>> = _accessoryActive.asStateFlow()
    val s88Occupied: StateFlow<Set<Int>> = _s88Occupied.asStateFlow()
    // Count of config data broadcasts (DLC 7 outside a request): the CS changed its data (concept 5.5).
    val configBroadcasts: StateFlow<Int> = _configBroadcasts.asStateFlow()
    val accessoryOrder: StateFlow<Map<Int, Long>> = _accessoryOrder.asStateFlow()
    val accessoryEcho: StateFlow<Map<Int, Long>> = _accessoryEcho.asStateFlow()

    inner class LocalBinder : Binder() {
        val service: Mbc89Service
            get() = this@Mbc89Service
    }

    override fun onCreate() {
        super.onCreate()
        val batteryFilter = IntentFilter(Intent.ACTION_BATTERY_CHANGED)
        val batteryNow = if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.TIRAMISU) {
            registerReceiver(batteryReceiver, batteryFilter, RECEIVER_NOT_EXPORTED)
        } else {
            registerReceiver(batteryReceiver, batteryFilter)
        }
        batteryNow?.let(::readBattery)
        transport = CanTcpTransport(serviceScope)
        identityStore = Mbc89IdentityStore(applicationContext)
        createNotificationChannel()
        transportStateCollector = serviceScope.launch {
            transport.state.collect { transportState ->
                if (transportState !is ConnectionState.Connected) resetBusWatch()
                val failure = persistenceFailure
                val target = reconnectTarget
                val lossReason = connectionLossReason
                _state.value = when {
                    failure != null && transportState is ConnectionState.Disconnected ->
                        ConnectionState.Failed(failure)
                    transportState is ConnectionState.Connected -> {
                        reconnectTarget = transportState.host to transportState.port
                        if (lossReason != null) MessageLog.add("Verbindung wiederhergestellt")
                        connectionLossReason = null
                        transportState
                    }
                    target != null && transportState is ConnectionState.Failed -> {
                        if (lossReason == null) MessageLog.add("Verbindung verloren: ${transportState.reason}")
                        connectionLossReason = transportState.reason
                        startReconnect(target)
                        ConnectionState.Reconnecting(transportState.reason)
                    }
                    target != null && lossReason != null && transportState is ConnectionState.Connecting ->
                        ConnectionState.Reconnecting(lossReason)
                    transportState is ConnectionState.Failed -> {
                        MessageLog.add("Verbindung fehlgeschlagen: ${transportState.reason}")
                        releaseWifiLock()
                        transportState
                    }
                    else -> transportState
                }
            }
        }
        busWatchTicker = serviceScope.launch {
            while (true) {
                delay(BUS_WATCH_TICK_MS)
                tickBusWatch()
            }
        }
        identityInitialization = serviceScope.launch {
            try {
                identityStore.checkSchemaVersion()
                persistedGuid = identityStore.loadGuid()
                val storedSystemArray = identityStore.loadSystemArray()
                syntheticSerial = identityStore.loadDeviceSerial(androidId())
                configuredKeyboardCount =
                    identityStore.loadKeyboardCount() ?: configuredKeyboardCount
                _control80fCount.value = identityStore.loadControl80fCount() ?: 0
                _memoryCount.value = identityStore.loadMemoryCount() ?: 0
                memory = identityStore.loadMemory() ?: Mbc89Memory()
                memory.restoreState(identityStore.loadMemoryState())
                savedMemoryState = memory.encodeState()
                _memoryInterlock.value = identityStore.loadMemoryInterlock()
                _memoryInterlock.value.forEachIndexed { instance, enabled -> memory.interlock[instance] = enabled }
                _memoryS88.value = identityStore.loadMemoryS88()
                applyS88Modules()
                core = Mbc89Core(
                    persistedGuid,
                    storedSystemArray,
                    syntheticSerial,
                    configuredKeyboardCount,
                )
                val initializedSystemArray = core.systemArraySnapshot
                if (storedSystemArray == null ||
                    !storedSystemArray.contentEquals(initializedSystemArray)
                ) {
                    identityStore.saveSystemArray(initializedSystemArray)
                }
                persistedSystemArray = initializedSystemArray
                _savedSystemArray.value = initializedSystemArray
                applyBattery()
                publishCoreState()
                packetCollector = serviceScope.launch {
                    transport.receivedPackets.collect { packet ->
                        _receivedCount.value += 1
                        logPacket("rx", packet)
                        observeBus(packet)
                        observeConfig(packet)
                        observeMs2Accessory(packet)
                        var autoPlays = emptyList<MemoryRoutePlay>()
                        val result = try {
                            coreMutex.withLock {
                                directLocos.follow(packet)
                                accessories.follow(packet)
                                s88States.follow(packet)
                                core.processDetailed(packet).also { processed ->
                                    memory.systemStopped = core.systemStopped
                                    processed.switchedAccessory?.let { command ->
                                        memory.noteSwitch(command)
                                        if (memory.tapKeyboardCommand(command, lengthen = false)) saveMemory()
                                    }
                                    processed.s88Contact?.let { contact ->
                                        if (s88Debounce.accept(contact.pin, contact.occupied, System.currentTimeMillis())) {
                                            memory.s88Event(contact.pin, contact.occupied)
                                            if (contact.occupied) settleS88(contact.pin)
                                        }
                                    }
                                    autoPlays = memory.takeAutoPlays()
                                    if (processed.switchedAccessory != null || processed.s88Contact != null) {
                                        saveMemoryState()
                                    }
                                }
                            }
                        } catch (exception: RuntimeException) {
                            reportError("CAN packet could not be processed: ${exception.message}")
                            return@collect
                        }
                        publishCoreState()
                        launchAutoPlays(autoPlays)
                        if (result.persistSystemArray) {
                            val updatedGuid = core.registeredGuid
                            val updatedSystemArray = core.systemArraySnapshot
                            try {
                                identityStore.saveModuleState(updatedGuid, updatedSystemArray)
                                if (debugLog) {
                                    Log.d(LOG_TAG, "saved SW=${updatedSystemArray[328]}.${updatedSystemArray[329]}")
                                }
                                persistedGuid = updatedGuid
                                persistedSystemArray = updatedSystemArray
                                _savedSystemArray.value = updatedSystemArray
                            } catch (exception: IOException) {
                                restorePersistedCore(
                                    exception.message ?: "System array could not be saved.",
                                )
                                return@collect
                            }
                        }
                        for (response in result.responses) {
                            delay(CONFIG_RESPONSE_DELAY_MS)
                            try {
                                transport.send(response)
                                logPacket("tx", response)
                            } catch (exception: IOException) {
                                reportError(exception.message ?: "CAN response could not be sent.")
                                break
                            }
                        }
                        if (result.restartRequested) {
                            coreMutex.withLock {
                                core = Mbc89Core(
                                    persistedGuid,
                                    persistedSystemArray,
                                    syntheticSerial,
                                    configuredKeyboardCount,
                                )
                                applyBattery()
                                publishCoreState()
                            }
                        }
                    }
                }
            } catch (exception: IOException) {
                identityLoadError = exception.message ?: "Stored module state could not be read."
                reportError(identityLoadError)
            }
        }
        isRunning = true
    }

    override fun onStartCommand(intent: Intent?, flags: Int, startId: Int): Int {
        startForeground(NOTIFICATION_ID, buildNotification())
        return START_NOT_STICKY
    }

    override fun onBind(intent: Intent?): IBinder = binder

    // CAN traffic goes to the Android log only in debuggable builds; errors are in the message tab.
    private val debugLog: Boolean by lazy {
        applicationInfo.flags and ApplicationInfo.FLAG_DEBUGGABLE != 0
    }

    private fun logPacket(direction: String, packet: CanPacket) {
        if (!debugLog) return
        val relevant = when (packet.canId) {
            0x00, 0x01, 0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x16, 0x17, 0x22, 0x23, 0x30, 0x31, 0x3a, 0x40, 0x41, 0x42, 0x44, 0x45 -> true
            else -> false
        }
        if (!relevant) return
        Log.d(
            LOG_TAG,
            "%s id=%02X hash=%02X%02X dlc=%d %s".format(
                direction,
                packet.canId,
                packet.hashHigh,
                packet.hashLow,
                packet.dataLength,
                packet.data.joinToString(" ") { "%02X".format(it.toInt() and 0xff) },
            ),
        )
    }

    private fun observeConfig(packet: CanPacket) {
        if (packet.canId == CsConfigReader.CAN_ID_REQUEST + 1) configAckWaiter?.complete(Unit)
        if (packet.canId == CsConfigReader.CAN_ID_STREAM) configLastStreamAt = System.currentTimeMillis()
        // A DLC 7 header outside a request is the change report of the CS: counted at once, because frames of the
        // stream can get lost on the way (18.11.2026: 12 of 15 data frames, end missing, no reload).
        if (packet.canId == CsConfigReader.CAN_ID_STREAM && packet.dataLength == BROADCAST_HEADER_DLC && configWaiter == null) {
            _configBroadcasts.value += 1
        }
        val received = synchronized(configReader) { configReader.onPacket(packet) } ?: return
        val waiter = configWaiter
        // The MS2 answers a request with a DLC 7 header as well (G0.10), so any stream during a request is the answer.
        if (waiter != null) {
            waiter.complete(received)
        } else {
            serviceScope.launch { storeConfig("broadcast", received, null) }
        }
    }

    // G0: reads config data from the central unit one request after the other and keeps the raw
    // and decoded data under Android/data/de.mbcneo.android/files/g0 for evaluation on the PC.
    // A name may carry follow-up requests after '|' (cs2CAN 2.0, 7.1 „Folge-Info“).
    fun readConfig(requests: List<String>) {
        if (configJob?.isActive == true) return
        configJob = serviceScope.launch {
            val hash = coreMutex.withLock { core.ownHash }
            if (hash == null) {
                reportError("Config-Daten: Modul noch ohne GUiD")
                _configStatus.value = ConfigStatus(lines = listOf(ConfigLine("Modul noch ohne GUiD", true)))
                return@launch
            }
            val lines = ArrayList<ConfigLine>()
            fun fail(text: String) {
                lines += ConfigLine(text, true)
                MessageLog.add(text)
            }
            val queue = ArrayDeque(requests)
            var ms2Entries: List<Ms2LocoList.Entry>? = null
            val ms2Infos = HashMap<String, String>()
            var done = 0
            var answered = 0
            while (queue.isNotEmpty()) {
                val entry = queue.removeFirst()
                val parts = entry.split('|', limit = 2)
                val name = parts.first()
                val label = parts.joinToString(" ")
                _configStatus.value = ConfigStatus(true, "${done + 1}/${done + 1 + queue.size}: $label …", lines.toList())
                // lokinfo: loco name in two follow-up frames of 8 bytes, padded with 0x00 (GBert clone-ms2-loco.c).
                val follows = if (name == MS2_LOCO_INFO) parts.drop(1).flatMap { listOf(it.take(8), it.drop(8).take(8)) }
                else parts.drop(1).flatMap { it.chunked(8) }
                // The MS2 never sends 0x41 and GBert sends the follow-up frames at once. Frames of a stream get
                // lost on the way (log 17.11.2026: 1–3 of 141 at random places); a stream without new data for
                // CONFIG_GAP_MS is incomplete and asked again, at most CONFIG_ATTEMPTS times.
                val start = System.currentTimeMillis()
                var result: CsConfigReader.Received? = null
                var incomplete: Pair<Int, Int>? = null
                var acked = false
                var sendFailed = false
                var attempt = 0
                while (attempt < CONFIG_ATTEMPTS) {
                    attempt++
                    if (attempt > 1) {
                        _configStatus.value = ConfigStatus(true, "${done + 1}/${done + 1 + queue.size}: $label (Versuch $attempt) …", lines.toList())
                    }
                    val waiter = CompletableDeferred<CsConfigReader.Received>()
                    val ack = CompletableDeferred<Unit>()
                    synchronized(configReader) { configReader.reset() }
                    configWaiter = waiter
                    configAckWaiter = ack
                    try {
                        send(CsConfigReader.request(name, hash.first, hash.second))
                        for (follow in follows) send(CsConfigReader.request(follow, hash.first, hash.second))
                    } catch (exception: IOException) {
                        reportError("Config-Daten $name: ${exception.message}")
                        fail("$label: nicht gesendet (${exception.message})")
                        sendFailed = true
                        break
                    }
                    val sent = System.currentTimeMillis()
                    incomplete = null
                    while (!waiter.isCompleted) {
                        delay(CONFIG_POLL_MS)
                        val now = System.currentTimeMillis()
                        val progress = synchronized(configReader) {
                            if (configReader.receiving) configReader.receivedBytes to configReader.expectedBytes else null
                        }
                        if (progress != null && now - configLastStreamAt > CONFIG_GAP_MS) {
                            incomplete = progress
                            break
                        }
                        if (progress == null && now - sent > CONFIG_TIMEOUT_MS) break
                    }
                    acked = acked || ack.isCompleted
                    configWaiter = null
                    configAckWaiter = null
                    result = if (waiter.isCompleted) waiter.await() else null
                    if (result != null && result.crcOk) break
                    if (result == null && incomplete == null) break
                }
                if (sendFailed) break
                val ms = System.currentTimeMillis() - start
                done++
                if (result != null && result.crcOk && attempt > 1) MessageLog.add("$label: vollständig im $attempt. Versuch")
                if (result == null) {
                    synchronized(configReader) { configReader.reset() }
                    val missing = incomplete
                    fail(
                        if (missing != null) "$label: unvollständig (${missing.first} von ${missing.second} Byte) nach $attempt Versuchen"
                        else "$label: keine Antwort nach ${CONFIG_TIMEOUT_MS / 1000} s, Quittung 0x41 ${if (acked) "ja" else "nein"}",
                    )
                } else {
                    val text = result.text?.takeIf { result.crcOk }
                    if (text != null) answered++ else fail("$label: Daten fehlerhaft (CRC ${if (result.crcOk) "ok" else "falsch"})")
                    if (name == MS2_LOCO_LIST && text != null) {
                        ms2Entries = Ms2LocoList.entries(text).also { list -> list.forEach { queue.add("$MS2_LOCO_INFO|${it.name}") } }
                    }
                    if (name == MS2_LOCO_INFO && text != null) ms2Infos[parts.getOrElse(1) { "" }] = text
                    storeConfig(name, result, ms)
                }
            }
            var success = answered == done
            var summary = if (success) "Erfolgreich: alle $done Dateien geladen"
            else "Nicht vollständig: $answered von $done Dateien geladen"
            ms2Entries?.let { list ->
                val text = Ms2LocoList.combine(list, ms2Infos)
                try {
                    File(filesDir, LOCO_LIST_MS2_FILE).writeText(text)
                } catch (exception: IOException) {
                    reportError("Lokliste MS2: nicht gespeichert (${exception.message})")
                }
                _locoListMs2Text.value = text
                val missing = list.filter { it.name !in ms2Infos }
                success = missing.isEmpty()
                summary = if (success) "Erfolgreich: ${list.size} von ${list.size} Loks vollständig geladen"
                else "Nicht vollständig: ${list.size - missing.size} von ${list.size} Loks – fehlt: ${missing.joinToString(", ") { it.name }}"
            }
            MessageLog.add(summary)
            _configStatus.value = ConfigStatus(lines = listOf(ConfigLine(summary, !success, success)) + lines)
        }
    }

    private suspend fun send(packet: CanPacket) {
        transport.send(packet)
        logPacket("ui", packet)
    }

    private fun storeConfig(name: String, result: CsConfigReader.Received, ms: Long?): String {
        val stamp = SimpleDateFormat("yyyyMMdd_HHmmss", Locale.GERMANY).format(Date())
        val base = name.replace(Regex("[^A-Za-z0-9_-]"), "_") + "_" + stamp
        val summary = result.text?.let { Cs2Text.summary(it) } ?: "-"
        val line = "$name: ${result.declaredLength} Byte" +
            (ms?.let { " in $it ms" } ?: "") +
            ", CRC ${if (result.crcOk) "ok" else "falsch"}, ${result.inflateNote}, $summary"
        try {
            val dir = File(getExternalFilesDir(null), "g0").apply { mkdirs() }
            File(dir, "$base.bin").writeBytes(result.raw)
            result.text?.let { File(dir, "$base.txt").writeText(it) }
            if (name == "loks" && result.crcOk && result.text != null) {
                File(filesDir, LOCO_LIST_FILE).writeText(result.text)
                _locoListText.value = result.text
            }
            if (name == "mags" && result.crcOk && result.text != null) {
                File(filesDir, ACCESSORY_LIST_FILE).writeText(result.text)
                _accessoryListText.value = result.text
            }
            val mags = _accessoryListText.value
            if (name == "magstat" && result.crcOk && result.text != null && mags != null) {
                val positions = AccessoryList.positions(mags, result.text)
                serviceScope.launch {
                    coreMutex.withLock {
                        positions.forEach { (locId, green) -> accessories.markSent(locId, green) }
                        publishCoreState()
                    }
                }
            }
            File(dir, "index.txt").appendText("$stamp $line\n")
        } catch (exception: IOException) {
            reportError("Config-Daten $name: nicht gespeichert (${exception.message})")
        }
        if (debugLog) Log.d(LOG_TAG, "config $line")
        MessageLog.add(line)
        return line
    }

    // Accessory protocol of the MS2 (user 17.11.2026): one setting MM or DCC (MS2 manual 60653, page 10-11),
    // not readable over CAN and not visible in answers (the track box acknowledges MM and DCC alike, log
    // 17.11.2026). A switch command of the MS2 itself (0x16, power on, not the hash 0x0300 of mbcNEO and the
    // mbc89 app) shows its protocol.
    private fun observeMs2Accessory(packet: CanPacket) {
        if (packet.canId != Mbc89CanProtocol.CAN_ID_MBCAN_ACCESSORY || packet.dataLength != 6) return
        if (packet.hashHigh == 0x03 && packet.hashLow == 0x00) return
        if (!synchronized(busWatch) { busWatch.ms2Present }) return
        val d = packet.data
        if (d[0] != 0.toByte() || d[1] != 0.toByte() || d[5] == 0.toByte()) return
        val locId = ((d[2].toInt() and 0xff) shl 8) or (d[3].toInt() and 0xff)
        if (locId in AccessoryStates.MM_BASE..AccessoryStates.LAST_LOC_ID) _ms2AccessoryDcc.value = locId >= AccessoryStates.DCC_BASE
    }

    private fun observeBus(packet: CanPacket) {
        val changed = synchronized(busWatch) { busWatch.onPacket(packet, System.currentTimeMillis()) }
        if (changed) publishBusWatch()
    }

    private fun tickBusWatch() {
        val streamEnded = synchronized(busWatch) { busWatch.tick(System.currentTimeMillis()) }
        publishBusWatch()
        serviceScope.launch {
            coreMutex.withLock {
                if (accessories.expire(System.currentTimeMillis())) _accessoryActive.value = accessories.activeSnapshot()
            }
        }
        if (streamEnded) pendingStopGo?.let { go ->
            pendingStopGo = null
            setSystemGo(go)
        }
    }

    private fun resetBusWatch() {
        synchronized(busWatch) { busWatch.reset() }
        pendingStopGo = null
        publishBusWatch()
    }

    private fun publishBusWatch() {
        synchronized(busWatch) {
            _csPresent.value = busWatch.csPresent
            _cs3Present.value = busWatch.cs3Present
            _ms2Present.value = busWatch.ms2Present
            _dataStreaming.value = busWatch.streaming
        }
    }

    // concept §9.16: during a data stream only stop/go are held back; everything else is dropped.
    private fun blockedByStream(): Boolean {
        if (!synchronized(busWatch) { busWatch.streaming }) return false
        reportError("Nicht gesendet – Datenübertragung läuft")
        return true
    }

    private fun reportError(text: String?) {
        _protocolError.value = text
        text?.let(MessageLog::add)
    }

    private fun readBattery(intent: Intent) {
        val voltage = intent.getIntExtra(BatteryManager.EXTRA_VOLTAGE, 0)
        battery = Triple(
            if (voltage in 1..99) voltage * 1000 else voltage,
            intent.getIntExtra(BatteryManager.EXTRA_TEMPERATURE, 0),
            intent.getIntExtra(BatteryManager.EXTRA_PLUGGED, 0) != 0,
        )
        serviceScope.launch {
            coreMutex.withLock {
                if (::core.isInitialized) {
                    applyBattery()
                    publishCoreState()
                }
            }
        }
    }

    private fun applyBattery() = battery.let { (voltage, temperature, charging) ->
        core.setDeviceMeasurements(voltage, temperature, charging)
    }

    private fun publishCoreState() {
        _systemArray.value = core.systemArraySnapshot
        _moduleRegistered.value = core.isRegistered
        _registeredGuid.value = core.registeredGuid
        _cs2Connected.value = core.cs2Connected
        _paraCenterDatabaseValid.value = core.isParaCenterDatabaseValid
        _paraCenterRegistrationStep.value = core.paraCenterRegistrationStep
        _systemStopped.value = core.systemStopped
        _keyboardCount.value = core.keyboardCount
        _keyboardStates.value = List(core.keyboardCount, core::keyboardState)
        _memoryLeds.value = List(Mbc89Memory.MEMORY_COUNT_MAX, memory::ledStates)
        _memoryOccupied.value = List(Mbc89Memory.MEMORY_COUNT_MAX, memory::hasRoutes)
        _memoryRoutes.value = memory.routeViews()
        _locomotiveStates.value = List(Mbc89Locomotives.SLOT_80) { core.locomotiveState(it + 1) }
        _directStates.value = directLocos.snapshot()
        _accessoryStates.value = accessories.snapshot()
        _accessoryActive.value = accessories.activeSnapshot()
        _s88Occupied.value = s88States.snapshot()
        _accessoryOrder.value = accessories.orderSnapshot()
        _accessoryEcho.value = accessories.echoSnapshot()
        _locomotiveGuids.value = List(Mbc89Locomotives.SLOT_80) { i ->
            val mapping = core.locomotiveMapping(if (i + 1 == Mbc89Locomotives.SLOT_80) 0 else i + 1)
            mapping.guid.fold(0) { id, b -> (id shl 8) or b } to mapping.assigned
        }
    }

    fun setMemoryCount(count: Int) {
        serviceScope.launch {
            identityInitialization?.join()
            if (identityLoadError != null) return@launch
            try {
                identityStore.saveMemoryCount(count)
            } catch (exception: IOException) {
                reportError(exception.message ?: "Memory count could not be saved.")
                return@launch
            }
            coreMutex.withLock {
                for (instance in count until Mbc89Memory.MEMORY_COUNT_MAX) memory.clearInstance(instance)
                saveMemory()
                saveMemoryState()
                _memoryCount.value = count
                applyS88Modules()
                publishCoreState()
            }
        }
    }

    fun setMemoryS88(instance: Int, module: Int) {
        require(instance in 0 until Mbc89Memory.MEMORY_COUNT_MAX) { "Memory instance is out of range." }
        require(module in 0..Mbc89Memory.S88_MODULE_MAX) { "s88 module is out of range." }
        serviceScope.launch {
            identityInitialization?.join()
            if (identityLoadError != null) return@launch
            if (Mbc89Memory.s88Overlaps(_memoryS88.value, _memoryCount.value, instance, module)) return@launch
            val updated = _memoryS88.value.toMutableList().also { it[instance] = module }
            try {
                identityStore.saveMemoryS88(updated)
            } catch (exception: IOException) {
                reportError(exception.message ?: "s88 modules could not be saved.")
                return@launch
            }
            coreMutex.withLock {
                _memoryS88.value = updated
                applyS88Modules()
            }
        }
    }

    // Only configured Memory instances take part in the automatic mode.
    private fun applyS88Modules() {
        _memoryS88.value.forEachIndexed { instance, module ->
            memory.s88Module[instance] = if (instance < _memoryCount.value) module else 0
        }
    }

    fun setMemoryInterlock(instance: Int, enabled: Boolean) {
        require(instance in 0 until Mbc89Memory.MEMORY_COUNT_MAX) { "Memory instance is out of range." }
        serviceScope.launch {
            identityInitialization?.join()
            if (identityLoadError != null) return@launch
            val updated = _memoryInterlock.value.toMutableList().also { it[instance] = enabled }
            try {
                identityStore.saveMemoryInterlock(updated)
            } catch (exception: IOException) {
                reportError(exception.message ?: "Memory interlocking could not be saved.")
                return@launch
            }
            coreMutex.withLock {
                memory.interlock[instance] = enabled
                publishCoreState()
            }
            _memoryInterlock.value = updated
        }
    }

    fun clearMemory(instance: Int) {
        serviceScope.launch {
            identityInitialization?.join()
            if (identityLoadError != null) return@launch
            coreMutex.withLock {
                memory.clearInstance(instance)
                saveMemory()
                saveMemoryState()
                publishCoreState()
            }
        }
    }

    fun pressMemory(instance: Int, index: Int) {
        pressMemoryKeys(instance, listOf(index))
    }

    // mbcNEO operates the Memory 6043 by key sequences (e.g. input, clear, route); they run one after the other.
    fun pressMemoryKeys(instance: Int, indices: List<Int>) {
        serviceScope.launch {
            identityInitialization?.join()
            if (identityLoadError != null) return@launch
            for (index in indices) if (!pressMemoryKey(instance, index)) break
        }
    }

    private suspend fun pressMemoryKey(instance: Int, index: Int): Boolean {
        var autoPlays = emptyList<MemoryRoutePlay>()
        val result = coreMutex.withLock {
            if (core.systemStopped) return false
            memory.systemStopped = false
            val pressed = memory.press(instance, index)
            if (pressed.routesChanged) saveMemory()
            saveMemoryState()
            autoPlays = memory.takeAutoPlays()
            publishCoreState()
            pressed
        }
        launchAutoPlays(autoPlays)
        if (result.deleteShown) {
            serviceScope.launch {
                delay(MEMORY_DELETE_DISPLAY_MS)
                coreMutex.withLock {
                    if (memory.finishDeleteDisplay(instance)) publishCoreState()
                }
            }
        }
        if (result.clearFlash) {
            serviceScope.launch {
                delay(MEMORY_COMMAND_GAP_MS)
                coreMutex.withLock {
                    memory.finishClearFlash(instance)
                    publishCoreState()
                }
            }
        }
        result.warningToken?.let { token ->
            serviceScope.launch {
                delay(MEMORY_WARNING_MS)
                coreMutex.withLock {
                    if (memory.expireWarning(instance, token)) publishCoreState()
                }
            }
        }
        if (result.commands.isNotEmpty()) {
            playMemoryCommands(instance, index - Mbc89Memory.FIRST_ROUTE_BUTTON, result.commands)
        }
        return true
    }

    // After the hold time of a bouncing contact the Memory gets its last real state (S88Debounce).
    private fun settleS88(pin: Int) {
        serviceScope.launch {
            delay(S88Debounce.HOLD_MS)
            var autoPlays = emptyList<MemoryRoutePlay>()
            coreMutex.withLock {
                val state = s88Debounce.settle(pin) ?: return@launch
                memory.s88Event(pin, state)
                autoPlays = memory.takeAutoPlays()
                saveMemoryState()
                publishCoreState()
            }
            launchAutoPlays(autoPlays)
        }
    }

    private fun launchAutoPlays(plays: List<MemoryRoutePlay>) {
        for (play in plays) {
            serviceScope.launch { playMemoryCommands(play.instance, play.localRoute, play.commands) }
        }
    }

    // Sends the commands of a set route; its LED flashes once per command.
    private suspend fun playMemoryCommands(instance: Int, local: Int, commands: List<MemoryCommand>) {
        try {
            for (command in commands) {
                if (blockedByStream()) break
                val packet = coreMutex.withLock {
                    core.buildAccessorySwitch(command.address, command.green, command.switchTime)
                } ?: break
                transport.send(packet)
                logPacket("ui", packet)
                coreMutex.withLock {
                    core.markAccessorySent(command.address, command.green)
                    accessories.markSent(command.address, command.green)
                    memory.setPlayLit(instance, local, true)
                    publishCoreState()
                }
                delay(MEMORY_COMMAND_GAP_MS)
                coreMutex.withLock {
                    memory.setPlayLit(instance, local, false)
                    publishCoreState()
                }
                delay(MEMORY_COMMAND_GAP_MS)
            }
        } catch (exception: IOException) {
            reportError(exception.message ?: "Accessory command could not be sent.")
        } finally {
            coreMutex.withLock {
                memory.finishPlay(instance, local)
                publishCoreState()
            }
        }
    }

    // Stores the last operating state (manual 1.3) whenever it changed.
    private suspend fun saveMemoryState() {
        val text = memory.encodeState()
        if (text == savedMemoryState) return
        try {
            identityStore.saveMemoryState(text)
            savedMemoryState = text
        } catch (exception: IOException) {
            reportError(exception.message ?: "Memory state could not be saved.")
        }
    }

    private suspend fun saveMemory() {
        try {
            identityStore.saveMemory(memory)
        } catch (exception: IOException) {
            reportError(exception.message ?: "Memory routes could not be saved.")
        }
    }

    private suspend fun restorePersistedCore(reason: String) {
        core = Mbc89Core(
            persistedGuid,
            persistedSystemArray,
            syntheticSerial,
            configuredKeyboardCount,
        )
        applyBattery()
        publishCoreState()
        reportError(reason)
        persistenceFailure = reason
        stopReconnect()
        transport.disconnect()
        _state.value = ConnectionState.Failed(reason)
    }

    // After losing an established connection the service tries again every few seconds until it is
    // back or the user disconnects; nothing that failed to send meanwhile is repeated.
    private fun startReconnect(target: Pair<String, Int>) {
        if (reconnectJob?.isActive == true) return
        reconnectJob = serviceScope.launch {
            while (reconnectTarget == target) {
                delay(RECONNECT_DELAY_MS)
                if (reconnectTarget != target) break
                core.onTransportConnecting()
                _cs2Connected.value = false
                transport.connect(target.first, target.second)
                if (transport.state.value is ConnectionState.Connected) break
            }
        }
    }

    private fun stopReconnect() {
        reconnectTarget = null
        connectionLossReason = null
        reconnectJob?.cancel()
        reconnectJob = null
    }

    fun connect(host: String, port: Int) {
        persistenceFailure = null
        stopReconnect()
        _protocolError.value = null
        serviceScope.launch {
            identityInitialization?.join()
            val loadError = identityLoadError
            if (loadError != null) {
                _state.value = ConnectionState.Failed(loadError)
                return@launch
            }
            core.onTransportConnecting()
            _cs2Connected.value = false
            acquireWifiLock()
            transport.connect(host, port)
        }
    }

    fun setSystemGo(go: Boolean) {
        if (synchronized(busWatch) { busWatch.streaming }) {
            pendingStopGo = go
            MessageLog.add(if (go) "GO wird nach der Datenübertragung gesendet" else "STOP wird nach der Datenübertragung gesendet")
            return
        }
        serviceScope.launch {
            identityInitialization?.join()
            if (identityLoadError != null) return@launch
            val packet = coreMutex.withLock { core.buildSystemStopGo(go) }
            try {
                transport.send(packet)
                logPacket("ui", packet)
            } catch (exception: IOException) {
                reportError(exception.message ?: "Stop/Go could not be sent.")
                return@launch
            }
            coreMutex.withLock { core.markSystemStopGoSent(go) }
            _systemStopped.value = core.systemStopped
        }
    }

    fun switchAccessory(kbIndex: Int, column: Int, green: Boolean) {
        serviceScope.launch {
            identityInitialization?.join()
            if (identityLoadError != null) return@launch
            if (blockedByStream()) return@launch
            val packet = coreMutex.withLock {
                core.buildKeyboardSwitch(kbIndex, column, green)
            } ?: return@launch
            try {
                transport.send(packet)
                logPacket("ui", packet)
            } catch (exception: IOException) {
                reportError(exception.message ?: "Accessory command could not be sent.")
                return@launch
            }
            var autoPlays = emptyList<MemoryRoutePlay>()
            coreMutex.withLock {
                core.markKeyboardSwitchSent(kbIndex, column, green)
                memory.systemStopped = core.systemStopped
                memory.noteSwitch(MemoryCommand(core.keyboardAddress(kbIndex, column), green))
                autoPlays = memory.takeAutoPlays()
                saveMemoryState()
                if (memory.tapKeyboardCommand(
                        MemoryCommand(core.keyboardAddress(kbIndex, column), green),
                    )
                ) {
                    saveMemory()
                }
                publishCoreState()
            }
            launchAutoPlays(autoPlays)
        }
    }

    // Stellpult (concept 5.4): switch an accessory by its Loc-ID, independent of the mbc89 Keyboards.
    fun switchAccessoryAddress(locId: Int, green: Boolean) {
        serviceScope.launch { switchNow(locId, green) }
    }

    private suspend fun switchNow(locId: Int, green: Boolean): Boolean {
        run {
            identityInitialization?.join()
            if (identityLoadError != null) return false
            if (blockedByStream()) return false
            val packet = coreMutex.withLock { core.buildAccessorySwitch(locId, green) } ?: return false
            try {
                transport.send(packet)
                logPacket("ui", packet)
            } catch (exception: IOException) {
                reportError(exception.message ?: "Accessory command could not be sent.")
                return false
            }
            var autoPlays = emptyList<MemoryRoutePlay>()
            coreMutex.withLock {
                core.markAccessorySent(locId, green)
                accessories.markSent(locId, green)
                memory.systemStopped = core.systemStopped
                memory.noteSwitch(MemoryCommand(locId, green))
                autoPlays = memory.takeAutoPlays()
                saveMemoryState()
                if (memory.tapKeyboardCommand(MemoryCommand(locId, green))) saveMemory()
                publishCoreState()
            }
            launchAutoPlays(autoPlays)
        }
        return true
    }

    // Article on several addresses (three-way turnout, double slip, signals): the commands one after the other as the
    // CS3 sends them - on, after the switching time off, then the next (01.12.2026: left on, the track box ended them
    // itself after ~0.85 s and took a later command before an earlier one, S 5 ended on Sh1 instead of Hp2).
    fun switchAccessorySequence(steps: List<Pair<Int, Boolean>>) {
        serviceScope.launch {
            for ((locId, green) in steps) {
                if (!switchNow(locId, green)) return@launch
                delay(SEQUENCE_ON_MS)
                sendTaster(locId, green, false)
                delay(SEQUENCE_GAP_MS)
            }
        }
    }

    // Uncoupler taster (G0.13): output on again every ~150 ms while pressed, off on release; no position. A single
    // "on" is ended by the bus after ~0.9 s; the CS3 repeats it every ~150 ms while its key is held (CAN log
    // 18.11.2026 10:36).
    fun pulseAccessory(locId: Int, green: Boolean, on: Boolean) {
        val previous = tasterJobs.remove(locId)
        previous?.cancel()
        val job = serviceScope.launch {
            previous?.join()
            identityInitialization?.join()
            if (identityLoadError != null) return@launch
            if (!on) {
                sendTaster(locId, green, false)
                return@launch
            }
            while (isActive) {
                if (!sendTaster(locId, green, true)) return@launch
                delay(TASTER_REPEAT_MS)
            }
        }
        if (on) tasterJobs[locId] = job
    }

    private suspend fun sendTaster(locId: Int, green: Boolean, on: Boolean): Boolean {
        if (blockedByStream()) return false
        val packet = coreMutex.withLock { core.buildAccessorySwitch(locId, green, power = on) } ?: return false
        return try {
            transport.send(packet)
            logPacket("ui", packet)
            true
        } catch (exception: IOException) {
            reportError(exception.message ?: "Accessory command could not be sent.")
            false
        }
    }

    fun sendLocomotiveCommand(command: LocomotiveCommand) {
        serviceScope.launch {
            identityInitialization?.join()
            if (identityLoadError != null) return@launch
            if (blockedByStream()) return@launch
            val packet = coreMutex.withLock { core.buildLocomotiveCommand(command) } ?: return@launch
            try {
                transport.send(packet)
                logPacket("ui", packet)
            } catch (exception: IOException) {
                reportError(exception.message ?: "Locomotive command could not be sent.")
                return@launch
            }
            coreMutex.withLock {
                core.markLocomotiveCommandSent(command)
                publishCoreState()
            }
        }
    }

    // Locos without a Connect6021 slot (concept 4.0): command with the real Loc-ID (DirectLocos).
    fun sendDirectCommand(command: LocomotiveCommand) {
        serviceScope.launch {
            identityInitialization?.join()
            if (identityLoadError != null) return@launch
            if (blockedByStream()) return@launch
            val packet = coreMutex.withLock { if (core.systemStopped) null else directLocos.buildCommand(command) } ?: return@launch
            try {
                transport.send(packet)
                logPacket("ui", packet)
            } catch (exception: IOException) {
                reportError(exception.message ?: "Locomotive command could not be sent.")
                return@launch
            }
            coreMutex.withLock {
                directLocos.markCommandSent(command)
                publishCoreState()
            }
        }
    }

    fun takeOverLocomotive(address: Int) {
        serviceScope.launch {
            identityInitialization?.join()
            if (identityLoadError != null) return@launch
            if (blockedByStream()) return@launch
            val packets = coreMutex.withLock { core.buildLocomotiveSync(address) }
            for (packet in packets) {
                try {
                    transport.send(packet)
                    logPacket("ui", packet)
                } catch (exception: IOException) {
                    reportError(exception.message ?: "Locomotive state could not be sent.")
                    return@launch
                }
            }
        }
    }

    fun setKeyboardCount(count: Int) {
        serviceScope.launch {
            identityInitialization?.join()
            if (identityLoadError != null) return@launch
            try {
                identityStore.saveKeyboardCount(count)
            } catch (exception: IOException) {
                reportError(exception.message ?: "Keyboard count could not be saved.")
                return@launch
            }
            configuredKeyboardCount = count
            coreMutex.withLock {
                core.keyboardCount = count
                publishCoreState()
            }
        }
    }

    fun setControl80fCount(count: Int) {
        serviceScope.launch {
            identityInitialization?.join()
            if (identityLoadError != null) return@launch
            try {
                identityStore.saveControl80fCount(count)
            } catch (exception: IOException) {
                reportError(exception.message ?: "Control 80f count could not be saved.")
                return@launch
            }
            _control80fCount.value = count
        }
    }

    // Wi-Fi power save delays frames by up to ~50 ms, which stretches every CS3 configuration read.
    // Low latency only works with the screen on; with the screen off the high performance lock keeps
    // Wi-Fi awake and the partial wake lock keeps the CPU reading. A client that stops reading fills
    // the mbc80 send buffer and blocked its loop until the watchdog restarted it.
    @Suppress("DEPRECATION")
    @SuppressLint("WakelockTimeout")
    private fun acquireWifiLock() {
        if (wifiLock?.isHeld != true) {
            val wifiManager = applicationContext.getSystemService(WifiManager::class.java)
            if (wifiManager != null) {
                if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.Q) {
                    lowLatencyLock = wifiManager.createWifiLock(
                        WifiManager.WIFI_MODE_FULL_LOW_LATENCY,
                        "mbcneo:can-tcp-low-latency",
                    ).apply {
                        setReferenceCounted(false)
                        acquire()
                    }
                }
                wifiLock = wifiManager.createWifiLock(
                    WifiManager.WIFI_MODE_FULL_HIGH_PERF,
                    "mbcneo:can-tcp",
                ).apply {
                    setReferenceCounted(false)
                    acquire()
                }
            }
        }
        if (wakeLock?.isHeld != true) {
            val powerManager = applicationContext.getSystemService(PowerManager::class.java) ?: return
            wakeLock = powerManager.newWakeLock(PowerManager.PARTIAL_WAKE_LOCK, "mbcneo:can-tcp").apply {
                setReferenceCounted(false)
                acquire()
            }
        }
    }

    @SuppressLint("HardwareIds")
    private fun androidId(): String? =
        Settings.Secure.getString(contentResolver, Settings.Secure.ANDROID_ID)

    private fun releaseWifiLock() {
        wifiLock?.takeIf { it.isHeld }?.release()
        wifiLock = null
        lowLatencyLock?.takeIf { it.isHeld }?.release()
        lowLatencyLock = null
        wakeLock?.takeIf { it.isHeld }?.release()
        wakeLock = null
    }

    fun disconnect() {
        persistenceFailure = null
        stopReconnect()
        serviceScope.launch {
            transport.disconnect()
            releaseWifiLock()
            withContext(Dispatchers.Main) {
                stopForeground(STOP_FOREGROUND_REMOVE)
                stopSelf()
            }
        }
    }

    // App swiped away from the recent apps: close the bridge connection and end the service.
    override fun onTaskRemoved(rootIntent: Intent?) {
        disconnect()
        super.onTaskRemoved(rootIntent)
    }

    override fun onDestroy() {
        isRunning = false
        unregisterReceiver(batteryReceiver)
        packetCollector?.cancel()
        transportStateCollector?.cancel()
        busWatchTicker?.cancel()
        serviceScope.cancel()
        transport.dispose()
        releaseWifiLock()
        super.onDestroy()
    }

    private fun createNotificationChannel() {
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.O) {
            val channel = NotificationChannel(
                CHANNEL_ID,
                "mbcNEO CAN-Verbindung",
                NotificationManager.IMPORTANCE_LOW,
            )
            getSystemService(NotificationManager::class.java).createNotificationChannel(channel)
        }
    }

    private fun buildNotification(): Notification {
        val activityIntent = PendingIntent.getActivity(
            this,
            0,
            Intent(this, MainActivity::class.java),
            PendingIntent.FLAG_UPDATE_CURRENT or PendingIntent.FLAG_IMMUTABLE,
        )
        return Notification.Builder(this, CHANNEL_ID)
            .setSmallIcon(android.R.drawable.stat_notify_sync)
            .setContentTitle("mbcNEO CAN-TCP")
            .setContentText("CAN-Verbindungsdienst aktiv")
            .setContentIntent(activityIntent)
            .setOngoing(true)
            .build()
    }

    companion object {
        const val LOCO_LIST_FILE = "loks.cs2"
        const val LOCO_LIST_MS2_FILE = "loks_ms2.cs2"
        const val ACCESSORY_LIST_FILE = "mags.cs2"
        private const val MS2_LOCO_LIST = "lokliste"
        private const val MS2_LOCO_INFO = "lokinfo"
        @Volatile
        var isRunning: Boolean = false
            private set

        private const val CHANNEL_ID = "mbcneo_can_connection"
        private const val LOG_TAG = "mbcneocan"
        private const val SEQUENCE_ON_MS = 250L
        private const val SEQUENCE_GAP_MS = 50L
        private const val BUS_WATCH_TICK_MS = 500L
        private const val CONFIG_ATTEMPTS = 3
        private const val CONFIG_GAP_MS = 1_000L
        private const val BROADCAST_HEADER_DLC = 7
        private const val TASTER_REPEAT_MS = 150L
        private const val CONFIG_POLL_MS = 100L
        private const val CONFIG_TIMEOUT_MS = 30_000L
        private const val NOTIFICATION_ID = 15731
        private const val CONFIG_RESPONSE_DELAY_MS = 0L
        private const val MEMORY_COMMAND_GAP_MS = 300L
        private const val MEMORY_WARNING_MS = 5_000L
        private const val RECONNECT_DELAY_MS = 5_000L
        private const val MEMORY_DELETE_DISPLAY_MS = 1_000L
    }
}

// State of "Daten neu laden" for the settings dialog: progress while running, then summary and failures.
data class ConfigLine(val text: String, val error: Boolean, val success: Boolean = false)

data class ConfigStatus(val running: Boolean = false, val progress: String = "", val lines: List<ConfigLine> = emptyList())
