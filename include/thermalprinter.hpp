#pragma once
#include "socketservice.hpp"
#include "escpos.hpp"
#include <string>
#include <functional>

/**
 * ThermalPrinter — High-level wrapper di atas SocketService + EscPos
 *
 * Mengimplementasikan fluent/builder pattern sehingga bisa di-chain:
 *   printer.init()
 *          .align(Center)
 *          .bold(true).println("TOKO HYLMI").bold(false)
 *          .separator()
 *          .cut();
 */

namespace PrinterThermal {

class ThermalPrinter {
private:
    SocketService& socket_;
    std::vector<uint8_t> buffer_;

    // Flush buffer ke printer
    void flush() {
        if (!buffer_.empty()) {
            socket_.sendData(buffer_);
            buffer_.clear();
        }
    }

    // Tambah bytes ke buffer
    ThermalPrinter& push(const std::vector<uint8_t>& bytes) {
        EscPos::append(buffer_, bytes);
        return *this;
    }

public:
    explicit ThermalPrinter(SocketService& socket) : socket_(socket) {}

    // ── Lifecycle ────────────────────────────────────────────────────────────

    // Initialize printer (kirim ESC @)
    ThermalPrinter& init() {
        return push(EscPos::init());
    }

    // Kirim semua buffered bytes ke printer sekarang
    ThermalPrinter& send() {
        flush();
        return *this;
    }

    // ── Text ─────────────────────────────────────────────────────────────────

    ThermalPrinter& print(const std::string& s) {
        return push(EscPos::text(s));
    }

    ThermalPrinter& println(const std::string& s = "") {
        return push(EscPos::println(s));
    }

    // ── Formatting ───────────────────────────────────────────────────────────

    ThermalPrinter& bold(bool on) {
        return push(EscPos::bold(on));
    }

    ThermalPrinter& underline(uint8_t thickness = 1) {
        return push(EscPos::underline(thickness));
    }

    ThermalPrinter& doubleStrike(bool on) {
        return push(EscPos::doubleStrike(on));
    }

    ThermalPrinter& align(EscPos::Align a) {
        return push(EscPos::align(a));
    }

    ThermalPrinter& alignLeft()   { return align(EscPos::Align::LEFT);   }
    ThermalPrinter& alignCenter() { return align(EscPos::Align::CENTER); }
    ThermalPrinter& alignRight()  { return align(EscPos::Align::RIGHT);  }

    // fontSize(2,2) = double width + double height
    ThermalPrinter& fontSize(uint8_t w, uint8_t h) {
        return push(EscPos::fontSize(w, h));
    }

    ThermalPrinter& fontSizeNormal() {
        return push(EscPos::fontSizeNormal());
    }

    // ── Paper ─────────────────────────────────────────────────────────────────

    ThermalPrinter& feed(uint8_t lines = 1) {
        return push(EscPos::feedLines(lines));
    }

    ThermalPrinter& feedDots(uint8_t dots) {
        return push(EscPos::feedDots(dots));
    }

    // Print garis pemisah (default: 32 karakter '-')
    ThermalPrinter& separator(uint8_t width = 32, char ch = '-') {
        return push(EscPos::separator(width, ch));
    }

    ThermalPrinter& cutFull() {
        push(EscPos::cutFull());
        return send();
    }

    ThermalPrinter& cutPartial() {
        push(EscPos::cutPartial());
        return send();
    }

    // Feed N lines lalu cut — paling umum dipakai di akhir struk
    ThermalPrinter& cut(uint8_t feedLines = 4) {
        push(EscPos::feedAndCut(feedLines));
        return send();
    }

    // ── Barcode / QR ─────────────────────────────────────────────────────────

    ThermalPrinter& qrCode(const std::string& data, uint8_t size = 4) {
        return push(EscPos::qrCode(data, size));
    }

    ThermalPrinter& barcode128(const std::string& data, uint8_t height = 80) {
        return push(EscPos::barcode128(data, height));
    }

    // ── Cash Drawer / Relay ───────────────────────────────────────────────────

    // Single short pulse (default, untuk laci standar)
    ThermalPrinter& openDrawer(uint8_t pin = 0) {
        push(EscPos::openDrawer(pin));
        return send();
    }

    // Trigger relay dengan durasi custom (ms) — untuk relay NO/COM
    // Default 1500ms, pin 2. Relay akan short selama ~durationMs.
    // Contoh: triggerRelay(2000) → relay nyambung ~2 detik
    ThermalPrinter& triggerRelay(uint32_t durationMs = 1500, uint8_t pin = 0) {
        push(EscPos::triggerRelay(durationMs, pin));
        return send();
    }

    // ── Helpers ───────────────────────────────────────────────────────────────

    // Print dua kolom: kiri & kanan dalam 1 baris
    // contoh: row("Nasi Goreng", "Rp 15.000")
    ThermalPrinter& row(const std::string& left, const std::string& right,
                        uint8_t totalWidth = 32) {
        int padding = totalWidth - static_cast<int>(left.size())
                                 - static_cast<int>(right.size());
        std::string line = left;
        if (padding > 0) line.append(padding, ' ');
        line += right;
        return println(line);
    }
};

} // namespace PrinterThermal
