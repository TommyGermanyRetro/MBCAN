package de.mbcneo.android

import android.content.Context
import android.net.Uri
import android.provider.DocumentsContract
import de.mbcneo.android.core.MiniJson
import java.io.File
import java.io.IOException
import java.text.SimpleDateFormat
import java.util.Date
import java.util.Locale
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.withContext

// Track layouts for operation without CS (G3, user 18.11.2026). One file format "<first plan> <date time>.gbs":
//   CS3: {"mbcneo":1,"gbs":<CS3 /app/api/gbs>,"mags":<CS3 /app/api/mags>}
// Stored in one folder on the device (user 18.11.2026: no web server, it must work without PC or NAS; other versions
// the user copies into this folder himself). With a CS the app stores every changed layout there by itself as a new
// file (never overwritten); without CS the newest file is shown unless an older one was chosen. The shown file is kept
// as a copy in CACHE_FILE.
object WebLayout {
    const val EXT = ".gbs"
    const val ROCRAIL_EXT = ".xml"
    private const val CACHE_FILE = "layout_active.gbs"

    class Entry(val name: String, val modified: Long)

    // Date and time from the file name "<plan> yyyy-MM-dd HH-mm[-ss].gbs" (autoSave), null without one.
    fun stamp(name: String): Long? {
        val m = Regex("""(\d{4}-\d{2}-\d{2} \d{2}-\d{2}(-\d{2})?)\.gbs$""").find(name) ?: return null
        val pattern = if (m.groupValues[2].isEmpty()) "yyyy-MM-dd HH-mm" else "yyyy-MM-dd HH-mm-ss"
        return try {
            SimpleDateFormat(pattern, Locale.GERMANY).apply { isLenient = false }.parse(m.groupValues[1])?.time
        } catch (exception: java.text.ParseException) {
            null
        }
    }

    // Newest first by the date in the name; copying sets all file times alike (S23 22.11.2026), so the file time
    // counts only for names without a date.
    fun newestFirst(entries: List<Entry>): List<Entry> = entries.sortedByDescending { stamp(it.name) ?: it.modified }

    interface Location {
        suspend fun list(): List<Entry>
        suspend fun read(name: String): String
        suspend fun write(name: String, text: String)
        suspend fun delete(name: String)
    }

    // ---- file contents ----



    // First plan name and file contents of the stored CS3 layout; null without one.
    fun currentCs3(context: Context): Pair<String, String>? {
        val (gbs, mags) = CsLayout.stored(context) ?: return null
        val first = try {
            CsLayout.parse(gbs, mags).firstOrNull()?.name
        } catch (exception: RuntimeException) {
            null
        } ?: return null
        return first to "{\"mbcneo\":1,\"gbs\":$gbs,\"mags\":$mags}"
    }

    private fun quote(text: String): String {
        val b = StringBuilder("\"")
        for (ch in text) {
            when {
                ch == '"' -> b.append("\\\"")
                ch == '\\' -> b.append("\\\\")
                ch == '\n' -> b.append("\\n")
                ch == '\r' -> b.append("\\r")
                ch == '\t' -> b.append("\\t")
                ch < ' ' -> b.append(String.format(Locale.ROOT, "\\u%04x", ch.code))
                else -> b.append(ch)
            }
        }
        return b.append('"').toString()
    }

    // Stores a layout when it differs from the newest file at this location (not from a copy in the app: after a
    // change of location or with a second device the newest file there counts): a new file "<first> <date time>.gbs",
    // never overwriting (user 18.11.2026); seconds added if that name exists. Returns the file name, null if unchanged.
    suspend fun autoSave(location: Location, first: String, text: String): String? {
        val files = location.list()
        val newest = files.firstOrNull()
        if (newest != null && location.read(newest.name) == text) return null
        val clean = first.replace(Regex("""[\\/:*?"<>|]"""), "_")
        val existing = files.map { it.name }.toSet()
        var name = "$clean ${SimpleDateFormat("yyyy-MM-dd HH-mm", Locale.GERMANY).format(Date())}$EXT"
        if (name in existing) name = "$clean ${SimpleDateFormat("yyyy-MM-dd HH-mm-ss", Locale.GERMANY).format(Date())}$EXT"
        location.write(name, text)
        return name
    }

    // Kind of a file of the Gleisplan-Ordner: Rocrail plan (.xml) or CS3 state (.gbs).
    fun kind(name: String): String =
        if (name.endsWith(ROCRAIL_EXT, ignoreCase = true)) FILE_ROCRAIL else FILE_CS3

    // Plans of a file and its article list: that of the CS3, or the elements of the Rocrail plan.
    class Content(val plans: List<LayoutPlan>, val articles: Map<Int, CsArticle>)

    fun content(text: String): Content = if (RocrailPlan.isRocrail(text)) {
        val plans = RocrailPlan.parse(text)
        Content(plans, RocrailPlan.articles(plans))
    } else try {
        val all = MiniJson.parse(text) as? Map<*, *> ?: throw IOException("kein JSON-Objekt")
        Content(CsLayout.parse(all["gbs"], all["mags"]), AccessoryList.fromWeb(all["mags"]))
    } catch (exception: RuntimeException) {
        throw IOException("Datei nicht lesbar: ${exception.message}")
    }

    fun cached(context: Context): Content? = try {
        File(context.filesDir, CACHE_FILE).takeIf { it.exists() }?.let { content(it.readText()) }
    } catch (exception: IOException) {
        null
    }

    fun cache(context: Context, text: String?) {
        val file = File(context.filesDir, CACHE_FILE)
        if (text == null) file.delete() else file.writeText(text)
    }

    // ---- folder on the tablet (Android file picker, persisted folder permission) ----

    class TabletFolder(private val context: Context, private val tree: Uri) : Location {
        private val resolver get() = context.contentResolver
        private val root: Uri get() = DocumentsContract.buildDocumentUriUsingTree(tree, DocumentsContract.getTreeDocumentId(tree))

        // errors of the Android file service (folder gone, permission withdrawn) are no IOException
        private inline fun <T> io(block: () -> T): T = try {
            block()
        } catch (exception: RuntimeException) {
            throw IOException(exception.message ?: exception.javaClass.simpleName)
        }

        private fun documents(): Map<String, Pair<Uri, Long>> = io {
            val children = DocumentsContract.buildChildDocumentsUriUsingTree(tree, DocumentsContract.getTreeDocumentId(tree))
            val result = HashMap<String, Pair<Uri, Long>>()
            resolver.query(
                children,
                arrayOf(
                    DocumentsContract.Document.COLUMN_DOCUMENT_ID,
                    DocumentsContract.Document.COLUMN_DISPLAY_NAME,
                    DocumentsContract.Document.COLUMN_LAST_MODIFIED,
                ),
                null, null, null,
            )?.use { c ->
                while (c.moveToNext()) {
                    val name = c.getString(1) ?: continue
                    // .gbs files and imported Rocrail plans (.xml, RocrailPlan)
                    if (name.endsWith(EXT) || name.endsWith(ROCRAIL_EXT, ignoreCase = true)) result[name] = DocumentsContract.buildDocumentUriUsingTree(tree, c.getString(0)) to c.getLong(2)
                }
            } ?: throw IOException("Ordner nicht lesbar")
            result
        }

        override suspend fun list(): List<Entry> = withContext(Dispatchers.IO) {
            newestFirst(documents().map { (name, doc) -> Entry(name, doc.second) })
        }

        override suspend fun read(name: String): String = withContext(Dispatchers.IO) {
            val uri = documents()[name]?.first ?: throw IOException("$name nicht gefunden")
            io { resolver.openInputStream(uri)?.use { String(it.readBytes(), Charsets.UTF_8) } } ?: throw IOException("$name nicht lesbar")
        }

        override suspend fun write(name: String, text: String) = withContext(Dispatchers.IO) {
            val uri = documents()[name]?.first
                ?: io { DocumentsContract.createDocument(resolver, root, "application/octet-stream", name) }
                ?: throw IOException("$name nicht angelegt")
            io { resolver.openOutputStream(uri, "wt")?.use { it.write(text.toByteArray(Charsets.UTF_8)) } } ?: throw IOException("$name nicht geschrieben")
            Unit
        }

        override suspend fun delete(name: String) = withContext(Dispatchers.IO) {
            val uri = documents()[name]?.first ?: return@withContext
            if (!io { DocumentsContract.deleteDocument(resolver, uri) }) throw IOException("$name nicht gelöscht")
        }
    }
}
