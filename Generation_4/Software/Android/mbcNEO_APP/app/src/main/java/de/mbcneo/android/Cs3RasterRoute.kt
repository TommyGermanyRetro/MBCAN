package de.mbcneo.android

import kotlin.math.PI
import kotlin.math.abs
import kotlin.math.floor
import kotlin.math.roundToInt

// Track between two connection points of a CS3 Gleisraster ("stellpult"), own design (user 23.11.2026: no code of
// Maerklin in the app; written from the observed pictures, checked against the user's CS3 data in Cs3RasterTest).
// Rules as seen on the CS3: points on the 35 px half-cell raster; pieces only horizontal, vertical or at 45 degrees;
// at each end the track may deviate from the direction of the connection point by at most 45 degrees. Of all such
// tracks with one, two or three pieces the smoothest is taken: smallest largest bend, then smallest sum of bends,
// then fewest pieces, then the shortest, then the most even straight parts. Result: polyline x0, y0, x1, y1, ...
// in CS3 coordinates.
object Cs3RasterRoute {
    private const val GRID = 35.0
    private const val EIGHTH = PI / 4

    // the eight directions, index k = angle k x 45 degrees (y down)
    private val STEP = arrayOf(
        intArrayOf(1, 0), intArrayOf(1, 1), intArrayOf(0, 1), intArrayOf(-1, 1),
        intArrayOf(-1, 0), intArrayOf(-1, -1), intArrayOf(0, -1), intArrayOf(1, -1),
    )

    private class Route(
        val points: List<Double>,
        val maxBend: Int,
        val sumBend: Int,
        val pieces: Int,
        val length: Double = 0.0,
        val balance: Int = 0,
    )

    // start, end: x, y, outward direction of the connection point (radians, 0 = right, y down)
    fun points(start: DoubleArray, end: DoubleArray): List<Double> {
        val x1 = cell(start[0])
        val y1 = cell(start[1])
        val x2 = cell(end[0])
        val y2 = cell(end[1])
        val dx = x2 - x1
        val dy = y2 - y1
        val begin = octant(start[2])
        // direction of travel into the end point = opposite of its outward direction
        val arrive = (octant(end[2]) + 4) % 8
        fun xy(vararg cells: Int) = cells.map { it * GRID }
        if (dx == 0 && dy == 0) return xy(x1, y1, x2, y2)
        val first = listOf(begin, (begin + 1) % 8, (begin + 7) % 8)
        val last = listOf(arrive, (arrive + 1) % 8, (arrive + 7) % 8)
        val routes = ArrayList<Route>()
        // one piece
        direction(dx, dy)?.let { w ->
            if (w in first && w in last) {
                routes += Route(xy(x1, y1, x2, y2), maxOf(bend(begin, w), bend(w, arrive)), bend(begin, w) + bend(w, arrive), 1)
            }
        }
        // two pieces: u for s steps, then v for t steps
        for (u in first) for (v in last) {
            if (u == v || (u + 4) % 8 == v) continue
            val (s, t) = solve(STEP[u], STEP[v], dx, dy) ?: continue
            if (s <= 0 || t <= 0) continue
            val bends = intArrayOf(bend(begin, u), bend(u, v), bend(v, arrive))
            routes += Route(
                xy(x1, y1, x1 + s * STEP[u][0], y1 + s * STEP[u][1], x2, y2), bends.max(), bends.sum(), 2,
                length(u, s) + length(v, t),
            )
        }
        // three pieces: u for s steps, a middle piece w, then v; s is tried from 1 up to the distance
        val far = abs(dx) + abs(dy)
        for (u in first) for (v in last) for (w in 0 until 8) {
            if (w == u || w == v || (w + 4) % 8 == u || (w + 4) % 8 == v) continue
            for (s in 1..far) {
                val bx = x1 + s * STEP[u][0]
                val by = y1 + s * STEP[u][1]
                val (k, t) = solve(STEP[w], STEP[v], x2 - bx, y2 - by) ?: continue
                if (k <= 0 || t <= 0) continue
                val cx = bx + k * STEP[w][0]
                val cy = by + k * STEP[w][1]
                val bends = intArrayOf(bend(begin, u), bend(u, w), bend(w, v), bend(v, arrive))
                routes += Route(
                    xy(x1, y1, bx, by, cx, cy, x2, y2), bends.max(), bends.sum(), 3,
                    length(u, s) + length(w, k) + length(v, t), abs(s - t),
                )
            }
        }
        return routes.minWithOrNull(
            compareBy<Route>({ it.maxBend }, { it.sumBend }, { it.pieces }, { it.length }, { it.balance }),
        )?.points
            ?: xy(x1, y1, x2, y2)
    }

    // length of n steps in direction k (diagonal steps are longer)
    private fun length(k: Int, n: Int): Double = if (k % 2 == 1) n * Math.sqrt(2.0) else n.toDouble()

    // coordinate in raster steps of 35 px
    private fun cell(v: Double): Int = floor(v / GRID + 0.5).toInt()

    // nearest of the eight directions
    private fun octant(angle: Double): Int = Math.floorMod((angle / EIGHTH).roundToInt(), 8)

    // bend between two directions in steps of 45 degrees (0-4)
    private fun bend(a: Int, b: Int): Int {
        val d = Math.floorMod(b - a, 8)
        return if (d > 4) 8 - d else d
    }

    // direction of a straight piece, null if it is not horizontal, vertical or at 45 degrees
    private fun direction(dx: Int, dy: Int): Int? {
        if (dx != 0 && dy != 0 && abs(dx) != abs(dy)) return null
        val sx = Integer.signum(dx)
        val sy = Integer.signum(dy)
        return STEP.indexOfFirst { it[0] == sx && it[1] == sy }.takeIf { it >= 0 }
    }

    // s x u + t x v = (dx, dy) in whole raster steps; null if there is no such pair
    private fun solve(u: IntArray, v: IntArray, dx: Int, dy: Int): Pair<Int, Int>? {
        val det = u[0] * v[1] - u[1] * v[0]
        if (det == 0) return null
        val sn = dx * v[1] - dy * v[0]
        val tn = u[0] * dy - u[1] * dx
        if (sn % det != 0 || tn % det != 0) return null
        return sn / det to tn / det
    }
}
