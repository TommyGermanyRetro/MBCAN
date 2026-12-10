package de.mbcneo.android

import android.content.Context
import de.mbcneo.android.core.MiniJson
import java.io.File
import java.io.IOException
import java.net.HttpURLConnection
import java.net.URL
import kotlin.math.PI
import kotlin.math.abs
import kotlin.math.atan2
import kotlin.math.cos
import kotlin.math.hypot
import kotlin.math.roundToInt
import kotlin.math.sin
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.withContext

// Track layout of the CS3 (concept 5.5, user 17.11.2026): read from the CS3 web interface /app/api/gbs (plans with
// articles at x, y, rotation and routes between connection points) and /app/api/mags (type, symbol, address,
// protocol, s88 contact). Drawn as the CS WebApp does (GleisbildRoute.jsx, useGetGbsData.js): a route is a cubic
// Bezier curve between the connection points of two articles, its control points lie in the direction of the
// connection at 0.6 x the distance; articles are their magicon in a 70 x 70 box around x, y, rotated.

// Gleisraster of the CS3 (its plan type "stellpult", 22.11.2026): own connection points at the 70 px cell edges
// (anPunkteStellpult), rotation offset (stellpultRotationOffset) and size (stellpultSize, e.g. DKW 140 x 70).
class LayoutType(
    val icon: String,
    val states: Int,
    val anchors: List<FloatArray>,
    val label: FloatArray?,
    val rasterAnchors: List<FloatArray> = emptyList(),
    val rasterRotation: Float = 0f,
    val rasterSize: FloatArray? = null,
)

class LayoutArticle(
    val internname: String,
    val name: String,
    val x: Float,
    val y: Float,
    val rotation: Float,
    val typ: String,
    val icon: String,
    val states: Int,
    val address: Int,
    val dcc: Boolean,
    val s88Device: Int,
    val s88Contact: Int,
    // Address x.5 in /app/api/mags: a one-output article on the green output (W 17, 18.11.2026; mags " .ungerade=1").
    val green: Boolean = false,
    // Arrow (gleisverweis, G2.2): name of the plan it leads to (gbs "trackconstructions", field gleiszusatz,
    // CS3 plus 18.11.2026: "_GX#201" -> "Thomas Welt"); null for other articles.
    val link: String? = null,
    // Gleisraster signal or element shown only by its symbol: rotation of its CS3 symbol, drawn in the cell when the CS3
    // symbols are there (user 01.12.2026, as the web app; null = no CS3 symbol for this article)
    val iconRotation: Float? = null,
    // its name then: offset x, y from the centre (web app: 270 left, 90 right, 0 above, 180 below)
    val iconLabel: FloatArray? = null,
)

class LayoutRoute(val points: FloatArray, val decoration: Int)

// raster = Gleisraster (CS3 "stellpult", CS2 grid, Rocrail); otherwise the free Gleisbild of the CS3
class LayoutPlan(
    val name: String,
    val width: Float,
    val height: Float,
    val articles: List<LayoutArticle>,
    val routes: List<LayoutRoute>,
    val raster: Boolean = false,
)

object CsLayout {
    private const val CONTROL_FACTOR = 0.6
    const val LINK_TYP = "gleisverweis"
    private const val TEXT_WIDTH = 70f
    private const val TEXT_HEIGHT = 10f
    // Text angles of symbols without opposite connection points, as on the CS3 screen (18.11.2026): contact
    // track label above; signals below and horizontal (seen: urc_lichtsignal_HP012_SH01, lichtsignal_HP01; all
    // signal types have the same label table entry, so all of them, SIGNAL_ANGLE).
    // Arrow (gleisverweis) at 90 degrees: label left beside it, turned (user 18.11.2026).
    private val LABEL_ANGLE = mapOf(
        "s88kontaktgleis" to 180f, "gleisverweis" to 0f, RocrailPlan.RIGHT to 0f, RocrailPlan.LEFT to 0f,
        RocrailPlan.DKW_RIGHT to 0f, RocrailPlan.DKW_LEFT to 0f, RocrailPlan.LEVEL_CROSSING to 0f,
        RocrailPlan.SIGNAL_2 to 0f, RocrailPlan.SIGNAL_3 to 0f, RocrailPlan.CS3_SIGNAL_2 to 0f, RocrailPlan.CS3_SIGNAL_3 to 0f,
        RocrailPlan.CS3_SIGNAL_4 to 0f, RocrailPlan.CS3_SIGNAL_4F to 0f, RocrailPlan.Y_TURNOUT to 0f, RocrailPlan.THREE_WAY to 0f, RocrailPlan.UNCOUPLER to 0f,
        RocrailPlan.SCISSORS to 0f, RocrailPlan.LINK to 0f, RocrailPlan.DKW2_RIGHT to 0f, RocrailPlan.DKW2_LEFT to 0f,
        RocrailPlan.TURNTABLE to 0f, RocrailPlan.TURNTABLE_EXIT to 0f, RocrailPlan.TEXT to 0f,
    )
    private const val SIGNAL_ANGLE = 0f
    // Label offsets differing from the table, as on the CS3 screen (18.11.2026): right turnout as far from the
    // straight track as the left turnout (text centre 13 instead of 23).
    private val LABEL_Y = mapOf("rechtsweiche" to -8f)
    private const val TIMEOUT_MS = 5_000
    const val GBS_FILE = "cs3_gbs.json"
    const val MAGS_FILE = "cs3_mags.json"

    var types: Map<String, LayoutType> = emptyMap()
        private set

    // Without a CS3 (or before its first load) the own table (TODO 7.R3).
    fun useOwnTypes() {
        types = OwnTypes.TABLE
    }

    fun loadTypes(text: String) {
        @Suppress("UNCHECKED_CAST")
        val root = MiniJson.parse(text) as Map<String, Map<String, Any?>>
        types = root.mapValues { (_, v) ->
            @Suppress("UNCHECKED_CAST")
            val an = (v["an"] as? List<List<Double>>).orEmpty().map { p -> FloatArray(3) { p[it].toFloat() } }
            @Suppress("UNCHECKED_CAST")
            val label = (v["label"] as? List<Double>)?.let { l -> FloatArray(4) { l[it].toFloat() } }
            @Suppress("UNCHECKED_CAST")
            val anS = (v["anS"] as? List<List<Double>>).orEmpty().map { p -> FloatArray(3) { p[it].toFloat() } }
            @Suppress("UNCHECKED_CAST")
            val sizeS = (v["sizeS"] as? List<Double>)?.let { s -> FloatArray(2) { s[it].toFloat() } }
            LayoutType(
                v["icon"] as? String ?: "", (v["states"] as? Double)?.toInt() ?: 0, an, label,
                anS, (v["rotS"] as? Double ?: 0.0).toFloat(), sizeS,
            )
        }
    }

    // "W#201" -> "W 1": the CS3 writes special characters as #xx (hex).
    fun decodeName(internname: String): String =
        Regex("#([0-9A-Fa-f]{2})").replace(internname) { it.groupValues[1].toInt(16).toChar().toString() }

    @Suppress("UNCHECKED_CAST")
    fun parse(gbsText: String, magsText: String): List<LayoutPlan> = parse(MiniJson.parse(gbsText), MiniJson.parse(magsText))

    // gbs and mags already read (also the parts of an exported .gbs file, WebLayout).
    @Suppress("UNCHECKED_CAST")
    fun parse(gbsJson: Any?, magsJson: Any?): List<LayoutPlan> {
        val gbs = gbsJson as Map<String, Any?>
        val mags = (magsJson as List<Map<String, Any?>>).associateBy { it["internname"] as String }
        val routes = gbs["routes"] as? List<Map<String, Any?>> ?: emptyList()
        val constructions = (gbs["trackconstructions"] as? List<Map<String, Any?>>).orEmpty()
            .associateBy { it["internname"] as? String ?: "" }
        val all = (gbs["plans"] as? List<Map<String, Any?>>).orEmpty()
        // plan of every placed element (a route of a Gleisraster may lead into another plan)
        val planOf = HashMap<String, String>()
        all.forEach { p ->
            (p["articles"] as? List<Map<String, Any?>>).orEmpty().forEach { a ->
                (a["internname"] as? String)?.let { planOf.putIfAbsent(it, p["name"] as? String ?: "") }
            }
        }
        // Gleisraster: the CS3 plan type "stellpult" (Cs3Raster)
        val rasters = all.filter { it["type"] == "stellpult" }.map { plan ->
            Cs3Raster.plan(
                plan["name"] as? String ?: "",
                (plan["articles"] as? List<Map<String, Any?>>).orEmpty(),
                { internname -> article(internname, mags) },
                { internname -> constructions[internname] },
                routes,
                { internname -> planOf[internname]?.takeIf { it != plan["name"] } },
            )
        }
        return all.filter { it["type"] == "plan" }.map { plan ->
            val min = plan["minpt"] as? Map<String, Any?>
            val max = plan["maxpt"] as? Map<String, Any?>
            val minX = (min?.get("x") as? Double ?: 0.0).toFloat()
            val minY = (min?.get("y") as? Double ?: 0.0).toFloat()
            val articles = (plan["articles"] as? List<Map<String, Any?>>).orEmpty().mapNotNull { a ->
                val internname = a["internname"] as? String ?: return@mapNotNull null
                constructions[internname]?.takeIf { it["typ"] == LINK_TYP }?.let { c ->
                    val target = c["gleiszusatz"] as? String ?: ""
                    return@mapNotNull LayoutArticle(
                        internname = internname,
                        name = target,
                        x = (a["x"] as Double).toFloat() - minX,
                        y = (a["y"] as Double).toFloat() - minY,
                        rotation = (a["rotation"] as? Double ?: 0.0).toFloat(),
                        typ = LINK_TYP,
                        icon = c["icon"] as? String ?: types[LINK_TYP]?.icon ?: "",
                        states = 0,
                        address = 0,
                        dcc = false,
                        s88Device = 0,
                        s88Contact = 0,
                        link = target,
                    )
                }
                // other track constructions (gleisende, gleisverlauf, ...): drawn and connected by their routes,
                // without name and address (user 23.11.2026: import of the CS3 Gleisbild was incomplete); a free text
                // carries its text (gleiszusatz, CS3 plus 10.12.2026)
                constructions[internname]?.let { c -> c["typ"] as? String }?.let { typ ->
                    return@mapNotNull LayoutArticle(
                        internname = internname,
                        name = if (typ == FREE_TEXT) constructions[internname]?.get("gleiszusatz") as? String ?: "" else "",
                        x = (a["x"] as Double).toFloat() - minX,
                        y = (a["y"] as Double).toFloat() - minY,
                        rotation = (a["rotation"] as? Double ?: 0.0).toFloat(),
                        typ = typ,
                        icon = types[typ]?.icon ?: "",
                        states = 0,
                        address = 0,
                        dcc = false,
                        s88Device = 0,
                        s88Contact = 0,
                    )
                }
                val mag = mags[internname] ?: return@mapNotNull null
                val typ = mag["typ"] as? String ?: return@mapNotNull null
                LayoutArticle(
                    internname = internname,
                    name = decodeName(internname),
                    x = (a["x"] as Double).toFloat() - minX,
                    y = (a["y"] as Double).toFloat() - minY,
                    rotation = (a["rotation"] as? Double ?: 0.0).toFloat(),
                    typ = typ,
                    icon = mag["icon"] as? String ?: types[typ]?.icon ?: "",
                    states = (mag["states"] as? Double)?.toInt() ?: types[typ]?.states ?: 0,
                    address = (mag["address"] as? Double ?: 0.0).toInt(),
                    dcc = mag["prot"] == "dcc",
                    s88Device = (mag["s88kennung"] as? Double ?: 0.0).toInt(),
                    s88Contact = (mag["s88kontakt"] as? Double ?: 0.0).toInt(),
                    green = (mag["address"] as? Double ?: 0.0) % 1.0 != 0.0,
                )
            }
            val byName = articles.associateBy { it.internname }
            val planRoutes = routes.mapNotNull { r ->
                val start = r["startPoint"] as? Map<String, Any?> ?: return@mapNotNull null
                val end = (r["endPoint"] ?: r["endpoint"]) as? Map<String, Any?> ?: return@mapNotNull null
                val a = byName[start["name"]] ?: return@mapNotNull null
                val b = byName[end["name"]] ?: return@mapNotNull null
                val p1 = anchor(a, (start["an"] as? Double ?: 0.0).toInt()) ?: return@mapNotNull null
                val p2 = anchor(b, (end["an"] as? Double ?: 0.0).toInt()) ?: return@mapNotNull null
                LayoutRoute(bezier(p1, p2), (r["decoration"] as? Double ?: 0.0).toInt())
            }
            val width = ((max?.get("x") as? Double ?: 0.0).toFloat() - minX)
            val height = ((max?.get("y") as? Double ?: 0.0).toFloat() - minY)
            LayoutPlan(plan["name"] as? String ?: "", width, height, articles, planRoutes)
        } + rasters
    }

    // Accessory article of /app/api/mags without position (the Gleisraster places it itself).
    private fun article(internname: String, mags: Map<String, Map<String, Any?>>): LayoutArticle? {
        val mag = mags[internname] ?: return null
        val typ = mag["typ"] as? String ?: return null
        return LayoutArticle(
            internname = internname,
            name = decodeName(internname),
            x = 0f,
            y = 0f,
            rotation = 0f,
            typ = typ,
            icon = mag["icon"] as? String ?: types[typ]?.icon ?: "",
            states = (mag["states"] as? Double)?.toInt() ?: types[typ]?.states ?: 0,
            address = (mag["address"] as? Double ?: 0.0).toInt(),
            dcc = mag["prot"] == "dcc",
            s88Device = (mag["s88kennung"] as? Double ?: 0.0).toInt(),
            s88Contact = (mag["s88kontakt"] as? Double ?: 0.0).toInt(),
            green = (mag["address"] as? Double ?: 0.0) % 1.0 != 0.0,
        )
    }

    // Label of an article as the CS3 screen shows it (observed on the CS3 plus, 18.11.2026); the CS WebApp differs.
    // The text runs along the track: the line between two opposite connection points of the symbol, without
    // them the label table angle + 90 (GleisbildArticles.js te); types seen on the CS3 have their own angle.
    // Distance and side from the label table (x, y): text box 70 x 10 with the offset x, y, turned by the angle.
    // An upside-down text is turned by 180 degrees around its own centre, it does not move.
    // Result: centre of the text relative to the article centre in plan coordinates, and the text angle.
    fun labelPlacement(typ: String, rotation: Float): FloatArray {
        RocrailPlan.labelPlacement(typ, rotation)?.let { return it }
        val type = types[typ]
        val label = type?.label ?: floatArrayOf(35f, -35f, 0f, 0f)
        val base = LABEL_ANGLE[typ] ?: (if (typ.contains("signal") && !typ.contains("signallampe")) SIGNAL_ANGLE else null)
            ?: type?.let { trackAngle(it.anchors) } ?: norm360(label[3] + 90f)
        val cx = TEXT_WIDTH / 2 - label[0]
        val cy = TEXT_HEIGHT / 2 - (LABEL_Y[typ] ?: label[1])
        val r = Math.toRadians((rotation + base).toDouble())
        val px = (cx * cos(r) - cy * sin(r)).toFloat()
        val py = (cx * sin(r) + cy * cos(r)).toFloat()
        var angle = norm360(rotation + base)
        if (angle > 90f && angle <= 270f) angle = norm360(angle + 180f)
        return floatArrayOf(px, py, angle)
    }

    private fun trackAngle(anchors: List<FloatArray>): Float? {
        val first = anchors.firstOrNull() ?: return null
        val opposite = anchors.drop(1).firstOrNull { abs(abs(it[2] - first[2]) - PI.toFloat()) < 0.01f } ?: return null
        val deg = Math.toDegrees(atan2((first[1] - opposite[1]).toDouble(), (first[0] - opposite[0]).toDouble())).toFloat()
        return ((deg % 180f) + 180f) % 180f
    }

    private fun norm360(v: Float): Float = ((v % 360f) + 360f) % 360f

    // Connection point an of an article: x, y and direction (radians) in plan coordinates (useGetGbsData: lK/jN).
    fun anchor(a: LayoutArticle, an: Int): FloatArray? {
        val p = types[a.typ]?.anchors?.getOrNull(an) ?: return null
        val rot = a.rotation * PI / 180.0
        val (sx, sy) = turn(p[0].toDouble(), p[1].toDouble(), -rot)
        return floatArrayOf((a.x - sx).toFloat(), (a.y - sy).toFloat(), normalize(rot + p[2]).toFloat())
    }

    // Start, two control points, end (useGetGbsData: calcPlanControlPoints).
    fun bezier(p1: FloatArray, p2: FloatArray): FloatArray {
        val c1 = control(p1, p2)
        val c2 = control(p2, p1)
        return floatArrayOf(p1[0], p1[1], c1[0], c1[1], c2[0], c2[1], p2[0], p2[1])
    }

    private fun control(n: FloatArray, e: FloatArray): FloatArray {
        val angle = n[2].toDouble()
        val (i, l) = turn(n[0].toDouble(), n[1].toDouble(), angle)
        val (u, c) = turn(e[0].toDouble(), e[1].toDouble(), angle)
        val d = CONTROL_FACTOR * hypot(u - i, c - l)
        return floatArrayOf((n[0] + d * sin(angle)).roundToInt().toFloat(), (n[1] - d * cos(angle)).roundToInt().toFloat())
    }

    private fun turn(x: Double, y: Double, a: Double): Pair<Double, Double> =
        Pair((x * cos(a) + y * sin(a)).roundToInt().toDouble(), (-x * sin(a) + y * cos(a)).roundToInt().toDouble())

    private fun normalize(a: Double): Double {
        var v = a
        if (v < 0) v += 2 * PI
        if (v >= 2 * PI) v -= 2 * PI
        return v
    }

    // Both files from the CS3 web interface; kept under files/ so the layout appears at once on the next start.
    suspend fun fetch(context: Context, host: String): Pair<String, String>? = withContext(Dispatchers.IO) {
        try {
            val gbs = get("$host/app/api/gbs")
            val mags = get("$host/app/api/mags")
            File(context.filesDir, GBS_FILE).writeText(gbs)
            File(context.filesDir, MAGS_FILE).writeText(mags)
            gbs to mags
        } catch (exception: IOException) {
            null
        }
    }

    fun stored(context: Context): Pair<String, String>? {
        val gbs = File(context.filesDir, GBS_FILE)
        val mags = File(context.filesDir, MAGS_FILE)
        return try {
            if (gbs.exists() && mags.exists()) gbs.readText() to mags.readText() else null
        } catch (exception: IOException) {
            null
        }
    }

    private fun get(url: String): String {
        val connection = URL(url).openConnection() as HttpURLConnection
        connection.connectTimeout = TIMEOUT_MS
        connection.readTimeout = TIMEOUT_MS
        try {
            if (connection.responseCode != HttpURLConnection.HTTP_OK) throw IOException("HTTP ${connection.responseCode}")
            return connection.inputStream.use { String(it.readBytes(), Charsets.UTF_8) }
        } finally {
            connection.disconnect()
        }
    }
}
