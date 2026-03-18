#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"
#include "kernel/procinfo.h"

int main() {
    int total_tests = 0;
    int passed_tests = 0;

    printf("----- TEST 1: Get total process count (plist = NULL) -----\n");
    int total_procs = ps_listinfo(0, 0);
    if (total_procs < 0) {
        printf("FAIL: ps_listinfo failed with code %d\n", total_procs);
    } else {
        printf("SUCCESS: total process count is %d\n", total_procs);
        passed_tests++;
    }
    total_tests++;


    printf("\n----- TEST 2: Sufficient limit -----\n");
    struct procinfo *plist = malloc(total_procs * sizeof(struct procinfo));

    int res = ps_listinfo(plist, total_procs);
    if (res < 0) {
        printf("FAIL: ps_listinfo failed with code %d\n", res);
    } else if (res > total_procs) {
        printf("FAIL: ps_listinfo returned more processes than the limit\n");
    } else if (res < total_procs) {
        printf("FAIL: ps_listinfo returned %d/%d processes\n", res, total_procs);
    } else {
        printf("SUCCESS: ps_listinfo returned %d/%d processes\n", res, total_procs);
        passed_tests++;
    }
    free(plist);
    total_tests++;

    printf("\n----- TEST 3: Insufficient limit (lim = 1) -----\n");
    struct procinfo single_proc;
    res = ps_listinfo(&single_proc, 1);
    if (res < 0) {
        printf("FAIL: ps_listinfo failed with code %d\n", res);
    } else if (res == 1 && total_procs > 1) {
        printf("FAIL: ps_listinfo returned only one process when more were available\n");
    } else {
        printf("SUCCESS: ps_listinfo returned %d > lim(1) processes\n", res);
        passed_tests++;
    }
    total_tests++;

    printf("\n----- TEST 4: Invalid address -----\n");
    res = ps_listinfo((struct procinfo *)0xffffffffffffffff, 10);
    if (res < 0) {
        printf("SUCCESS: ps_listinfo correctly failed with invalid address\n");
        passed_tests++;
    } else {
        printf("FAIL: ps_listinfo should have failed with invalid address but returned %d\n", res);
    }
    total_tests++;

    printf("\n----- SUMMARY -----\n");
    printf("Passed tests: %d/%d\n", passed_tests, total_tests);
    exit(0);
}