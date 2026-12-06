#pragma once
#include <stdint.h>
#include <stddef.h>
#include <time.h>
void greetings_init();
bool greetings_update(const char *json,size_t length);
// Nếu có lời chúc, vẽ thay toàn bộ đồng hồ; không tự clear/present panel.
bool greetings_render(const tm &local,uint64_t uptime_ms);
