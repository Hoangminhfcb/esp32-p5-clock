idf_component_register(
    SRCS "main.cpp" "hal/panel.cpp" "hal/button.cpp"
         "gfx/clock_face.cpp" "gfx/color.cpp"
         "gfx/font.cpp" "gfx/utf8.cpp" "gfx/text.cpp" "gfx/fonts/fonts.cpp"
         "app/clock.cpp" "app/clock_palette.cpp" "app/lunar.cpp"
         "app/greeting_schedule.cpp" "app/greetings.cpp" "net/remote.cpp" "net/remote_api.cpp"
    INCLUDE_DIRS "."
    EMBED_TXTFILES "net/www/clock.html"
    REQUIRES mqtt mbedtls nvs_flash esp_wifi esp_event esp_netif esp_http_server esp_timer json driver ESP32-HUB75-MatrixPanel-DMA
)
