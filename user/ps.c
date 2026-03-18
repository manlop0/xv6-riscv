#include "kernel/types.h"
#include "kernel/stat.h"
#include "kernel/procinfo.h"
#include "user/user.h"

const char* state_names[] = {
    "UNUSED", "USED", "SLEEPING", "RUNNABLE", "RUNNING", "ZOMBIE"
};

const int PID_WIDTH = 8;
const int NAME_WIDTH = 16;
const int STATE_WIDTH = 16;
const int PPID_WIDTH = 8;
const int PNAME_WIDTH = 16;

void print_str_padded(const char *s, int width) {
    int len = strlen(s);
    for(int i = len; i < width; i++) {
        printf(" ");
    }
    printf("%s", s);
}

void print_int_padded(int n, int width) {
    
    int len = 1;
    int temp = n;
    while(temp > 9) {
        len++;
        temp /= 10;
    }
    
    for(int i = len; i < width; i++) {
        printf(" ");
    }

    printf("%d", n);
}

int main(void) {
    int lim = 4;
    struct procinfo *plist = malloc(lim * sizeof(struct procinfo));

    while (1) {
        int count = ps_listinfo(plist, lim);

        if (count < 0) {
            fprintf(2, "Error: error bad address\n");
            free(plist);
            exit(1);
        }

        if (count > lim) {
            lim = 2 * count;
            free(plist);
            plist = malloc(lim * sizeof(struct procinfo));
            continue;
        }

        print_str_padded("PID", PID_WIDTH);
        print_str_padded("NAME", NAME_WIDTH);
        print_str_padded("STATE", STATE_WIDTH);
        print_str_padded("PPID", PPID_WIDTH);
        print_str_padded("PNAME", PNAME_WIDTH);
        printf("\n");

        for (int i = 0; i < count; i++) {
            const char* state_name = "???";
            if (plist[i].state >= 0 && plist[i].state <= 5) {
                state_name = state_names[plist[i].state];
            }

            print_int_padded(plist[i].pid, PID_WIDTH);
            print_str_padded(plist[i].name, NAME_WIDTH);
            print_str_padded(state_name, STATE_WIDTH);
            print_int_padded(plist[i].ppid, PPID_WIDTH);
            print_str_padded(plist[i].pname, PNAME_WIDTH);
            printf("\n");
        }
        break;
    }

    free(plist);
    exit(0);
}