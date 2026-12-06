#include "net/remote_api.h"
#include "net/remote.h"
#include "cJSON.h"
#include <cstring>
esp_err_t remote_api_get(httpd_req_t *r){
    RemoteConfig config;remote_get(&config);
    cJSON *root=cJSON_CreateObject();cJSON_AddBoolToObject(root,"enabled",config.enabled);
    cJSON_AddStringToObject(root,"uri",config.uri);cJSON_AddStringToObject(root,"username",config.username);cJSON_AddStringToObject(root,"device",config.device);
    cJSON_AddBoolToObject(root,"password_set",config.password[0]!=0);
    char *json=cJSON_PrintUnformatted(root);cJSON_Delete(root);
    if(!json)return httpd_resp_send_err(r,HTTPD_500_INTERNAL_SERVER_ERROR,"Khong du bo nho");
    httpd_resp_set_type(r,"application/json; charset=utf-8");httpd_resp_set_hdr(r,"Cache-Control","no-store");
    esp_err_t error=httpd_resp_sendstr(r,json);cJSON_free(json);return error;
}
esp_err_t remote_api_save(httpd_req_t *r){
    if(r->content_len<=0||r->content_len>768)return httpd_resp_send_err(r,HTTPD_400_BAD_REQUEST,"Cau hinh qua dai");
    char body[769];int length=0;
    while(length<r->content_len){int count=httpd_req_recv(r,body+length,r->content_len-length);if(count<=0)return ESP_FAIL;length+=count;}body[length]=0;
    cJSON *root=cJSON_Parse(body),*enabled=cJSON_GetObjectItemCaseSensitive(root,"enabled");
    RemoteConfig old={},next={};remote_get(&old);next.version=1;
    bool valid=cJSON_IsBool(enabled);next.enabled=cJSON_IsTrue(enabled);
    const char *names[]={"uri","username","password","device"};char *targets[]={next.uri,next.username,next.password,next.device};
    const size_t sizes[]={sizeof(next.uri),sizeof(next.username),sizeof(next.password),sizeof(next.device)};
    for(int i=0;i<4;++i){cJSON *item=cJSON_GetObjectItemCaseSensitive(root,names[i]);if(!cJSON_IsString(item)||strlen(item->valuestring)>=sizes[i])valid=false;else strcpy(targets[i],item->valuestring);}
    cJSON_Delete(root);
    if(!next.password[0]&&strcmp(old.uri,next.uri)==0&&strcmp(old.username,next.username)==0)strcpy(next.password,old.password);
    if(!valid||!remote_store(next))return httpd_resp_send_err(r,HTTPD_400_BAD_REQUEST,"Dung wss:// hoac mqtts://; can user, mat khau va device ID (chu/so/-/_). Doi host/user phai nhap lai mat khau.");
    httpd_resp_set_type(r,"text/plain; charset=utf-8");
    return httpd_resp_sendstr(r,next.enabled?"Đã bật MQTT. ESP giữ Wi-Fi để nhận lịch lời chúc; giờ vẫn đồng bộ mỗi ngày.":"Đã tắt MQTT. Đồng hồ trở về chế độ Wi-Fi tiết kiệm điện.");
}
