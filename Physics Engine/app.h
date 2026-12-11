/*
 * app.h -- 图形界面主循环（依赖 EasyX）
 */
#ifndef PE_APP_H
#define PE_APP_H

#ifdef __cplusplus
extern "C" {
#endif

/* 打开图形窗口运行交互式演示；n 为初始质量幂次。返回 0 正常退出。 */
int pe_run_gui(int n);

#ifdef __cplusplus
}
#endif

#endif /* PE_APP_H */
