package de.mbcneo.android

import de.mbcneo.android.core.AccessoryStates
import java.io.IOException
import javax.xml.parsers.DocumentBuilderFactory
import org.w3c.dom.Element

// Import of a Rocrail track plan (plan.xml, user 22.11.2026): a grid like the CS2 pages (TODO R), one plan per level
// (<zlevel title z>). Elements with x, y (cell), z (level), ori (west = default, north, east, south) and type:
// <tk> track straight/curve/buffer (buffer stop symbol), <sw> turnout left/right, crossing (two cells), accessory (uncoupler),
// <sg> signal light with aspects, <fb> sensor (s88). Address = port1, or (addr1 - 1) x 4 + port1 when addr1 is set;
// prot "D" = DCC, otherwise MM. Name = the Rocrail id only, never the description (user 22.11.2026).
//
// Turnouts are drawn as in Rocrail (svg/themes/SpDrS60 turnoutright.svg / turnoutleft.svg): straight through the
// cell, the branch from the entry end to the middle of the side edge (own types rr_rechtsweiche / rr_linksweiche,
// OwnSymbols); the CS3 symbol ends its branch near the straight exit and missed the neighbour track (user 22.11.2026
// "passt nicht").
//
// Turning, derived from the plan "Felix Welt" (Rocrail 2.1, every neighbour checked 22.11.2026): each ori has a
// base edge c (edges 0 right, 1 top, 2 left, 3 bottom; west 2, north 3, east 0, south 1). Straight = c to c + 2,
// curve = c to c + 1, buffer stop open to c. Turnouts: branch to c + 1; a right turnout starts at c, a left one at c + 2.
// A crossing covers its cell and the next one along c + 2: straight through both, diagonal from the first cell's
// c + 3 edge to the second cell's c + 1 edge.
object RocrailPlan {
    private val BASE = mapOf("west" to 2, "north" to 3, "east" to 0, "south" to 1)
    private const val CELL = CsGrid.CELL
    const val RIGHT = "rr_rechtsweiche"
    const val LEFT = "rr_linksweiche"
    const val DKW_RIGHT = "rr_dkw_rechts"
    const val DKW_LEFT = "rr_dkw_links"
    const val LEVEL_CROSSING = "rr_bahnuebergang"
    // own symbols only (no CS3 symbol for these names): signal lying beside the track, turntable
    const val SIGNAL_2 = "rr_signal"
    const val SIGNAL_3 = "rr_signal3"
    // signal of a CS3 Gleisraster (own cell beside the track): in the other half of the cell, nearer to the track,
    // the name on the far side (user 23.11.2026)
    const val CS3_SIGNAL_2 = "rr_signal_cs3"
    const val CS3_SIGNAL_3 = "rr_signal3_cs3"
    // multi-aspect signal of the CS3 (Hp0, Hp1, Sh1, Hp2 on two addresses): four lamps, tap opens the aspect choice
    const val CS3_SIGNAL_4 = "rr_signal4_cs3"
    // the form signal Hp0/Hp1/Sh1/Hp2 on three addresses (AccessoryList.FORM_SIGNAL_FOUR), drawn as CS3_SIGNAL_4
    const val CS3_SIGNAL_4F = "rr_signal4f_cs3"
    // the same for a Rocrail signal (beside the track in its cell), only by the article type chosen in the Stellpult
    const val SIGNAL_4 = "rr_signal4"
    const val SIGNAL_4F = "rr_signal4f"
    const val TURNTABLE = "rr_drehscheibe"
    // further symbols of the CS3 Gleisraster (user 23.11.2026: every type of a CS3 Stellpult in the raster)
    const val Y_TURNOUT = "rr_y_weiche"
    const val THREE_WAY = "rr_dreiwegweiche"
    const val UNCOUPLER = "rr_entkuppler"
    const val SCISSORS = "rr_hosentraeger"
    const val TUNNEL = "rr_tunnel"
    const val BRIDGE = "rr_bruecke"
    const val LINK = "rr_verweis"
    const val DKW2_RIGHT = "rr_dkw2_rechts"
    const val DKW2_LEFT = "rr_dkw2_links"
    // exit of a turntable (CS3 "ds_16pos"/"ds_24pos": gleiszusatz "<position>;<turntable>"): box with the turntable
    // name, the exit number below as a text only element
    const val TURNTABLE_EXIT = "rr_ds_abgang"
    const val TEXT = "rr_text"
    const val BUFFER = "rr_prellbock"
    private const val BUFFER_BAR = 21f

    fun isRocrail(text: String): Boolean = text.trimStart().startsWith("<") && text.contains("<plan")

    // Articles of the plans for the Stellpult (concept 5.4.1): name, first address, protocol and the CS3 type nearest to the
    // Rocrail element; a signal with three aspects only when its second address is free.
    fun articles(plans: List<LayoutPlan>): Map<Int, CsArticle> {
        val elements = plans.flatMap { it.articles }.filter { it.address > 0 && !it.typ.startsWith("s88") }
            .associateBy { AccessoryStates.locId(it.address, it.dcc) }
        return elements.mapNotNull { (locId, a) ->
            val csTyp = when (a.typ) {
                RIGHT -> "rechtsweiche"
                LEFT -> "linksweiche"
                DKW_RIGHT, DKW_LEFT -> "dkw_1antrieb"
                SIGNAL_2 -> "lichtsignal_HP01"
                SIGNAL_3 -> if (locId + 1 in elements) "lichtsignal_HP01" else "lichtsignal_HP012"
                else -> return@mapNotNull null
            }
            locId to CsArticle(a.address, a.name, AccessoryList.typ(csTyp), a.dcc, csTyp)
        }.toMap()
    }

    // The plans with the article types of the Stellpult: number of positions and the raster symbol for it.
    fun typed(plans: List<LayoutPlan>, list: Map<Int, CsArticle>): List<LayoutPlan> = plans.map { plan ->
        LayoutPlan(plan.name, plan.width, plan.height, plan.articles.map { typed(it, list) }, plan.routes, plan.raster)
    }

    private fun typed(a: LayoutArticle, list: Map<Int, CsArticle>): LayoutArticle {
        if (a.address <= 0) return a
        val csTyp = list[AccessoryStates.locId(a.address, a.dcc)]?.csTyp ?: return a
        val states = OwnTypes.TABLE[csTyp]?.states ?: return a
        val signal = csTyp.contains("signal") && !csTyp.contains("signallampe")
        val typ = when {
            (a.typ == SIGNAL_2 || a.typ == SIGNAL_3) && signal -> when {
                csTyp == AccessoryList.FORM_SIGNAL_FOUR -> SIGNAL_4F
                states >= 4 -> SIGNAL_4
                states == 3 -> SIGNAL_3
                else -> SIGNAL_2
            }
            a.typ == DKW_RIGHT && csTyp == AccessoryList.SLIP_TWO_DRIVES -> DKW2_RIGHT
            a.typ == DKW_LEFT && csTyp == AccessoryList.SLIP_TWO_DRIVES -> DKW2_LEFT
            else -> a.typ
        }
        if (typ == a.typ && states == a.states) return a
        return LayoutArticle(
            a.internname, a.name, a.x, a.y, a.rotation, typ, a.icon, states, a.address, a.dcc, a.s88Device, a.s88Contact, a.green, a.link,
        )
    }

    fun parse(text: String): List<LayoutPlan> {
        val root = try {
            DocumentBuilderFactory.newInstance().newDocumentBuilder().parse(text.byteInputStream()).documentElement
        } catch (exception: Exception) {
            throw IOException("Rocrail-Plan nicht lesbar: ${exception.message}")
        }
        val levels = root.children("zlevel").map { (it.attr("z").toIntOrNull() ?: 0) to it.attr("title") }
            .ifEmpty { listOf(0 to "Rocrail") }
        val elements = listOf("tk", "sw", "sg", "fb").flatMap { tag ->
            root.getElementsByTagName(tag).let { list -> (0 until list.length).map { list.item(it) as Element } }
        }
        return levels.mapNotNull { (z, title) ->
            val onLevel = elements.filter { (it.attr("z").toIntOrNull() ?: 0) == z }
            if (onLevel.isEmpty()) null else plan(title.ifBlank { "Ebene $z" }, onLevel)
        }
    }

    private fun plan(name: String, elements: List<Element>): LayoutPlan {
        val cells = elements.map { (it.attr("x").toIntOrNull() ?: 0) to (it.attr("y").toIntOrNull() ?: 0) }
        val minX = cells.minOf { it.first }
        val minY = cells.minOf { it.second }
        val maxX = cells.maxOf { it.first } + 1
        val maxY = cells.maxOf { it.second }
        val articles = ArrayList<LayoutArticle>()
        val routes = ArrayList<LayoutRoute>()
        for (e in elements) {
            // half a cell margin round the plan, so labels at the outer cells stay inside
            val cx = ((e.attr("x").toIntOrNull() ?: 0) - minX) * CELL + CELL
            val cy = ((e.attr("y").toIntOrNull() ?: 0) - minY) * CELL + CELL
            val c = BASE[e.attr("ori").ifEmpty { "west" }] ?: 2
            val type = e.attr("type")
            when (e.tagName) {
                "tk" -> when (type) {
                    "curve" -> routes += CsGrid.track(cx, cy, c, (c + 1) % 4)
                    // buffer stop (svg buffer: track from the open edge c to a bar near the far edge, user 22.11.2026)
                    // the track part as a plan line (same colour as the other tracks), the symbol only the bar
                    "buffer" -> {
                        routes += bufferTrack(cx, cy, c)
                        articles += article(e, cx, cy, BUFFER, ((2 - c + 4) % 4) * 90f, states = 1, name = "")
                    }
                    else -> routes += CsGrid.track(cx, cy, c, (c + 2) % 4)
                }
                "sw" -> when (type) {
                    // own symbol at 0 degrees = Rocrail west: straight left-right, branch to the bottom
                    "left", "right" -> articles += article(
                        e, cx, cy, if (type == "right") RIGHT else LEFT, ((2 - c + 4) % 4) * 90f, states = 2,
                    )
                    // crossing over two cells (svg crossingright / crossingleft, 64 x 32): straight through both,
                    // diagonal dir=false (right) from the first cell's c + 1 edge to the second cell's c + 3 edge,
                    // dir=true (left) the other way; with an address a switched double slip (DKW, user 22.11.2026)
                    "crossing" -> {
                        val (dx, dy) = step((c + 2) % 4)
                        val right = e.attr("dir") != "true"
                        if ((e.attr("port1").toIntOrNull() ?: 0) > 0) {
                            articles += article(
                                e, cx + dx * CELL / 2, cy + dy * CELL / 2, if (right) DKW_RIGHT else DKW_LEFT,
                                ((2 - c + 4) % 4) * 90f, states = 2,
                            )
                        } else {
                            val nx = cx + dx * CELL
                            val ny = cy + dy * CELL
                            routes += CsGrid.track(cx, cy, c, (c + 2) % 4)
                            routes += CsGrid.track(nx, ny, c, (c + 2) % 4)
                            routes += if (right) diagonal(cx, cy, (c + 1) % 4, nx, ny, (c + 3) % 4)
                            else diagonal(cx, cy, (c + 3) % 4, nx, ny, (c + 1) % 4)
                        }
                    }
                    // accessory 10 = level crossing (svg accessory-10: road across the track, user 22.11.2026)
                    "accessory" -> {
                        routes += CsGrid.track(cx, cy, c, (c + 2) % 4)
                        if (e.attr("accnr") == "10") articles += article(e, cx, cy, LEVEL_CROSSING, ((2 - c + 4) % 4) * 90f, states = 1)
                    }
                    else -> routes += CsGrid.track(cx, cy, c, (c + 2) % 4)
                }
                // signal beside the track, lying along it (svg signalmain-2-r: track through the cell, signal above
                // it for west); a "blockstate" signal is shown as turntable (user 22.11.2026)
                "sg" -> {
                    routes += CsGrid.track(cx, cy, c, (c + 2) % 4)
                    if (e.attr("signal") == "blockstate") {
                        articles += article(e, cx, cy, TURNTABLE, 0f, states = 1)
                    } else {
                        val aspects = e.attr("aspects").toIntOrNull() ?: 2
                        articles += article(
                            e, cx, cy, if (aspects >= 3) SIGNAL_3 else SIGNAL_2, ((2 - c + 4) % 4) * 90f,
                            states = if (aspects >= 3) 3 else 2,
                        )
                    }
                }
                "fb" -> {
                    routes += CsGrid.track(cx, cy, c, (c + 2) % 4)
                    articles += article(e, cx, cy, "s88kontaktgleis", if (c % 2 == 1) 90f else 0f, sensor = true)
                }
            }
        }
        return LayoutPlan(name, (maxX - minX + 1) * CELL, (maxY - minY + 2) * CELL, articles, routes, raster = true)
    }

    private fun article(
        e: Element, cx: Float, cy: Float, typ: String, rotation: Float, sensor: Boolean = false, states: Int? = null,
        name: String? = null,
    ): LayoutArticle {
        val port = e.attr("port1").toIntOrNull() ?: 0
        val addr = e.attr("addr1").toIntOrNull() ?: 0
        val address = if (addr > 0) (addr - 1) * 4 + port else port
        val type = CsLayout.types[typ]
        return LayoutArticle(
            internname = "rocrail:${e.attr("id")}",
            name = name ?: e.attr("id"),
            x = cx,
            y = cy,
            rotation = rotation,
            typ = typ,
            icon = type?.icon.orEmpty(),
            states = states ?: type?.states ?: 2,
            address = if (sensor) 0 else address,
            dcc = e.attr("prot") == "D",
            s88Device = 0,
            s88Contact = if (sensor) address else 0,
        )
    }

    // Label of an own Rocrail element (user 22.11.2026: next to the element, not over a track): horizontal, inside
    // its cell on the side without track - turnout opposite the branch (c + 3), signal on the other side of the
    // track than the signal (c + 1); double slip, level crossing and turntable just outside the symbol. Offset
    // (dx, dy, angle) from the element centre; null for other types.
    fun labelPlacement(typ: String, rotation: Float): FloatArray? {
        if (!typ.startsWith("rr_")) return null
        val c = ((2 - Math.round(rotation / 90f)) % 4 + 4) % 4
        val (side, distance) = when (typ) {
            RIGHT, LEFT -> (c + 3) % 4 to CELL * 0.32f
            SIGNAL_2, SIGNAL_3, SIGNAL_4, SIGNAL_4F -> (c + 1) % 4 to CELL * 0.32f
            CS3_SIGNAL_2, CS3_SIGNAL_3, CS3_SIGNAL_4, CS3_SIGNAL_4F -> (c + 3) % 4 to CELL * 0.32f
            // also the CS3 double slip: above the crossing as the web app (m10, 22.11.2026)
            DKW_RIGHT, DKW_LEFT, DKW2_RIGHT, DKW2_LEFT -> (c + 3) % 4 to CELL * 0.62f
            UNCOUPLER -> (c + 1) % 4 to CELL * 0.45f
            SCISSORS -> (c + 2) % 4 to CELL * 0.8f
            LINK, TURNTABLE_EXIT, TEXT -> return floatArrayOf(0f, 0f, 0f)
            // Y and three-way turnout: all straight edges are track, the name in the free corner beside the entry
            Y_TURNOUT, THREE_WAY -> {
                val r = Math.toRadians(rotation.toDouble())
                val vx = CELL * 0.42f
                val vy = CELL * 0.4f
                return floatArrayOf(
                    (vx * Math.cos(r) - vy * Math.sin(r)).toFloat(), (vx * Math.sin(r) + vy * Math.cos(r)).toFloat(), 0f,
                )
            }
            else -> (c + 1) % 4 to CELL * 0.62f
        }
        val (sx, sy) = step(side)
        return floatArrayOf(sx * distance, sy * distance, 0f)
    }

    // buffer track from the open edge c to the bar near the far edge (symbol: bar at 58 of 70, centre 35)
    private fun bufferTrack(cx: Float, cy: Float, c: Int): LayoutRoute {
        val (ax, ay) = step(c)
        val sx = cx + ax * CELL / 2
        val sy = cy + ay * CELL / 2
        val ex = cx - ax * BUFFER_BAR
        val ey = cy - ay * BUFFER_BAR
        return LayoutRoute(floatArrayOf(sx, sy, sx, sy, ex, ey, ex, ey), 0)
    }

    // cell step for an edge: 0 right, 1 up, 2 left, 3 down
    private fun step(edge: Int): Pair<Int, Int> = when (edge) {
        0 -> 1 to 0
        1 -> 0 to -1
        2 -> -1 to 0
        else -> 0 to 1
    }

    private fun diagonal(x1: Float, y1: Float, e1: Int, x2: Float, y2: Float, e2: Int): LayoutRoute {
        val (ax, ay) = step(e1)
        val (bx, by) = step(e2)
        val sx = x1 + ax * CELL / 2
        val sy = y1 + ay * CELL / 2
        val ex = x2 + bx * CELL / 2
        val ey = y2 + by * CELL / 2
        return LayoutRoute(floatArrayOf(sx, sy, x1, y1, x2, y2, ex, ey), 0)
    }

    private fun Element.attr(name: String): String = getAttribute(name).orEmpty()

    private fun Element.children(tag: String): List<Element> =
        (0 until childNodes.length).map { childNodes.item(it) }.filterIsInstance<Element>().filter { it.tagName == tag }
}
