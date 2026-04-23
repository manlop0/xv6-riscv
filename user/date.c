#include "kernel/types.h"
#include "user/user.h"

#define SECONDS_PER_DAY 86400
#define SECONDS_PER_HOUR 3600
#define SECONDS_PER_MINUTE 60

int days_in_month[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};

int is_leap_year(int year) {
    return (year % 4 == 0 && (year % 100 != 0 || year % 400 == 0));
}

struct datetime {
    int year;
    int month;
    int day;
    int hour;
    int minute;
    int second;
    int ms;
};

void ns_to_datetime(long long ns, struct datetime *dt) {
    long long total_seconds = ns / 1000000000L;
    long long nanoseconds = ns % 1000000000L;

    if (nanoseconds < 0) {
        nanoseconds += 1000000000L;
        total_seconds -= 1;
    }

    int days = total_seconds / SECONDS_PER_DAY;
    int rem_seconds = total_seconds % SECONDS_PER_DAY;

    if (rem_seconds < 0) {
        rem_seconds += SECONDS_PER_DAY;
        days -= 1;
    }

    dt->hour = rem_seconds / SECONDS_PER_HOUR;
    rem_seconds %= SECONDS_PER_HOUR;
    dt->minute = rem_seconds / SECONDS_PER_MINUTE;
    dt->second = rem_seconds % SECONDS_PER_MINUTE;
    dt->ms = nanoseconds / 1000000;

    days += 719468;
    int era = (days >= 0 ? days : days - 146096) / 146097;
    unsigned doe = days - era * 146097;
    unsigned yoe = (doe - doe/1460 + doe/36524 - doe/146096) / 365;

    int y = (int)yoe + era * 400;
    unsigned doy = doe - (365*yoe + yoe/4 - yoe/100);
    unsigned mp = (5*doy + 2)/153;
    unsigned d = doy - (153*mp+2)/5 + 1;
    unsigned m = mp < 10 ? mp+3 : mp-9;

    dt->year = y + (m <= 2);
    dt->month = m;
    dt->day = d;
}

int main(int argc, char *argv[]) {
    long long ns;
    
    if (rtc_time((uint64*)&ns) < 0) {
        printf("failed to read RTC\n");
        exit(1);
    }

    struct datetime dt;
    ns_to_datetime(ns, &dt);

    printf("%d-", dt.year);
    
    if (dt.month + 1 < 10) printf("0");
    printf("%d-", dt.month);
    
    if (dt.day < 10) printf("0");
    printf("%d ", dt.day);
    
    if (dt.hour < 10) printf("0");
    printf("%d:", dt.hour);
    
    if (dt.minute < 10) printf("0");
    printf("%d:", dt.minute);
    
    if (dt.second < 10) printf("0");
    printf("%d.", dt.second);
    
    if (dt.ms < 10) printf("00");
    else if (dt.ms < 100) printf("0");
    printf("%d\n", dt.ms);

    exit(0);
}