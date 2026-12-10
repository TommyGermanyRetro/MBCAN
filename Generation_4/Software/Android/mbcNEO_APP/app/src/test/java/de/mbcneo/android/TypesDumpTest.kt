package de.mbcneo.android

import java.io.File
import org.junit.Assume.assumeTrue
import org.junit.Test

// Helper: writes the type table of the CS3 web app (folder in MBCNEO_CS3WEB) to MBCNEO_TYPES_OUT, the source of
// OwnTypes.kt. Skipped without both variables.
class TypesDumpTest {
    @Test
    fun dump() {
        val dir = System.getenv("MBCNEO_CS3WEB")?.let { File(it) }
        val out = System.getenv("MBCNEO_TYPES_OUT")
        val js = dir?.listFiles()?.firstOrNull { it.name.startsWith("EnhancedErrorBoundary.") && it.name.endsWith(".js") }
        assumeTrue(js != null && out != null)
        File(out!!).writeText(Cs3WebAssets.typesJson(js!!.readText()))
    }
}
