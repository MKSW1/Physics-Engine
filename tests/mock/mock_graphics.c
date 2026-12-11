/*
 * tests/mock/mock_graphics.c -- EasyX 替身的实现
 */
#include "graphics.h"
#include "conio.h"

#include <stdio.h>
#include <string.h>
#include <wchar.h>
#include <time.h>

static unsigned long g_calls = 0;
static int g_w = 1280, g_h = 760;

unsigned long mock_draw_calls(void) { return g_calls; }

void initgraph(int width, int height, ...) { g_w = width; g_h = height; g_calls++; }
void closegraph(void) { g_calls++; }
int  getwidth(void)  { return g_w; }
int  getheight(void) { return g_h; }
void setbkcolor(COLORREF c) { (void)c; g_calls++; }
void cleardevice(void) { g_calls++; }
void setfillcolor(COLORREF c) { (void)c; g_calls++; }
void setlinecolor(COLORREF c) { (void)c; g_calls++; }
void settextcolor(COLORREF c) { (void)c; g_calls++; }
int  setbkmode(int m) { (void)m; g_calls++; return 0; }
void setlinestyle(int style, int thickness, const DWORD *u, DWORD n)
{
    (void)style; (void)thickness; (void)u; (void)n; g_calls++;
}
void settextstyle(int height, int width, const wchar_t *face)
{
    (void)height; (void)width; (void)face; g_calls++;
}
void outtextxy(int x, int y, const wchar_t *str)
{
    (void)x; (void)y; (void)str; g_calls++;
}
int  textwidth(const wchar_t *str)
{
    size_t n = str ? wcslen(str) : 0;
    return (int)n * 14;          /* 假设等宽 14px，足以触发"截断"分支 */
}
int  textheight(const wchar_t *str) { (void)str; return 24; }
void solidrectangle(int l, int t, int r, int b) { (void)l; (void)t; (void)r; (void)b; g_calls++; }
void rectangle(int l, int t, int r, int b) { (void)l; (void)t; (void)r; (void)b; g_calls++; }
void line(int x1, int y1, int x2, int y2) { (void)x1; (void)y1; (void)x2; (void)y2; g_calls++; }
void solidcircle(int x, int y, int r) { (void)x; (void)y; (void)r; g_calls++; }
void circle(int x, int y, int r) { (void)x; (void)y; (void)r; g_calls++; }
void putpixel(int x, int y, COLORREF c) { (void)x; (void)y; (void)c; g_calls++; }
void BeginBatchDraw(void) { g_calls++; }
void FlushBatchDraw(void) { g_calls++; }
void EndBatchDraw(void) { g_calls++; }

/* ---- 最小 Win32 / conio 行为 ---- */
unsigned long long GetTickCount64(void)
{
    return (unsigned long long)((double)clock() * 1000.0 / (double)CLOCKS_PER_SEC);
}
DWORD GetTickCount(void)
{
    return (DWORD)GetTickCount64();
}
void Sleep(DWORD ms)
{
    (void)ms;   /* 测试环境不做真实等待 */
}
int SetConsoleOutputCP(unsigned cp) { (void)cp; return 1; }
int SetConsoleCP(unsigned cp) { (void)cp; return 1; }

static int g_pending = 0;
int kbhit(void) { return g_pending > 0; }
int _getch(void) { g_pending = 0; return 27; }   /* 模拟按下 ESC */
int getch(void) { return _getch(); }
