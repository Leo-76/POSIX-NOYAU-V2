/* cal: calendar of a month or a year, with the September 1752 change to the Gregorian calendar. */
#include "common.h"
#include <time.h>
static int leap(int y) { return y <= 1752 ? y % 4 == 0 : (y % 4 == 0 && y % 100) || y % 400 == 0; }
/* 0 = Sunday */
static int weekday(int y, int m, int d) {
    static const int t[] = {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4};
    if (y > 1752 || (y == 1752 && (m > 9 || (m == 9 && d >= 14)))) { if (m < 3) y--; return (y + y / 4 - y / 100 + y / 400 + t[m - 1] + d) % 7; }
    if (m < 3) y--;
    return (y + y / 4 + t[m - 1] + d + 5) % 7;
}
static int mdays(int y, int m) { static const int d[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31}; return d[m - 1] + (m == 2 && leap(y)); }
static const char *const months[] = {"January", "February", "March", "April", "May", "June", "July", "August", "September", "October", "November", "December"};
/* eight lines of 20 columns: title, weekday names, six weeks */
static void month(int y, int m, int with_year, char out[8][24]) {
    char title[32];
    if (with_year) snprintf(title, sizeof title, "%s %d", months[m - 1], y); else snprintf(title, sizeof title, "%s", months[m - 1]);
    int pad = (20 - (int)strlen(title)) / 2;
    snprintf(out[0], 24, "%*s%-*s", pad, "", 20 - pad, title);
    strcpy(out[1], "Su Mo Tu We Th Fr Sa");
    for (int i = 2; i < 8; i++) sprintf(out[i], "%20s", "");
    int col = weekday(y, m, 1), row = 2;
    for (int d = 1; d <= mdays(y, m); d++) {
        if (y == 1752 && m == 9 && d == 3) d = 14;
        char num[4]; snprintf(num, sizeof num, "%2d", d);
        memcpy(out[row] + col * 3, num, 2);
        if (++col == 7) col = 0, row++;
    }
}
static void line(char *s) { size_t n = strlen(s); while (n && s[n - 1] == ' ') s[--n] = 0; puts(s); }
int main(int argc, char **argv) {
    prog = "cal";
    time_t now = time(NULL);
    struct tm *t = localtime(&now);
    int m = t->tm_mon + 1, y = t->tm_year + 1900, whole = 0;
    if (argc > 3) die(1, "usage: cal [[month] year]");
    if (argc == 2) y = atoi(argv[1]), whole = 1;
    if (argc == 3) m = atoi(argv[1]), y = atoi(argv[2]);
    if (y < 1 || y > 9999 || m < 1 || m > 12) die(1, "invalid date");
    char a[8][24];
    if (!whole) {
        month(y, m, 1, a);
        for (int i = 0; i < 8; i++) line(a[i]);
        return finish();
    }
    printf("%*s%d\n\n", 30, "", y);
    for (int q = 0; q < 12; q += 3) {
        char b[3][8][24];
        for (int k = 0; k < 3; k++) month(y, q + k + 1, 0, b[k]);
        for (int i = 0; i < 8; i++) {
            char row[80];
            snprintf(row, sizeof row, "%s  %s  %s", b[0][i], b[1][i], b[2][i]);
            line(row);
        }
    }
    return finish();
}
