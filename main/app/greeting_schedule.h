#pragma once
#include <stdint.h>
#include <stddef.h>
constexpr int GREETING_DATES=8,GREETING_MESSAGES=4,GREETING_BYTES=192;
struct GreetingDay { char date[11]; uint8_t count,duration; char messages[GREETING_MESSAGES][GREETING_BYTES]; };
struct GreetingSchedule { uint32_t version; uint8_t count; GreetingDay days[GREETING_DATES]; };
struct GreetingSequence {
    int64_t minute=-1; uint32_t revision=0; int index=-1; uint64_t started=0;
    void reset(){minute=-1;index=-1;}
    int select(int64_t current_minute,uint32_t current_revision,int count,uint64_t now_ms,int duration) {
        if(count<=0){reset();return -1;}
        if(current_revision!=revision){revision=current_revision;reset();}
        if(current_minute!=minute){index=(minute<0||current_minute<minute)?0:(index+1)%count;minute=current_minute;started=now_ms;}
        return now_ms-started<static_cast<uint64_t>(duration)*1000?index:-1;
    }
};
// Chỉ nhận ngày Gregorian cụ thể YYYY-MM-DD (2000..2099).
bool greeting_date_valid(const char *date);
bool greeting_schedule_parse(const char *json,size_t length,GreetingSchedule *out);
