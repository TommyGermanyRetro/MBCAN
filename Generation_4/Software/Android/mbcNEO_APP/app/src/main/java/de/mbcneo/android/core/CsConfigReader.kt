package de.mbcneo.android.core

import de.mbcneo.android.transport.CanPacket
import java.io.ByteArrayOutputStream
import java.util.zip.DataFormatException
import java.util.zip.Inflater

// cs2CAN 2.0, chapter 7: request config data (0x40, 8 byte name) and receive the stream (0x42).
// DLC 6/7 opens a stream (length, CRC; DLC 7 = broadcast of a change), DLC 8 carries the data padded
// with 0x00; any other DLC aborts. CRC-16 start 0xFFFF, polynomial 0x1021 (chapter 7.2, page 49).
class CsConfigReader {
    data class Received(
        val broadcast: Boolean,
        val hashHigh: Int,
        val hashLow: Int,
        val declaredLength: Int,
        val declaredCrc: Int,
        val raw: ByteArray,
        val crcOverLength: Int,
        val crcOverPadded: Int,
        val text: String?,
        val inflateNote: String,
    ) {
        val crcOk: Boolean get() = declaredCrc == crcOverLength || declaredCrc == crcOverPadded
    }

    private var open = false
    private var broadcast = false
    private var hashHigh = 0
    private var hashLow = 0
    private var length = 0
    private var crc = 0
    private val data = ByteArrayOutputStream()

    val receiving: Boolean get() = open
    val receivedBytes: Int get() = data.size()
    val expectedBytes: Int get() = length

    // Returns a finished stream, or null while it is still running or the packet is no stream data.
    fun onPacket(packet: CanPacket): Received? {
        if (packet.canId != CAN_ID_STREAM) return null
        when (packet.dataLength) {
            HEADER_DLC, BROADCAST_HEADER_DLC -> {
                val d = packet.data
                open = true
                broadcast = packet.dataLength == BROADCAST_HEADER_DLC
                hashHigh = packet.hashHigh
                hashLow = packet.hashLow
                length = ((d[0].toInt() and 0xff) shl 24) or ((d[1].toInt() and 0xff) shl 16) or
                    ((d[2].toInt() and 0xff) shl 8) or (d[3].toInt() and 0xff)
                crc = ((d[4].toInt() and 0xff) shl 8) or (d[5].toInt() and 0xff)
                data.reset()
                return if (length == 0) finish() else null
            }
            DATA_DLC -> {
                if (!open) return null
                data.write(packet.data, 0, DATA_DLC)
                return if (data.size() >= length) finish() else null
            }
            else -> {
                open = false
                return null
            }
        }
    }

    fun reset() {
        open = false
        data.reset()
    }

    private fun finish(): Received {
        open = false
        val padded = data.toByteArray()
        val raw = padded.copyOf(length.coerceAtMost(padded.size))
        val (text, note) = decode(raw)
        return Received(
            broadcast, hashHigh, hashLow, length, crc, raw,
            crc16(raw), crc16(padded), text, note,
        )
    }

    companion object {
        const val CAN_ID_REQUEST = 0x40
        const val CAN_ID_STREAM = 0x42
        private const val HEADER_DLC = 6
        private const val BROADCAST_HEADER_DLC = 7
        private const val DATA_DLC = 8
        private const val NAME_LENGTH = 8

        fun request(name: String, hashHigh: Int, hashLow: Int): CanPacket {
            val bytes = name.toByteArray(Charsets.ISO_8859_1)
            require(bytes.size <= NAME_LENGTH) { "Config data name longer than 8 bytes." }
            return CanPacket.create(0, CAN_ID_REQUEST, hashHigh, hashLow, bytes.copyOf(NAME_LENGTH))
        }

        fun crc16(bytes: ByteArray): Int {
            var acc = 0xffff
            for (b in bytes) {
                acc = acc xor ((b.toInt() and 0xff) shl 8)
                repeat(8) {
                    acc = if (acc and 0x8000 != 0) ((acc shl 1) xor 0x1021) else (acc shl 1)
                    acc = acc and 0xffff
                }
            }
            return acc
        }

        // The CS sends zlib data (protocol table, page 46/47); where the zlib stream starts is not
        // described there, so both offset 0 and offset 4 (after a 4-byte length) are tried, otherwise
        // the bytes are taken as plain text (MS2).
        fun decode(raw: ByteArray): Pair<String?, String> {
            for (offset in listOf(0, 4)) {
                if (raw.size > offset + 1 && isZlibHeader(raw[offset], raw[offset + 1])) {
                    inflate(raw, offset)?.let { return String(it, Charsets.UTF_8) to "zlib ab Byte $offset" }
                }
            }
            return if (raw.isNotEmpty() && raw.all { it == 0.toByte() || it >= 0x09 }) {
                String(stripMs2Spaces(raw), Charsets.UTF_8).trimEnd('\u0000') to "Klartext"
            } else {
                null to "nicht lesbar"
            }
        }

        // The MS2 starts every line on an 8-byte boundary and fills the rest of the frame after a newline
        // with spaces; they are dropped (GBert/railroad read-cs2-config.c, strip_ms2_spaces).
        fun stripMs2Spaces(raw: ByteArray): ByteArray {
            val out = ByteArrayOutputStream(raw.size)
            var newline = false
            for (i in raw.indices) {
                if (i % 8 != 0 && newline) continue
                newline = raw[i] == 0x0a.toByte()
                out.write(raw[i].toInt())
            }
            return out.toByteArray()
        }

        private fun isZlibHeader(cmf: Byte, flg: Byte): Boolean {
            val c = cmf.toInt() and 0xff
            val f = flg.toInt() and 0xff
            return c and 0x0f == 8 && ((c shl 8) or f) % 31 == 0
        }

        private fun inflate(raw: ByteArray, offset: Int): ByteArray? {
            val inflater = Inflater()
            return try {
                inflater.setInput(raw, offset, raw.size - offset)
                val out = ByteArrayOutputStream()
                val buffer = ByteArray(4096)
                while (!inflater.finished()) {
                    val n = inflater.inflate(buffer)
                    if (n == 0 && (inflater.needsInput() || inflater.needsDictionary())) break
                    out.write(buffer, 0, n)
                }
                out.toByteArray()
            } catch (exception: DataFormatException) {
                null
            } finally {
                inflater.end()
            }
        }
    }
}

// Minimal reader for the .cs2 text format (chapter 8): "[file]" header, section lines without dot,
// ".key=value" and "..key=value" entries. Enough to count sections and see which keys occur.
object Cs2Text {
    data class Section(val name: String, val entries: List<Pair<String, String>>)

    fun sections(text: String): List<Section> {
        val result = ArrayList<Section>()
        var name: String? = null
        var entries = ArrayList<Pair<String, String>>()
        for (rawLine in text.lineSequence()) {
            val line = rawLine.trim()
            if (line.isEmpty() || line.startsWith("[")) continue
            if (!line.startsWith(".")) {
                name?.let { result += Section(it, entries) }
                name = line
                entries = ArrayList()
                continue
            }
            val eq = line.indexOf('=')
            entries += if (eq < 0) line to "" else line.substring(0, eq) to line.substring(eq + 1)
        }
        name?.let { result += Section(it, entries) }
        return result
    }

    fun summary(text: String): String =
        sections(text).groupingBy { it.name }.eachCount().entries.joinToString(", ") { "${it.key} × ${it.value}" }
}
