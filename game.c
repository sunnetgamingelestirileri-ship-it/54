/*
 * HABABAM SINIFI ARCADE - oyun mantigi + yazilim cizici
 * Platformdan bagimsiz: PS3'te main_ps3.c, bilgisayarda test.c kullanir.
 * Grafiklerin hepsi kodla cizilir, harici dosya gerekmez.
 */
#include "game.h"
#include <stdio.h>
#include <string.h>
#include <math.h>

#ifndef HI_PATH
#define HI_PATH "hababam_hi.dat"
#endif

#define RGB(r,g,b) ((uint32_t)(((r) << 16) | ((g) << 8) | (b)))

/* ------------------------------------------------------------ font 5x7 */
/* ASCII 32..90 (bosluk .. Z), sutun bazli, en ustteki satir = bit 0 */
static const unsigned char font[59][5] = {
    {0x00,0x00,0x00,0x00,0x00}, {0x00,0x00,0x5F,0x00,0x00}, {0x00,0x07,0x00,0x07,0x00},
    {0x14,0x7F,0x14,0x7F,0x14}, {0x24,0x2A,0x7F,0x2A,0x12}, {0x23,0x13,0x08,0x64,0x62},
    {0x36,0x49,0x56,0x20,0x50}, {0x00,0x08,0x07,0x03,0x00}, {0x00,0x1C,0x22,0x41,0x00},
    {0x00,0x41,0x22,0x1C,0x00}, {0x2A,0x1C,0x7F,0x1C,0x2A}, {0x08,0x08,0x3E,0x08,0x08},
    {0x00,0x80,0x70,0x30,0x00}, {0x08,0x08,0x08,0x08,0x08}, {0x00,0x00,0x60,0x60,0x00},
    {0x20,0x10,0x08,0x04,0x02}, {0x3E,0x51,0x49,0x45,0x3E}, {0x00,0x42,0x7F,0x40,0x00},
    {0x72,0x49,0x49,0x49,0x46}, {0x21,0x41,0x49,0x4D,0x33}, {0x18,0x14,0x12,0x7F,0x10},
    {0x27,0x45,0x45,0x45,0x39}, {0x3C,0x4A,0x49,0x49,0x31}, {0x41,0x21,0x11,0x09,0x07},
    {0x36,0x49,0x49,0x49,0x36}, {0x46,0x49,0x49,0x29,0x1E}, {0x00,0x00,0x14,0x00,0x00},
    {0x00,0x40,0x34,0x00,0x00}, {0x00,0x08,0x14,0x22,0x41}, {0x14,0x14,0x14,0x14,0x14},
    {0x00,0x41,0x22,0x14,0x08}, {0x02,0x01,0x59,0x09,0x06}, {0x3E,0x41,0x5D,0x59,0x4E},
    {0x7C,0x12,0x11,0x12,0x7C}, {0x7F,0x49,0x49,0x49,0x36}, {0x3E,0x41,0x41,0x41,0x22},
    {0x7F,0x41,0x41,0x41,0x3E}, {0x7F,0x49,0x49,0x49,0x41}, {0x7F,0x09,0x09,0x09,0x01},
    {0x3E,0x41,0x41,0x51,0x73}, {0x7F,0x08,0x08,0x08,0x7F}, {0x00,0x41,0x7F,0x41,0x00},
    {0x20,0x40,0x41,0x3F,0x01}, {0x7F,0x08,0x14,0x22,0x41}, {0x7F,0x40,0x40,0x40,0x40},
    {0x7F,0x02,0x1C,0x02,0x7F}, {0x7F,0x04,0x08,0x10,0x7F}, {0x3E,0x41,0x41,0x41,0x3E},
    {0x7F,0x09,0x09,0x09,0x06}, {0x3E,0x41,0x51,0x21,0x5E}, {0x7F,0x09,0x19,0x29,0x46},
    {0x26,0x49,0x49,0x49,0x32}, {0x03,0x01,0x7F,0x01,0x03}, {0x3F,0x40,0x40,0x40,0x3F},
    {0x1F,0x20,0x40,0x20,0x1F}, {0x3F,0x40,0x38,0x40,0x3F}, {0x63,0x14,0x08,0x14,0x63},
    {0x03,0x04,0x78,0x04,0x03}, {0x61,0x59,0x49,0x4D,0x43}
};

/* ------------------------------------------------------------ cizim */
static uint32_t *fb;

static void rect(int x, int y, int w, int h, uint32_t c)
{
    int x0 = x < 0 ? 0 : x, y0 = y < 0 ? 0 : y;
    int x1 = x + w > GW ? GW : x + w, y1 = y + h > GH ? GH : y + h;
    for (int j = y0; j < y1; j++)
        for (int i = x0; i < x1; i++)
            fb[j * GW + i] = c;
}

static void circle(int cx, int cy, int r, uint32_t c)
{
    for (int dy = -r; dy <= r; dy++)
        for (int dx = -r; dx <= r; dx++)
            if (dx * dx + dy * dy <= r * r) {
                int x = cx + dx, y = cy + dy;
                if ((unsigned)x < GW && (unsigned)y < GH) fb[y * GW + x] = c;
            }
}

static void text(int x, int y, const char *s, int sc, uint32_t c)
{
    for (; *s; s++, x += 6 * sc) {
        int ch = *s;
        if (ch >= 'a' && ch <= 'z') ch -= 32;
        if (ch < 32 || ch > 90) continue;
        for (int col = 0; col < 5; col++) {
            unsigned char bits = font[ch - 32][col];
            for (int row = 0; row < 7; row++)
                if (bits & (1 << row)) rect(x + col * sc, y + row * sc, sc, sc, c);
        }
    }
}

static int text_w(const char *s, int sc) { return (int)strlen(s) * 6 * sc; }

static void text_c(int cx, int y, const char *s, int sc, uint32_t c)
{
    text(cx - text_w(s, sc) / 2, y, s, sc, c);
}

/* golgeli yazi */
static void text_s(int cx, int y, const char *s, int sc, uint32_t c)
{
    text_c(cx + sc, y + sc, s, sc, RGB(0, 0, 0));
    text_c(cx, y, s, sc, c);
}

/* ------------------------------------------------------------ rastgele */
static uint32_t rng = 2463534242u;
static uint32_t rnd(void) { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return rng; }
static float rndf(float a, float b) { return a + (rnd() % 10000) / 10000.0f * (b - a); }

/* ------------------------------------------------------------ dunya */
#define E      12                 /* karakter kutusu */
#define NDESK  12
#define LEFT_W 16
#define TOP_W  46
#define RIGHT_W 624
#define BOT_W  344

static void desk_rect(int i, int *x, int *y, int *w, int *h)
{
    *x = 80 + (i % 4) * 130;
    *y = 80 + (i / 4) * 80;
    *w = 60;
    *h = 22;
}

static int blocked(float x, float y)
{
    if (x < LEFT_W || y < TOP_W || x + E > RIGHT_W || y + E > BOT_W) return 1;
    for (int i = 0; i < NDESK; i++) {
        int dx, dy, dw, dh;
        desk_rect(i, &dx, &dy, &dw, &dh);
        if (x < dx + dw && x + E > dx && y < dy + dh && y + E > dy) return 1;
    }
    return 0;
}

static int move_ent(float *x, float *y, float dx, float dy)
{
    int moved = 0;
    if (dx != 0 && !blocked(*x + dx, *y)) { *x += dx; moved = 1; }
    if (dy != 0 && !blocked(*x, *y + dy)) { *y += dy; moved = 1; }
    return moved;
}

static float dist(float ax, float ay, float bx, float by)
{
    float dx = ax - bx, dy = ay - by;
    return sqrtf(dx * dx + dy * dy);
}

/* ------------------------------------------------------------ durum */
enum { ST_TITLE, ST_BANNER, ST_PLAY, ST_PAUSE, ST_OVER };

typedef struct { float x, y; int alive; } Item;

static const char *char_name[3]  = { "HAYTA ISMAIL", "TULUM HAYRI", "INEK SABAN" };
static const char *char_trait[3] = { "HIZLI - 3 CAN", "DENGELI - 3 CAN", "YAVAS - 5 CAN" };
static const float char_speed[3] = { 2.0f, 1.7f, 1.45f };

static int state, character, level, lives, score, hiscore;
static int banner_t, over_t, stun_t, frame;
static const char *banner_msg = "";
static int prev_confirm, prev_start, prev_left, prev_right;

static float pX, pY; static int pAnim, pMoving;
static float hX, hY, hTX, hTY; static int hChase, hStuck, hWander;
static Item items[16]; static int nitems, remaining;
static Item bell;

static void load_hi(void)
{
    FILE *f = fopen(HI_PATH, "rb");
    if (!f) return;
    int v = 0;
    if (fread(&v, sizeof v, 1, f) == 1 && v > 0 && v < 100000000) hiscore = v;
    fclose(f);
}

static void save_hi(void)
{
    FILE *f = fopen(HI_PATH, "wb");
    if (!f) return;
    fwrite(&hiscore, sizeof hiscore, 1, f);
    fclose(f);
}

static void pick_target(void)
{
    for (int t = 0; t < 100; t++) {
        float x = rndf(20, 600), y = rndf(50, 328);
        if (!blocked(x, y)) { hTX = x; hTY = y; return; }
    }
    hTX = 300; hTY = 300;
}

static void spawn(Item *it)
{
    for (int t = 0; t < 300; t++) {
        float x = rndf(20, 600), y = rndf(50, 328);
        if (blocked(x, y)) continue;
        if (dist(x, y, pX, pY) < 70) continue;
        it->x = x; it->y = y; it->alive = 1;
        return;
    }
    it->x = 300; it->y = 300; it->alive = 1;
}

static void reset_positions(void)
{
    pX = 24; pY = 320;
    hX = 590; hY = 60;
    hChase = 0; hStuck = 0; hWander = 0; stun_t = 0;
    pick_target();
}

static void start_level(const char *msg)
{
    reset_positions();
    nitems = 5 + level;
    if (nitems > 14) nitems = 14;
    remaining = nitems;
    for (int i = 0; i < nitems; i++) spawn(&items[i]);
    spawn(&bell);
    banner_msg = msg;
    banner_t = 100;
    state = ST_BANNER;
}

static void new_game(void)
{
    level = 1;
    lives = (character == 2) ? 5 : 3;
    score = 0;
    start_level("DERS ZILI CALDI! KANTINDEN YEMEKLERI TOPLA");
}

void game_init(void)
{
    state = ST_TITLE; character = 1; hiscore = 0;
    load_hi();
}

static void game_over(void)
{
    state = ST_OVER; over_t = 0;
    if (score > hiscore) { hiscore = score; save_hi(); }
}

/* ------------------------------------------------------------ guncelle */
static void update_play(const Input *in)
{
    /* oyuncu */
    float dx = (float)(in->right - in->left), dy = (float)(in->down - in->up);
    if (dx != 0 && dy != 0) { dx *= 0.7071f; dy *= 0.7071f; }
    float sp = char_speed[character];
    pMoving = (dx != 0 || dy != 0);
    if (pMoving) { move_ent(&pX, &pY, dx * sp, dy * sp); pAnim++; }

    /* yemekleri topla */
    for (int i = 0; i < nitems; i++) {
        if (items[i].alive && dist(pX, pY, items[i].x, items[i].y) < 11) {
            items[i].alive = 0; remaining--; score += 100;
        }
    }
    if (bell.alive && dist(pX, pY, bell.x, bell.y) < 11) {
        bell.alive = 0; stun_t = 180; score += 50;
    }
    if (remaining <= 0) {
        score += 200 + level * 50;
        level++;
        start_level("SEVIYE TAMAM! MAHMUT HOCA HIZLANIYOR");
        return;
    }

    /* Mahmut Hoca */
    if (stun_t > 0) {
        stun_t--;
    } else {
        float spd = 1.0f + 0.1f * level;
        if (spd > 1.65f) spd = 1.65f;
        float d = dist(hX, hY, pX, pY);
        if (hWander > 0) hWander--;
        hChase = (d < 170 && hWander == 0);
        if (hChase) { hTX = pX; hTY = pY; }
        else if (dist(hX, hY, hTX, hTY) < 6) pick_target();

        float vx = hTX - hX, vy = hTY - hY;
        float l = sqrtf(vx * vx + vy * vy);
        if (l > 0.01f) { vx = vx / l * spd; vy = vy / l * spd; }
        if (move_ent(&hX, &hY, vx, vy)) hStuck = 0;
        else {
            if (++hStuck > 15) { hWander = 120; pick_target(); hStuck = 0; }
        }

        if (d < 11) {
            lives--;
            if (lives <= 0) { game_over(); return; }
            reset_positions();
            banner_msg = "YAKALANDIN! MAHMUT HOCA SENI GORDU";
            banner_t = 90;
            state = ST_BANNER;
        }
    }
}

void game_update(const Input *in)
{
    frame++;
    int c_edge = in->confirm && !prev_confirm;
    int s_edge = in->start && !prev_start;
    int l_edge = in->left && !prev_left;
    int r_edge = in->right && !prev_right;
    prev_confirm = in->confirm; prev_start = in->start;
    prev_left = in->left; prev_right = in->right;

    switch (state) {
    case ST_TITLE:
        if (l_edge) character = (character + 2) % 3;
        if (r_edge) character = (character + 1) % 3;
        if (c_edge || s_edge) { rng ^= (uint32_t)frame * 2654435761u; new_game(); }
        break;
    case ST_BANNER:
        if (--banner_t <= 0) state = ST_PLAY;
        break;
    case ST_PLAY:
        if (s_edge) { state = ST_PAUSE; break; }
        update_play(in);
        break;
    case ST_PAUSE:
        if (s_edge) state = ST_PLAY;
        break;
    case ST_OVER:
        over_t++;
        if (over_t > 60 && (c_edge || s_edge)) state = ST_TITLE;
        break;
    }
}

/* ------------------------------------------------------------ sprite'lar */
static void kid(int x, int y, int who, int anim, int sc)
{
    static const uint32_t body[3] = { RGB(200,40,40), RGB(40,90,200), RGB(60,160,70) };
    static const uint32_t hair[3] = { RGB(30,20,15), RGB(120,65,20), RGB(210,160,40) };
    uint32_t skin = RGB(240,190,150), dark = RGB(40,40,60);
    int w  = (who == 2) ? 16 : 12;
    int ox = (who == 2) ? -2 : 0;
    int lo = (anim / 6) % 2;

    rect(x + 2*sc, y + 9*sc, 3*sc, 3*sc - (lo ? sc : 0), dark);
    rect(x + 7*sc, y + 9*sc, 3*sc, 3*sc - (lo ? 0 : sc), dark);
    rect(x + ox*sc, y + 3*sc, w*sc, 7*sc, body[who]);
    circle(x + 6*sc, y - sc, 5*sc, skin);
    rect(x + 2*sc, y - 6*sc, 8*sc, 2*sc, hair[who]);
    rect(x + 1*sc, y - 4*sc, 10*sc, 2*sc, hair[who]);
    rect(x + 4*sc, y - 1*sc, sc, sc, dark);
    rect(x + 8*sc, y - 1*sc, sc, sc, dark);
    if (who == 0) rect(x + 4*sc, y + 1*sc, 4*sc, sc, hair[who]);          /* biyik */
    if (who == 2) rect(x + 5*sc, y + 1*sc, 3*sc, sc, RGB(190,90,90));      /* agiz (tok) */
}

static void hoca(int x, int y, int anim, int sc)
{
    uint32_t skin = RGB(235,185,145), suit = RGB(90,90,105), dark = RGB(25,25,30);
    int lo = (anim / 8) % 2;
    rect(x + 2*sc, y + 9*sc, 3*sc, 3*sc - (lo ? sc : 0), dark);
    rect(x + 7*sc, y + 9*sc, 3*sc, 3*sc - (lo ? 0 : sc), dark);
    rect(x, y + 3*sc, 12*sc, 7*sc, suit);
    rect(x + 5*sc, y + 4*sc, 2*sc, 5*sc, RGB(200,30,30));                  /* kravat */
    circle(x + 6*sc, y - sc, 5*sc, skin);
    rect(x + 0*sc, y - 3*sc, sc, 3*sc, RGB(170,170,170));                  /* yan sac */
    rect(x + 11*sc, y - 3*sc, sc, 3*sc, RGB(170,170,170));
    rect(x + 3*sc, y - 2*sc, 3*sc, 2*sc, dark);                            /* gozluk */
    rect(x + 7*sc, y - 2*sc, 3*sc, 2*sc, dark);
    rect(x + 3*sc, y + 1*sc, 6*sc, sc, dark);                              /* biyik */
}

static void sandwich(int x, int y)
{
    rect(x, y, 10, 3, RGB(225,170,90));
    rect(x, y + 3, 10, 2, RGB(70,170,60));
    rect(x, y + 5, 10, 2, RGB(190,60,50));
    rect(x, y + 7, 10, 3, RGB(210,150,75));
}

static void bell_sprite(int x, int y)
{
    int r = 5 + ((frame / 10) % 2);
    circle(x + 5, y + 5, r, RGB(250,210,40));
    rect(x + 4, y + 9, 3, 3, RGB(160,110,20));
    rect(x + 3, y + 2, 2, 2, RGB(255,245,170));
}

static void heart(int x, int y)
{
    uint32_t c = RGB(230,40,70);
    circle(x + 3, y + 3, 3, c); circle(x + 8, y + 3, 3, c);
    rect(x + 1, y + 3, 10, 3, c); rect(x + 3, y + 6, 6, 2, c); rect(x + 5, y + 8, 2, 2, c);
}

/* ------------------------------------------------------------ cizim */
static void draw_floor(void)
{
    for (int ty = 0; ty < GH; ty += 32)
        for (int tx = 0; tx < GW; tx += 32)
            rect(tx, ty, 32, 32, ((tx + ty) / 32) % 2 ? RGB(196,170,120) : RGB(184,158,108));
}

static void draw_class(void)
{
    draw_floor();
    /* ust bar + duvar */
    rect(0, 0, GW, 30, RGB(15,15,30));
    rect(0, 30, GW, 16, RGB(120,95,70));
    rect(0, 30, LEFT_W, GH - 30, RGB(120,95,70));
    rect(RIGHT_W, 30, GW - RIGHT_W, GH - 30, RGB(120,95,70));
    rect(0, BOT_W, GW, GH - BOT_W, RGB(120,95,70));
    /* karatahta */
    rect(200, 32, 240, 13, RGB(30,70,50));
    rect(200, 32, 240, 1, RGB(90,60,30));
    text_c(320, 36, "HABABAM SINIFI", 1, RGB(230,230,230));
    /* siralar */
    for (int i = 0; i < NDESK; i++) {
        int x, y, w, h;
        desk_rect(i, &x, &y, &w, &h);
        rect(x, y + h, w, 4, RGB(80,50,25));
        rect(x, y, w, h, RGB(150,100,50));
        rect(x, y, w, 2, RGB(185,130,70));
        rect(x + 6, y + 6, 14, 10, RGB(235,235,220));      /* defter */
    }
}

static void draw_hud(void)
{
    char buf[64];
    snprintf(buf, sizeof buf, "SKOR %06d", score);       text(8, 8, buf, 2, RGB(255,230,80));
    snprintf(buf, sizeof buf, "REKOR %06d", hiscore);    text(200, 8, buf, 2, RGB(200,200,255));
    snprintf(buf, sizeof buf, "SEVIYE %d", level);       text(420, 8, buf, 2, RGB(140,255,160));
    for (int i = 0; i < lives; i++) heart(530 + i * 16, 9);
}

static void draw_entities(void)
{
    for (int i = 0; i < nitems; i++)
        if (items[i].alive) sandwich((int)items[i].x + 1, (int)items[i].y + 1);
    if (bell.alive) bell_sprite((int)bell.x, (int)bell.y);

    int p_first = pY < hY;
    if (p_first) kid((int)pX, (int)pY, character, pMoving ? pAnim : 0, 1);
    hoca((int)hX, (int)hY, (int)(hX + hY), 1);
    if (!p_first) kid((int)pX, (int)pY, character, pMoving ? pAnim : 0, 1);

    if (stun_t > 0) text_c((int)hX + 6, (int)hY - 18, "ZZZ", 1, RGB(120,200,255));
    else if (hChase && ((frame / 8) % 2)) text_c((int)hX + 6, (int)hY - 18, "!", 2, RGB(255,60,60));
}

static void overlay(const char *l1, const char *l2)
{
    rect(70, 130, 500, 100, RGB(10,10,25));
    rect(70, 130, 500, 3, RGB(255,230,80));
    rect(70, 227, 500, 3, RGB(255,230,80));
    text_c(320, 146, l1, 4, RGB(255,230,80));
    if (l2) text_c(320, 196, l2, 1, RGB(230,230,230));
}

static void draw_title(void)
{
    draw_floor();
    /* hareketli seritler */
    for (int i = 0; i < 6; i++) {
        int y = (frame * 2 + i * 70) % (GH + 40) - 20;
        rect(0, y, GW, 6, RGB(170,140,95));
    }
    rect(60, 14, 520, 112, RGB(15,15,35));
    rect(60, 14, 520, 3, RGB(255,230,80));
    rect(60, 123, 520, 3, RGB(255,230,80));
    text_s(320, 28, "HABABAM SINIFI", 5, RGB(255,230,80));
    text_s(320, 76, "ARCADE", 3, RGB(255,120,90));
    char buf[48];
    snprintf(buf, sizeof buf, "REKOR %06d", hiscore);
    text_c(320, 106, buf, 1, RGB(200,200,255));

    for (int i = 0; i < 3; i++) {
        int cx = 160 + i * 160;
        int sel = (i == character);
        rect(cx - 72, 140, 144, 148, sel ? RGB(255,230,80) : RGB(15,15,35));
        rect(cx - 69, 143, 138, 142, RGB(40,40,70));
        kid(cx - 24, 192, i, sel ? frame : 0, 4);
        text_c(cx, 252, char_name[i], 1, RGB(255,255,255));
        text_c(cx, 266, char_trait[i], 1, sel ? RGB(255,230,80) : RGB(150,150,170));
    }
    if ((frame / 30) % 2) text_s(320, 300, "X VEYA START: BASLA", 2, RGB(255,255,255));
    text_c(320, 334, "SOL/SAG: KARAKTER SEC   START: DURAKLAT", 1, RGB(20,20,20));
}

void game_render(uint32_t *buffer)
{
    fb = buffer;
    if (state == ST_TITLE) { draw_title(); return; }

    draw_class();
    draw_entities();
    draw_hud();

    if (state == ST_BANNER) {
        char buf[16];
        snprintf(buf, sizeof buf, "SEVIYE %d", level);
        overlay(buf, banner_msg);
    } else if (state == ST_PAUSE) {
        overlay("DURAKLATILDI", "DEVAM ETMEK ICIN START");
    } else if (state == ST_OVER) {
        char buf[48];
        rect(70, 120, 500, 120, RGB(10,10,25));
        rect(70, 120, 500, 3, RGB(255,60,60));
        rect(70, 237, 500, 3, RGB(255,60,60));
        text_c(320, 134, "OYUN BITTI", 5, RGB(255,70,70));
        snprintf(buf, sizeof buf, "SKOR %06d", score);
        text_c(320, 184, buf, 2, RGB(255,230,80));
        if (score >= hiscore && score > 0) text_c(320, 206, "YENI REKOR!", 1, RGB(140,255,160));
        if (over_t > 60 && (frame / 30) % 2) text_c(320, 220, "X: ANA MENU", 1, RGB(230,230,230));
    }
}
