#include "net/remote.h"
#include "app/greetings.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "mqtt_client.h"
#include "esp_crt_bundle.h"
#include "esp_log.h"
#include "nvs.h"
#include <atomic>
#include <cstring>
#include <cstdlib>
#include <cstdio>
#include <cctype>
#if __has_include("config/remote_seed.h")
#include "config/remote_seed.h"
#endif
static SemaphoreHandle_t s_mutex;
static RemoteConfig s_config={};
static std::atomic<bool> s_enabled{false},s_dirty{false};
static esp_mqtt_client_handle_t s_client=nullptr;
static char s_topic[80];
static char *s_payload=nullptr;
static int s_received=0,s_expected=0;
static bool valid_config(const RemoteConfig &c){
    if(c.version!=1||!memchr(c.uri,0,sizeof(c.uri))||!memchr(c.username,0,sizeof(c.username))||!memchr(c.password,0,sizeof(c.password))||!memchr(c.device,0,sizeof(c.device)))return false;
    if(!c.enabled)return true;
    if((strncmp(c.uri,"wss://",6)!=0&&strncmp(c.uri,"mqtts://",8)!=0)||!c.username[0]||!c.password[0]||!c.device[0])return false;
    for(const char *p=c.uri;*p;++p)if(isspace(static_cast<unsigned char>(*p))||*p=='@'||*p=='#')return false;
    for(const char *p=c.device;*p;++p)if(!isalnum(static_cast<unsigned char>(*p))&&*p!='-'&&*p!='_')return false;
    return true;
}
void remote_init(){
    s_mutex=xSemaphoreCreateMutex();configASSERT(s_mutex);s_config.version=1;
    bool stored=false;
    nvs_handle_t handle;
    if(nvs_open("clock",NVS_READONLY,&handle)==ESP_OK){
        RemoteConfig loaded={};size_t size=sizeof(loaded);
        if(nvs_get_blob(handle,"remote",&loaded,&size)==ESP_OK&&size==sizeof(loaded)&&valid_config(loaded)){s_config=loaded;stored=true;}
        nvs_close(handle);
    }
    s_enabled=s_config.enabled;
#ifdef P5_REMOTE_SEED
    if(!stored){const RemoteConfig seed=P5_REMOTE_SEED;if(!remote_store(seed))ESP_LOGW("remote","Khong luu duoc cau hinh MQTT ban dau");}
#else
    (void)stored;
#endif
}
void remote_get(RemoteConfig *out){xSemaphoreTake(s_mutex,portMAX_DELAY);*out=s_config;xSemaphoreGive(s_mutex);}
bool remote_store(const RemoteConfig &config){
    if(!valid_config(config))return false;
    nvs_handle_t handle;esp_err_t error=nvs_open("clock",NVS_READWRITE,&handle);
    if(error==ESP_OK){error=nvs_set_blob(handle,"remote",&config,sizeof(config));if(error==ESP_OK)error=nvs_commit(handle);nvs_close(handle);}
    if(error!=ESP_OK)return false;
    xSemaphoreTake(s_mutex,portMAX_DELAY);s_config=config;xSemaphoreGive(s_mutex);
    s_enabled=config.enabled;s_dirty=true;return true;
}
bool remote_enabled(){return s_enabled.load();}
static void discard(){free(s_payload);s_payload=nullptr;s_received=s_expected=0;}
static void event(void *,esp_event_base_t,int32_t id,void *data){
    auto e=static_cast<esp_mqtt_event_handle_t>(data);
    if(id==MQTT_EVENT_CONNECTED){esp_mqtt_client_subscribe(s_client,s_topic,1);ESP_LOGI("remote","MQTT da ket noi");}
    else if(id==MQTT_EVENT_DISCONNECTED){discard();ESP_LOGW("remote","MQTT mat ket noi, tu thu lai");}
    else if(id==MQTT_EVENT_DATA){
        if(e->current_data_offset==0){
            discard();
            if(e->topic_len!=static_cast<int>(strlen(s_topic))||memcmp(e->topic,s_topic,e->topic_len)!=0||e->total_data_len<=0||e->total_data_len>8192)return;
            s_expected=e->total_data_len;s_payload=static_cast<char*>(malloc(s_expected+1));if(!s_payload){s_expected=0;return;}
        }
        if(!s_payload||e->current_data_offset!=s_received||e->total_data_len!=s_expected||e->data_len<0||s_received+e->data_len>s_expected){discard();return;}
        memcpy(s_payload+s_received,e->data,e->data_len);s_received+=e->data_len;
        if(s_received==s_expected){s_payload[s_received]=0;if(!greetings_update(s_payload,s_received))ESP_LOGW("remote","Bo qua lich loi chuc khong hop le");discard();}
    }
}
void remote_tick(bool online){
    const bool dirty=s_dirty.exchange(false);
    if(s_client&&(dirty||!online||!remote_enabled())){esp_mqtt_client_stop(s_client);esp_mqtt_client_destroy(s_client);s_client=nullptr;discard();}
    if(!s_client&&online&&remote_enabled()){
        RemoteConfig config;remote_get(&config);
        snprintf(s_topic,sizeof(s_topic),"p5/%s/schedule",config.device);
        esp_mqtt_client_config_t mqtt={};
        mqtt.broker.address.uri=config.uri;mqtt.broker.verification.crt_bundle_attach=esp_crt_bundle_attach;
        mqtt.credentials.username=config.username;mqtt.credentials.authentication.password=config.password;
        mqtt.credentials.client_id=config.device;mqtt.session.keepalive=30;mqtt.network.reconnect_timeout_ms=10000;
        mqtt.buffer.size=2048;mqtt.task.stack_size=6144;
        s_client=esp_mqtt_client_init(&mqtt);
        if(s_client){esp_mqtt_client_register_event(s_client,static_cast<esp_mqtt_event_id_t>(ESP_EVENT_ANY_ID),event,nullptr);if(esp_mqtt_client_start(s_client)!=ESP_OK){esp_mqtt_client_destroy(s_client);s_client=nullptr;}}
    }
}
