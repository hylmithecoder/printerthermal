#pragma once
#include <vector>
#include <string>
#include <cstdint>

/**
 * ESC/POS Low-Level Byte Command Definitions
 * Compatible with: Epson TM series, SNBC, Xprinter, Sewoo, dan thermal printer
 * umum yang menggunakan protokol ESC/POS via TCP port 9100.
 *
 * Referensi: Epson ESC/POS Command Reference
 */

namespace PrinterThermal {
namespace EscPos {

// ── Control Characters ────────────────────────────────────────────────────────
constexpr uint8_t NUL = 0x00;  // Null
constexpr uint8_t HT  = 0x09;  // Horizontal Tab
constexpr uint8_t LF  = 0x0A;  // Line Feed (print & feed 1 line)
constexpr uint8_t FF  = 0x0C;  // Form Feed
constexpr uint8_t CR  = 0x0D;  // Carriage Return
constexpr uint8_t ESC = 0x1B;  // Escape
constexpr uint8_t GS  = 0x1D;  // Group Separator
constexpr uint8_t DLE = 0x10;  // Data Link Escape

// ── Printer Initialization ────────────────────────────────────────────────────
// ESC @ — Initialize Printer (reset semua settings ke default)
inline std::vector<uint8_t> init() {
    return { ESC, 0x40 };
}

// ── Text Alignment ─────────────────────────────────────────────────────────────
// ESC a n  (n: 0=left, 1=center, 2=right)
enum class Align : uint8_t { LEFT = 0, CENTER = 1, RIGHT = 2 };

inline std::vector<uint8_t> align(Align a) {
    return { ESC, 0x61, static_cast<uint8_t>(a) };
}

// ── Font Style ─────────────────────────────────────────────────────────────────
// ESC E n  — Bold (n: 0=off, 1=on)
inline std::vector<uint8_t> bold(bool on) {
    return { ESC, 0x45, on ? uint8_t(1) : uint8_t(0) };
}

// ESC - n  — Underline (n: 0=off, 1=1dot, 2=2dot)
inline std::vector<uint8_t> underline(uint8_t thickness = 1) {
    return { ESC, 0x2D, thickness };
}

// ESC G n  — Double Strike (n: 0=off, 1=on)
inline std::vector<uint8_t> doubleStrike(bool on) {
    return { ESC, 0x47, on ? uint8_t(1) : uint8_t(0) };
}

// ESC ! n  — Select Print Mode (bit field)
//   bit 0: font B (smaller), bit 3: bold, bit 4: double height, bit 5: double width, bit 7: underline
inline std::vector<uint8_t> printMode(uint8_t mode) {
    return { ESC, 0x21, mode };
}

// ── Font Size ─────────────────────────────────────────────────────────────────
// GS ! n  — Character size
// n = (width_multiplier-1) << 4 | (height_multiplier-1)
// contoh: 2x2 = 0x11, 1x2 = 0x01, 2x1 = 0x10
inline std::vector<uint8_t> fontSize(uint8_t widthMul, uint8_t heightMul) {
    // width & height multiplier: 1..8
    uint8_t w = (widthMul  - 1) & 0x07;
    uint8_t h = (heightMul - 1) & 0x07;
    return { GS, 0x21, static_cast<uint8_t>((w << 4) | h) };
}

// Reset ke font size normal (1x1)
inline std::vector<uint8_t> fontSizeNormal() {
    return fontSize(1, 1);
}

// ── Paper Feed ────────────────────────────────────────────────────────────────
// LF — Feed 1 line
inline std::vector<uint8_t> feedLine(uint8_t n = 1) {
    std::vector<uint8_t> out;
    for (uint8_t i = 0; i < n; i++) out.push_back(LF);
    return out;
}

// ESC d n — Feed n lines
inline std::vector<uint8_t> feedLines(uint8_t n) {
    return { ESC, 0x64, n };
}

// ESC J n — Feed n dots (1 dot ≈ 0.125mm pada 203 DPI)
inline std::vector<uint8_t> feedDots(uint8_t dots) {
    return { ESC, 0x4A, dots };
}

// ── Paper Cut ────────────────────────────────────────────────────────────────
// GS V m  — Cut paper
// m=0: full cut, m=1: partial cut (lebih umum)
// GS V 66 n — Feed n lines lalu cut
inline std::vector<uint8_t> cutFull() {
    return { GS, 0x56, 0x00 };
}

inline std::vector<uint8_t> cutPartial() {
    return { GS, 0x56, 0x01 };
}

// Feed n lines lalu cut partial (GS V 66 n)
inline std::vector<uint8_t> feedAndCut(uint8_t feedLines = 4) {
    return { GS, 0x56, 0x42, feedLines };
}

// ── Horizontal Line (manual dengan karakter '-') ─────────────────────────────
inline std::vector<uint8_t> separator(uint8_t width = 32, char ch = '-') {
    std::vector<uint8_t> out(width, static_cast<uint8_t>(ch));
    out.push_back(LF);
    return out;
}

// ── Text Helpers ──────────────────────────────────────────────────────────────
inline std::vector<uint8_t> text(const std::string& s) {
    return std::vector<uint8_t>(s.begin(), s.end());
}

inline std::vector<uint8_t> println(const std::string& s) {
    std::vector<uint8_t> out = text(s);
    out.push_back(LF);
    return out;
}

// ── Cash Drawer / Relay ───────────────────────────────────────────────────────
// ESC p m t1 t2
//   m  : pin (0 = pin 2, 1 = pin 5)
//   t1 : on-time  = t1 × 2ms  (max 255 → 510ms per pulse)
//   t2 : off-time = t2 × 2ms  (min 1  →   2ms gap antar pulse)
//
// Satu ESC p hanya bisa short relay max 510ms.
// Untuk durasi lebih panjang, chain beberapa pulse dengan off-gap minimal.
//
// triggerRelay(durationMs, pin):
//   Hitung berapa pulse dibutuhkan, tiap pulse on=510ms, off=2ms.
//   Relay akan nyaris tersambung terus selama ~durationMs.
//
// Contoh: triggerRelay(1500) → 3 pulse × (510ms on + 2ms off) ≈ 1536ms

inline std::vector<uint8_t> openDrawer(uint8_t pin = 0) {
    // Single short pulse (default lama: 50ms on, 500ms off)
    return { ESC, 0x70, pin, 0x19, 0xFA };
}

inline std::vector<uint8_t> triggerRelay(uint32_t durationMs, uint8_t pin = 0) {
    constexpr uint32_t MAX_ON_MS  = 510;  // t1=0xFF → 255×2ms
    constexpr uint8_t  T1_MAX     = 0xFF; // on-time  max per pulse
    constexpr uint8_t  T2_MIN     = 0x01; // off-time min = 2ms (hampir seamless)

    std::vector<uint8_t> out;

    if (durationMs == 0) return out;

    // Berapa pulse penuh @510ms yang dibutuhkan
    uint32_t fullPulses   = durationMs / MAX_ON_MS;
    uint32_t remainderMs  = durationMs % MAX_ON_MS;

    // Pulse penuh (masing-masing 510ms on, 2ms off)
    for (uint32_t i = 0; i < fullPulses; i++) {
        out.insert(out.end(), { ESC, 0x70, pin, T1_MAX, T2_MIN });
    }

    // Sisa durasi (misal 1500ms: 2 full + 480ms sisa)
    if (remainderMs > 0) {
        // t1 = ceil(remainderMs / 2), capped at 0xFF
        uint8_t t1 = static_cast<uint8_t>(
            std::min((remainderMs + 1) / 2, static_cast<uint32_t>(0xFF))
        );
        out.insert(out.end(), { ESC, 0x70, pin, t1, T2_MIN });
    }

    return out;
}

// ── QR Code ───────────────────────────────────────────────────────────────────
// GS ( k — QR Code (model 2, error correction L, size 4)
inline std::vector<uint8_t> qrCode(const std::string& data, uint8_t size = 4) {
    std::vector<uint8_t> out;
    uint16_t dataLen = static_cast<uint16_t>(data.size() + 3);
    uint8_t pL = dataLen & 0xFF;
    uint8_t pH = (dataLen >> 8) & 0xFF;

    // Select model 2
    out.insert(out.end(), { GS, 0x28, 0x6B, 0x04, 0x00, 0x31, 0x41, 0x32, 0x00 });
    // Set size
    out.insert(out.end(), { GS, 0x28, 0x6B, 0x03, 0x00, 0x31, 0x43, size });
    // Error correction level L
    out.insert(out.end(), { GS, 0x28, 0x6B, 0x03, 0x00, 0x31, 0x45, 0x30 });
    // Store data
    out.insert(out.end(), { GS, 0x28, 0x6B, pL, pH, 0x31, 0x50, 0x30 });
    out.insert(out.end(), data.begin(), data.end());
    // Print
    out.insert(out.end(), { GS, 0x28, 0x6B, 0x03, 0x00, 0x31, 0x51, 0x30 });

    return out;
}

// ── Barcode (Code128) ─────────────────────────────────────────────────────────
// GS k m d1..dk NUL
// m=73 untuk Code128
inline std::vector<uint8_t> barcode128(const std::string& data, uint8_t height = 80) {
    std::vector<uint8_t> out;
    // Set barcode height: GS h n
    out.insert(out.end(), { GS, 0x68, height });
    // HRI below barcode: GS H 2
    out.insert(out.end(), { GS, 0x48, 0x02 });
    // Print Code128: GS k 73 len data
    out.insert(out.end(), { GS, 0x6B, 0x49, static_cast<uint8_t>(data.size()) });
    out.insert(out.end(), data.begin(), data.end());
    return out;
}

// ── Utility: Append vectors ───────────────────────────────────────────────────
inline std::vector<uint8_t>& append(std::vector<uint8_t>& dst,
                                     const std::vector<uint8_t>& src) {
    dst.insert(dst.end(), src.begin(), src.end());
    return dst;
}

} // namespace EscPos
} // namespace PrinterThermal
