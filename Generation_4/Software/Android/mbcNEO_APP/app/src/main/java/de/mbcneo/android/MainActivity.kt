package de.mbcneo.android

import android.os.Bundle
import android.widget.Toast
import androidx.activity.ComponentActivity
import androidx.activity.compose.setContent
import androidx.activity.enableEdgeToEdge
import androidx.activity.viewModels
import androidx.compose.foundation.Image
import androidx.compose.foundation.background
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.width
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.CompositionLocalProvider
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableIntStateOf
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.saveable.rememberSaveable
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.res.painterResource
import androidx.compose.ui.text.SpanStyle
import androidx.compose.ui.text.buildAnnotatedString
import androidx.compose.ui.text.withStyle
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import kotlinx.coroutines.delay

class MainActivity : ComponentActivity() {
    private val model = DemoModel()
    private val connection: ConnectionViewModel by viewModels()

    // back in the foreground: read the Gleisplan-Ordner again, a file changed meanwhile is shown new (user 23.11.2026)
    override fun onResume() {
        super.onResume()
        model.layoutRefresh++
    }

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        enableEdgeToEdge()
        // symbols and track layout types: copy loaded from the user's CS3, else the own ones (7.R2/7.R3)
        Cs3WebAssets.load(this)
        model.csHost = getSharedPreferences(PREFS, MODE_PRIVATE).getString(PREF_CS_HOST, "") ?: ""
        val prefs = getSharedPreferences(PREFS, MODE_PRIVATE)
        model.csHttps = prefs.getBoolean(PREF_CS_HTTPS, false)
        model.csPort = prefs.getString(PREF_CS_PORT, "") ?: ""
        model.layoutShown = prefs.getString(PREF_LAYOUT_SHOWN, "") ?: ""
        model.layoutChoices = (prefs.getString(PREF_LAYOUT_CHOICES, "") ?: "").lineSequence().mapNotNull { line ->
            val i = line.indexOf('=')
            val source = if (i > 0) LayoutSource.entries.firstOrNull { it.name == line.substring(0, i) } else null
            source?.let { it to line.substring(i + 1) }
        }.toMap()
        model.saveLayoutChoices = { choices ->
            prefs.edit().putString(PREF_LAYOUT_CHOICES, choices.entries.joinToString("\n") { "${it.key.name}=${it.value}" }).apply()
        }
        model.layoutTree = getSharedPreferences(PREFS, MODE_PRIVATE).getString(PREF_LAYOUT_TREE, "") ?: ""
        model.lokTree = prefs.getString(PREF_LOK_TREE, "") ?: ""
        model.rasterView = prefs.getBoolean(PREF_RASTER_VIEW, false)
        model.saveRasterView = { prefs.edit().putBoolean(PREF_RASTER_VIEW, it).apply() }
        model.themeMode = prefs.getString(PREF_THEME, THEME_SYSTEM) ?: THEME_SYSTEM
        model.saveTheme = { prefs.edit().putString(PREF_THEME, it).apply() }
        model.lokPictures = decodeLokPictures(prefs.getString(PREF_LOK_PICTURES, "") ?: "")
        model.saveLokPictures = { prefs.edit().putString(PREF_LOK_PICTURES, encodeLokPictures(it)).apply() }
        model.deskLoks = (prefs.getString(PREF_DESK_LOKS, "") ?: "").lineSequence().mapNotNull { line ->
            val parts = line.split('\t', limit = 3)
            val slot = parts.getOrNull(1)?.toIntOrNull()
            if (parts.size == 3 && slot != null) Triple(parts[0], slot, parts[2]) else null
        }.groupBy({ it.first }, { it.second to it.third }).mapValues { it.value.toMap() }
        model.saveDeskLoks = { desks ->
            prefs.edit().putString(
                PREF_DESK_LOKS,
                desks.flatMap { (kind, map) -> map.map { (slot, name) -> "$kind\t$slot\t$name" } }.joinToString("\n"),
            ).apply()
        }
        model.ms2Dcc = getSharedPreferences(PREFS, MODE_PRIVATE).getBoolean(PREF_MS2_DCC, false)
        model.ownArticles = decodeOwnArticles(prefs.getString(PREF_OWN_ARTICLES, "") ?: "")
        model.saveOwnArticles = { prefs.edit().putString(PREF_OWN_ARTICLES, encodeOwnArticles(it)).apply() }
        model.toast = { Toast.makeText(this, it, Toast.LENGTH_SHORT).show() }
        model.sendStopGo = connection::setSystemGo
        // at a CS2 nothing is operated, only the hint (user 23.11.2026); STOP/GO stays for safety
        fun cs2(): Boolean = model.cs2Unsupported.also { if (it) model.toast(CS2_HINT) }
        model.sendLoco = { if (!cs2()) connection.sendLocomotive(it) }
        model.sendDirect = { if (!cs2()) connection.sendDirect(it) }
        // every switching command vibrates (6.4); a taster only when pressed
        model.sendAccessory = sendAccessory@{ id, green ->
            if (cs2()) return@sendAccessory
            model.buzz()
            model.markPending(id)
            connection.switchAccessoryAddress(id, green)
        }
        model.sendAccessorySequence = sendAccessorySequence@{ steps ->
            if (steps.isEmpty() || cs2()) return@sendAccessorySequence
            model.buzz()
            steps.forEach { model.markPending(it.first) }
            connection.switchAccessorySequence(steps)
        }
        model.pulseAccessory = pulseAccessory@{ id, green, on ->
            if (on && cs2()) return@pulseAccessory
            if (on) {
                model.buzz()
                model.markPending(id)
            }
            connection.pulseAccessory(id, green, on)
        }
        model.pressMemory = { group, keys -> if (!cs2()) { model.buzz(); connection.pressMemoryKeys(group, keys) } }
        model.vibration = prefs.getBoolean(PREF_VIBRATION, true)
        model.saveVibration = { prefs.edit().putBoolean(PREF_VIBRATION, it).apply() }
        model.vibrate = { long -> vibrate(if (long) VIBRATE_LONG_MS else VIBRATE_SHORT_MS) }
        model.clearMemory = connection::clearMemory
        model.setMemoryInterlock = connection::setMemoryInterlock
        model.setMemoryS88 = connection::setMemoryS88
        model.routeNames = decodeRouteNames(getSharedPreferences(PREFS, MODE_PRIVATE).getString(PREF_ROUTE_NAMES, "") ?: "")
        model.saveRouteNames = { names ->
            getSharedPreferences(PREFS, MODE_PRIVATE).edit().putString(PREF_ROUTE_NAMES, encodeRouteNames(names)).apply()
        }
        model.toggleConnection = { model.dialog = Dlg.Settings }
        setContent {
            var splashDone by rememberSaveable { mutableStateOf(false) }
            if (!splashDone) {
                SplashScreen { splashDone = true }
            } else {
                val systemDark = androidx.compose.foundation.isSystemInDarkTheme()
                val dark = when (model.themeMode) {
                    THEME_LIGHT -> false
                    THEME_DARK -> true
                    else -> systemDark
                }
                LaunchedEffect(dark) { model.dark = dark }
                CompositionLocalProvider(
                    LocalPal provides if (dark) DarkPal else LightPal,
                    LocalVm provides connection,
                    LocalCsHost provides model.csBase,
                    LocalLokTree provides model.lokTree,
                    LocalLokChoice provides { l: Lok -> model.lokPictures[model.lokPictureKey(l)] },
                ) {
                    LiveSync(model, connection)
                    App(model)
                }
            }
        }
    }
}

private const val VIBRATE_SHORT_MS = 25L
private const val VIBRATE_LONG_MS = 250L

private fun android.content.Context.vibrate(ms: Long) {
    val vibrator = if (android.os.Build.VERSION.SDK_INT >= 31) {
        (getSystemService(android.os.VibratorManager::class.java))?.defaultVibrator
    } else {
        @Suppress("DEPRECATION")
        getSystemService(android.os.Vibrator::class.java)
    } ?: return
    if (!vibrator.hasVibrator()) return
    vibrator.vibrate(android.os.VibrationEffect.createOneShot(ms, android.os.VibrationEffect.DEFAULT_AMPLITUDE))
}

// Start screen as in the mbc89 app: MBCAN picture and "Loading" with one dot per second for 5 s.
@Composable
private fun SplashScreen(onFinished: () -> Unit) {
    var seconds by remember { mutableIntStateOf(0) }
    LaunchedEffect(Unit) {
        while (seconds < SPLASH_SECONDS) {
            delay(1_000)
            seconds += 1
        }
        onFinished()
    }
    Column(
        modifier = Modifier.fillMaxSize().background(Color.White),
        horizontalAlignment = Alignment.CenterHorizontally,
        verticalArrangement = Arrangement.Center,
    ) {
        Image(
            painter = painterResource(R.drawable.mbc_start),
            contentDescription = "MBCAN - Fernsteuerung einer Märklin-Modelleisenbahn",
            modifier = Modifier.width(690.dp),
        )
        Spacer(modifier = Modifier.height(32.dp))
        Text(
            buildAnnotatedString {
                append("Loading")
                append(".".repeat(seconds))
                withStyle(SpanStyle(color = Color.Transparent)) {
                    append(".".repeat(SPLASH_SECONDS - seconds))
                }
            },
            color = Color.Black,
            fontSize = 24.sp,
        )
    }
}

private const val SPLASH_SECONDS = 5
