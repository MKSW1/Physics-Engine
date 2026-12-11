/*
 * render.cpp -- EasyX 绘制层
 *
 * 只负责"把世界画出来"，不参与物理推进，也不读键盘。
 * 所有文字使用宽字符（工程字符集为 Unicode），中英文都能正确显示。
 */
#include "render.h"

#include <graphics.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>


#define WIN_W      1280
#define WIN_H      760
#define PAD        36
#define GROUND_Y   470
#define WALL_PX    96          /* 墙面在屏幕上的 x */
#define SCALE      58.0        /* 每世界单位对应的像素 */
#define BLOCK_H    78

static const COLORREF C_BG     = RGB(11, 15, 25);
static const COLORREF C_PANEL  = RGB(20, 26, 41);
static const COLORREF C_LINE   = RGB(38, 48, 70);
static const COLORREF C_TEXT   = RGB(226, 232, 240);
static const COLORREF C_MUTED  = RGB(118, 132, 156);
static const COLORREF C_ACCENT = RGB(62, 220, 158);
static const COLORREF C_AMBER  = RGB(247, 193, 104);
static const COLORREF C_RED    = RGB(236, 90, 92);
static const COLORREF C_BLUE   = RGB(86, 156, 247);

static const wchar_t *F_NUM  = L"Consolas";
static const wchar_t *F_CN   = L"微软雅黑";

static void text_at(int x, int y, const wchar_t *s, COLORREF color, int size, const wchar_t *face)
{
    settextcolor(color);
    settextstyle(size, 0, face);
    outtextxy(x, y, s);
}

static void text_center(int cx, int y, const wchar_t *s, COLORREF color, int size, const wchar_t *face)
{
    settextcolor(color);
    settextstyle(size, 0, face);
    outtextxy(cx - textwidth(s) / 2, y, s);
}

/* 自动缩字号以适应给定宽度（长数字不会撑出卡片） */
static void text_fit(int x, int y, const wchar_t *s, COLORREF color, int max_w, int size, const wchar_t *face)
{
    int h = size;
    while (h > 11) {
        settextstyle(h, 0, face);
        if (textwidth(s) <= max_w) break;
        h -= 2;
    }
    settextcolor(color);
    settextstyle(h, 0, face);
    outtextxy(x, y, s);
}

static void card(int x, int y, int w, int h)
{
    setfillcolor(C_PANEL);
    solidrectangle(x, y, x + w, y + h);
    setlinecolor(C_LINE);
    rectangle(x, y, x + w, y + h);
}

void render_scene_init(void)
{
    setbkmode(TRANSPARENT);
}

static void draw_ground(const pe_world *w)
{
    (void)w;
    setlinestyle(PS_SOLID, 2, NULL, 0);
    setlinecolor(C_LINE);
    line(WALL_PX, GROUND_Y, WIN_W - PAD, GROUND_Y);

    /* 刻度：每 5 个世界单位一条短刻线，给运动一点参照 */
    for (int i = 0; i <= 20; i += 5) {
        int x = WALL_PX + (int)(i * SCALE);
        setlinecolor(RGB(30, 38, 56));
        line(x, GROUND_Y + 4, x, GROUND_Y + 10);
    }
}

static void draw_wall(const pe_world *w)
{
    (void)w;
    setfillcolor(RGB(46, 56, 78));
    solidrectangle(WALL_PX - 14, GROUND_Y - 250, WALL_PX, GROUND_Y);
    setfillcolor(RGB(60, 72, 98));
    solidrectangle(WALL_PX - 14, GROUND_Y - 250, WALL_PX - 10, GROUND_Y);

    /* 斜纹 */
    setlinecolor(RGB(36, 44, 62));
    for (int y = GROUND_Y - 240; y < GROUND_Y; y += 14) {
        line(WALL_PX - 12, y, WALL_PX - 2, y + 10);
    }
}

static void draw_velocity(const pe_body *b, pe_real wall_x)
{
    const pe_real v = b->v;
    if (v == 0.0L) return;

    int cx = WALL_PX + (int)((b->x - wall_x) * SCALE);
    int y  = GROUND_Y - BLOCK_H - 26;
    int len = (int)(18.0L + 120.0L * (v > 0 ? v : -v) /
                    (1.0L + (v > 0 ? v : -v)));
    if (len > 150) len = 150;
    int dir = v > 0 ? 1 : -1;
    int x2 = cx + dir * (len / 2 + 20);

    setlinestyle(PS_SOLID, 3, NULL, 0);
    setlinecolor(C_AMBER);
    line(cx, y, x2, y);
    line(x2, y, x2 - dir * 8, y - 6);
    line(x2, y, x2 - dir * 8, y + 6);
}

static void draw_block(const pe_body *b, pe_real wall_x, COLORREF face, const wchar_t *label,
                       const wchar_t *sub, COLORREF sub_color, int is_small)
{
    int cx = WALL_PX + (int)((b->x - wall_x) * SCALE);
    int half = (int)(b->half_width * SCALE);
    int h = is_small ? BLOCK_H : (int)(BLOCK_H * 1.1);
    int l = cx - half, r = cx + half, t = GROUND_Y - h, bt = GROUND_Y;

    setfillcolor(face);
    solidrectangle(l, t, r, bt);

    /* 高光边 */
    setlinecolor(RGB(255, 255, 255));
    setlinestyle(PS_SOLID, 2, NULL, 0);
    line(l + 2, bt - 2, r - 2, bt - 2);

    if (label) text_center(cx, t + h / 2 - 26, label, RGB(255, 255, 255), is_small ? 20 : 26, F_NUM);
    if (sub)   text_center(cx, t + h / 2 + 2, sub, sub_color, 16, F_CN);
}

static void draw_header(const pe_view *v)
{
    wchar_t buf[256];

    text_at(PAD, 20, L"碰撞物块 × 圆周率", C_TEXT, 34, F_CN);
    text_at(PAD, 62, L"Colliding Blocks  ·  事件驱动弹性碰撞模拟", C_MUTED, 16, F_NUM);

    swprintf(buf, 256, L"n = %d", v->n);
    text_at(WIN_W - PAD - 150, 18, buf, C_ACCENT, 34, F_NUM);

    swprintf(buf, 256, L"质量比 1 : 10^%d", v->n);
    text_at(WIN_W - PAD - 220, 62, buf, C_MUTED, 17, F_CN);
}

static void draw_cards(const pe_view *v)
{
    const int gap = 14;
    const int cw  = (WIN_W - 2 * PAD - 3 * gap) / 4;
    const int cy  = 492, ch = 84;
    wchar_t buf[256];

    /* 1. 碰撞次数 */
    card(PAD, cy, cw, ch);
    text_at(PAD + 16, cy + 12, L"碰撞次数", C_MUTED, 15, F_CN);
    swprintf(buf, 256, L"%lld", v->collisions);
    text_fit(PAD + 16, cy + 36, buf, C_TEXT, cw - 32, 30, F_NUM);

    /* 2. 精确理论值 */
    card(PAD + cw + gap, cy, cw, ch);
    text_at(PAD + cw + gap + 16, cy + 12, L"精确理论值（不靠模拟）", C_MUTED, 15, F_CN);
    {
        wchar_t wide[256];
        const char *e = v->exact ? v->exact : "-";
        size_t i = 0;
        while (e[i] && i < 255) { wide[i] = (wchar_t)(unsigned char)e[i]; i++; }
        wide[i] = 0;
        text_fit(PAD + cw + gap + 16, cy + 38, wide, C_ACCENT, cw - 32, 22, F_NUM);
    }

    /* 3. 相对误差 */
    card(PAD + 2 * (cw + gap), cy, cw, ch);
    text_at(PAD + 2 * (cw + gap) + 16, cy + 12, L"相对误差", C_MUTED, 15, F_CN);
    if (v->has_error) {
        swprintf(buf, 256, L"%.6f%%", v->error_percent);
    } else {
        swprintf(buf, 256, L"—");
    }
    text_at(PAD + 2 * (cw + gap) + 16, cy + 38, buf, C_TEXT, 26, F_NUM);

    /* 4. 速度 */
    card(PAD + 3 * (cw + gap), cy, cw, ch);
    text_at(PAD + 3 * (cw + gap) + 16, cy + 12, L"碰撞速率", C_MUTED, 15, F_CN);
    if (v->analytic) {
        swprintf(buf, 256, L"解析解");
    } else if (v->speed > 0.0) {
        swprintf(buf, 256, L"%.0f 次/秒", v->speed);
    } else {
        swprintf(buf, 256, L"—");
    }
    text_at(PAD + 3 * (cw + gap) + 16, cy + 38, buf, C_TEXT, 26, F_NUM);
}

/* 逐字符绘制数字串：与参考串相同的前缀高亮 */
static void draw_digits(int x, int y, const wchar_t *tag, const char *digits,
                        const char *ref, int max_chars)
{
    wchar_t ch[2] = { 0, 0 };
    int advance, i;

    settextstyle(24, 0, F_NUM);
    advance = textwidth(L"0");
    if (advance <= 0) advance = 14;

    text_at(x, y, tag, C_MUTED, 18, F_CN);

    int cx = x + 52;
    for (i = 0; i < max_chars && digits[i]; i++) {
        int same = (ref && ref[i] && ref[i] == digits[i]);
        ch[0] = (wchar_t)(unsigned char)digits[i];
        text_at(cx, y, ch, same ? C_ACCENT : C_TEXT, 24, F_NUM);
        cx += advance;
    }
    if (digits[i]) {
        text_at(cx, y, L"…", C_MUTED, 24, F_NUM);
    }
}

static void draw_digit_panel(const pe_view *v)
{
    char count_str[64];
    int max_chars;

    snprintf(count_str, sizeof count_str, "%lld", v->collisions);

    settextstyle(24, 0, F_NUM);
    max_chars = (WIN_W - 2 * PAD - 52) / (textwidth(L"0") > 0 ? textwidth(L"0") : 14);
    if (max_chars > 56) max_chars = 56;

    text_at(PAD, 592, v->pi_ref_odd ? L"碰撞次数与 π√10 的数字对照" : L"碰撞次数与 π 的数字对照",
            C_TEXT, 18, F_CN);

    draw_digits(PAD, 624, L"N", count_str, v->exact, max_chars);
    draw_digits(PAD, 654, v->pi_ref_odd ? L"π√10" : L"π", v->pi_ref, v->exact, max_chars);

    if (v->finished && !v->analytic) {
        text_at(WIN_W - PAD - 300, 592, L"✓ 全部碰撞结束", C_ACCENT, 18, F_CN);
    }
}

void render_frame(const pe_world *w, const pe_view *v)
{
    BeginBatchDraw();
    setbkcolor(C_BG);
    cleardevice();

    draw_header(v);

    /* 进度条 */
    {
        int bw = WIN_W - 2 * PAD;
        double p = v->progress;
        if (p < 0.0) p = 0.0;
        if (p > 1.0) p = 1.0;
        setfillcolor(RGB(26, 33, 50));
        solidrectangle(PAD, 478, PAD + bw, 482);
        setfillcolor(C_ACCENT);
        solidrectangle(PAD, 478, PAD + (int)(bw * p), 482);
    }

    draw_wall(w);
    draw_ground(w);

    draw_block(&w->heavy, w->wall_x, C_BLUE, L"10^n", L"重块", RGB(200, 220, 255), 0);
    draw_block(&w->light, w->wall_x, C_RED, L"m", L"轻块", RGB(255, 225, 225), 1);

    draw_velocity(&w->light, w->wall_x);
    draw_velocity(&w->heavy, w->wall_x);

    draw_cards(v);
    draw_digit_panel(v);

    if (v->status) text_at(PAD, 690, v->status, C_AMBER, 17, F_CN);

    text_at(PAD, 716,
            L"空格 暂停/继续    R 重新开始    E 直接出结果    ←/→ 调整 n    ESC 退出",
            C_MUTED, 15, F_CN);

    if (v->paused) {
        text_center(WIN_W / 2, 300, L"已暂停", RGB(255, 255, 255), 40, F_CN);
    }
    if (v->analytic) {
        text_center(WIN_W / 2, 250, L"该 n 值碰撞次数过多，已切换为解析解", C_MUTED, 20, F_CN);
    }

    FlushBatchDraw();
}

void render_shutdown(void)
{
    EndBatchDraw();
}
