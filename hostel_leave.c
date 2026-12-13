/* Hostel Leave Management System - PPS Hackathon */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define STUDENTS   5
#define MAX_LEAVES 100

#define PENDING  0
#define APPROVED 1
#define REJECTED 2

struct Date { int d, m, y; };

struct Student {
    int roll;
    char name[30];
    int balance;            /* leave days left */
};

struct Leave {
    int roll;
    struct Date from, to;
    int days;
    int status;             /* PENDING, APPROVED or REJECTED */
};

struct Student students[STUDENTS] = {
    {101, "Aarav", 15},
    {102, "Diya",  15},
    {103, "Rahul", 10},
    {104, "Sneha",  3},
    {105, "Kiran",  0}
};

struct Leave leaves[MAX_LEAVES];
int leaveCount = 0;

/* ---------- helper functions ---------- */

/* Read one line from the keyboard */
void readLine(char line[], int size)
{
    if (fgets(line, size, stdin) == NULL)
        exit(0);
}

/* Read a number; returns -1 if the input is not a number */
int readInt(void)
{
    char line[50];
    int n;

    readLine(line, sizeof line);
    if (sscanf(line, "%d", &n) != 1)
        return -1;
    return n;
}

int isLeap(int y)
{
    return (y % 4 == 0 && y % 100 != 0) || y % 400 == 0;
}

int daysInMonth(int m, int y)
{
    int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};

    if (m == 2 && isLeap(y))
        return 29;
    return days[m - 1];
}

/* Read a date; returns 1 if valid, 0 if not */
int readDate(struct Date *dt)
{
    char line[50];

    readLine(line, sizeof line);
    if (sscanf(line, "%d %d %d", &dt->d, &dt->m, &dt->y) != 3)
        return 0;
    if (dt->y < 2000 || dt->y > 2100 || dt->m < 1 || dt->m > 12)
        return 0;
    return dt->d >= 1 && dt->d <= daysInMonth(dt->m, dt->y);
}

/* Convert a date to a day number, so dates can be compared and subtracted */
long dayNumber(struct Date dt)
{
    long total = dt.d;
    int i;

    for (i = 2000; i < dt.y; i++)
        total += isLeap(i) ? 366 : 365;
    for (i = 1; i < dt.m; i++)
        total += daysInMonth(i, dt.y);
    return total;
}

struct Date getToday(void)
{
    time_t now = time(NULL);
    struct tm *t = localtime(&now);
    struct Date today;

    today.d = t->tm_mday;
    today.m = t->tm_mon + 1;
    today.y = t->tm_year + 1900;
    return today;
}

/* Returns the array index of a student, or -1 if not found */
int findStudent(int roll)
{
    int i;

    for (i = 0; i < STUDENTS; i++)
        if (students[i].roll == roll)
            return i;
    return -1;
}

/* Days already requested by a student but not yet decided */
int pendingDays(int roll)
{
    int i, total = 0;

    for (i = 0; i < leaveCount; i++)
        if (leaves[i].roll == roll && leaves[i].status == PENDING)
            total += leaves[i].days;
    return total;
}

/* Returns 1 if the new dates clash with a pending or approved leave */
int isOverlap(int roll, struct Date from, struct Date to)
{
    int i;

    for (i = 0; i < leaveCount; i++)
        if (leaves[i].roll == roll && leaves[i].status != REJECTED &&
            dayNumber(from) <= dayNumber(leaves[i].to) &&
            dayNumber(to) >= dayNumber(leaves[i].from))
            return 1;
    return 0;
}

/* ---------- FUNCTION 1: student applies for leave ---------- */
void applyLeave(void)
{
    struct Leave L;
    int s, available;

    if (leaveCount == MAX_LEAVES) {
        printf("Leave register is full.\n");
        return;
    }

    printf("Enter roll number: ");
    L.roll = readInt();
    s = findStudent(L.roll);
    if (s == -1) {
        printf("Student not found.\n");
        return;
    }

    available = students[s].balance - pendingDays(L.roll);
    printf("Hello %s. Days you can apply for: %d\n", students[s].name, available);
    if (available <= 0) {
        printf("REFUSED: your leave balance is over.\n");
        return;
    }

    printf("From date (DD MM YYYY): ");
    if (!readDate(&L.from)) {
        printf("Invalid date.\n");
        return;
    }
    printf("To date   (DD MM YYYY): ");
    if (!readDate(&L.to)) {
        printf("Invalid date.\n");
        return;
    }

    if (dayNumber(L.from) < dayNumber(getToday())) {
        printf("Leave cannot start in the past.\n");
        return;
    }
    if (dayNumber(L.to) < dayNumber(L.from)) {
        printf("'To' date cannot be before 'From' date.\n");
        return;
    }
    if (isOverlap(L.roll, L.from, L.to)) {
        printf("You already have a leave on these dates.\n");
        return;
    }

    L.days = (int)(dayNumber(L.to) - dayNumber(L.from)) + 1;
    if (L.days > available) {      /* LEVEL UP */
        printf("REFUSED: you asked for %d days but only %d are available.\n",
               L.days, available);
        return;
    }

    L.status = PENDING;
    leaves[leaveCount++] = L;
    printf("Applied for %d day(s). Request ID: %d (waiting for warden)\n",
           L.days, leaveCount);
}

/* ---------- FUNCTION 2: warden approves or rejects ---------- */
void wardenDecision(void)
{
    char password[30];
    int i, id, choice, s, found = 0;

    printf("Warden password: ");
    readLine(password, sizeof password);
    password[strcspn(password, "\n")] = '\0';
    if (strcmp(password, "warden123") != 0) {
        printf("Wrong password.\n");
        return;
    }

    printf("\n--- Pending Requests ---\n");
    for (i = 0; i < leaveCount; i++) {
        if (leaves[i].status == PENDING) {
            s = findStudent(leaves[i].roll);
            printf("ID %d | %d %s | %02d-%02d-%d to %02d-%02d-%d | %d day(s)\n",
                   i + 1, leaves[i].roll, students[s].name,
                   leaves[i].from.d, leaves[i].from.m, leaves[i].from.y,
                   leaves[i].to.d, leaves[i].to.m, leaves[i].to.y,
                   leaves[i].days);
            found = 1;
        }
    }
    if (!found) {
        printf("No pending requests.\n");
        return;
    }

    printf("Enter request ID: ");
    id = readInt();
    if (id < 1 || id > leaveCount || leaves[id - 1].status != PENDING) {
        printf("Invalid request ID.\n");
        return;
    }

    printf("1. Approve  2. Reject : ");
    choice = readInt();
    if (choice == 1) {
        s = findStudent(leaves[id - 1].roll);
        leaves[id - 1].status = APPROVED;
        students[s].balance -= leaves[id - 1].days;
        printf("Approved. %s has %d day(s) left.\n",
               students[s].name, students[s].balance);
    } else if (choice == 2) {
        leaves[id - 1].status = REJECTED;
        printf("Rejected. Balance not changed.\n");
    } else {
        printf("Invalid choice. Request is still pending.\n");
    }
}

/* ---------- FUNCTION 3: leave balance of every student ---------- */
void showBalances(void)
{
    int i;

    printf("\n%-6s %-10s %s\n", "Roll", "Name", "Balance");
    for (i = 0; i < STUDENTS; i++)
        printf("%-6d %-10s %d\n",
               students[i].roll, students[i].name, students[i].balance);
}

/* ---------- FUNCTION 4: students on leave today ---------- */
void onLeaveToday(void)
{
    struct Date today = getToday();
    long t = dayNumber(today);
    int i, s, count = 0;

    printf("\n--- On leave today (%02d-%02d-%d) ---\n", today.d, today.m, today.y);
    for (i = 0; i < leaveCount; i++) {
        if (leaves[i].status == APPROVED &&
            t >= dayNumber(leaves[i].from) && t <= dayNumber(leaves[i].to)) {
            s = findStudent(leaves[i].roll);
            printf("%d %s (back after %02d-%02d-%d)\n",
                   leaves[i].roll, students[s].name,
                   leaves[i].to.d, leaves[i].to.m, leaves[i].to.y);
            count++;
        }
    }
    if (count == 0)
        printf("Nobody is on leave today.\n");
}

int main(void)
{
    int choice;

    do {
        printf("\n  +==========================================+\n");
        printf("  |                                          |\n");
        printf("  |     H O S T E L   L E A V E   D E S K    |\n");
        printf("  |         Leave Management System          |\n");
        printf("  |                                          |\n");
        printf("  +==========================================+\n");
        printf("1. Apply for leave (Student)\n");
        printf("2. Approve / Reject (Warden)\n");
        printf("3. View leave balances\n");
        printf("4. Students on leave today\n");
        printf("0. Exit\n");
        printf("Enter choice: ");
        choice = readInt();

        switch (choice) {
            case 1: applyLeave();     break;
            case 2: wardenDecision(); break;
            case 3: showBalances();   break;
            case 4: onLeaveToday();   break;
            case 0: printf("Goodbye!\n"); break;
            default: printf("Invalid choice.\n");
        }
    } while (choice != 0);

    return 0;
}
