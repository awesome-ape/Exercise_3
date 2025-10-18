#include <signal.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Signal Handlers
void handleSIGUSR1(int signum) {
    printf("[Outcome:] The TA announced: Everyone get 100 on the exercise!\n");
}
void handleSIGUSR2(int signum) {
    printf("[Outcome:] You picked it up just in time.\n");
}
void handleSIGTERM(int signum) {
    printf("[Outcome:] Food delivery is here.\n");
}

void menu() {
    printf("\nSimulate a distraction:\n");
    printf("  1 = Email notification\n");
    printf("  2 = Reminder to pick up delivery\n");
    printf("  3 = Doorbell Ringing\n");
    printf("  q = Quit\n");
    printf(">> ");
}

void runFocusMode(int numOfRounds, int duration) {
    struct sigaction sa;
    sigset_t set, pendingSet, temp;

    // Register handlers
    sigfillset(&sa.sa_mask);
    sa.sa_flags = 0;

    sa.sa_handler = handleSIGUSR1;
    sigaction(SIGUSR1, &sa, NULL);

    sa.sa_handler = handleSIGUSR2;
    sigaction(SIGUSR2, &sa, NULL);

    sa.sa_handler = handleSIGTERM;
    sigaction(SIGTERM, &sa, NULL);

    // Block signals
    sigemptyset(&set);
    sigaddset(&set, SIGUSR1);
    sigaddset(&set, SIGUSR2);
    sigaddset(&set, SIGTERM);
    sigprocmask(SIG_BLOCK, &set, NULL);

    printf("Entering Focus Mode. All distractions are blocked.\n");

    for (int i = 0; i < numOfRounds; i++) {
        printf("══════════════════════════════════════════════\n");
        printf("                Focus Round %d                \n", i + 1);
        printf("──────────────────────────────────────────────\n");

        for (int j = 0; j < duration; j++) {
            menu();

            char input;
            scanf(" %c", &input);

            if (input == 'q') {
                break;
            } else if (input == '1') {
                kill(getpid(), SIGUSR1);
            } else if (input == '2') {
                kill(getpid(), SIGUSR2);
            } else if (input == '3') {
                kill(getpid(), SIGTERM);
            } else {
                printf("Invalid choice. Please try again.\n");
            }
        }

        printf("──────────────────────────────────────────────\n");
        printf("        Checking pending distractions...      \n");
        printf("──────────────────────────────────────────────\n");

        int flag = 0;
        sigpending(&pendingSet);

        if (sigismember(&pendingSet, SIGUSR1)) {
            flag = 1;
            printf(" - Email notification is waiting.\n");
            sigemptyset(&temp); sigaddset(&temp, SIGUSR1);
            sigprocmask(SIG_UNBLOCK, &temp, NULL);
            sigprocmask(SIG_BLOCK, &set, NULL);
        }
        if (sigismember(&pendingSet, SIGUSR2)) {
            flag = 1;
            printf(" - You have a reminder to pick up your delivery.\n");
            sigemptyset(&temp); sigaddset(&temp, SIGUSR2);
            sigprocmask(SIG_UNBLOCK, &temp, NULL);
            sigprocmask(SIG_BLOCK, &set, NULL);
        }
        if (sigismember(&pendingSet, SIGTERM)) {
            flag = 1;
            printf(" - The doorbell is ringing.\n");
            sigemptyset(&temp); sigaddset(&temp, SIGTERM);
            sigprocmask(SIG_UNBLOCK, &temp, NULL);
            sigprocmask(SIG_BLOCK, &set, NULL);
        }

        if (flag == 0) {
            printf("No distractions reached you this round.\n");
        }

        printf("──────────────────────────────────────────────\n");
        printf("             Back to Focus Mode.              \n");
        printf("══════════════════════════════════════════════\n");
    }

    printf("\nFocus Mode complete. All distractions are now unblocked.\n");
}

// main for testing
// int main(int argc, char *argv[]) {
//     if (argc != 3) {
//         printf("Usage: %s <numOfRounds> <duration>\n", argv[0]);
//         return 1;
//     }
//     int numOfRounds = atoi(argv[1]);
//     int duration = atoi(argv[2]);
//     runFocusMode(numOfRounds, duration);
//     return 0;
// }