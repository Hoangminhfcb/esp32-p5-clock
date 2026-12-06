#pragma once
#include <stdint.h>
struct RemoteConfig { uint32_t version; bool enabled; char uri[192],username[64],password[128],device[33]; };
void remote_init();
void remote_get(RemoteConfig *out);
bool remote_store(const RemoteConfig &config);
bool remote_enabled();
// Gọi chỉ từ tác vụ mạng; TLS/MQTT chỉ bắt đầu khi có giờ hợp lệ và địa chỉ IP.
void remote_tick(bool online);
