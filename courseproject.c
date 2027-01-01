#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <time.h>
#include <unistd.h>
#include <stdlib.h>
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <string.h>
#include <signal.h>

// Only active live views intercept Ctrl+C. The main menu keeps the usual
// terminal interrupt behavior.
static volatile sig_atomic_t stopLiveView = 0;

static void requestMenu(int signum) {
    (void)signum;
    stopLiveView = 1;
}

static int beginLiveView(struct sigaction *previous) {
    struct sigaction action = {0};
    action.sa_handler = requestMenu;
    sigemptyset(&action.sa_mask);
    stopLiveView = 0;
    if (sigaction(SIGINT, &action, previous) == -1) {
        perror("Could not configure Ctrl+C");
        return 0;
    }
    return 1;
}

static void endLiveView(const struct sigaction *previous) {
    if (sigaction(SIGINT, previous, NULL) == -1) {
        perror("Could not restore Ctrl+C");
        exit(EXIT_FAILURE);
    }
}

void clearScreen() {
    printf("\033[H\033[J");
}

struct WorldTime {
    const char* location;
    int offset_minutes;
};

void displayWorldTime(int base_hour, int minutes, int seconds, struct WorldTime city) {
    int city_minutes_of_day = (base_hour * 60 + minutes + city.offset_minutes + 1440) % 1440;
    int city_hour = city_minutes_of_day / 60;
    int city_minutes = city_minutes_of_day % 60;
    printf("  |  %-14s %02d:%02d:%02d  |\n", city.location, city_hour, city_minutes, seconds);
}

void displayAllTimes(int utc_hour, int minutes, int seconds, int live) {
    struct WorldTime cities[] = {
        {"UTC", 0},
        {"India", 330},
        {"New York EST", -300},     // Fixed standard time, not daylight time.
        {"Los Angeles PST", -480},
        {"Japan", 540}
    };

    printf("  +--------------------------------+\n");
    printf("  |        World Time Clock        |\n");
    printf("  +--------------------------------+\n");
    
    for (size_t i = 0; i < sizeof cities / sizeof cities[0]; i++) {
        displayWorldTime(utc_hour, minutes, seconds, cities[i]);
    }
    
    printf("  +--------------------------------+\n");
    if (live) {
        printf("  | Press Ctrl+C for menu         |\n");
        printf("  +--------------------------------+\n");
    }
}

// Use a monotonic clock so system time corrections and scheduling pauses do not
// change the measured duration. Return -1 if the clock is unavailable.
static long long elapsedSeconds(const struct timespec *start) {
    struct timespec now;
    if (clock_gettime(CLOCK_MONOTONIC, &now) == -1) {
        perror("Could not read monotonic clock");
        return -1;
    }
    long long elapsed = (long long)now.tv_sec - (long long)start->tv_sec;
    if (now.tv_nsec < start->tv_nsec) {
        elapsed--;
    }
    return elapsed;
}

void startStopwatch() {
    struct timespec start;
    if (clock_gettime(CLOCK_MONOTONIC, &start) == -1) {
        perror("Could not start stopwatch");
        return;
    }
    while (!stopLiveView) {
        long long elapsed = elapsedSeconds(&start);
        if (elapsed < 0) {
            return;
        }
        long long hours = elapsed / 3600;
        int minutes = (int)((elapsed % 3600) / 60);
        int seconds = (int)(elapsed % 60);
        clearScreen();
        printf("  +--------------------------------+\n");
        printf("  |          Stopwatch             |\n");
        printf("  +--------------------------------+\n");
        printf("  |            %02lld:%02d:%02d            |\n", hours, minutes, seconds);
        printf("  +--------------------------------+\n");
        printf("  | Press Ctrl+C for menu         |\n");
        printf("  +--------------------------------+\n");

        sleep(1);
    }
}

// Return 1 on completion so the notification stays visible above the menu.
static int startTimer(int hours, int minutes, int seconds) {
    int total_seconds = hours * 3600 + minutes * 60 + seconds;
    struct timespec start;
    if (clock_gettime(CLOCK_MONOTONIC, &start) == -1) {
        perror("Could not start timer");
        return 0;
    }

    while (!stopLiveView) {
        long long elapsed = elapsedSeconds(&start);
        if (elapsed < 0) {
            return 0;
        }
        if (elapsed >= total_seconds) {
            break;
        }
        int remaining = total_seconds - (int)elapsed;
        clearScreen();
        hours = remaining / 3600;
        minutes = (remaining % 3600) / 60;
        seconds = remaining % 60;

        printf("  +--------------------------------+\n");
        printf("  |            Timer               |\n");
        printf("  +--------------------------------+\n");
        printf("  |            %02d:%02d:%02d            |\n", hours, minutes, seconds);
        printf("  +--------------------------------+\n");
        printf("  | Press Ctrl+C for menu         |\n");
        printf("  +--------------------------------+\n");

        sleep(1);
    }

    clearScreen();
    if (stopLiveView) {
        puts("Timer cancelled.");
        return 1;
    }
    printf("\n\n  +--------------------------------+\n");
    printf("  |         Time's Up!!!           |\n");
    printf("  +--------------------------------+\n");
    return 1;
}

static void discardInputLine(void) {
    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF) {
        // Discard the rest of the line.
    }
}

// Parse bounded integer fields before converting to int.
static int readIntegerLine(int *const fields[], size_t field_count) {
    char line[128];
    if (!fgets(line, sizeof line, stdin)) {
        return -1;  // EOF or read error.
    }
    if (!strchr(line, '\n') && !feof(stdin)) {
        discardInputLine();
        return 0;
    }
    char *cursor = line;
    for (size_t i = 0; i < field_count; i++) {
        char *end;
        errno = 0;
        long number = strtol(cursor, &end, 10);
        if (end == cursor || errno == ERANGE || number < INT_MIN ||
            number > INT_MAX || (*end && !isspace((unsigned char)*end))) {
            return 0;
        }
        *fields[i] = (int)number;
        cursor = end;
    }
    while (isspace((unsigned char)*cursor)) {
        cursor++;
    }
    return *cursor == '\0';
}

// Return 1 when a time, timer result, or error should remain visible above the menu.
int inputTime(void) {
    int hours, minutes, seconds;
    printf("Enter time (HH MM SS): ");
    int *fields[] = {&hours, &minutes, &seconds};
    int result = readIntegerLine(fields, 3);
    if (result != 1) {
        if (result == 0) {
            printf("Invalid input!\n");
            return 1;
        }
        return 0;
    }

    printf("\n1. Use as UTC World Clock Time\n");
    printf("2. Use as Timer\n");
    printf("Select option: ");
    
    int option;
    int *selection[] = {&option};
    result = readIntegerLine(selection, 1);
    if (result != 1 || (option != 1 && option != 2)) {
        if (result >= 0) {
            puts("Invalid option. Please try again.");
            return 1;
        }
        return 0;
    }
    
    if (option == 1) {
        if (hours < 0 || hours > 23 || minutes < 0 || minutes > 59 ||
            seconds < 0 || seconds > 59) {
            puts("Invalid UTC time!");
            return 1;
        }
        clearScreen();
        displayAllTimes(hours, minutes, seconds, 0);
        return 1;
    } else if (option == 2) {
        if (hours < 0 || hours > 99 || minutes < 0 || minutes > 59 ||
            seconds < 0 || seconds > 59) {
            puts("Invalid timer duration! Use 0–99 hours, 0–59 minutes and seconds.");
            return 1;
        }
        struct sigaction previous;
        if (!beginLiveView(&previous)) {
            return 0;
        }
        int result = startTimer(hours, minutes, seconds);
        endLiveView(&previous);
        return result;
    }
    return 0;
}

void displayMenu() {
    printf("  +--------------------------------+\n");
    printf("  |        World Time Clock        |\n");
    printf("  +--------------------------------+\n");
    printf("  | 1. Display World Time          |\n");
    printf("  | 2. Start Stopwatch             |\n");
    printf("  | 3. Input Time/Timer            |\n");
    printf("  | 4. Exit                        |\n");
    printf("  +--------------------------------+\n");
    printf("  Select an option: ");
}

int main() {
    int choice;
    int preserveResult = 0;
    // Keep prompts and live clock frames visible when stdout is a pipe.
    setvbuf(stdout, NULL, _IONBF, 0);

    while (1) {
        if (!preserveResult) {
            clearScreen();
        }
        preserveResult = 0;
        displayMenu();
        int *selection[] = {&choice};
        int result = readIntegerLine(selection, 1);
        if (result == -1) {
            return 0;
        }
        if (result != 1) {
            choice = 0;  // Use the existing invalid-option path.
        }

        switch (choice) {
            case 1: {
                struct sigaction previous;
                if (!beginLiveView(&previous)) {
                    return EXIT_FAILURE;
                }
                while (!stopLiveView) {
                    time_t now = time(NULL);
                    struct tm *utc = gmtime(&now);
                    if (!utc) {
                        fputs("Could not read UTC time.\n", stderr);
                        endLiveView(&previous);
                        return 1;
                    }
                    clearScreen();
                    displayAllTimes(utc->tm_hour, utc->tm_min, utc->tm_sec, 1);
                    sleep(1);
                }
                endLiveView(&previous);
                break;
            }
            case 2: {
                struct sigaction previous;
                if (!beginLiveView(&previous)) {
                    return EXIT_FAILURE;
                }
                startStopwatch();
                endLiveView(&previous);
                break;
            }
            case 3:
                preserveResult = inputTime();
                break;
            case 4:
                exit(0);
                break;
            default:
                clearScreen();
                printf("Invalid option. Please try again.\n");
                preserveResult = 1;
        }
    }
    return 0;
}
