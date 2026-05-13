#include <stdio.h>
#include <string.h>
#include <time.h>
#include <pthread.h>
#include <unistd.h>
#include <stdlib.h>

#define MAX_HOURS    4
#define MIN_HOURS    2
#define MAX_SECONDS  (MAX_HOURS * 3600)
#define MIN_SECONDS  (MIN_HOURS * 3600)
#define MAX_SESSIONS 9999

typedef struct {
    time_t start;
    int    stopped;
    int    maxed;
} TimerState;

typedef struct {
    char   day[10];
    int    date, month, year;
    time_t start, end;
    int    duration;
} Record;

typedef struct {
    char   username[20];
    char   password[20];
    char   firstname[20];
    char   middlename[20];
    char   lastname[20];
    char   fullname[65];
    Record records[MAX_SESSIONS];
    int    count;
} Student;

TimerState timerState;

int g_soundChoice = 1;

void beep(int times, int delayMs) {
    for (int i = 0; i < times; i++) {
        printf("\a");
        fflush(stdout);
        usleep(delayMs * 1000);
    }
}


void soundDanger() {
    printf("\n  !!! DANGER !!! You did NOT reach the minimum study time !!!\n");
    for (int burst = 0; burst < 4; burst++) {
        beep(5, 120);  
        usleep(250000);
    }
}

void soundSimple() {
    printf("\n  [ALARM] Simple alert!\n");
    beep(3, 600);
}

void soundEscalating() {
    printf("\n  [ALARM] Escalating alarm!\n");
    int delay = 700;
    for (int round = 0; round < 4; round++) {
        beep(3, delay);
        delay -= 150;  
        usleep(100000);
    }
}


void soundSiren() {
    printf("\n  [ALARM] Siren alarm!\n");
    for (int i = 0; i < 6; i++) {
        beep(1, 900);
        usleep(350000);
    }
}
void soundTerrifying() {
    printf("\n  [ALARM] *** TERRIFYING ALARM — TIME IS COMPLETELY UP!!! ***\n");
    
    for (int burst = 0; burst < 5; burst++) {
        beep(8, 70);
        usleep(120000);
    }

    beep(4, 900);
}

void playMaxSound(int choice) {
    switch (choice) {
        case 1: soundSimple();     break;
        case 2: soundEscalating(); break;
        case 3: soundSiren();      break;
        case 4: soundTerrifying(); break;
        default: soundSimple();    break;
    }
}


int selectSound() {
    int choice = 0;
    printf("\n  ======= SOUND SETTINGS =======\n");
    printf("  Choose your MAX TIME alarm:\n\n");
    printf("  1. Simple        - 3 calm beeps\n");
    printf("  2. Escalating    - gets faster & louder\n");
    printf("  3. Siren         - slow warning siren\n");
    printf("  4. TERRIFYING    - rapid fire storm!\n");
    printf("  ===============================\n");
    printf("  Enter choice (1-4): ");
    scanf("%d", &choice);

    if (choice < 1 || choice > 4) {
        printf("  Invalid! Defaulting to Simple.\n");
        choice = 1;
    }

    const char *names[] = {"", "Simple", "Escalating", "Siren", "TERRIFYING"};
    printf("  Alarm set to: [%s]\n", names[choice]);
    return choice;
}

void getFilename(char *username, char *out) {
    sprintf(out, "%s_records.txt", username);
}

int accountExists(char *username) {
    char filename[50];
    getFilename(username, filename);
    FILE *fp = fopen(filename, "r");
    if (fp) { fclose(fp); return 1; }
    return 0;
}

void saveRecords(Student *s) {
    char filename[50];
    getFilename(s->username, filename);

    FILE *fp = fopen(filename, "w");
    if (!fp) {
        printf("\n  [FILE] ERROR: Could not save records to file!\n");
        return;
    }

    fprintf(fp, "FIRSTNAME:%s\n",  s->firstname);
    fprintf(fp, "MIDDLENAME:%s\n", s->middlename);
    fprintf(fp, "LASTNAME:%s\n",   s->lastname);
    fprintf(fp, "FULLNAME:%s\n",   s->fullname);
    fprintf(fp, "USERNAME:%s\n",   s->username);
    fprintf(fp, "PASSWORD:%s\n",   s->password);
    fprintf(fp, "COUNT:%d\n",      s->count);

    for (int i = 0; i < s->count; i++) {
        Record *r = &s->records[i];
        fprintf(fp, "---RECORD:%d---\n", i + 1);
        fprintf(fp, "DAY:%s\n",      r->day);
        fprintf(fp, "DATE:%d\n",     r->date);
        fprintf(fp, "MONTH:%d\n",    r->month);
        fprintf(fp, "YEAR:%d\n",     r->year);
        fprintf(fp, "START:%ld\n",   (long)r->start);
        fprintf(fp, "END:%ld\n",     (long)r->end);
        fprintf(fp, "DURATION:%d\n", r->duration);
    }

    fclose(fp);
    printf("\n  [FILE] Records saved to '%s'\n", filename);
}

int loadRecords(Student *s) {
    char filename[50];
    getFilename(s->username, filename);

    FILE *fp = fopen(filename, "r");
    if (!fp) return 0;

    char line[100];
    int  idx = -1;

    while (fgets(line, sizeof(line), fp)) {
        line[strcspn(line, "\n")] = 0;

        if      (strncmp(line, "FIRSTNAME:",  10) == 0) strcpy(s->firstname,  line + 10);
        else if (strncmp(line, "MIDDLENAME:", 11) == 0) strcpy(s->middlename, line + 11);
        else if (strncmp(line, "LASTNAME:",   9)  == 0) strcpy(s->lastname,   line + 9);
        else if (strncmp(line, "FULLNAME:",   9)  == 0) strcpy(s->fullname,   line + 9);
        else if (strncmp(line, "PASSWORD:",   9)  == 0) strcpy(s->password,   line + 9);
        else if (strncmp(line, "COUNT:",      6)  == 0) s->count = atoi(line + 6);

        else if (strncmp(line, "---RECORD:", 10) == 0)
            idx = atoi(line + 10) - 1;

        else if (idx >= 0 && idx < MAX_SESSIONS) {
            Record *r = &s->records[idx];
            if      (strncmp(line, "DAY:",      4) == 0) strcpy(r->day, line + 4);
            else if (strncmp(line, "DATE:",     5) == 0) r->date     = atoi(line + 5);
            else if (strncmp(line, "MONTH:",    6) == 0) r->month    = atoi(line + 6);
            else if (strncmp(line, "YEAR:",     5) == 0) r->year     = atoi(line + 5);
            else if (strncmp(line, "START:",    6) == 0) r->start    = (time_t)atol(line + 6);
            else if (strncmp(line, "END:",      4) == 0) r->end      = (time_t)atol(line + 4);
            else if (strncmp(line, "DURATION:", 9) == 0) r->duration = atoi(line + 9);
        }
    }

    fclose(fp);
    return 1;
}

void showWeeklyReport(Student *s) {
    if (s->count == 0) {
        printf("\n  No records to generate a weekly report!\n");
        return;
    }

    printf("\n========== WEEKLY PROGRESS REPORT ==========\n");
    printf("  Student: %s\n\n", s->fullname);
    printf("  %-4s %-10s %-12s %-12s %-12s\n",
           "No.", "Day", "Duration", "Change", "Trend");
    printf("  -------------------------------------------------------\n");

    for (int i = 0; i < s->count; i++) {
        Record *r = &s->records[i];

        int h  = r->duration / 3600;
        int m  = (r->duration % 3600) / 60;
        int sc = r->duration % 60;
        char durStr[20];
        sprintf(durStr, "%02d:%02d:%02d", h, m, sc);

        char changeStr[20] = "---";
        char trend[20]     = "First session";

        if (i > 0) {
            int diff = r->duration - s->records[i - 1].duration;
            int ah   = abs(diff) / 3600;
            int am   = (abs(diff) % 3600) / 60;
            int as_  = abs(diff) % 60;

            if (diff > 0) {
                sprintf(changeStr, "+%02d:%02d:%02d", ah, am, as_);
                strcpy(trend, "INCREASED ?");
            } else if (diff < 0) {
                sprintf(changeStr, "-%02d:%02d:%02d", ah, am, as_);
                strcpy(trend, "DECREASED ?");
            } else {
                strcpy(changeStr, "No change");
                strcpy(trend, "SAME -");
            }
        }

        printf("  %-4d %-10s %-12s %-12s %-12s\n",
               i + 1, r->day, durStr, changeStr, trend);
    }

    printf("  -------------------------------------------------------\n");

    if (s->count >= 2) {
        int overall = s->records[s->count - 1].duration - s->records[0].duration;
        if (overall > 0)
            printf("  Overall: Your study time INCREASED from first to last session! Great work!\n");
        else if (overall < 0)
            printf("  Overall: Your study time DECREASED from first to last session. Try harder!\n");
        else
            printf("  Overall: Your study time stayed the same.\n");
    }

    printf("==============================================\n");

    char filename[50];
    sprintf(filename, "%s_weekly_report.txt", s->username);
    FILE *fp = fopen(filename, "w");
    if (fp) {
        fprintf(fp, "===== WEEKLY PROGRESS REPORT =====\n");
        fprintf(fp, "Student: %s\n\n", s->fullname);
        fprintf(fp, "%-4s %-10s %-12s %-12s %-12s\n",
                "No.", "Day", "Duration", "Change", "Trend");
        fprintf(fp, "-------------------------------------------------\n");

        for (int i = 0; i < s->count; i++) {
            Record *r = &s->records[i];

            int h  = r->duration / 3600;
            int m  = (r->duration % 3600) / 60;
            int sc = r->duration % 60;
            char durStr[20];
            sprintf(durStr, "%02d:%02d:%02d", h, m, sc);

            char changeStr[20] = "---";
            char trend[20]     = "First session";

            if (i > 0) {
                int diff = r->duration - s->records[i - 1].duration;
                int ah   = abs(diff) / 3600;
                int am   = (abs(diff) % 3600) / 60;
                int as_  = abs(diff) % 60;

                if (diff > 0) {
                    sprintf(changeStr, "+%02d:%02d:%02d", ah, am, as_);
                    strcpy(trend, "INCREASED");
                } else if (diff < 0) {
                    sprintf(changeStr, "-%02d:%02d:%02d", ah, am, as_);
                    strcpy(trend, "DECREASED");
                } else {
                    strcpy(changeStr, "No change");
                    strcpy(trend, "SAME");
                }
            }

            fprintf(fp, "%-4d %-10s %-12s %-12s %-12s\n",
                    i + 1, r->day, durStr, changeStr, trend);
        }

        fclose(fp);
        printf("\n  [FILE] Weekly report saved to '%s'\n", filename);
    }
}


void clearBuffer() {
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
}

void *timerThread(void *arg) {
    (void)arg;

    while (1) {
        if (timerState.stopped) break;

        time_t now;
        time(&now);
        int elapsed = (int)difftime(now, timerState.start);

        int h = elapsed / 3600;
        int m = (elapsed % 3600) / 60;
        int s = elapsed % 60;

        printf("\r  Timer: %02d:%02d:%02d  /  Max: %02d:00:00    ",
               h, m, s, MAX_HOURS);
        fflush(stdout);

        if (elapsed >= MAX_SECONDS) {
            printf("\n\n  *** TIME IS UP! Maximum %d hours reached! Session auto-stopped! ***\n",
                   MAX_HOURS);
            timerState.maxed   = 1;
            timerState.stopped = 1;

            playMaxSound(g_soundChoice);
            break;
        }

        sleep(1);
    }

    return NULL;
}

void showTable(Student *s) {
    if (s->count == 0) {
        printf("\n  No records yet!\n");
        return;
    }

    printf("\n========== STUDY DURATION RECORDER ==========\n");
    printf("  Student: %s\n\n", s->fullname);
    printf("  %-4s %-10s %-12s %-10s %-10s %-12s %-12s\n",
           "No.", "Day", "Date", "Start", "End", "Duration", "Status");
    printf("  -------------------------------------------------------------------------\n");

    for (int i = 0; i < s->count; i++) {
        Record *r = &s->records[i];

        struct tm *ts = localtime(&r->start);
        char startStr[10];
        strftime(startStr, sizeof(startStr), "%H:%M:%S", ts);

        struct tm *te = localtime(&r->end);
        char endStr[10];
        strftime(endStr, sizeof(endStr), "%H:%M:%S", te);

        int h = r->duration / 3600;
        int m = (r->duration % 3600) / 60;
        int sc = r->duration % 60;
        char durStr[20];
        sprintf(durStr, "%02d:%02d:%02d", h, m, sc);

        char dateStr[15];
        sprintf(dateStr, "%02d/%02d/%04d", r->date, r->month, r->year);

        const char *status;
        if (r->duration >= MAX_SECONDS)      status = "MAX REACHED";
        else if (r->duration >= MIN_SECONDS) status = "GOOD";
        else                                  status = "BELOW MIN!";

        printf("  %-4d %-10s %-12s %-10s %-10s %-12s %-12s\n",
               i + 1, r->day, dateStr, startStr, endStr, durStr, status);
    }

    printf("  -------------------------------------------------------------------------\n");
    printf("  Total sessions   : %d / %d\n", s->count, MAX_SESSIONS);
    printf("  Minimum required : %d hours\n", MIN_HOURS);
    printf("  Maximum allowed  : %d hours\n", MAX_HOURS);
    printf("==============================================\n");
}


void registerStudent(Student *s) {
    printf("\n--- REGISTER MENU ---\n");
    printf("Enter first name  : "); scanf("%s", s->firstname);
    printf("Enter middle name : "); scanf("%s", s->middlename);
    printf("Enter last name   : "); scanf("%s", s->lastname);

    sprintf(s->fullname, "%s %s %s", s->firstname, s->middlename, s->lastname);

    printf("Enter username    : "); scanf("%s", s->username);

    while (accountExists(s->username)) {
        printf("  Username '%s' is already taken! Choose another: ", s->username);
        scanf("%s", s->username);
    }

    printf("Enter password    : "); scanf("%s", s->password);

    s->count = 0;
    saveRecords(s);

    printf("\n  Account created successfully! Welcome, %s!\n", s->fullname);
}

int loginStudent(Student *s) {
    char loguser[20], logpass[20];

    printf("\n--- LOGIN MENU ---\n");
    printf("Username: "); scanf("%s", loguser);
    printf("Password: "); scanf("%s", logpass);

    strcpy(s->username, loguser);

    if (!loadRecords(s)) {
        printf("  Login failed! No account found for '%s'.\n", loguser);
        return 0;
    }

    if (strcmp(logpass, s->password) != 0) {
        printf("  Login failed! Wrong password.\n");
        return 0;
    }

    printf("  Login successful! Welcome back, %s!\n", s->fullname);
    if (s->count > 0)
        printf("  You have %d session(s) on record.\n\n", s->count);
    else
        printf("  No sessions recorded yet.\n\n");

    return 1;
}

int main() {
    Student student;
    memset(&student, 0, sizeof(Student));

    int choice;

    printf("\n***====== STUDENT DURATION RECORDER ======***\n\n");

        int startChoice = 0;
    printf("  1. Create new account\n");
    printf("  2. Login to existing account\n");
    printf("  Enter choice: ");
    scanf("%d", &startChoice);
    clearBuffer();

    if (startChoice == 1) {
        registerStudent(&student);

    } else if (startChoice == 2) {
        int attempts = 0, loggedIn = 0;
        while (attempts < 3) {
            if (loginStudent(&student)) { loggedIn = 1; break; }
            attempts++;
            if (attempts < 3)
                printf("  Try again (%d attempt(s) left).\n\n", 3 - attempts);
        }
        if (!loggedIn) {
            printf("\n  Too many failed attempts. Exiting.\n");
            return 0;
        }

    } else {
        printf("  Invalid choice. Exiting.\n");
        return 0;
    }

    
    do {
        printf("\n====== MENU ======\n");
        printf("1. Start Study Session\n");
        printf("2. Show Records Table\n");
        printf("3. Show Weekly Report\n");
        printf("4. Sound Settings\n");   
        printf("5. Exit\n");             
        printf("Enter choice: ");
        scanf("%d", &choice);
        clearBuffer();

        if (choice == 1) {

            if (student.count >= MAX_SESSIONS) {
                printf("\a  Maximum number of sessions (%d) reached!\n", MAX_SESSIONS);
                continue;
            }

            Record *r = &student.records[student.count];

            printf("\nEnter day (e.g. Monday) : "); scanf("%s", r->day);
            printf("Enter date  (dd)        : "); scanf("%d", &r->date);
            printf("Enter month (mm)        : "); scanf("%d", &r->month);
            printf("Enter year  (yyyy)      : "); scanf("%d", &r->year);
            clearBuffer();

            printf("\nPress ENTER to START the session...");
            getchar();

            time(&timerState.start);
            timerState.stopped = 0;
            timerState.maxed   = 0;
            r->start           = timerState.start;

            printf("\n  Session started! Study hard, %s!\n", student.fullname);
            printf("  Press ENTER TWICE to stop early.\n\n");

            pthread_t tid;
            pthread_create(&tid, NULL, timerThread, NULL);

            int enterCount = 0;
            while (!timerState.stopped) {
                char ch = getchar();
                if (ch == '\n') {
                    enterCount++;
                    if (enterCount == 1)
                        printf("\n  Press ENTER one more time to confirm stop...\n\n");
                    if (enterCount >= 2) {
                        timerState.stopped = 1;
                        break;
                    }
                }
            }

            pthread_join(tid, NULL);

            time(&r->end);
            r->duration = (int)difftime(r->end, r->start);

            int h  = r->duration / 3600;
            int m  = (r->duration % 3600) / 60;
            int sc = r->duration % 60;

            printf("\n  ----------------------------------------\n");
            if (timerState.maxed)
                printf("  Session auto-stopped at MAX time (%d hours).\n", MAX_HOURS);
            else
                printf("  Session stopped by student.\n");

            printf("  Total study time : %02d:%02d:%02d\n", h, m, sc);

            if (r->duration < MIN_SECONDS) {
                printf(" \a \a \a WARNING: You studied less than the minimum %d hours!\n", MIN_HOURS);
                soundDanger();
            } else {
                printf("  Great job! You met the minimum study requirement!\n");
            }

            student.count++;
            printf("  Sessions recorded: %d / %d\n", student.count, MAX_SESSIONS);
            printf("  ----------------------------------------\n");

            saveRecords(&student);

        } else if (choice == 2) {
            showTable(&student);

        } else if (choice == 3) {
            showWeeklyReport(&student);

        } else if (choice == 4) {
        
            g_soundChoice = selectSound();
            clearBuffer();

        } else if (choice == 5) {
            printf("\nGoodbye, %s! Keep studying hard!\n", student.fullname);

        } else {
            printf("  Invalid choice. Enter 1 to 5.\n");
        }

    } while (choice != 5);

    return 0;
} 
