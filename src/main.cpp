// Turns an ESP32 dev board into a USB <-> TTL serial bridge.
//
//   PC  <--USB--> [on-board USB-UART] <--UART0--> ESP32 <--UART2--> Target
//
// UART0 already goes to the board's USB-UART chip, so we just shuffle
// bytes between UART0 and UART2 in both directions.

#include <cstdint>
#include <cstring>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/uart.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "esp_err.h"

// ---- Config -----------------------------------------------------------------

// PC side. Keep at 115200 unless you also bump it in platformio.ini /
// whatever monitor you use.
#define PC_BAUD         115200

// Target side. Set this to whatever your device speaks.
// Common values: 9600, 115200, 230400, 460800, 500000, 921600, 1500000.
#define TARGET_BAUD     115200

#define BRIDGE_BUF_SIZE 1024

#define UART_PC         UART_NUM_0   // PC side (on-board USB-UART)
#define UART_TTL        UART_NUM_2   // TTL side (to the target)

#define TTL_TX_PIN      GPIO_NUM_17  // ESP32 TX2 -> target RX
#define TTL_RX_PIN      GPIO_NUM_16  // ESP32 RX2 <- target TX

// ---- Implementation ---------------------------------------------------------

namespace {

struct bridge_dir_t {
    uart_port_t from;
    uart_port_t to;
    const char *tag;
};

void configure_uart(uart_port_t port, int tx_pin, int rx_pin, int baud)
{
    uart_config_t cfg = {};
    cfg.baud_rate  = baud;
    cfg.data_bits  = UART_DATA_8_BITS;
    cfg.parity     = UART_PARITY_DISABLE;
    cfg.stop_bits  = UART_STOP_BITS_1;
    cfg.flow_ctrl  = UART_HW_FLOWCTRL_DISABLE;
    cfg.source_clk = UART_SCLK_DEFAULT;

    // IDF's console may already own UART0; kick it off first.
    uart_driver_delete(port);

    ESP_ERROR_CHECK(uart_driver_install(port,
                                        BRIDGE_BUF_SIZE * 2,
                                        BRIDGE_BUF_SIZE * 2,
                                        0, nullptr, 0));
    ESP_ERROR_CHECK(uart_param_config(port, &cfg));

    if (tx_pin >= 0 && rx_pin >= 0) {
        ESP_ERROR_CHECK(uart_set_pin(port, tx_pin, rx_pin,
                                     UART_PIN_NO_CHANGE,
                                     UART_PIN_NO_CHANGE));

        // Pull RX up so a disconnected/idle line doesn't look like noise.
        gpio_set_pull_mode(static_cast<gpio_num_t>(rx_pin),
                           GPIO_PULLUP_ONLY);
    }
}

void bridge_task(void *arg)
{
    auto *dir = static_cast<bridge_dir_t *>(arg);
    uint8_t buf[BRIDGE_BUF_SIZE];

    for (;;) {
        int n = uart_read_bytes(dir->from, buf, sizeof(buf), pdMS_TO_TICKS(20));
        if (n > 0) {
            uart_write_bytes(dir->to, reinterpret_cast<const char *>(buf), n);
        }
    }
}

} // namespace

extern "C" void app_main(void)
{
    // Don't let IDF logs bleed into the bridged stream.
    esp_log_level_set("*", ESP_LOG_NONE);

    configure_uart(UART_PC,  -1, -1, PC_BAUD);                     // default pins
    configure_uart(UART_TTL, TTL_TX_PIN, TTL_RX_PIN, TARGET_BAUD); // GPIO17 / GPIO16

    // Quick hello so you know the bridge actually came up after a reset.
    char banner[160];
    int len = snprintf(banner, sizeof(banner),
        "\r\n=== ESP32 UART BRIDGE READY ===\r\n"
        "  PC baud:     %d\r\n"
        "  Target baud: %d\r\n"
        "  Target RX -> ESP32 GPIO%d\r\n"
        "  Target TX <- ESP32 GPIO%d\r\n\r\n",
        PC_BAUD, TARGET_BAUD, TTL_TX_PIN, TTL_RX_PIN);
    uart_write_bytes(UART_PC, banner, len);

    static bridge_dir_t pc_to_ttl = { UART_PC,  UART_TTL, "pc->ttl" };
    static bridge_dir_t ttl_to_pc = { UART_TTL, UART_PC,  "ttl->pc" };

    xTaskCreate(bridge_task, "pc->ttl", 4096, &pc_to_ttl, 10, nullptr);
    xTaskCreate(bridge_task, "ttl->pc", 4096, &ttl_to_pc, 10, nullptr);
}
