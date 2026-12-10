package de.mbcneo.android

import kotlin.math.PI
import kotlin.math.abs
import kotlin.math.cos
import kotlin.math.sin

// Gleisraster of the CS3 (its plan type "stellpult", user 22.11.2026; in mbcNEO "Stellpult" is only the key tab):
// a grid of 70 x 70 px cells (centres at 35 + 70 n), rotation in steps of 90 degrees, connection points of the
// types at the cell edges (anPunkteStellpult, LayoutType.rasterAnchors; point = centre - turned anchor). Shown in
// the same raster as CS2 and Rocrail with the own raster symbols (RocrailPlan): 56 px cells, half a cell margin.
// Turnouts: the entry is the connection point where both ways start (CS3 indices: rechtsweiche 2, linksweiche 1),
// the raster symbol is turned so that its entry lies on that edge.
object Cs3Raster {
    private const val CS3_CELL = 70f
    private const val CELL = CsGrid.CELL
    private const val SCALE = CELL / CS3_CELL

    // entry connection point of a turnout (index in anPunkteStellpult) and the entry edge of the raster symbol at 0
    // degrees (RocrailPlan: right turnout enters from the left edge 2, left turnout from the right edge 0)
    private val TURNOUTS = mapOf(
        "rechtsweiche" to Triple(RocrailPlan.RIGHT, 2, 2),
        "linksweiche" to Triple(RocrailPlan.LEFT, 1, 0),
    )
    // turnouts with an entry and two or three ways: raster symbol, index of the entry connection point, entry edge of
    // the symbol at 0 degrees (bottom)
    private val BRANCHES = mapOf(
        "y_weiche" to Triple(RocrailPlan.Y_TURNOUT, 1, 3),
        "dreiwegweiche" to Triple(RocrailPlan.THREE_WAY, 2, 3),
    )
    // straight pieces through one cell with their own mark (track as a plan line for tunnel and bridge)
    private val STRAIGHT = mapOf(
        "entkupplungsgleis" to RocrailPlan.UNCOUPLER,
        "entkupplungsgleis_1" to RocrailPlan.UNCOUPLER,
        "gleistunnel" to RocrailPlan.TUNNEL,
        "gleisbruecke" to RocrailPlan.BRIDGE,
    )
    private const val TRACK = "gleisverlauf"
    private const val BUFFER = "gleisende"
    private const val SCISSORS = "hosentraeger"
    private const val LINK = "gleisverweis"

    // Types with a second raster shape (seen on the CS3 plus 22.11.2026): at 45 degrees the CS3 shows the other shape
    // straight (a right turnout at 45 degrees as a left turnout with its straight way diagonal, the double slip with
    // one straight and one diagonal way); the connection points of the article (an) are then those of that shape in
    // the given order (geometry data like OwnTypes).
    class Mapping(val typ: String, val rotation: Float, val an: IntArray)

    private val MAPPINGS = mapOf(
        "rechtsweiche" to Mapping("linksweiche", 90f, intArrayOf(2, 0, 1)),
        "linksweiche" to Mapping("rechtsweiche", 0f, intArrayOf(1, 2, 0)),
        "dkw_2antriebe" to Mapping("dkw_2antriebe", 90f, intArrayOf(3, 5, 1, 4)),
        "dkw_1antrieb" to Mapping("dkw_1antrieb", 90f, intArrayOf(3, 5, 1, 4)),
    )

    // typ: type of the article; shape/turn/mapping: shown shape and its rotation in the raster (rasterTurn)
    class Item(val internname: String, val typ: String, val x: Float, val y: Float, val rotation: Float, val article: LayoutArticle?) {
        val shape: String
        val turn: Float
        val mapping: Mapping?

        init {
            val (t, m) = rasterTurn(typ, rotation)
            turn = t
            mapping = m
            shape = m?.typ ?: typ
        }
    }

    // Rotation of an article in the raster (own rule from the CS3 pictures, user 23.11.2026: no code of Maerklin):
    // a type with a second shape shows it at odd multiples of 45 degrees, turned by the rotation - 45 degrees + the
    // rotation of the second shape; otherwise (and for all other types) the rotation rounded to 90 degrees (a half
    // step down). Both minus the rotation offset of the type.
    fun rasterTurn(typ: String, rotation: Float): Pair<Float, Mapping?> {
        val offset = CsLayout.types[typ]?.rasterRotation ?: 0f
        val second = MAPPINGS[typ]
        val turn: Float
        var mapping: Mapping? = null
        if (second != null) {
            val k = Math.floorMod(kotlin.math.floor(rotation / 45.0 + 0.5).toInt(), 8)
            if (k % 2 == 1) {
                mapping = second
                turn = (k - 1) * 45f + second.rotation - offset
            } else {
                turn = k * 45f - offset
            }
        } else {
            turn = kotlin.math.ceil(rotation / 90.0 - 0.5).toFloat() * 90f - offset
        }
        return ((turn % 360f + 360f) % 360f) to mapping
    }

    @Suppress("UNCHECKED_CAST")
    fun plan(
        name: String,
        placed: List<Map<String, Any?>>,
        resolve: (internname: String) -> LayoutArticle?,
        construction: (internname: String) -> Map<String, Any?>?,
        routes: List<Map<String, Any?>>,
        otherPlan: (internname: String) -> String? = { null },
    ): LayoutPlan {
        val items = placed.mapNotNull { a ->
            val internname = a["internname"] as? String ?: return@mapNotNull null
            val x = (a["x"] as? Double ?: 0.0).toFloat()
            val y = (a["y"] as? Double ?: 0.0).toFloat()
            // outside the raster: not shown (the CS3 keeps the turntable article itself at -40/-40, 23.11.2026)
            if (x < 0f || y < 0f) return@mapNotNull null
            val r = (a["rotation"] as? Double ?: 0.0).toFloat()
            val article = resolve(internname)
            val typ = article?.typ ?: construction(internname)?.get("typ") as? String ?: return@mapNotNull null
            Item(internname, typ, x, y, r, article)
        }
        if (items.isEmpty()) return LayoutPlan(name, CELL, CELL, emptyList(), emptyList(), raster = true)
        // connection points in CS3 coordinates with their outward direction (x, y, angle), routes as CS3 polylines
        // shape points of every item, and its connection points by the article index an (mapped for the second shape)
        val shapePoints = items.associate { item ->
            item.internname to CsLayout.types[item.shape]?.rasterAnchors.orEmpty().map { cs3Point(it, item) }
        }
        val points = items.associate { item ->
            val all = shapePoints[item.internname].orEmpty()
            item.internname to (item.mapping?.an?.map { all.getOrNull(it) }?.filterNotNull() ?: all)
        }
        // a track into another plan ends in the next cell with a link box to that plan (as the CS3 web app shows it)
        val links = ArrayList<Pair<DoubleArray, String>>()
        val paths = routes.mapNotNull { r ->
            val start = r["startPoint"] as? Map<String, Any?> ?: return@mapNotNull null
            val end = (r["endPoint"] ?: r["endpoint"]) as? Map<String, Any?> ?: return@mapNotNull null
            val p1 = points[start["name"]]?.getOrNull((start["an"] as? Double ?: 0.0).toInt())
            val p2 = points[end["name"]]?.getOrNull((end["an"] as? Double ?: 0.0).toInt())
            val away1 = (start["name"] as? String)?.let(otherPlan)
            val away2 = (end["name"] as? String)?.let(otherPlan)
            when {
                p1 != null && p2 != null -> Cs3RasterRoute.points(p1, p2)
                p1 != null && away2 != null -> linkStub(p1).also { links += it to away2 }.let { listOf(p1[0], p1[1], it[0], it[1]) }
                p2 != null && away1 != null -> linkStub(p2).also { links += it to away1 }.let { listOf(p2[0], p2[1], it[0], it[1]) }
                else -> null
            }
        }
        // plan area: all cells and all route points, origin on a cell border (cell centres stay on the raster)
        val pathX = paths.flatMap { p -> p.filterIndexed { i, _ -> i % 2 == 0 } }
        val pathY = paths.flatMap { p -> p.filterIndexed { i, _ -> i % 2 == 1 } }
        fun origin(cells: List<Float>, extra: List<Double>): Float {
            val border = cells.min() - CS3_CELL / 2
            val needed = (extra.minOrNull() ?: border.toDouble()).toFloat()
            return border - CS3_CELL * kotlin.math.ceil(((border - needed) / CS3_CELL).coerceAtLeast(0f))
        }
        val cellX = items.map { it.x } + links.map { it.first[0].toFloat() }
        val cellY = items.map { it.y } + links.map { it.first[1].toFloat() }
        val originX = origin(cellX, pathX)
        val originY = origin(cellY, pathY)
        val endX = maxOf(cellX.max() + CS3_CELL / 2, (pathX.maxOrNull() ?: 0.0).toFloat())
        val endY = maxOf(cellY.max() + CS3_CELL / 2, (pathY.maxOrNull() ?: 0.0).toFloat())
        // CS3 coordinates -> raster: 56 px cells, half a cell margin
        fun rx(x: Float) = (x - originX) * SCALE + CELL / 2
        fun ry(y: Float) = (y - originY) * SCALE + CELL / 2
        val articles = ArrayList<LayoutArticle>()
        val lines = ArrayList<LayoutRoute>()
        for (item in items) {
            val x = rx(item.x)
            val y = ry(item.y)
            val type = CsLayout.types[item.typ]
            val anchors = shapePoints[item.internname].orEmpty().map { floatArrayOf(rx(it[0].toFloat()), ry(it[1].toFloat())) }
            val connections = points[item.internname].orEmpty().map { floatArrayOf(rx(it[0].toFloat()), ry(it[1].toFloat())) }
            val turnout = TURNOUTS[item.shape]
            val branches = BRANCHES[item.typ]
            val straight = STRAIGHT[item.typ]
            when {
                turnout != null && anchors.size >= 3 -> {
                    val entry = edge(anchors[turnout.second], x, y)
                    articles += copy(item.article!!, x, y, turnout.first, ((turnout.third - entry + 4) % 4) * 90f, 2)
                }
                item.typ == TRACK && anchors.size >= 2 -> lines += line(anchors[0], anchors[1])
                branches != null && anchors.size > branches.second && item.article != null -> {
                    val entry = edge(anchors[branches.second], x, y)
                    articles += copy(item.article, x, y, branches.first, ((branches.third - entry + 4) % 4) * 90f, item.article.states)
                }
                straight != null && anchors.size >= 2 -> {
                    val across = if (edge(anchors[0], x, y) % 2 == 0) 0f else 90f
                    if (straight != RocrailPlan.UNCOUPLER) lines += line(anchors[0], anchors[1])
                    articles += if (item.article != null) copy(item.article, x, y, straight, across, item.article.states)
                    else mark(item.internname, x, y, straight, across)
                }
                // scissors crossing: two parallel tracks one cell apart (connection points 0-1 and 2-3), symbol between them
                item.typ == SCISSORS && anchors.size >= 4 && item.article != null -> {
                    val mx = anchors.map { it[0] }.average().toFloat()
                    val my = anchors.map { it[1] }.average().toFloat()
                    val across = if (abs(anchors[0][1] - anchors[1][1]) < 0.5f) 0f else 90f
                    articles += copy(item.article, mx, my, RocrailPlan.SCISSORS, across, item.article.states)
                }
                // link to another plan: short track from its connection point, box with the plan name, tap jumps
                item.typ == LINK && anchors.isNotEmpty() -> {
                    lines += line(anchors[0], floatArrayOf(x, y))
                    val target = construction(item.internname)?.get("gleiszusatz") as? String ?: ""
                    articles += LayoutArticle(
                        "raster:${item.internname}", target, x, y, 0f, RocrailPlan.LINK, "", 0, 0, false, 0, 0, link = target,
                    )
                }
                // exit of a turntable (CS3 23.11.2026: box "W 6" with the exit number = position + 1 below, no track)
                item.typ.startsWith("ds_") && item.article == null -> {
                    val (position, turntable) = (construction(item.internname)?.get("gleiszusatz") as? String ?: "")
                        .split(';', limit = 2).let { (it.getOrNull(0)?.trim()?.toIntOrNull() ?: -1) to it.getOrElse(1) { "" } }
                    articles += LayoutArticle(
                        "raster:${item.internname}", turntable, x, y - CELL * 0.12f, 0f, RocrailPlan.TURNTABLE_EXIT, "", 0, 0, false, 0, 0,
                    )
                    if (position >= 0) {
                        articles += LayoutArticle(
                            "raster:${item.internname}:n", "${position + 1}", x, y + CELL * 0.25f, 0f, RocrailPlan.TEXT, "", 0, 0, false, 0, 0,
                        )
                    }
                }
                // double slip (two cells, straight or at 45 degrees): as on the CS3 the ways between its connection
                // points 0-2 and 1-3 (CS3 plus 22.11.2026, m10 at 45 degrees), one straight over two cells, one
                // diagonal over one cell = the Rocrail double slip symbol at the crossing, with its position
                item.typ.startsWith("dkw") && connections.size >= 4 && item.article != null -> {
                    val first = connections[0] to connections[2]
                    val second = connections[1] to connections[3]
                    fun axial(p: Pair<FloatArray, FloatArray>) =
                        abs(p.first[0] - p.second[0]) < 0.5f || abs(p.first[1] - p.second[1]) < 0.5f
                    val (straight, diagonal) = if (axial(first)) first to second else second to first
                    val mx = (diagonal.first[0] + diagonal.second[0]) / 2
                    val my = (diagonal.first[1] + diagonal.second[1]) / 2
                    val horizontal = abs(straight.first[1] - straight.second[1]) < 0.5f
                    // "/" on screen (y down): x and y run against each other
                    val rising = (diagonal.second[0] - diagonal.first[0]) * (diagonal.second[1] - diagonal.first[1]) < 0
                    // turned by 90 degrees "/" becomes "\\"
                    val twoDrives = item.article.states >= 4
                    val typ = when {
                        twoDrives && rising == horizontal -> RocrailPlan.DKW2_RIGHT
                        twoDrives -> RocrailPlan.DKW2_LEFT
                        rising == horizontal -> RocrailPlan.DKW_RIGHT
                        else -> RocrailPlan.DKW_LEFT
                    }
                    articles += copy(item.article, mx, my, typ, if (horizontal) 0f else 90f, item.article.states)
                }
                item.typ == BUFFER && anchors.isNotEmpty() -> {
                    val open = edge(anchors[0], x, y)
                    lines += line(anchors[0], floatArrayOf(x - (anchors[0][0] - x) * 0.75f, y - (anchors[0][1] - y) * 0.75f))
                    articles += LayoutArticle(
                        "raster:${item.internname}", "", x, y, ((2 - open + 4) % 4) * 90f, RocrailPlan.BUFFER, "", 1, 0, false, 0, 0,
                    )
                }
                // element without article and without raster connection points (gleisbruecke_mitte, pultbruecke, ...,
                // CS3 plus 10.12.2026): its symbol in its cell, turned as on the CS3, not switchable
                item.article == null && type != null && type.rasterAnchors.isEmpty() -> {
                    val turn = ((item.rotation + type.rasterRotation) % 360f + 360f) % 360f
                    articles += LayoutArticle(
                        "raster:${item.internname}",
                        if (item.typ == FREE_TEXT) construction(item.internname)?.get("gleiszusatz") as? String ?: "" else "",
                        x, y, turn, item.typ, type.icon, 0, 0, false, 0, 0,
                        iconRotation = turn, iconLabel = floatArrayOf(0f, 0f),
                    )
                }
                item.article != null -> {
                    val signal =item.typ.contains("signal") && !item.typ.contains("signallampe")
                    // signal: raster rotation + 90 degrees (user 22.11.2026: m05 at 90 head down, m06 at 180 head left)
                    articles += if (signal) {
                        val typ = when {
                            item.typ == AccessoryList.FORM_SIGNAL_FOUR -> RocrailPlan.CS3_SIGNAL_4F
                            item.article.states >= 4 -> RocrailPlan.CS3_SIGNAL_4
                            item.article.states == 3 -> RocrailPlan.CS3_SIGNAL_3
                            else -> RocrailPlan.CS3_SIGNAL_2
                        }
                        val raster = copy(item.article, x, y, typ, item.turn + 90f, item.article.states.coerceAtMost(4))
                        // the CS3 symbol of its type when there (user 01.12.2026): as the web app upright when the
                        // signal stands vertical (90/270), head to the left at 0 and to the right at 180
                        val quarter = Math.floorMod(Math.round(item.rotation / 90f), 4)
                        val upright = when (quarter) {
                            0 -> 270f
                            2 -> 90f
                            else -> 0f
                        }
                        val label = when (quarter) {
                            0 -> floatArrayOf(0f, -CELL * 0.45f)
                            1 -> floatArrayOf(CELL * 0.62f, 0f)
                            2 -> floatArrayOf(0f, CELL * 0.45f)
                            else -> floatArrayOf(-CELL * 0.62f, 0f)
                        }
                        LayoutArticle(
                            raster.internname, raster.name, raster.x, raster.y, raster.rotation, raster.typ, item.article.icon,
                            raster.states, raster.address, raster.dcc, raster.s88Device, raster.s88Contact, raster.green,
                            raster.link, iconRotation = upright, iconLabel = label,
                        )
                    } else {
                        copy(item.article, x, y, item.typ, item.rotation + (type?.rasterRotation ?: 0f), item.article.states)
                    }
                }
            }
        }
        for ((p, plan) in links) {
            articles += LayoutArticle(
                "raster:link:$plan:${p[0]}:${p[1]}", plan, rx(p[0].toFloat()), ry(p[1].toFloat()), 0f, RocrailPlan.LINK, "",
                0, 0, false, 0, 0, link = plan,
            )
        }
        for (path in paths) {
            for (i in 0 until path.size / 2 - 1) {
                lines += line(
                    floatArrayOf(rx(path[2 * i].toFloat()), ry(path[2 * i + 1].toFloat())),
                    floatArrayOf(rx(path[2 * i + 2].toFloat()), ry(path[2 * i + 3].toFloat())),
                )
            }
        }
        return LayoutPlan(name, rx(endX) + CELL / 2, ry(endY) + CELL / 2, articles, lines, raster = true)
    }

    // element without article (tunnel, bridge): drawn only, not switchable
    private fun mark(internname: String, x: Float, y: Float, typ: String, rotation: Float) =
        LayoutArticle("raster:$internname", "", x, y, rotation, typ, "", 0, 0, false, 0, 0)

    // centre of the next cell beyond a connection point (outward direction rounded to 45 degrees)
    private fun linkStub(p: DoubleArray): DoubleArray {
        val k = Math.floorMod(Math.round(p[2] / (PI / 4)).toInt(), 8)
        val dx = intArrayOf(1, 1, 0, -1, -1, -1, 0, 1)[k]
        val dy = intArrayOf(0, 1, 1, 1, 0, -1, -1, -1)[k]
        return doubleArrayOf(p[0] + dx * CS3_CELL / 2, p[1] + dy * CS3_CELL / 2)
    }

    private fun copy(a: LayoutArticle, x: Float, y: Float, typ: String, rotation: Float, states: Int) = LayoutArticle(
        a.internname, a.name, x, y, ((rotation % 360f) + 360f) % 360f, typ,
        if (typ.startsWith("rr_")) "" else a.icon, states, a.address, a.dcc, a.s88Device, a.s88Contact, a.green, a.link,
    )

    // connection point in CS3 coordinates: centre - anchor turned by the raster rotation (Item.turn, as
    // CsLayout.anchor), outward direction = turn + anchor direction (radians, 0 = right, y down; the scissors
    // crossing's directions in the type data lie 90 degrees off). The turn holds the rotation offset of the type
    // (e.g. gleisverlauf 90: rotation 0 = vertical track).
    internal fun cs3Point(anchor: FloatArray, item: Item): DoubleArray {
        var a = item.turn * PI / 180.0
        val ax = Math.round(anchor[0] * cos(a) - anchor[1] * sin(a)).toDouble()
        val ay = Math.round(anchor[0] * sin(a) + anchor[1] * cos(a)).toDouble()
        if (item.shape == "hosentraeger") a -= PI / 2
        val angle = ((a + anchor[2]) % (2 * PI) + 2 * PI) % (2 * PI)
        return doubleArrayOf(item.x - ax, item.y - ay, angle)
    }

    // cell edge of a point: 0 right, 1 top, 2 left, 3 bottom
    private fun edge(p: FloatArray, x: Float, y: Float): Int {
        val dx = p[0] - x
        val dy = p[1] - y
        return if (abs(dx) >= abs(dy)) (if (dx > 0) 0 else 2) else (if (dy < 0) 1 else 3)
    }

    private fun line(a: FloatArray, b: FloatArray) = LayoutRoute(floatArrayOf(a[0], a[1], a[0], a[1], b[0], b[1], b[0], b[1]), 0)
}
