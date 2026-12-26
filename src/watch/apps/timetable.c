/* SPDX-License-Identifier: Apache-2.0
 * Samsung Galaxy Fit3 timetable app. Uses only functions declared in ui.h.
 * Time is deliberately a manual fallback: Monday 10:00 AM.
 */
#include "ui.h"
#include "timetable_data.h"

#define C_BG       0x0000
#define C_TT_CARD     0x10A3  /* close RGB565 approximation of #12151C */
#define C_BLUE     0x3C1F  /* #3B82F6 */
#define C_GREEN    0x05B5  /* #10B981 */
#define C_PURPLE   0xA15F  /* #A855F7 */
#define C_CYAN     0x06B6  /* #06B6D4 */
#define C_MUTED2   0x9CF3
#define C_BORDER   0x2147
#define C_WHITE2   0xFFFF
#define SCREEN_HOME 0
#define SCREEN_GRID 1
#define SCREEN_DAY  2
#define CARD_X 10
#define CARD_W 236
#define INNER_X 12
#define INNER_W 208
#define LINE_H 28
#define CARD_GAP 8

typedef struct {
    lv_obj_t *root;
    u8 screen;
    u8 day;
    u8 selected_entry;
    u16 now_min;
    char time_line[48];
    char end_line[48];
    char meta_line[96];
    char progress_line[48];
    char status_line[12];
} TimetableState;

static u16 type_color(u8 type) {
    if (type == TT_LAB) return C_GREEN;
    if (type == TT_TUTORIAL) return C_PURPLE;
    if (type == TT_BREAK) return C_CYAN;
    return C_BLUE;
}

static char *append_time(char *out, u16 mins) {
    u16 hour = (u16)(mins / 60u);
    u16 minute = (u16)(mins % 60u);
    u16 shown = (u16)(hour % 12u);
    if (!shown) shown = 12;
    out = put(out, "");
    out = putn(out, shown, 1);
    out = put(out, ":");
    out = putn(out, minute, 2);
    return put(out, hour >= 12 ? " PM" : " AM");
}

static void make_time_range(char *out, const tt_entry_t *entry) {
    out = append_time(out, entry->start_min);
    out = put(out, " - ");
    append_time(out, entry->end_min);
}

static int name_lines(const char *name) {
    int n = 0;
    int len = 0;
    if (!name) return 1;
    while (name[len]) len++;
    /* At 208 px and the 24 px native small font, reserve 15 ASCII chars per line. */
    n = (len + 14) / 15;
    if (n < 1) n = 1;
    return n;
}

static lv_obj_t *safe_box(lv_obj_t *parent, int x, int y, int w, int h, int radius, u16 color) {
    lv_obj_t *obj;
    if (!parent || w <= 0 || h <= 0) return 0;
    obj = lv_obj_create(parent);
    if (!obj) return 0;
    lv_obj_set_size(obj, w, h);
    lv_obj_set_pos(obj, x, y);
    lv_obj_clear_flag(obj, FL_SCROLLABLE);
    set_bg_color(obj, color);
    set_bg_opa(obj, 255);
    set_border_width(obj, 0);
    set_radius(obj, radius);
    set_pad_all(obj, 0);
    return obj;
}

static lv_obj_t *safe_text(lv_obj_t *parent, int x, int y, int w, const void *font, u16 color, const char *text) {
    lv_obj_t *label;
    if (!parent || !text || w <= 0) return 0;
    label = lv_label_create(parent);
    if (!label) return 0;
    lv_obj_set_pos(label, x, y);
    lv_obj_set_width(label, w);
    set_text_color(label, color);
    set_text_align(label, ALIGN_LEFT);
    lv_label_set_text(label, text);
    if (font) set_text_font(label, font);
    return label;
}

static void clear_screen(TimetableState *s) {
    if (!s || !s->root) return;
    lv_obj_clean(s->root);
    set_bg_color(s->root, C_BG);
    set_bg_opa(s->root, 255);
}

static void show_home(TimetableState *s);
static void show_grid(TimetableState *s);
static void show_day(TimetableState *s);

static void home_button(lv_event_t *e) {
    TimetableState *s = (TimetableState *)lv_event_get_user_data(e);
    if (!s || lv_event_get_code(e) != EV_CLICKED) return;
    show_grid(s);
}

static void grid_home_button(lv_event_t *e) {
    TimetableState *s = (TimetableState *)lv_event_get_user_data(e);
    if (!s || lv_event_get_code(e) != EV_CLICKED) return;
    show_home(s);
}


/* Each tile has its own small heap context, freed when the root is cleaned only by app close.
 * To avoid per-tile allocations, day selection is handled by six dedicated callbacks. */
static void select_mon(lv_event_t *e) { TimetableState *s=(TimetableState *)lv_event_get_user_data(e); if(s&&lv_event_get_code(e)==EV_CLICKED){s->day=0;show_day(s);} }
static void select_tue(lv_event_t *e) { TimetableState *s=(TimetableState *)lv_event_get_user_data(e); if(s&&lv_event_get_code(e)==EV_CLICKED){s->day=1;show_day(s);} }
static void select_wed(lv_event_t *e) { TimetableState *s=(TimetableState *)lv_event_get_user_data(e); if(s&&lv_event_get_code(e)==EV_CLICKED){s->day=2;show_day(s);} }
static void select_thu(lv_event_t *e) { TimetableState *s=(TimetableState *)lv_event_get_user_data(e); if(s&&lv_event_get_code(e)==EV_CLICKED){s->day=3;show_day(s);} }
static void select_fri(lv_event_t *e) { TimetableState *s=(TimetableState *)lv_event_get_user_data(e); if(s&&lv_event_get_code(e)==EV_CLICKED){s->day=4;show_day(s);} }
static void select_sat(lv_event_t *e) { TimetableState *s=(TimetableState *)lv_event_get_user_data(e); if(s&&lv_event_get_code(e)==EV_CLICKED){s->day=5;show_day(s);} }
static void back_to_grid(lv_event_t *e) { TimetableState *s=(TimetableState *)lv_event_get_user_data(e); if(s&&lv_event_get_code(e)==EV_CLICKED)show_grid(s); }
static void previous_day(lv_event_t *e) { TimetableState *s=(TimetableState *)lv_event_get_user_data(e); if(s&&lv_event_get_code(e)==EV_CLICKED){s->day=(u8)(s->day ? s->day-1 : 5);show_day(s);} }
static void next_day(lv_event_t *e) { TimetableState *s=(TimetableState *)lv_event_get_user_data(e); if(s&&lv_event_get_code(e)==EV_CLICKED){s->day=(u8)((s->day+1)%TT_DAY_COUNT);show_day(s);} }

static void add_card(TimetableState *s, int *cursor, const tt_entry_t *entry) {
    int lines, card_h, y;
    lv_obj_t *card;
    lv_obj_t *accent;
    if (!s || !cursor || !entry) return;
    lines = name_lines(entry->name);
    card_h = 16 + 25 + 6 + lines * LINE_H + 8;
    if (entry->type != TT_BREAK) card_h += 22;
    y = *cursor;
    card = safe_box(s->root, CARD_X, y, CARD_W, card_h, 16, C_TT_CARD);
    if (!card) return;
    accent = safe_box(card, 0, 0, 4, card_h, 2, type_color(entry->type));
    (void)accent;
    make_time_range(s->time_line, entry);
    safe_text(card, INNER_X, 8, INNER_W, FT_SMALL, type_color(entry->type), s->time_line);
    safe_text(card, INNER_X, 34, INNER_W, FT_SMALL, C_WHITE2, entry->name);
    if (entry->type != TT_BREAK) {
        char *p = s->meta_line;
        p = put(p, entry->code); p = put(p, " | "); p = put(p, entry->room); p = put(p, " | "); put(p, entry->prof);
        safe_text(card, INNER_X, 34 + lines * LINE_H, INNER_W, FT_SMALL, C_MUTED2, s->meta_line);
    }
    *cursor = y + card_h + CARD_GAP;
}

static void show_day(TimetableState *s) {
    const tt_day_t *day;
    int y = 8;
    int i;
    lv_obj_t *head;
    if (!s || s->day >= TT_DAY_COUNT) return;
    clear_screen(s);
    s->screen = SCREEN_DAY;
    day = &TT_DAYS[s->day];
    head = safe_box(s->root, 10, y, 236, 48, 12, C_BG);
    if (!head) return;
    safe_text(head, 0, 8, 34, FT_BTN, C_WHITE2, "<");
    safe_text(head, 42, 8, 150, FT_BTN, C_WHITE2, day->full_name);
    { char *p = s->time_line; p = putn(p, (u32)s->day + 1u, 1); p = put(p, "/6"); safe_text(head, 194, 12, 42, FT_SMALL, C_MUTED2, s->time_line); }
    lv_obj_add_event_cb(head, back_to_grid, EV_CLICKED, s);
    lv_obj_add_flag(s->root, FL_SCROLLABLE);
    lv_obj_set_scrollbar_mode(s->root, 0);
    y += 56;
    for (i = 0; i < day->count; i++) add_card(s, &y, &day->entries[i]);
    {
        lv_obj_t *prev = safe_box(s->root, 10, y, 108, 42, 14, C_TT_CARD);
        lv_obj_t *next = safe_box(s->root, 138, y, 108, 42, 14, C_TT_CARD);
        if (prev) { safe_text(prev, 0, 8, 108, FT_BTN, C_WHITE2, "< PREV"); lv_obj_add_event_cb(prev, previous_day, EV_CLICKED, s); }
        if (next) { safe_text(next, 0, 8, 108, FT_BTN, C_WHITE2, "NEXT >"); lv_obj_add_event_cb(next, next_day, EV_CLICKED, s); }
    }
}

static void show_grid(TimetableState *s) {
    static void (*const handlers[TT_DAY_COUNT])(lv_event_t *) = { select_mon, select_tue, select_wed, select_thu, select_fri, select_sat };
    int i;
    int y = 12;
    if (!s) return;
    clear_screen(s);
    s->screen = SCREEN_GRID;
    safe_text(s->root, 14, y, 220, FT_NAME, C_WHITE2, "TIMETABLE");
    y += 38;
    safe_text(s->root, 14, y, 220, FT_SMALL, C_MUTED2, "Select a Day");
    y += 42;
    for (i = 0; i < TT_DAY_COUNT; i++) {
        int col = i & 1;
        int row = i >> 1;
        int x = 10 + col * 128;
        int ty = y + row * 94;
        lv_obj_t *tile = safe_box(s->root, x, ty, 118, 82, 16, C_TT_CARD);
        if (!tile) continue;
        if (i == s->day) set_bg_color(tile, C_BLUE);
        safe_text(tile, 10, 12, 98, FT_BTN, C_WHITE2, TT_DAYS[i].short_name);
        safe_text(tile, 10, 44, 98, FT_SMALL, C_MUTED2, TT_DAYS[i].summary_text);
        lv_obj_add_event_cb(tile, handlers[i], EV_CLICKED, s);
    }
    {
        lv_obj_t *home = safe_box(s->root, 10, 366, 236, 28, 12, C_TT_CARD);
        if (home) { safe_text(home, 0, 2, 236, FT_SMALL, C_WHITE2, "HOME"); lv_obj_add_event_cb(home, grid_home_button, EV_CLICKED, s); }
    }
}

static void show_home(TimetableState *s) {
    const tt_day_t *day;
    const tt_entry_t *current = 0;
    const tt_entry_t *next = 0;
    int i;
    int y = 12;
    int lines;
    int card_h;
    lv_obj_t *card;
    if (!s) return;
    clear_screen(s);
    s->screen = SCREEN_HOME;
    s->day = 0;
    s->now_min = 600;
    day = &TT_DAYS[0];
    for (i = 0; i < day->count; i++) {
        const tt_entry_t *e = &day->entries[i];
        if (s->now_min >= e->start_min && s->now_min < e->end_min) { current = e; if (i + 1 < day->count) next = &day->entries[i + 1]; break; }
        if (s->now_min < e->start_min) { next = e; break; }
    }
    safe_text(s->root, 12, y, 164, FT_BTN, C_WHITE2, "MON | 10:00 AM");
    if (current && current->type == TT_BREAK) put(s->status_line, "BREAK");
    else if (current) put(s->status_line, "LIVE");
    else put(s->status_line, "NEXT");
    {
        lv_obj_t *pill = safe_box(s->root, 184, y - 2, 60, 28, 14, current && current->type == TT_BREAK ? C_CYAN : C_GREEN);
        if (pill) safe_text(pill, 0, 2, 60, FT_SMALL, C_WHITE2, s->status_line);
    }
    y += 38;
    if (!current) current = next;
    if (!current) current = &day->entries[0];
    lines = name_lines(current->name);
    card_h = 32 + 24 + lines * LINE_H + 112;
    card = safe_box(s->root, 10, y, 236, card_h, 16, C_TT_CARD);
    if (card) {
        safe_box(card, 0, 0, 4, card_h, 2, type_color(current->type));
        make_time_range(s->time_line, current);
        safe_text(card, 12, 8, 208, FT_SMALL, type_color(current->type), s->time_line);
        safe_text(card, 12, 34, 208, FT_NAME, C_WHITE2, current->name);
        {
            char *p = s->meta_line;
            p = put(p, current->code); p = put(p, " | ");
            *p++ = (char)current->type; *p = 0;
        }
        safe_text(card, 12, 34 + lines * LINE_H, 208, FT_SMALL, C_MUTED2, s->meta_line);
        if (current->type != TT_BREAK) {
            char *p = s->progress_line;
            p = put(p, current->room); p = put(p, " | "); put(p, current->prof);
            safe_text(card, 12, 60 + lines * LINE_H, 208, FT_SMALL, C_MUTED2, s->progress_line);
        }
        safe_box(card, 12, 88 + lines * LINE_H, 208, 6, 3, type_color(current->type));
        if (next) {
            make_time_range(s->end_line, next);
            safe_text(card, 12, 102 + lines * LINE_H, 208, FT_SMALL, C_MUTED2, "NEXT CLASS");
            safe_text(card, 12, 126 + lines * LINE_H, 208, FT_SMALL, C_WHITE2, next->name);
        }
    }
    y += card_h + 12;
    {
        lv_obj_t *button = safe_box(s->root, 10, y, 236, 48, 18, C_BLUE);
        if (button) { safe_text(button, 0, 11, 236, FT_BTN, C_WHITE2, "Full Timetable"); lv_obj_add_event_cb(button, home_button, EV_CLICKED, s); }
    }
}

static void *timetable_create(lv_obj_t *root) {
    TimetableState *s;
    if (!root) return 0;
    s = (TimetableState *)app_malloc(sizeof(TimetableState));
    if (!s) return 0;
    fill8(s, 0, sizeof(TimetableState));
    s->root = root;
    s->day = 0;
    show_home(s);
    return s;
}

static int timetable_back(void *state) {
    TimetableState *s = (TimetableState *)state;
    if (!s) return 0;
    if (s->screen == SCREEN_DAY) { show_grid(s); return 1; }
    if (s->screen == SCREEN_GRID) { show_home(s); return 1; }
    return 0;
}

static void timetable_destroy(void *state) {
    TimetableState *s = (TimetableState *)state;
    if (s) app_free(s);
}

APP_EXPORT(timetable, "Timetable", 0, timetable_create, timetable_back, timetable_destroy)
