/*
 * tests/mock/graphics.h -- EasyX 的最小替身（仅用于 Linux 编译/逻辑校验）
 *
 * 提供与 EasyX 同名的函数与常量，内部把调用记录下来，
 * 不做任何真实绘制，因此可以在 CI 上跑通渲染层的每一行代码。
 */
#ifndef MOCK_GRAPHICS_H
#define MOCK_GRAPHICS_H

#include "windows.h"

#ifdef __cplusplus
extern "C" {
#endif

/* EasyX 常量 */
#define BLACK        0x00000000
#define BLUE         0x00FF0000
#define GREEN        0x0000FF00
#define CYAN         0x00FFFF00
#define RED          0x000000FF
#define MAGENTA      0x00FF00FF
#define BROWN        0x00002A55
#define LIGHTGRAY    0x00C0C0C0
#define DARKGRAY     0x00808080
#define LIGHTBLUE    0x00FFBF00
#define LIGHTGREEN   0x0090EE90
#define LIGHTCYAN    0x00FFFFE0
#define LIGHTRED     0x00C080FF
#define LIGHTMAGENTA 0x00FF80FF
#define YELLOW       0x0000FFFF
#define WHITE        0x00FFFFFF

void initgraph(int width, int height, ...);
void closegraph(void);
int  getwidth(void);
int  getheight(void);
void setbkcolor(COLORREF color);
void cleardevice(void);
void setfillcolor(COLORREF color);
void setlinecolor(COLORREF color);
void settextcolor(COLORREF color);
int  setbkmode(int mode);
void setlinestyle(int style, int thickness, const DWORD *userstyle, DWORD count);
void settextstyle(int height, int width, const wchar_t *face);
void outtextxy(int x, int y, const wchar_t *str);
int  textwidth(const wchar_t *str);
int  textheight(const wchar_t *str);
void solidrectangle(int left, int top, int right, int bottom);
void rectangle(int left, int top, int right, int bottom);
void line(int x1, int y1, int x2, int y2);
void solidcircle(int x, int y, int radius);
void circle(int x, int y, int radius);
void putpixel(int x, int y, COLORREF color);
void BeginBatchDraw(void);
void FlushBatchDraw(void);
void EndBatchDraw(void);

/* 供测试统计用 */
unsigned long mock_draw_calls(void);

#ifdef __cplusplus
}
#endif

#endif /* MOCK_GRAPHICS_H */
