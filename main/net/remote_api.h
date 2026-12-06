#pragma once
#include "esp_http_server.h"
esp_err_t remote_api_get(httpd_req_t *request);
esp_err_t remote_api_save(httpd_req_t *request);
