#include "app/greeting_schedule.h"
#include <cassert>
#include <cstring>
#include <cstdio>
static GreetingSchedule schedule;
static bool parse(const char *text){return greeting_schedule_parse(text,strlen(text),&schedule);}
int main(){
 assert(parse(R"({"version":1,"events":[{"date":"2026-12-25","messages":["Chúc mừng Giáng sinh!","An lành","Hạnh phúc"],"duration_s":10}]})"));
 assert(schedule.count==1&&schedule.days[0].count==3&&schedule.days[0].duration==10);
 assert(!parse(R"({"version":1,"events":[{"date":"2026-02-29","messages":["a"]}]})"));
 assert(greeting_date_valid("2028-02-29")&&!greeting_date_valid("2026-02-29"));
 assert(!parse(R"({"version":1,"events":[{"date":"2026-12-25","messages":["a"],"duration_s":true}]})"));
 assert(!parse(R"({"version":1,"events":[{"date":"2026-12-25","messages":["a"]},{"date":"2026-12-25","messages":["b"]}]})"));
 assert(!parse(R"({"version":1,"events":[]}garbage)"));
 assert(!parse(R"({"version":2,"events":[]})"));
 assert(parse(R"({"version":1,"events":[]})")&&schedule.count==0);
 GreetingSequence sequence;
 assert(sequence.select(100,1,3,0,10)==0);
 assert(sequence.select(100,1,3,9999,10)==0);
 assert(sequence.select(100,1,3,10000,10)==-1);
 assert(sequence.select(101,1,3,60000,10)==1);
 assert(sequence.select(102,1,3,120000,10)==2);
 assert(sequence.select(103,1,3,180000,10)==0);
 assert(sequence.select(103,1,3,190000,10)==-1); // Retained duplicate must not restart.
 assert(sequence.select(103,2,3,190001,10)==0); // Editing starts the new sequence.
 assert(sequence.select(104,2,0,200000,10)==-1);
 sequence.reset();assert(sequence.select(0,2,3,240000,10)==0);
 puts("Greeting tests passed: schema, leap dates, expiry window, rotation, edits and clear");
}
