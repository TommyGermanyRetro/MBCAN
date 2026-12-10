package de.mbcneo.android

// Raster of the Gleisraster (CS3 "stellpult" and Rocrail import): cell size and the track between two cell edges.
// mbcNEO is for CS3, CS3+ and MS2 only (user 23.11.2026, no CS2 at hand); the CS2 grid pages over CAN (former R1-R4,
// R8) were removed.
object CsGrid {
    // Grid cell: the track ends of the 70 px CS3 symbols (+-28 px) meet the neighbour cells.
    const val CELL = 56f

    // Track between two cell edges (edge -1 = buffer stop at the cell centre) as a cubic Bezier curve.
    fun track(cx: Float, cy: Float, from: Int, to: Int): LayoutRoute {
        fun edge(e: Int): Pair<Float, Float> = when (e) {
            0 -> cx + CELL / 2 to cy
            1 -> cx to cy - CELL / 2
            2 -> cx - CELL / 2 to cy
            3 -> cx to cy + CELL / 2
            else -> cx to cy
        }
        val (x1, y1) = edge(from)
        val (x2, y2) = edge(to)
        val k = 0.55f
        return LayoutRoute(
            floatArrayOf(x1, y1, x1 + (cx - x1) * k, y1 + (cy - y1) * k, x2 + (cx - x2) * k, y2 + (cy - y2) * k, x2, y2),
            0,
        )
    }
}
