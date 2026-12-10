package de.mbcneo.android.core

import de.mbcneo.android.transport.CanPacket
import java.io.ByteArrayOutputStream
import java.util.zip.Deflater
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Test

class CsConfigReaderTest {
    private fun header(length: Int, crc: Int, dlc: Int = 6): CanPacket {
        val d = byteArrayOf(
            (length ushr 24).toByte(), (length ushr 16).toByte(), (length ushr 8).toByte(), length.toByte(),
            (crc ushr 8).toByte(), crc.toByte(),
        )
        return CanPacket.create(0, 0x42, 0x57, 0x38, if (dlc == 7) d + byteArrayOf(0) else d)
    }

    private fun stream(payload: ByteArray, dlc: Int = 6): List<CanPacket> {
        val padded = payload.copyOf((payload.size + 7) / 8 * 8)
        return listOf(header(payload.size, CsConfigReader.crc16(padded), dlc)) +
            padded.toList().chunked(8).map { CanPacket.create(0, 0x42, 0x57, 0x38, it.toByteArray()) }
    }

    private fun zlib(text: String): ByteArray {
        val deflater = Deflater()
        deflater.setInput(text.toByteArray())
        deflater.finish()
        val out = ByteArrayOutputStream()
        val buffer = ByteArray(1024)
        while (!deflater.finished()) out.write(buffer, 0, deflater.deflate(buffer))
        deflater.end()
        return out.toByteArray()
    }

    @Test
    fun crcMatchesTheProtocolAlgorithm() {
        assertEquals(0x29b1, CsConfigReader.crc16("123456789".toByteArray()))
    }

    @Test
    fun requestCarriesTheEightByteName() {
        val packet = CsConfigReader.request("gbs-0", 0x57, 0x38)
        assertEquals(0x40, packet.canId)
        assertEquals(8, packet.dataLength)
        assertEquals("gbs-0", String(packet.data, Charsets.ISO_8859_1).trimEnd('\u0000'))
    }

    @Test
    fun readsZlibStreamWithLengthPrefix() {
        val text = "[lokomotive]\nlokomotive\n .name=BR 01\n .uid=0x4005\nlokomotive\n .name=V 200\n"
        val packed = zlib(text)
        val payload = byteArrayOf(0, 0, 0, text.length.toByte()) + packed
        val reader = CsConfigReader()
        val packets = stream(payload)
        packets.dropLast(1).forEach { assertNull(reader.onPacket(it)) }
        val result = reader.onPacket(packets.last())!!
        assertTrue(result.crcOk)
        assertFalse(result.broadcast)
        assertEquals("zlib ab Byte 4", result.inflateNote)
        assertEquals(text, result.text)
        assertEquals("lokomotive × 2", Cs2Text.summary(result.text!!))
    }

    @Test
    fun readsPlainTextAndBroadcastHeader() {
        val text = "[lokomotive]\nlok\n .nr=3\n .name=MaK 1206\nnumloks\n .wert=8\n"
        // The MS2 starts every line on an 8-byte boundary, the gap is filled with spaces (lokliste_ms2.bin).
        val padded = text.split('\n').dropLast(1).joinToString("") { line ->
            val withNewline = "$line\n"
            withNewline + " ".repeat((8 - withNewline.length % 8) % 8)
        }
        val reader = CsConfigReader()
        val result = stream(padded.toByteArray(), dlc = 7).firstNotNullOf { reader.onPacket(it) }
        assertTrue(result.broadcast)
        assertTrue(result.crcOk)
        assertEquals("Klartext", result.inflateNote)
        assertEquals(text, result.text)
    }

    @Test
    fun otherDlcAbortsTheStream() {
        val reader = CsConfigReader()
        reader.onPacket(header(16, 0))
        assertTrue(reader.receiving)
        reader.onPacket(CanPacket.create(0, 0x42, 0, 0, ByteArray(5)))
        assertFalse(reader.receiving)
    }
}
