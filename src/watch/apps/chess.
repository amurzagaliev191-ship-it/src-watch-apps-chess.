#include "ui.h"
#include <stdlib.h>

#define CELL 30
#define OFF_X 8
#define OFF_Y 76
#define SPR_W 16
#define SPR_H 16

static const uint16_t SPRITES[7][16] = {
    {0},
    {0x0000,0x0000,0x0000,0x03C0,0x07E0,0x07E0,0x03C0,0x07E0,0x03C0,0x03C0,0x07E0,0x07E0,0x0FF0,0x1FF8,0x1FF8,0x0000},
    {0x0000,0x01C0,0x07E0,0x0FF0,0x1FF8,0x1DF8,0x1FF0,0x0FE0,0x07E0,0x07C0,0x0FE0,0x0FF0,0x1FF8,0x1FF8,0x0000,0x0000},
    {0x0000,0x0180,0x03C0,0x07E0,0x0660,0x07E0,0x03C0,0x07E0,0x07E0,0x03C0,0x03C0,0x07E0,0x0FF0,0x1FF8,0x1FF8,0x0000},
    {0x0000,0x1B6C,0x1B6C,0x1FFC,0x0FF8,0x07F0,0x07F0,0x07F0,0x07F0,0x07F0,0x07F0,0x0FF8,0x1FFC,0x1FFC,0x0000,0x0000},
    {0x0000,0x1188,0x5BD2,0x5BD2,0x7FFE,0x3FFC,0x1FF8,0x0FF0,0x0FF0,0x07E0,0x07E0,0x0FF0,0x1FF8,0x3FFC,0x0000,0x0000},
    {0x0180,0x07E0,0x0180,0x03C0,0x1FF8,0x3FFC,0x3FFC,0x1FF8,0x0FF0,0x07E0,0x07E0,0x0FF0,0x1FF8,0x3FFC,0x3FFC,0x0000}
};

static const int VAL[7] = {0, 10, 30, 32, 50, 90, 900};

typedef struct {
    int8_t b[64];
    int sel, last_f, last_t, turn, cap_w, cap_b;
    lv_obj_t *cells[64];
    lv_obj_t *canv[64];
    lv_color_t buf[64][SPR_W * SPR_H];
    lv_obj_t *status;
    lv_obj_t *score;
} chess_t;

static void draw_piece(chess_t *s, int idx) {
    int8_t p = s->b[idx];
    lv_color_t *px = s->buf[idx];
    if (p == 0) {
        lv_obj_add_flag(s->canv[idx], LV_OBJ_FLAG_HIDDEN);
        return;
    }
    lv_obj_clear_flag(s->canv[idx], LV_OBJ_FLAG_HIDDEN);
    int ap = abs(p);
    lv_color_t fill = (p > 0) ? lv_color_hex(0xFFFFFF) : lv_color_hex(0x1A202C);
    lv_color_t edge = (p > 0) ? lv_color_hex(0x111111) : lv_color_hex(0xF7FAFC);

    for (int y = 0; y < SPR_H; y++) {
        for (int x = 0; x < SPR_W; x++) {
            int on = (SPRITES[ap][y] >> (15 - x)) & 1;
            if (on) {
                px[y * SPR_W + x] = fill;
            } else {
                int near = 0;
                for (int dy = -1; dy <= 1; dy++) {
                    for (int dx = -1; dx <= 1; dx++) {
                        int nx = x + dx, ny = y + dy;
                        if (nx >= 0 && nx < 16 && ny >= 0 && ny < 16) {
                            if ((SPRITES[ap][ny] >> (15 - nx)) & 1) near = 1;
                        }
                    }
                }
                px[y * SPR_W + x] = near ? edge : lv_color_hex(0x00FF00);
            }
        }
    }
    lv_obj_invalidate(s->canv[idx]);
}

static int valid_move(const int8_t *b, int f, int t) {
    if (f == t) return 0;
    int8_t p = b[f], dst = b[t];
    if ((p > 0 && dst > 0) || (p < 0 && dst < 0)) return 0;
    int fx = f % 8, fy = f / 8, tx = t % 8, ty = t / 8;
    int dx = tx - fx, dy = ty - fy, adx = abs(dx), ady = abs(dy), ap = abs(p);

    if (ap == 1) {
        int dir = (p > 0) ? -1 : 1, start = (p > 0) ? 6 : 1;
        if (dx == 0 && dst == 0) {
            if (dy == dir) return 1;
            if (fy == start && dy == 2 * dir && b[f + dir * 8] == 0) return 1;
        }
        if (adx == 1 && dy == dir && dst != 0) return 1;
        return 0;
    }
    if (ap == 2) return (adx == 1 && ady == 2) || (adx == 2 && ady == 1);
    if (ap == 6) return adx <= 1 && ady <= 1;
    if (ap == 3 && adx != ady) return 0;
    if (ap == 4 && dx != 0 && dy != 0) return 0;
    if (ap == 5 && dx != 0 && dy != 0 && adx != ady) return 0;

    int sx = (dx == 0) ? 0 : (dx > 0 ? 1 : -1);
    int sy = (dy == 0) ? 0 : (dy > 0 ? 1 : -1);
    int cx = fx + sx, cy = fy + sy;
    while (cx != tx || cy != ty) {
        if (b[cy * 8 + cx] != 0) return 0;
        cx += sx; cy += sy;
    }
    return 1;
}

static void redraw(chess_t *s) {
    for (int i = 0; i < 64; i++) {
        int dark = ((i / 8) + (i % 8)) % 2;
        uint32_t col = dark ? 0xAE8A68 : 0xECDAB9;
        if (i == s->last_f || i == s->last_t) col = dark ? 0xAAA23A : 0xCDD26A;
        if (i == s->sel) col = 0xF6E05E;
        else if (s->sel >= 0 && valid_move(s->b, s->sel, i)) {
            col = (s->b[i] < 0) ? 0xFC8181 : 0x68D391;
        }
        lv_obj_set_style_bg_color(s->cells[i], lv_color_hex(col), 0);
        draw_piece(s, i);
    }
    lv_label_set_text_fmt(s->score, "W:+%d   B:+%d", s->cap_w, s->cap_b);
}

static void reset_game(chess_t *s) {
    int8_t init[64] = {
        -4,-2,-3,-5,-6,-3,-2,-4,-1,-1,-1,-1,-1,-1,-1,-1,
         0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
         0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
         1, 1, 1, 1, 1, 1, 1, 1, 4, 2, 3, 5, 6, 3, 2, 4
    };
    for (int i = 0; i < 64; i++) s->b[i] = init[i];
    s->sel = -1; s->last_f = -1; s->last_t = -1;
    s->turn = 1; s->cap_w = 0; s->cap_b = 0;
    lv_label_set_text(s->status, "Your turn");
    redraw(s);
}

static void on_new(lv_event_t *e) { reset_game(lv_event_get_user_data(e)); }

static void ai_move(chess_t *s) {
    int bf = -1, bt = -1, bsc = -99999;
    int8_t tmp[64];

    for (int f = 0; f < 64; f++) {
        if (s->b[f] >= 0) continue;
        for (int t = 0; t < 64; t++) {
            if (!valid_move(s->b, f, t)) continue;
            for (int k = 0; k < 64; k++) tmp[k] = s->b[k];

            int sc = (tmp[t] > 0) ? VAL[tmp[t]] * 10 : 0;
            tmp[t] = tmp[f];
            if (tmp[t] == -1 && t / 8 == 7) { tmp[t] = -5; sc += 70; }
            tmp[f] = 0;

            int tx = t % 8, ty = t / 8;
            if (tx >= 2 && tx <= 5 && ty >= 2 && ty <= 5) sc += 4;
            if (abs(s->b[f]) == 6 && f / 8 == 0 && t / 8 > 0) sc -= 15;

            int max_loss = 0;
            for (int wf = 0; wf < 64; wf++) {
                if (tmp[wf] <= 0) continue;
                for (int wt = 0; wt < 64; wt++) {
                    if (tmp[wt] < 0 && valid_move(tmp, wf, wt)) {
                        int loss = VAL[-tmp[wt]] * 9;
                        if (loss > max_loss) max_loss = loss;
                    }
                }
            }
            sc -= max_loss;
            sc += (rand() % 5);

            if (sc > bsc) { bsc = sc; bf = f; bt = t; }
        }
    }

    if (bf >= 0) {
        int win = (s->b[bt] == 6);
        if (s->b[bt] > 0) s->cap_b += VAL[s->b[bt]] / 10;
        s->b[bt] = s->b[bf];
        if (s->b[bt] == -1 && bt / 8 == 7) s->b[bt] = -5;
        s->b[bf] = 0;
        s->last_f = bf; s->last_t = bt;
        if (win) {
            lv_label_set_text(s->status, "Black wins!");
            s->turn = 0;
            return;
        }
        lv_label_set_text(s->status, "Your turn");
    }
    s->turn = 1;
}

static void on_cell(lv_event_t *e) {
    chess_t *s = lv_event_get_user_data(e);
    if (s->turn != 1) return;
    int idx = (int)(intptr_t)lv_obj_get_user_data(lv_event_get_target(e));
    if (s->sel < 0) {
        if (s->b[idx] > 0) { s->sel = idx; redraw(s); }
    } else if (s->sel == idx) {
        s->sel = -1; redraw(s);
    } else if (valid_move(s->b, s->sel, idx)) {
        int win = (s->b[idx] == -6);
        if (s->b[idx] < 0) s->cap_w += VAL[-s->b[idx]] / 10;
        s->b[idx] = s->b[s->sel];
        if (s->b[idx] == 1 && idx / 8 == 0) s->b[idx] = 5;
        s->b[s->sel] = 0;
        s->last_f = s->sel; s->last_t = idx; s->sel = -1;
        if (win) {
            lv_label_set_text(s->status, "You win!");
            s->turn = 0; redraw(s); return;
        }
        s->turn = -1;
        ai_move(s);
        redraw(s);
    } else if (s->b[idx] > 0) {
        s->sel = idx; redraw(s);
    }
}

void *create(lv_obj_t *root) {
    chess_t *s = app_malloc(sizeof(chess_t));
    lv_obj_set_style_bg_color(root, lv_color_hex(0x14171D), 0);

    s->status = lv_label_create(root);
    lv_obj_set_pos(s->status, 14, 38);
    lv_obj_set_style_text_color(s->status, lv_color_hex(0xFFFFFF), 0);

    lv_obj_t *btn = lv_btn_create(root);
    lv_obj_set_size(btn, 64, 28);
    lv_obj_set_pos(btn, 178, 32);
    lv_obj_set_style_bg_color(btn, lv_color_hex(0x2D3748), 0);
    lv_obj_add_event_cb(btn, on_new, LV_EVENT_CLICKED, s);
    lv_obj_t *bl = lv_label_create(btn);
    lv_label_set_text(bl, "New");
    lv_obj_center(bl);

    for (int i = 0; i < 64; i++) {
        lv_obj_t *c = lv_obj_create(root);
        lv_obj_set_size(c, CELL, CELL);
        lv_obj_set_pos(c, OFF_X + (i % 8) * CELL, OFF_Y + (i / 8) * CELL);
        lv_obj_set_style_radius(c, 0, 0);
        lv_obj_set_style_border_width(c, 0, 0);
        lv_obj_set_style_pad_all(c, 0, 0);
        lv_obj_clear_flag(c, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_set_user_data(c, (void *)(intptr_t)i);
        lv_obj_add_event_cb(c, on_cell, LV_EVENT_CLICKED, s);
        s->cells[i] = c;

        lv_obj_t *cv = lv_canvas_create(c);
        lv_canvas_set_buffer(cv, s->buf[i], SPR_W, SPR_H, LV_IMG_CF_TRUE_COLOR_CHROMA_KEYED);
        lv_obj_center(cv);
        lv_obj_add_flag(cv, LV_OBJ_FLAG_EVENT_BUBBLE);
        s->canv[i] = cv;
    }

    s->score = lv_label_create(root);
    lv_obj_set_pos(s->score, 14, 326);
    lv_obj_set_style_text_color(s->score, lv_color_hex(0xCBD5E0), 0);

    reset_game(s);
    return s;
}

int back(void *state) { return 0; }
void destroy(void *state) { app_free(state); }
