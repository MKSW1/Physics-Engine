/*
 * physics.h -- 一维弹性碰撞核心（纯算法，不依赖 EasyX / Windows）
 *
 * 模型（Galperin 撞块问题）：
 *   两个物块在同一条无摩擦水平轨道上，轻块质量 m1 靠在左侧刚性墙边，
 *   重块质量 m2 = 10^n 从右向左运动。所有碰撞均为完全弹性碰撞。
 *
 * 实现要点：使用"事件驱动"的解析解调度 -- 每次直接求出下一次碰撞的
 * 精确时刻 t*，把物块精确推进到接触位置后瞬时完成速度交换，因此没有
 * 时间步长、没有穿透、没有迭代上限，碰撞计数天然精确。
 *
 * 作者：MKSW1    许可：MIT
 */
#ifndef PE_PHYSICS_H
#define PE_PHYSICS_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* 物理量统一使用 long double：MSVC 上等价于 double(53bit)，
   MinGW/GCC 上为 80bit，均比 float 精度高，可覆盖 n <= 24 的模拟。 */
typedef long double pe_real;

/* 下一次碰撞的类型 */
typedef enum {
    PE_EVENT_NONE  = 0,   /* 不再发生碰撞，系统已分离 */
    PE_EVENT_WALL  = 1,   /* 轻块撞墙 */
    PE_EVENT_BLOCK = 2    /* 两块相撞 */
} pe_event;

/* 单个物块（一维，位置为质心坐标） */
typedef struct {
    pe_real mass;        /* 质量 */
    pe_real half_width;  /* 半宽，用于接触判定与绘制 */
    pe_real x;           /* 质心位置 */
    pe_real v;           /* 速度（向右为正） */
} pe_body;

/* 世界状态 */
typedef struct {
    pe_real wall_x;      /* 墙面坐标（墙在左侧，向左为负方向） */
    pe_body light;       /* 轻块（左） */
    pe_body heavy;       /* 重块（右） */
    pe_real time;        /* 已推进的模拟时间 */
    pe_real energy0;     /* 初始总动能，用于守恒校验 */
    int64_t collisions;  /* 累计碰撞次数 */
    int finished;        /* 1 = 系统已不可能再碰撞 */
} pe_world;

/* 初始条件；提供默认构造，避免调用方自己拼参数 */
typedef struct {
    pe_real wall_x;
    pe_real mass_ratio;      /* m2 / m1，本项目中等于 10^n */
    pe_real light_half_width;
    pe_real heavy_half_width;
    pe_real light_gap_to_wall; /* 轻块与墙的初始间隙 */
    pe_real gap_between;       /* 两块之间的初始间隙 */
    pe_real heavy_speed;       /* 重块初速度（取负值向左） */
} pe_config;

/* 用给定质量比填充一套"好看又稳定"的默认参数 */
void pe_config_defaults(pe_config *cfg, pe_real mass_ratio);

/* 按配置初始化世界（轻块静止，重块向左运动） */
void pe_world_init(pe_world *w, const pe_config *cfg);

/* 求下一次碰撞的精确时刻；无碰撞返回 PE_EVENT_NONE */
pe_event pe_next_event(const pe_world *w, pe_real *t_out);

/* 处理一次碰撞（把两块推进到接触点并交换速度），不做时间预算判断 */
void pe_apply_event(pe_world *w, pe_event kind, pe_real t);

/* 推进至多 budget 次碰撞，返回实际发生的碰撞次数 */
int64_t pe_run_events(pe_world *w, int64_t budget);

/* 推进 dt 的模拟时间（在最后一次碰撞后可能提前结束） */
void pe_run_time(pe_world *w, pe_real dt);

/* 一路跑到结束（用于基准测试/无界面模式），返回总碰撞数 */
int64_t pe_run_to_end(pe_world *w, int64_t max_events);

/* 当前总动能（仅碰撞为弹性时守恒） */
pe_real pe_energy(const pe_world *w);

/* 是否已结束 */
int pe_is_finished(const pe_world *w);

#ifdef __cplusplus
}
#endif

#endif /* PE_PHYSICS_H */
