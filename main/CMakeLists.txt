# Mỗi thư mục con là 1 lớp (layer) — xem docs/architecture.md
#   config/  hal/  gfx/  app/  net/  tests/
# #include luôn ghi kèm thư mục, ví dụ:  #include "gfx/text.h"

idf_component_register(
    SRCS
        "main.cpp"
        # hal — phần cứng
        "hal/panel.cpp"
        "hal/button.cpp"
        # gfx — đồ họa (font, chữ, màu)
        "gfx/font.cpp"
        "gfx/utf8.cpp"
        "gfx/color.cpp"
        "gfx/text.cpp"
        "gfx/fonts/fonts.cpp"
        # app — logic ứng dụng
        "app/settings.cpp"
        "app/settings_nvs.cpp"
        "app/profiles.cpp"
        "app/slideshow.cpp"
        "app/notice.cpp"
        "app/screen.cpp"
        "app/display_task.cpp"
        "app/link_state.cpp"
        # net — WiFi + web
        "net/wifi.cpp"
        "net/dns_server.cpp"
        "net/http_util.cpp"
        "net/web_api.cpp"
        "net/web_server.cpp"
        "net/link.cpp"
        # tests — test panel lúc khởi động
        "tests/panel_tests.cpp"
    REQUIRES esp_app_format nvs_flash esp_wifi esp_event esp_netif esp_http_server esp_timer json driver ESP32-HUB75-MatrixPanel-DMA
    INCLUDE_DIRS "."
    EMBED_TXTFILES
        "net/www/index.html"
        "net/www/style.css"
        "net/www/app.js"
)
