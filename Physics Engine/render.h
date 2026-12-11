/*
 * render.h -- 绘制接口（仅渲染，不做任何物理或输入处理）
 */
#ifndef PE_RENDER_H
#define PE_RENDER_H

#include <wchar.h>

#include "physics.h"

#ifdef __cplusplus
extern "C" {
#endif

/* 界面需要显示的一帧快照 */
typedef struct {
    int        n;                 /* 质量幂次 */
    long long  collisions;        /* 当前碰撞次数 */
    const char *exact;            /* 精确理论值（十进制字符串） */
    const char *pi_ref;           /* pi 或 pi*sqrt(10) 的数字串 */
    int        pi_ref_odd;        /* 1 = pi*sqrt(10) */
    int        paused;
    int        finished;
    int        analytic;          /* 1 = 解析模式（未做模拟） */
    double     speed;             /* 每秒碰撞数 */
    double     error_percent;     /* 与精确值的相对误差（%） */
    int        has_error;         /* error_percent 是否有效 */
    double     progress;          /* 0..1 */
    const wchar_t *status;        /* 底部状态行 */
} pe_view;

void render_scene_init(void);
void render_frame(const pe_world *w, const pe_view *v);
void render_shutdown(void);

#ifdef __cplusplus
}
#endif

#endif /* PE_RENDER_H */
