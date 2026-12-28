package de.mbcneo.android

import org.junit.Assert.assertEquals
import org.junit.Test
import java.io.File

// The pictures of the manual (assets/anleitung.md) and the files in assets/bilder belong together.
class ManualPicturesTest {
    @Test
    fun everyPictureOfTheManualIsThere() {
        val assets = File("src/main/assets")
        val used = File(assets, "anleitung.md").readLines().mapNotNull { PICTURE.find(it)?.groupValues?.get(2) }
        val files = File(assets, "bilder").listFiles().orEmpty().map { "bilder/${it.name}" }
        assertEquals(files.sorted(), used.sorted())
    }
}
