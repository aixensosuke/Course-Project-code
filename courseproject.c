#include <stdio.h>
#include <time.h>
#include <unistd.h>
#include <stdlib.h>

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

void displayAllTimes(int utc_hour, int minutes, int seconds) {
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
    printf("  | Press Ctrl+C to exit          |\n");
    printf("  +--------------------------------+\n");
}

void startStopwatch() {
    int hours = 0, minutes = 0, seconds = 0;
    while (1) {
        clearScreen();
        printf("  +--------------------------------+\n");
        printf("  |          Stopwatch             |\n");
        printf("  +--------------------------------+\n");
        printf("  |            %02d:%02d:%02d            |\n", hours, minutes, seconds);
        printf("  +--------------------------------+\n");
        printf("  | Press Ctrl+C to exit          |\n");
        printf("  +--------------------------------+\n");
        
        sleep(1);
        seconds++;
        if (seconds == 60) {
            seconds = 0;
            minutes++;
        }
        if (minutes == 60) {
            minutes = 0;
            hours++;
        }
    }
}

void startTimer(int hours, int minutes, int seconds) {
    int total_seconds = hours * 3600 + minutes * 60 + seconds;
    
    while (total_seconds > 0) {
        clearScreen();
        hours = total_seconds / 3600;
        minutes = (total_seconds % 3600) / 60;
        seconds = total_seconds % 60;
        
        printf("  +--------------------------------+\n");
        printf("  |            Timer               |\n");
        printf("  +--------------------------------+\n");
        printf("  |            %02d:%02d:%02d            |\n", hours, minutes, seconds);
        printf("  +--------------------------------+\n");
        printf("  | Press Ctrl+C to exit          |\n");
        printf("  +--------------------------------+\n");
        
        sleep(1);
        total_seconds--;
    }
    
    if (total_seconds == 0) {
        clearScreen();
        printf("\n\n  +--------------------------------+\n");
        printf("  |         Time's Up!!!           |\n");
        printf("  +--------------------------------+\n");
        sleep(2);
    }
}

static void discardInputLine(void) {
    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF) {
        // Discard the rest of the line.
    }
}

void inputTime() {
    int hours, minutes, seconds;
    printf("Enter time (HH MM SS): ");
    int fields = scanf("%d %d %d", &hours, &minutes, &seconds);
    if (fields != 3) {
        if (fields != EOF) {
            printf("Invalid input!\n");
            discardInputLine();
        }
        return;
    }
    discardInputLine();
    
    printf("\n1. Use as UTC World Clock Time\n");
    printf("2. Use as Timer\n");
    printf("Select option: ");
    
    int option;
    int result = scanf("%d", &option);
    if (result == EOF) {
        return;
    }
    discardInputLine();
    if (result != 1) {
        return;
    }
    
    if (option == 1) {
        if (hours < 0 || hours > 23 || minutes < 0 || minutes > 59 ||
            seconds < 0 || seconds > 59) {
            puts("Invalid UTC time!");
            return;
        }
        clearScreen();
        displayAllTimes(hours, minutes, seconds);
    } else if (option == 2) {
        startTimer(hours, minutes, seconds);
    }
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

    while (1) {
        clearScreen();
        displayMenu();
        int result = scanf("%d", &choice);
        if (result == EOF) {
            return 0;
        }
        discardInputLine();
        if (result != 1) {
            choice = 0;  // Use the existing invalid-option path.
        }

        switch (choice) {
            case 1:
                while (1) {
                    time_t now = time(NULL);
                    struct tm *utc = gmtime(&now);
                    if (!utc) {
                        fputs("Could not read UTC time.\n", stderr);
                        return 1;
                    }
                    clearScreen();
                    displayAllTimes(utc->tm_hour, utc->tm_min, utc->tm_sec);
                    sleep(1);
                }
                break;
            case 2:
                startStopwatch();
                break;
            case 3:
                inputTime();
                break;
            case 4:
                exit(0);
                break;
            default:
                printf("Invalid option. Please try again.\n");
                sleep(1);
        }
    }
    return 0;
}
