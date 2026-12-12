// =====================================================================
//  P5 HUB75 64x32 + ESP32  |  ESP-IDF + ESP32-HUB75-MatrixPanel-DMA
//
//  Thứ tự khởi động:
//    NVS -> ghép nối + cài đặt -> panel -> (test) -> WiFi -> ESP-NOW -> web -> task vẽ panel
//
//  Kiến trúc & cấu trúc thư mục: xem README.md và docs/architecture.md
// =====================================================================
#include "nvs_flash.h"
#include "esp_timer.h"

#include "config/app_config.h"
#include "hal/panel.h"
#include "app/settings.h"
#include "app/profiles.h"
#include "app/slideshow.h"
#include "net/dns_server.h"
#include "app/notice.h"
#include "app/display_task.h"
#include "app/link_state.h"
#include "net/wifi.h"
#include "net/web_server.h"
#include "net/link.h"
#include "tests/panel_tests.h"

static void nvs_setup(void)
{
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        err = nvs_flash_init();
    }
    ESP_ERROR_CHECK(err);
}

// Sau lời chào: hiện tên WiFi của mạch (mỗi mạch 1 tên khác nhau)
static void show_ssid(void *) { notice_show(link_ap_ssid(), SHOW_SSID_MS); }

static void schedule_show_ssid(uint32_t after_ms)
{
    if (SHOW_SSID_MS == 0) return;
    const esp_timer_create_args_t a = { .callback = show_ssid, .arg = nullptr, .dispatch_method = ESP_TIMER_TASK,
                                        .name = "ssid", .skip_unhandled_events = true };
    esp_timer_handle_t t;
    if (esp_timer_create(&a, &t) == ESP_OK) esp_timer_start_once(t, (uint64_t)after_ms * 1000);
}

extern "C" void app_main(void)
{
    nvs_setup();
    notice_init();
    link_state_init();          // vai trò: riêng / master / slave (nhớ trong NVS)
    settings_init();
    profiles_init();
    slideshow_init();
    panel_init();

#ifdef RUN_STARTUP_TESTS
    tests_run_startup();
#endif

    wifi_start();
    link_start();
    const bool slave = link_role() == LINK_SLAVE;
    if (!slave) { dns_server_start(); web_server_start(); }                  // slave không phát WiFi -> không cần web

    notice_show(BOOT_MESSAGE, BOOT_MESSAGE_MS);     // lời chào lúc khởi động
    if (!slave) schedule_show_ssid(BOOT_MESSAGE[0] ? BOOT_MESSAGE_MS : 0);
    display_task_start();
}
