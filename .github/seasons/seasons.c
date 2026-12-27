// Copyright 2026 Frobbly Foundation
// SPDX-License-Identifier: Apache-2.0

/* Dresses the pond for the season, by the date in the Philippines.
 *
 * GitHub runs this every day after the blog is built (see workflows/site.yml):
 *
 *     tcc -I.github/blog .github/seasons/seasons.c .github/blog/files.c \
 *         .github/blog/text.c -run @ *.html blogs/*.html
 *
 * The pages mark what a season may change:
 *
 *     <!-- season:quack -->Quack!<!-- /season:quack -->
 *
 * A season is one file, like birthday.html, with its own version of any of those
 * parts. The parts it leaves out stay as they are in the page. {year} in it becomes
 * the new year.
 *
 * To add a season, copy one of the files here, change it, and add it to the list below.
 * To see one before its day comes, set SEASON to its name, or TODAY to a date like
 * 2027-02-14. SEASON=none is the normal pond.
 */

#include "files.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

typedef struct { const char *name; int month, day, to_month, to_day; } Season;

#define EASTER 0 /* in place of a month: this many days after Easter Sunday */

/* The first one that fits today wins, so short ones go above long ones. */
static const Season seasons[] = {
    {"birthday",    3, 22,  3, 22},
    {"krxhian",     4, 20,  4, 20},
    {"valentines",  2,  8,  2, 14},
    {"new-year",   12, 27,  1,  7},
    {"lent",   EASTER, -46, EASTER, -1}, /* from Ash Wednesday */
    {"summer", EASTER, 0,    5, 31},
    {"halloween",  10, 15, 10, 31},
    {"christmas",  12,  1, 12, 26},
};

#define FOLDER ".github/seasons/"
#define OPEN "<!-- season:"
#define CLOSE "<!-- /season:"
#define END " -->"

static char new_year[16];

static char *copy(const char *s, size_t n)
{
    Buf b = {0};
    add(&b, s, n);
    return b.s;
}

/* The next part at or after s: its name, what is in it, and where it starts and stops. */
typedef struct { char *name, *inside; const char *start, *stop; } Part;

static int next_part(const char *path, const char *s, Part *p)
{
    const char *name, *inside, *close;
    Buf mark = {0};
    if (!(p->start = strstr(s, OPEN))) return 0;
    name = p->start + strlen(OPEN);
    if (!(inside = strstr(name, END))) fail(path, "A season comment never ends.");
    p->name = copy(name, (size_t)(inside - name));
    inside += strlen(END);
    addall(&mark, CLOSE, p->name, END, NULL);
    if (!(close = strstr(inside, mark.s))) fail(path, "Missing %s", mark.s);
    p->inside = copy(inside, (size_t)(close - inside));
    p->stop = close + mark.len;
    return 1;
}

static void add_with_year(Buf *b, const char *s)
{
    const char *year;
    while ((year = strstr(s, "{year}")) != NULL) {
        add(b, s, (size_t)(year - s));
        adds(b, new_year);
        s = year + strlen("{year}");
    }
    adds(b, s);
}

/* The season files mix each color with its night one. Safari before 16.2 can't, and paints
   it black, so this writes the same color as plain rgb(). */
static char *plain_colors(const char *path, const char *s)
{
    Buf b = {0};
    const char *mix;
    while ((mix = strstr(s, "color-mix(")) != NULL) {
        unsigned day[3], night[3];
        double amount;
        int i, length = 0;
        sscanf(mix, "color-mix(in srgb, #%2x%2x%2x, #%2x%2x%2x calc(var(--dusk) * %lf))%n",
               &day[0], &day[1], &day[2], &night[0], &night[1], &night[2], &amount, &length);
        if (!length) fail(path, "Write colors like color-mix(in srgb, #ffcf3f, #7a6a5a calc(var(--dusk) * .5))");
        add(&b, s, (size_t)(mix - s));
        for (i = 0; i < 3; i++) {
            char part[80];
            snprintf(part, sizeof part, "%scalc(%.2f%% + %.4f * var(--dusk))", i ? " " : "rgb(",
                     day[i] / 2.55, ((double)night[i] - day[i]) / 255 * amount);
            adds(&b, part);
        }
        adds(&b, ")");
        s = mix + length;
    }
    adds(&b, s);
    return b.s;
}

/* Copies a page, with the season's parts in place of its own. Parts can hold parts. */
static void dress(Buf *b, const char *path, const char *page, const char *file, const char *season)
{
    Part p, new;
    while (next_part(path, page, &p)) {
        const char *s = season;
        int found = 0;
        add(b, page, (size_t)(p.start - page));
        while (!found && next_part(file, s, &new)) {
            found = strcmp(new.name, p.name) == 0;
            s = new.stop;
        }
        if (found) add_with_year(b, new.inside);
        else dress(b, path, p.inside, file, season);
        page = p.stop;
    }
    adds(b, page);
}

/* Counts from January 1, which is day 1. */
static int day_of_year(int year, int month, int day)
{
    static const int before[] = {0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334};
    int leap = (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
    return before[month - 1] + day + (leap && month > 2);
}

/* Easter is the first Sunday after the first full moon of spring. This is the usual way
   to work that out without a telescope (Meeus, Jones and Butcher). */
static int easter(int year)
{
    int moon = year % 19, century = year / 100, rest = year % 100;
    int h = (19 * moon + century - century / 4 - (century - (century + 8) / 25 + 1) / 3 + 15) % 30;
    int sunday = (32 + 2 * (century % 4) + 2 * (rest / 4) - h - rest % 4) % 7;
    int late = (moon + 11 * h + 22 * sunday) / 451;
    int date = h + sunday - 7 * late + 114;
    return day_of_year(year, date / 31, date % 31 + 1);
}

static int day_in(int year, int month, int day)
{
    return month == EASTER ? easter(year) + day : day_of_year(year, month, day);
}

static const char *todays_season(void)
{
    const char *today = getenv("TODAY"), *name = getenv("SEASON");
    time_t now = time(NULL) + 8 * 60 * 60; /* the Philippines is 8 hours ahead of GMT */
    struct tm *t = gmtime(&now);
    int year = t->tm_year + 1900, month = t->tm_mon + 1, day = t->tm_mday;
    size_t i;

    if (today && *today && (sscanf(today, "%d-%d-%d", &year, &month, &day) != 3 || month < 1 || month > 12))
        fail(NULL, "TODAY should look like 2027-02-14.");
    snprintf(new_year, sizeof new_year, "%d", month > 6 ? year + 1 : year);
    if (name && *name) return strcmp(name, "none") == 0 ? NULL : name;

    for (i = 0; i < sizeof seasons / sizeof *seasons; i++) {
        const Season *s = &seasons[i];
        int now_is = day_of_year(year, month, day);
        int from = day_in(year, s->month, s->day), to = day_in(year, s->to_month, s->to_day);
        /* New Year starts in one year and ends in the next. */
        if (from <= to ? now_is >= from && now_is <= to : now_is >= from || now_is <= to) return s->name;
    }
    return NULL;
}

int main(int argc, char **argv)
{
    const char *name = todays_season(), *season = "";
    Buf file = {0}, *page = grab(NULL, sizeof *page * (size_t)argc);
    int i;

    addall(&file, FOLDER, name ? name : "", ".html", NULL);
    if (name) season = plain_colors(file.s, read_file(file.s));

    /* Dress every page before writing any, so a mistake never leaves the site half done. */
    for (i = 1; i < argc; i++) {
        memset(&page[i], 0, sizeof *page);
        dress(&page[i], argv[i], read_file(argv[i]), file.s, season);
    }
    for (i = 1; i < argc; i++) write_file(argv[i], &page[i]);

    printf("The pond today: %s (%d pages)\n", name ? name : "as always", argc - 1);
    return 0;
}
