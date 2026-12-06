#include "app/greeting_schedule.h"
#include "cJSON.h"
#include <cstring>
#include <cctype>
bool greeting_date_valid(const char *s) {
    if(!s||strlen(s)!=10||s[4]!='-'||s[7]!='-')return false;
    for(int i=0;i<10;++i)if(i!=4&&i!=7&&!isdigit(static_cast<unsigned char>(s[i])))return false;
    int y=(s[0]-'0')*1000+(s[1]-'0')*100+(s[2]-'0')*10+s[3]-'0';
    int m=(s[5]-'0')*10+s[6]-'0',d=(s[8]-'0')*10+s[9]-'0';
    if(y<2000||y>2099||m<1||m>12)return false;
    static const int days[]={31,28,31,30,31,30,31,31,30,31,30,31};
    return d>=1&&d<=days[m-1]+(m==2&&y%4==0);
}
bool greeting_schedule_parse(const char *json,size_t length,GreetingSchedule *out) {
    if(!json||length==0||length>8192||memchr(json,0,length))return false;
    const char *end=nullptr;
    cJSON *root=cJSON_ParseWithLengthOpts(json,length,&end,false);
    if(!root)return false;
    while(end<json+length&&isspace(static_cast<unsigned char>(*end)))++end;
    bool valid=end==json+length;
    cJSON *version=cJSON_GetObjectItemCaseSensitive(root,"version"),*events=cJSON_GetObjectItemCaseSensitive(root,"events");
    valid=valid&&cJSON_IsNumber(version)&&version->valuedouble==1&&cJSON_IsArray(events)&&cJSON_GetArraySize(events)<=GREETING_DATES;
    memset(out,0,sizeof(*out));out->version=1;
    if(valid)for(int i=0;i<cJSON_GetArraySize(events)&&valid;++i) {
        cJSON *event=cJSON_GetArrayItem(events,i),*date=cJSON_GetObjectItemCaseSensitive(event,"date"),*messages=cJSON_GetObjectItemCaseSensitive(event,"messages"),*duration=cJSON_GetObjectItemCaseSensitive(event,"duration_s");
        valid=cJSON_IsString(date)&&greeting_date_valid(date->valuestring)&&cJSON_IsArray(messages)&&cJSON_GetArraySize(messages)>=1&&cJSON_GetArraySize(messages)<=GREETING_MESSAGES;
        int seconds=10;
        if(duration){valid=valid&&cJSON_IsNumber(duration)&&duration->valuedouble>=5&&duration->valuedouble<=30&&duration->valuedouble==duration->valueint;seconds=duration->valueint;}
        if(!valid)break;
        for(int j=0;j<i;++j)if(strcmp(out->days[j].date,date->valuestring)==0)valid=false;
        GreetingDay &day=out->days[i];strcpy(day.date,date->valuestring);day.duration=seconds;
        for(int j=0;j<cJSON_GetArraySize(messages)&&valid;++j) {
            cJSON *item=cJSON_GetArrayItem(messages,j);
            valid=cJSON_IsString(item)&&strlen(item->valuestring)>0&&strlen(item->valuestring)<GREETING_BYTES;
            if(valid){
                for(const char *p=item->valuestring;*p;++p)if(static_cast<unsigned char>(*p)<32)valid=false;
                if(valid)strcpy(day.messages[j],item->valuestring);
            }
        }
        day.count=cJSON_GetArraySize(messages);++out->count;
    }
    cJSON_Delete(root);return valid;
}
