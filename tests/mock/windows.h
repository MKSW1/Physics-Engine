/*
 * tests/mock/windows.h -- Linux 下的最小 Windows API 替身
 *
 * 只用于在没有装 EasyX 的机器上做"能否编译/跑通逻辑"的校验，
 * 不参与 Windows 正式构建。
 */
#ifndef MOCK_WINDOWS_H
#define MOCK_WINDOWS_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef unsigned char      BYTE;
typedef unsigned short     WORD;
typedef unsigned long      DWORD;
typedef unsigned long      COLORREF;
typedef long               LONG;
typedef void              *HWND;
typedef unsigned long long ULONGLONG;

#ifndef RGB
#define RGB(r, g, b) ((COLORREF)(((BYTE)(r) | ((WORD)((BYTE)(g)) << 8)) | (((DWORD)(BYTE)(b)) << 16)))
#endif

#define CP_UTF8 65001
#define TRANSPARENT 1
#define PS_SOLID 0

unsigned long long GetTickCount64(void);
DWORD GetTickCount(void);
void Sleep(DWORD ms);
int  SetConsoleOutputCP(unsigned cp);
int  SetConsoleCP(unsigned cp);

#ifdef __cplusplus
}
#endif

#endif /* MOCK_WINDOWS_H */
