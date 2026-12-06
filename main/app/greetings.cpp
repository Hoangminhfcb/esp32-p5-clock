#include "app/greetings.h"
#include "app/greeting_schedule.h"
#include "gfx/text.h"
#include "config/app_config.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "nvs.h"
#include "esp_log.h"
#include <cstdio>
#include <cstring>
#include <cstdlib>
static SemaphoreHandle_t s_mutex;
static GreetingSchedule s_schedule={};
static uint32_t s_revision=1;
static GreetingSequence s_sequence;
static char s_day[11]={};
void greetings_init() {
    s_mutex=xSemaphoreCreateMutex();configASSERT(s_mutex);
    nvs_handle_t handle;
    if(nvs_open("greetings",NVS_READONLY,&handle)==ESP_OK){
        size_t length=0;
        if(nvs_get_blob(handle,"schedule",nullptr,&length)==ESP_OK&&length>1&&length<=8193){
            char *json=static_cast<char*>(malloc(length));
            if(json){if(nvs_get_blob(handle,"schedule",json,&length)==ESP_OK&&(json[length-1]!=0||!greeting_schedule_parse(json,length-1,&s_schedule)))memset(&s_schedule,0,sizeof(s_schedule));free(json);}
        }
        nvs_close(handle);
    }
}
bool greetings_update(const char *json,size_t length) {
    GreetingSchedule *next=static_cast<GreetingSchedule*>(calloc(1,sizeof(GreetingSchedule)));
    if(!next)return false;
    bool valid=greeting_schedule_parse(json,length,next);
    if(valid){
        xSemaphoreTake(s_mutex,portMAX_DELAY);
        bool changed=memcmp(&s_schedule,next,sizeof(*next))!=0;
        if(changed){
            nvs_handle_t handle;esp_err_t err=nvs_open("greetings",NVS_READWRITE,&handle);
            if(err==ESP_OK){char *copy=static_cast<char*>(malloc(length+1));if(copy){memcpy(copy,json,length);copy[length]=0;err=nvs_set_blob(handle,"schedule",copy,length+1);free(copy);}else err=ESP_ERR_NO_MEM;if(err==ESP_OK)err=nvs_commit(handle);nvs_close(handle);}
            valid=err==ESP_OK;
            if(valid){s_schedule=*next;++s_revision;ESP_LOGI("greetings","Da luu %d ngay",s_schedule.count);}
            else ESP_LOGE("greetings","Luu lich: %s",esp_err_to_name(err));
        }
        xSemaphoreGive(s_mutex);
    }
    free(next);return valid;
}
bool greetings_render(const tm &local,uint64_t uptime_ms) {
    char date[11];snprintf(date,sizeof(date),"%04u-%02u-%02u",static_cast<unsigned>((local.tm_year+1900)%10000),static_cast<unsigned>((local.tm_mon+1)%100),static_cast<unsigned>(local.tm_mday%100));
    char message[GREETING_BYTES]={};uint64_t elapsed=0;int duration=10;
    xSemaphoreTake(s_mutex,portMAX_DELAY);
    if(strcmp(s_day,date)!=0){strcpy(s_day,date);s_sequence.reset();}
    const GreetingDay *selected=nullptr;
    for(int i=0;i<s_schedule.count;++i)if(strcmp(s_schedule.days[i].date,date)==0){selected=&s_schedule.days[i];break;}
    if(selected){
        int index=s_sequence.select(local.tm_hour*60+local.tm_min,s_revision,selected->count,uptime_ms,selected->duration);
        if(index>=0){strcpy(message,selected->messages[index]);duration=selected->duration;elapsed=uptime_ms-s_sequence.started;}
    } else s_sequence.reset();
    xSemaphoreGive(s_mutex);
    if(!message[0])return false;
    const Font *font=font_get(0,16);auto metrics=text_measure(font,message);
    if(metrics.height>PANEL_H){font=font_get(0,12);metrics=text_measure(font,message);}
    int x_q8=(PANEL_W-metrics.width)*128;
    if(metrics.width>PANEL_W)x_q8=PANEL_W*256-static_cast<int>(elapsed*(metrics.width+PANEL_W)*256/(duration*1000));
    const Paint paint={FX_SOLID,hue_to_rgb(static_cast<uint8_t>(uptime_ms/250)),0};
    text_draw_smooth(x_q8,(PANEL_H-metrics.height)/2,font,message,paint,metrics.top);
    return true;
}
