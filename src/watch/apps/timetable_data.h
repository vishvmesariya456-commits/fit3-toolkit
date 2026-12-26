#ifndef TIMETABLE_DATA_H
#define TIMETABLE_DATA_H

#include <stdint.h>

/*
 * BVM B.Tech EL Sem 4 | Div 11 | Batch A11 | Tut P11
 * Target: Samsung Galaxy Fit3 (R390XXU0AZA3, fit3-toolkit)
 * Pure 7-bit ASCII only (no bullet/em-dash glyphs that render as boxes).
 * Times stored as minutes from midnight (e.g. 10:00 AM = 600, 2:00 PM = 840).
 */

typedef enum {
    TT_LECTURE  = 'L', /* Blue   #3B82F6 */
    TT_LAB      = 'P', /* Green  #10B981 */
    TT_TUTORIAL = 'T', /* Purple #A855F7 */
    TT_BREAK    = 'B'  /* Cyan   #06B6D4 */
} tt_type_t;

typedef struct {
    uint16_t start_min;
    uint16_t end_min;
    uint8_t  type;       /* tt_type_t */
    const char *name;    /* Full subject name, wrapped cleanly */
    const char *code;    /* "" for Break */
    const char *room;    /* "" for Break */
    const char *prof;    /* "" for Break */
} tt_entry_t;

typedef struct {
    const char *short_name;   /* "MON".."SAT" */
    const char *full_name;    /* "Monday".."Saturday" */
    const char *summary_text; /* Pure ASCII, e.g. "3L | 1P" */
    const tt_entry_t *entries;
    uint8_t count;
} tt_day_t;

static const tt_entry_t TT_MON[] = {
    {  600,  715, TT_LAB,     "Control Systems Lab",              "208EL", "F204", "DMP" },
    {  715,  840, TT_BREAK,   "Break",                            "",      "",     ""    },
    {  840,  895, TT_LECTURE, "Mathematics - III",                "201BS", "A218", "RBG" },
    {  900,  955, TT_LECTURE, "Analog Integrated Circuit",        "205EL", "A218", "AAD" },
    {  960, 1015, TT_LECTURE, "Control Systems",                  "208EL", "A218", "DMP" }
};

static const tt_entry_t TT_TUE[] = {
    {  600,  715, TT_LAB,     "Microcontrollers Lab",             "206EL", "F103", "MSH" },
    {  715,  840, TT_BREAK,   "Break",                            "",      "",     ""    },
    {  840,  895, TT_LECTURE, "Microcontrollers",                 "206EL", "A218", "MSH" },
    {  900,  955, TT_LECTURE, "Control Systems",                  "208EL", "A219", "DMP" },
    {  960, 1015, TT_LECTURE, "Mathematics - III",                "201BS", "A218", "RBG" },
    { 1020, 1080, TT_LECTURE, "Analog and Digital Communication", "207EL", "A218", "NRA" }
};

static const tt_entry_t TT_WED[] = {
    {  600,  715, TT_LAB,     "Analog Integrated Circuit Lab",    "205EL", "F404", "SPS" },
    {  715,  960, TT_BREAK,   "Break",                            "",      "",     ""    },
    {  960, 1015, TT_LECTURE, "Microcontrollers",                 "206EL", "A218", "MSH" },
    { 1020, 1080, TT_LECTURE, "Analog Integrated Circuit",        "205EL", "A218", "AAD" }
};

static const tt_entry_t TT_THU[] = {
    {  600,  655, TT_LECTURE, "Microcontrollers",                 "206EL", "A218", "MSH" },
    {  660,  715, TT_LECTURE, "Analog and Digital Communication", "207EL", "A218", "NRA" },
    {  715,  960, TT_BREAK,   "Break",                            "",      "",     ""    },
    {  960, 1080, TT_LAB,     "Analog and Digital Comm Lab",      "207EL", "F305", "NRA" }
};

static const tt_entry_t TT_FRI[] = {
    {  600,  655, TT_LECTURE, "Mathematics - III",                "201BS", "A218", "RBG" },
    {  660,  715, TT_LECTURE, "Analog Integrated Circuit",        "205EL", "A218", "AAD" },
    {  715,  840, TT_BREAK,   "Break",                            "",      "",     ""    },
    {  840,  900, TT_TUTORIAL,"Mathematics - III Tut P11",        "201BS", "A205", "RBG" },
    {  900,  955, TT_LECTURE, "Control Systems",                  "208EL", "A218", "DMP" },
    {  960, 1080, TT_LAB,     "Mini Project Lab",                 "202PW", "F404", "DMP" }
};

static const tt_entry_t TT_SAT[] = {
    {  660,  715, TT_LECTURE, "Analog and Digital Communication", "207EL", "A218", "NRA" }
};

#define TT_DAY_COUNT 6

static const tt_day_t TT_DAYS[TT_DAY_COUNT] = {
    { "MON", "Monday",    "3L | 1P",      TT_MON, (uint8_t)(sizeof(TT_MON) / sizeof(TT_MON[0])) },
    { "TUE", "Tuesday",   "4L | 1P",      TT_TUE, (uint8_t)(sizeof(TT_TUE) / sizeof(TT_TUE[0])) },
    { "WED", "Wednesday", "2L | 1P",      TT_WED, (uint8_t)(sizeof(TT_WED) / sizeof(TT_WED[0])) },
    { "THU", "Thursday",  "2L | 1P",      TT_THU, (uint8_t)(sizeof(TT_THU) / sizeof(TT_THU[0])) },
    { "FRI", "Friday",    "3L | 1T | 1P", TT_FRI, (uint8_t)(sizeof(TT_FRI) / sizeof(TT_FRI[0])) },
    { "SAT", "Saturday",  "1L",           TT_SAT, (uint8_t)(sizeof(TT_SAT) / sizeof(TT_SAT[0])) }
};

#endif /* TIMETABLE_DATA_H */
