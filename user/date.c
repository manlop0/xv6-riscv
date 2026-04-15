#include "kernel/types.h"
#include "user/user.h"

#define SECONDS_PER_DAY 86400
#define SECONDS_PER_HOUR 3600
#define SECONDS_PER_MINUTE 60

int days_in_month[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};

int is_leap_year(int year) {
    return (year % 4 == 0 && (year % 100 != 0 || year % 400 == 0));
}

int main(int argc, char *argv[]) {
    uint64 ns;
    
    if (rtc_time(&ns) < 0) {
        printf("failed to read RTC\n");
        exit(1);
    }

    uint64 total_seconds = ns / 1000000000ULL;
    uint64 nanoseconds = ns % 1000000000ULL;

    int days = total_seconds / SECONDS_PER_DAY;
    int rem_seconds = total_seconds % SECONDS_PER_DAY;

    int hour = rem_seconds / SECONDS_PER_HOUR;
    rem_seconds %= SECONDS_PER_HOUR;
    int minute = rem_seconds / SECONDS_PER_MINUTE;
    int second = rem_seconds % SECONDS_PER_MINUTE;

    int year = 1970;
    while (1) {
        int days_this_year = is_leap_year(year) ? 366 : 365;
        if (days >= days_this_year) {
            days -= days_this_year;
            year++;
        } else {
            break;
        }
    }

    int month = 0;
    while (1) {
        int days_this_month = days_in_month[month];
        if (month == 1 && is_leap_year(year)) {
            days_this_month++;
        }
        if (days >= days_this_month) {
            days -= days_this_month;
            month++;
        } else {
            break;
        }
    }

    int day = days + 1;
    int ms = nanoseconds / 1000000;

    printf("%d-", year);
    
    if (month + 1 < 10) printf("0");
    printf("%d-", month + 1);
    
    if (day < 10) printf("0");
    printf("%d ", day);
    
    if (hour < 10) printf("0");
    printf("%d:", hour);
    
    if (minute < 10) printf("0");
    printf("%d:", minute);
    
    if (second < 10) printf("0");
    printf("%d.", second);
    
    if (ms < 10) printf("00");
    else if (ms < 100) printf("0");
    printf("%d\n", ms);

    exit(0);
}