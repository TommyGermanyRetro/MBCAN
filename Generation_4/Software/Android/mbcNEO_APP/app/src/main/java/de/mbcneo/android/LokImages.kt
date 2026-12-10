package de.mbcneo.android

import android.content.Context
import android.graphics.BitmapFactory
import androidx.compose.runtime.staticCompositionLocalOf
import androidx.compose.ui.graphics.ImageBitmap
import androidx.compose.ui.graphics.asImageBitmap
import java.io.File
import java.io.IOException
import java.net.HttpURLConnection
import java.net.URL
import java.net.URLEncoder
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.withContext

// Address of the CS web server for loco pictures (concept 9.9); empty = no pictures.
val LocalCsHost = staticCompositionLocalOf { "" }

// Folder on the device with the user's own loco pictures (SAF tree URI); empty = none.
val LocalLokTree = staticCompositionLocalOf { "" }

const val PREFS = "mbcneo"
const val PREF_CS_HOST = "csHost"
const val PREF_CS_HTTPS = "csHttps"
const val PREF_CS_PORT = "csPort"

// Web address from the settings fields (user 18.11.2026: http/https, IP, sub folder where it makes sense, port):
// "https://192.168.1.10:8443/ordner" without a trailing slash; empty without IP.
fun webBase(https: Boolean, host: String, port: String, folder: String = ""): String {
    if (host.isBlank()) return ""
    val p = port.trim().takeIf { it.isNotEmpty() }?.let { ":$it" } ?: ""
    val f = folder.trim().trim('/').takeIf { it.isNotEmpty() }?.let { "/$it" } ?: ""
    return "${if (https) "https" else "http"}://${host.trim()}$p$f"
}
// file choice per source "SOURCE=name" per line (DemoModel.layoutChoices)
const val PREF_LAYOUT_CHOICES = "layoutChoices"
const val PREF_LAYOUT_SHOWN = "layoutShown"
const val PREF_LAYOUT_TREE = "layoutTree"
const val PREF_LOK_TREE = "lokTree"
const val PREF_RASTER_VIEW = "rasterView"
const val PREF_THEME = "theme"
const val PREF_VIBRATION = "vibration"
const val THEME_SYSTEM = "system"
const val THEME_LIGHT = "light"
const val THEME_DARK = "dark"
const val PREF_MS2_DCC = "ms2AccessoryDcc"
const val PREF_ROUTE_NAMES = "routeNames"

// Local names of the Memory routes: one "group:route=name" per line.
fun encodeRouteNames(names: Map<String, String>): String = names.entries.joinToString("\n") { "${it.key}=${it.value}" }

fun decodeRouteNames(text: String): Map<String, String> =
    text.lineSequence().mapNotNull { line ->
        val i = line.indexOf('=')
        if (i <= 0) null else line.substring(0, i) to line.substring(i + 1)
    }.toMap()

// Loco pictures of the CS (concept 9.9, G0.6): http://<CS>/app/assets/lok/<.icon>.png, name URL-encoded,
// unknown = 404. Kept under files/lokbilder and shown from there at once, also without a connection.
// The CS is asked once per app start with If-Modified-Since; an unreachable CS is asked again later.
object LokImages {
    private val memory = HashMap<String, ImageBitmap?>()
    private val checked = HashSet<String>()

    private fun name(icon: String) = URLEncoder.encode(icon, "UTF-8").replace("+", "%20")

    private fun file(context: Context, icon: String) =
        File(File(context.filesDir, "lokbilder").apply { mkdirs() }, "${name(icon)}.png")

    fun cached(host: String, icon: String): ImageBitmap? = synchronized(memory) { memory["$host/$icon"] }

    suspend fun stored(context: Context, host: String, icon: String): ImageBitmap? = withContext(Dispatchers.IO) {
        val key = "$host/$icon"
        synchronized(memory) { if (key in memory) return@withContext memory[key] }
        val f = file(context, icon)
        val image = if (f.exists()) BitmapFactory.decodeFile(f.path)?.asImageBitmap() else null
        synchronized(memory) { memory[key] = image }
        image
    }

    // Returns true when the stored picture was replaced or removed.
    suspend fun refresh(context: Context, host: String, icon: String): Boolean = withContext(Dispatchers.IO) {
        val key = "$host/$icon"
        synchronized(memory) { if (key in checked) return@withContext false }
        val f = file(context, icon)
        var changed = false
        try {
            val connection = URL("$host/app/assets/lok/${name(icon)}.png").openConnection() as HttpURLConnection
            connection.connectTimeout = TIMEOUT_MS
            connection.readTimeout = TIMEOUT_MS
            if (f.exists()) connection.ifModifiedSince = f.lastModified()
            when (connection.responseCode) {
                HttpURLConnection.HTTP_OK -> {
                    f.writeBytes(connection.inputStream.use { it.readBytes() })
                    if (connection.lastModified > 0) f.setLastModified(connection.lastModified)
                    changed = true
                }
                HttpURLConnection.HTTP_NOT_FOUND -> changed = f.delete()
            }
            connection.disconnect()
        } catch (exception: IOException) {
            return@withContext false
        }
        synchronized(memory) {
            checked += key
            if (changed) memory.remove(key)
        }
        changed
    }

    // ---- loco picture folder of the user (22.11.2026): "<.icon>.png", else "<loco name>.png" ----
    // Names compared without case, "/" as "-" (file names cannot hold "/", e.g. "Re 4/4" -> "Re 4-4.png").
    // The folder is listed once; choosing the folder again reads it anew.

    private var folderTree = ""
    private var folderIndex: Map<String, android.net.Uri> = emptyMap()

    fun key(name: String) = name.trim().replace('/', '-').lowercase()

    fun resetFolder() = synchronized(memory) {
        folderTree = ""
        folderDisplayTree = ""
        folderIndex = emptyMap()
        memory.keys.removeAll { it.startsWith("folder:") }
    }

    private fun index(context: Context, tree: String): Map<String, android.net.Uri> = synchronized(memory) {
        if (tree == folderTree) return folderIndex
        val treeUri = android.net.Uri.parse(tree)
        val result = HashMap<String, android.net.Uri>()
        try {
            val children = android.provider.DocumentsContract.buildChildDocumentsUriUsingTree(
                treeUri, android.provider.DocumentsContract.getTreeDocumentId(treeUri),
            )
            context.contentResolver.query(
                children,
                arrayOf(
                    android.provider.DocumentsContract.Document.COLUMN_DOCUMENT_ID,
                    android.provider.DocumentsContract.Document.COLUMN_DISPLAY_NAME,
                ),
                null, null, null,
            )?.use { c ->
                while (c.moveToNext()) {
                    val name = c.getString(1) ?: continue
                    if (name.endsWith(".png", ignoreCase = true)) {
                        result[key(name.dropLast(4))] =
                            android.provider.DocumentsContract.buildDocumentUriUsingTree(treeUri, c.getString(0))
                    }
                }
            }
        } catch (exception: RuntimeException) {
            MessageLog.add("Lokbilder-Ordner nicht lesbar: ${exception.message}")
        }
        folderTree = tree
        folderIndex = result
        result
    }

    fun folderCount(context: Context, tree: String): Int = index(context, tree).size

    private var folderDisplay: List<String> = emptyList()
    private var folderDisplayTree = ""

    // File names (without .png) in the folder, sorted; for the picture choice.
    fun folderNames(context: Context, tree: String): List<String> = synchronized(memory) {
        if (tree == folderDisplayTree) return folderDisplay
        val treeUri = android.net.Uri.parse(tree)
        val result = ArrayList<String>()
        try {
            val children = android.provider.DocumentsContract.buildChildDocumentsUriUsingTree(
                treeUri, android.provider.DocumentsContract.getTreeDocumentId(treeUri),
            )
            context.contentResolver.query(
                children, arrayOf(android.provider.DocumentsContract.Document.COLUMN_DISPLAY_NAME), null, null, null,
            )?.use { c ->
                while (c.moveToNext()) {
                    val name = c.getString(0) ?: continue
                    if (name.endsWith(".png", ignoreCase = true)) result += name.dropLast(4)
                }
            }
        } catch (exception: RuntimeException) {
            MessageLog.add("Lokbilder-Ordner nicht lesbar: ${exception.message}")
        }
        result.sortWith(String.CASE_INSENSITIVE_ORDER)
        folderDisplayTree = tree
        folderDisplay = result
        result
    }

    // ".icon" names of the pictures a CS delivered (files/lokbilder).
    fun csNames(context: Context): List<String> =
        File(context.filesDir, "lokbilder").listFiles().orEmpty().filter { it.name.endsWith(".png") }
            .map { java.net.URLDecoder.decode(it.name.dropLast(4), "UTF-8") }.sortedWith(String.CASE_INSENSITIVE_ORDER)

    suspend fun fromFolder(context: Context, tree: String, names: List<String>): ImageBitmap? = withContext(Dispatchers.IO) {
        val index = index(context, tree)
        for (name in names) {
            val k = key(name)
            if (k.isEmpty()) continue
            synchronized(memory) { memory["folder:$k"]?.let { return@withContext it } }
            val uri = index[k] ?: continue
            val image = try {
                context.contentResolver.openInputStream(uri)?.use { BitmapFactory.decodeStream(it) }?.asImageBitmap()
            } catch (exception: IOException) {
                null
            }
            synchronized(memory) { memory["folder:$k"] = image }
            if (image != null) return@withContext image
        }
        null
    }

    private const val TIMEOUT_MS = 4_000
}
