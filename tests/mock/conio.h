/*
 * tests/mock/conio.h -- Linux 下的 <conio.h> 替身
 */
#ifndef MOCK_CONIO_H
#define MOCK_CONIO_H

#ifdef __cplusplus
extern "C" {
#endif

int kbhit(void);
int _getch(void);
int getch(void);

#ifdef __cplusplus
}
#endif

#endif /* MOCK_CONIO_H */
