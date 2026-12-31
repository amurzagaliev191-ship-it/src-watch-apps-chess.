#include "../ui.h"

#define CELL 30
#define OFF_X 8
#define OFF_Y 76

typedef struct {
    int8_t b[64];
    int8_t tmp[64];
    int val[7];
    int sel, last_f, last_t, turn, cap_w, cap_b;
    uint32_t rng;
    lv_obj_t *cells[64];
    lv_obj_t *pieces[64];
    lv_obj_t *lbls[64];
    lv_obj_t *status;
    lv_obj_t *score;
    char score_txt[24];
    char sym[2];
} chess_t;

static int my_abs(int x) { return x < 0 ? -x : x; }

static uint32_t my_rand(chess_t *s) {
    s->rng = s->rng * 1664525u + 1013904223u;
    return (s->rng >> 16);
}

static void upd_score(chess_t *s) {
    int w = s->cap_w, b = s->cap_b, p = 0;
    s->score_txt[p++] = 'W'; s->score_txt[p++] = ':'; s->score_txt[p++] = '+';
    if (w >= 10) s->score_txt[p++] = '0' + (w / 10);
    s->score_txt[p++] = '0' + (w % 10);
    s->score_txt[p++] = ' '; s->score_txt[p++] = ' ';
    s->score_txt[p++] = 'B'; s->score_txt[p++] = ':'; s->score_txt[p++] = '+';
    if (b >= 10) s->score_txt[p++] = '0' + (b / 10);
    s->score_txt[p++] = '0' + (b % 10);
    s->score_txt[p] = 0;
    lv_label_set_text(s->score, s->score_txt);
}

static int valid_move(const int8_t *b, int f, int t) {
    if (f == t) return 0;
    int8_t p = b[f], dst = b[t];
    if ((p > 0 && dst > 0) || (p < 0 && dst < 0)) return 0;
    int fx = f & 7, fy = f >> 3, tx = t & 7, ty = t >> 3;
    int dx = tx - fx, dy = ty - fy, adx = my_abs(dx), ady = my_abs(dy), ap = my_abs(p);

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
        if (b[(cy << 3) + cx] != 0) return 0;
        cx += sx; cy += sy;
    }
    return 1;
}

static void redraw(chess_t *s) {
    for (int i = 0; i < 64; i++) {
        int dark = ((i >> 3) + (i & 7)) & 1;
        uint32_t col = dark ? 0xAE8A68 : 0xECDAB9;
        if (i == s->last_f || i == s->last_t) col = dark ? 0xAAA23A : 0xCDD26A;
        if (i == s->sel) col = 0xF6E05E;
        else if (s->sel >= 0 && valid_move(s->b, s->sel, i)) {
            col = (s->b[i] < 0) ? 0xFC8181 : 0x68D391;
        }
        lv_obj_set_style_bg_color(s->cells[i], lv_color_hex(col), 0);

        int8_t p = s->b[i];
        if (p == 0) {
            lv_obj_add_flag(s->pieces[i], LV_OBJ_FLAG_HIDDEN);
        } else {
            lv_obj_clear_flag(s->pieces[i], LV_OBJ_FLAG_HIDDEN);
            lv_obj_set_style_bg_color(s->pieces[i],
                lv_color_hex(p > 0 ? 0xFFFFFF : 0x1A202C), 0);
            lv_obj_set_style_border_color(s->pieces[i],
                lv_color_hex(p > 0 ? 0x1A202C : 0xE2E8F0), 0);
            int ap = my_abs(p);
            char ch = 'P';
            if (ap == 2) ch = 'N';
            else if (ap == 3) ch = 'B';
            else if (ap == 4) ch = 'R';
            else if (ap == 5) ch = 'Q';
            else if (ap == 6) ch = 'K';
            s->sym[0] = ch; s->sym[1] = 0;
            lv_label_set_text(s->lbls[i], s->sym);
            lv_obj_set_style_text_color(s->lbls[i],
                lv_color_hex(p > 0 ? 0x111111 : 0xFFFFFF), 0);
        }
    }
    upd_score(s);
}

static void reset_game(chess_t *s) {
    for (int i = 0; i < 64; i++) s->b[i] = 0;
    s->b[0] = -4; s->b[1] = -2; s->b[2] = -3; s->b[3] = -5;
    s->b[4] = -6; s->b[5] = -3; s->b[6] = -2; s->b[7] = -4;
    for (int i = 8; i < 16; i++) s->b[i] = -1;
    for (int i = 48; i < 56; i++) s->b[i] = 1;
    s->b[56] = 4; s->b[57] = 2; s->b[58] = 3; s->b[59] = 5;
    s->b[60] = 6; s->b[61] = 3; s->b[62] = 2; s->b[63] = 4;

    s->sel = -1; s->last_f = -1; s->last_t = -1;
    s->turn = 1; s->cap_w = 0; s->cap_b = 0;
    lv_label_set_text(s->status, "Your turn");
    redraw(s);
}

static void on_new(lv_event_t *e) { reset_game(lv_event_get_user_data(e)); }

static void ai_move(chess_t *s) {
    int bf = -1, bt = -1, bsc = -99999;

    for (int f = 0; f < 64; f++) {
        if (s->b[f] >= 0) continue;
        for (int t = 0; t < 64; t++) {
            if (!valid_move(s->b, f, t)) continue;
            for (int k = 0; k < 64; k++) s->tmp[k] = s->b[k];

            int sc = (s->tmp[t] > 0) ? s->val[s->tmp[t]] * 10 : 0;
            s->tmp[t] = s->tmp[f];
            if (s->tmp[t] == -1 && (t >> 3) == 7) { s->tmp[t] = -5; sc += 70; }
            s->tmp[f] = 0;

            int tx = t & 7, ty = t >> 3;
            if (tx >= 2 && tx <= 5 && ty >= 2 && ty <= 5) sc += 4;
            if (my_abs(s->b[f]) == 6 && (f >> 3) == 0 && (t >> 3) > 0) sc -= 15;

            int max_loss = 0;
            for (int wf = 0; wf < 64; wf++) {
                if (s->tmp[wf] <= 0) continue;
                for (int wt = 0; wt < 64; wt++) {
                    if (s->tmp[wt] < 0 && valid_move(s->tmp, wf, wt)) {
                        int loss = s->val[-s->tmp[wt]] * 9;
                        if (loss > max_loss) max_loss = loss;
                    }
                }
            }
            sc -= max_loss;
            sc += (int)(my_rand(s) & 3);

            if (sc > bsc) { bsc = sc; bf = f; bt = t; }
        }
    }

    if (bf >= 0) {
        int win = (s->b[bt] == 6);
        if (s->b[bt] > 0) s->cap_b += s->val[s->b[bt]] / 10;
        s->b[bt] = s->b[bf];
        if (s->b[bt] == -1 && (bt >> 3) == 7) s->b[bt] = -5;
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
        if (s->b[idx] < 0) s->cap_w += s->val[-s->b[idx]] / 10;
        s->b[idx] = s->b[s->sel];
        if (s->b[idx] == 1 && (idx >> 3) == 0) s->b[idx] = 5;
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
    s->rng = lv_tick_get() ^ 0x5A3C91u;
    s->val[0] = 0; s->val[1] = 10; s->val[2] = 30; s->val[3] = 32;
    s->val[4] = 50; s->val[5] = 90; s->val[6] = 900;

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
        lv_obj_set_pos(c, OFF_X + (i & 7) * CELL, OFF_Y + (i >> 3) * CELL);
        lv_obj_set_style_radius(c, 0, 0);
        lv_obj_set_style_border_width(c, 0, 0);
        lv_obj_set_style_pad_all(c, 0, 0);
        lv_obj_clear_flag(c, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_set_user_data(c, (void *)(intptr_t)i);
        lv_obj_add_event_cb(c, on_cell, LV_EVENT_CLICKED, s);
        s->cells[i] = c;

        lv_obj_t *p = lv_obj_create(c);
        lv_obj_set_size(p, 24, 24);
        lv_obj_center(p);
        lv_obj_set_style_radius(p, 12, 0);
        lv_obj_set_style_border_width(p, 2, 0);
        lv_obj_set_style_pad_all(p, 0, 0);
        lv_obj_clear_flag(p, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_add_flag(p, LV_OBJ_FLAG_EVENT_BUBBLE);
        s->pieces[i] = p;

        lv_obj_t *l = lv_label_create(p);
        lv_obj_center(l);
        s->lbls[i] = l;
    }

    s->score = lv_label_create(root);
    lv_obj_set_pos(s->score, 14, 326);
    lv_obj_set_style_text_color(s->score, lv_color_hex(0xCBD5E0), 0);

    reset_game(s);
    return s;
}

int back(void *state) { return 0; }
void destroy(void *state) { app_free(state); }
