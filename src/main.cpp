/**
 * main.cpp — Demo print struk thermal printer via ESC/POS over TCP
 *
 * Target : 10.10.1.197:9100
 * Protocol: ESC/POS (raw bytes over TCP)
 *
 * Build:
 *   cd build && cmake .. && make && ./PrinterThermalLib
 */

#include <iostream>
#include <ctime>
#include "../include/socketservice.hpp"
#include "../include/thermalprinter.hpp"
#include "escpos.hpp"

using namespace PrinterThermal;
using namespace PrinterThermal::EscPos;

const uint8_t PAPER_WIDTH = 48;  // karakter per baris (80mm paper)
// Durasi relay short dalam milidetik
const uint32_t RELAY_DURATION_MS = 1500;  // ganti 1000/

// Helper: format harga ke "Rp XX.XXX"
std::string formatRp(long amount) {
    std::string s = std::to_string(amount);
    std::string result;
    int count = 0;
    for (int i = static_cast<int>(s.size()) - 1; i >= 0; i--) {
        if (count > 0 && count % 3 == 0) result = "." + result;
        result = s[i] + result;
        count++;
    }
    return "Rp " + result;
}

// Helper: timestamp sekarang
std::string getTimestamp() {
    std::time_t now = std::time(nullptr);
    char buf[32];
    std::strftime(buf, sizeof(buf), "%d/%m/%Y  %H:%M:%S", std::localtime(&now));
    return std::string(buf);
}

void tryPrint(ThermalPrinter &p){
    // ── MULAI PRINT STRUK ────────────────────────────────────────────────
    p.init();                                   // ESC @  reset printer

    // ── HEADER ──────────────────────────────────────────────────────────
    p.alignCenter()
        .fontSize(2, 2)                            // double width + height
        .bold(true)
        .println("TOKO HYLMI")
        .bold(false)
        .fontSizeNormal()
        .println("Jl. Sudirman No.12, Medan")
        .println("Telp: 0821-1234-5678")
        .separator(PAPER_WIDTH)

    // ── INFO TRANSAKSI ───────────────────────────────────────────────────
        .alignLeft()
        .println("No  : INV-20240503-001")
        .println("Tgl : " + getTimestamp())
        .println("Kasir: Hylmi Aulia")
        .separator(PAPER_WIDTH)

    // ── DAFTAR ITEM ──────────────────────────────────────────────────────
        .println("ITEM")
        .separator(PAPER_WIDTH, '=')

        .row("Nasi Goreng Spesial", "x2",     PAPER_WIDTH)
        .alignRight().println(formatRp(30000)).alignLeft()

        .row("Ayam Bakar", "x1",              PAPER_WIDTH)
        .alignRight().println(formatRp(25000)).alignLeft()

        .row("Es Teh Manis", "x3",            PAPER_WIDTH)
        .alignRight().println(formatRp(9000)).alignLeft()

        .row("Kerupuk", "x1",                 PAPER_WIDTH)
        .alignRight().println(formatRp(3000)).alignLeft()

        .separator(PAPER_WIDTH, '=')

    // ── SUBTOTAL & TOTAL ─────────────────────────────────────────────────
        .row("Subtotal",  formatRp(67000),    PAPER_WIDTH)
        .row("Diskon 5%", "-" + formatRp(3350), PAPER_WIDTH)
        .separator(PAPER_WIDTH)
        .bold(true)
        .row("TOTAL",     formatRp(63650),    PAPER_WIDTH)
        .bold(false)
        .println()
        .row("Bayar",     formatRp(100000),   PAPER_WIDTH)
        .row("Kembalian", formatRp(36350),    PAPER_WIDTH)
        .separator(PAPER_WIDTH)

    // ── QR CODE ──────────────────────────────────────────────────────────
        .alignCenter()
        .println("Scan untuk e-receipt:")
        .qrCode("https://tokohylmi.id/invoice/INV-20240503-001", 4)
        .feed(1)

    // ── FOOTER ───────────────────────────────────────────────────────────
        .println("Terima kasih telah berbelanja!")
        .println("www.tokohylmi.id")
        .feed(1)

    // ── CUT ──────────────────────────────────────────────────────────────
        .feed(4)
        .cutPartial();                             // feed 4 baris lalu cut

    std::cout << "[INFO] Struk berhasil dikirim ke printer.\n";
}

void openDrawer(ThermalPrinter &p){
    p.openDrawer(0);
    std::cout << "[INFO] Cash drawer command sent!\n";
}

void testRelay(ThermalPrinter &p){
    std::cout << "[INFO] Triggering relay for " << RELAY_DURATION_MS << "ms...\n";
    p.triggerRelay(RELAY_DURATION_MS, 0);  // pin 2, 
}

int main() {
    const std::string PRINTER_IP   = "10.10.1.197";
    const int         PRINTER_PORT = 9100;

    try {
        // ── Koneksi ke printer ───────────────────────────────────────────────
        std::cout << "[INFO] Connecting to " << PRINTER_IP
                  << ":" << PRINTER_PORT << " ...\n";

        SocketService socket(PRINTER_IP, PRINTER_PORT);
        socket.connectToPrinter();
        std::cout << "[INFO] Connected.\n";

        ThermalPrinter printer(socket);
        // openDrawer(printer);
        // testRelay(printer)
        tryPrint(printer);
        
    } catch (const std::runtime_error& e) {
        std::cerr << "[ERROR] " << e.what() << "\n";
        return 1;
    }

    return 0;
}
