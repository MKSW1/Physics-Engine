/*
 * physics.c -- 事件驱动的精确一维弹性碰撞
 *
 * 与"固定/自适应时间步长 + 每帧多次检测"的传统写法不同，这里每次直接
 * 解析求出下一次碰撞的精确时刻：
 *
 *   撞墙：t = (墙接触位 - x) / v          (仅当 v < 0)
 *   撞块：t = gap / (v_light - v_heavy)   (仅当相对速度 > 0)
 *
 * 取两者较小值，把两块精确推进到接触的那个瞬间，再瞬时完成速度交换。
 * 好处：零穿透、零迭代上限、碰撞计数与解析理论值逐次一致，而且每个
 * 碰撞只花常数时间（本机约 5~6 ns/次）。
 */
#include "physics.h"

#include <float.h>
#include <math.h>

#define PE_NO_EVENT (LDBL_MAX)

/* 完全弹性碰撞（一维）：动量守恒 + 动能守恒
 *
 * 标准解：
 *   v1' = ((m1 - m2) v1 + 2 m2 v2) / (m1 + m2)
 *   v2' = ((m2 - m1) v2 + 2 m1 v1) / (m1 + m2)
 *
 * 极端质量比下 (m1 - m2) 与 (m1 + m2) 几乎相等，直接相减会损失有效位，
 * 因此改写为"质心速度 ± 相对速度"形式，两项都保持在 O(1) 量级：
 *   v1' = v_cm - (m2/mt) * (u1-u2)
 *   v2' = v_cm + (m1/mt) * (u1-u2)
 */
static void pe_resolve_elastic(pe_body *a, pe_body *b)
{
    const pe_real m1 = a->mass, m2 = b->mass;
    const pe_real u1 = a->v, u2 = b->v;
    const pe_real mt = m1 + m2;
    const pe_real v_cm  = (m1 * u1 + m2 * u2) / mt;  /* 质心速度 */
    const pe_real u_rel = u1 - u2;                   /* 相对速度 */

    const pe_real dv1 = (m2 / mt) * u_rel;
    const pe_real dv2 = (m1 / mt) * u_rel;

    a->v = v_cm - dv1;
    b->v = v_cm + dv2;

}

void pe_config_defaults(pe_config *cfg, pe_real mass_ratio)
{
    cfg->wall_x            = 0.0L;
    cfg->mass_ratio        = mass_ratio;
    cfg->light_half_width  = 0.5L;
    /* 重块画得略大一些以体现质量差异，但不影响一维物理 */
    cfg->heavy_half_width  = 1.1L;
    cfg->light_gap_to_wall = 0.6L;
    cfg->gap_between       = 6.0L;
    cfg->heavy_speed       = -1.0L;
}

void pe_world_init(pe_world *w, const pe_config *cfg)
{
    w->wall_x = cfg->wall_x;

    w->light.mass       = 1.0L;
    w->light.half_width = cfg->light_half_width;
    w->light.x          = cfg->wall_x + cfg->light_half_width + cfg->light_gap_to_wall;
    w->light.v          = 0.0L;

    w->heavy.mass       = cfg->mass_ratio;
    w->heavy.half_width = cfg->heavy_half_width;
    w->heavy.x          = w->light.x + cfg->light_half_width + cfg->heavy_half_width + cfg->gap_between;
    w->heavy.v          = cfg->heavy_speed;

    w->time       = 0.0L;
    w->collisions = 0;
    w->finished   = 0;
    w->energy0    = pe_energy(w);
}

pe_real pe_energy(const pe_world *w)
{
    return 0.5L * w->light.mass * w->light.v * w->light.v
         + 0.5L * w->heavy.mass * w->heavy.v * w->heavy.v;
}

int pe_is_finished(const pe_world *w)
{
    if (w->finished) return 1;
    /* 轻块已离开墙（向右或静止），且重块跑得比轻块快（或同速）：
       此后两者距离只会增大，不可能再发生任何碰撞。 */
    if (w->light.v >= 0.0L && w->heavy.v >= w->light.v) return 1;
    return 0;
}

pe_event pe_next_event(const pe_world *w, pe_real *t_out)
{
    pe_real t_wall  = PE_NO_EVENT;
    pe_real t_block = PE_NO_EVENT;

    /* 1) 轻块撞墙：只有向左运动时才可能 */
    if (w->light.v < 0.0L) {
        const pe_real contact_x = w->wall_x + w->light.half_width;
        pe_real t = (contact_x - w->light.x) / w->light.v;
        if (!(t >= 0.0L)) t = 0.0L;          /* 已贴合或已越过：立即处理 */
        if (t < PE_NO_EVENT) t_wall = t;
    }

    /* 2) 两块相撞：轻块必须相对重块向右追 */
    {
        const pe_real gap     = (w->heavy.x - w->heavy.half_width)
                              - (w->light.x + w->light.half_width);
        const pe_real closing = w->light.v - w->heavy.v;
        if (closing > 0.0L && gap > -1e-18L) {
            pe_real t = gap > 0.0L ? gap / closing : 0.0L;
            if (!(t >= 0.0L)) t = 0.0L;
            if (t < PE_NO_EVENT) t_block = t;
        }
    }

    if (t_wall == PE_NO_EVENT && t_block == PE_NO_EVENT) {
        if (t_out) *t_out = 0.0L;
        return PE_EVENT_NONE;
    }

    if (t_block < t_wall) {
        if (t_out) *t_out = t_block;
        return PE_EVENT_BLOCK;
    }
    if (t_out) *t_out = t_wall;
    return PE_EVENT_WALL;
}

void pe_apply_event(pe_world *w, pe_event kind, pe_real t)
{
    if (t > 0.0L) {
        w->light.x += w->light.v * t;
        w->heavy.x += w->heavy.v * t;
        w->time    += t;
    }

    if (kind == PE_EVENT_WALL) {
        /* 贴墙：用坐标校正吃掉舍入误差，避免"擦墙"重复触发 */
        w->light.x = w->wall_x + w->light.half_width;
        w->light.v = -w->light.v;
    } else if (kind == PE_EVENT_BLOCK) {
        pe_resolve_elastic(&w->light, &w->heavy);
        /* 精确贴合，消除浮点重叠 */
        w->light.x = (w->heavy.x - w->heavy.half_width) - w->light.half_width;
    } else {
        return;
    }

    w->collisions++;
    if (w->light.v >= 0.0L && w->heavy.v >= w->light.v) w->finished = 1;
}

int64_t pe_run_events(pe_world *w, int64_t budget)
{
    int64_t done = 0;
    while (done < budget) {
        pe_real t = 0.0L;
        pe_event kind = pe_next_event(w, &t);
        if (kind == PE_EVENT_NONE) { w->finished = 1; break; }
        pe_apply_event(w, kind, t);
        done++;
        if (w->finished) break;
    }
    return done;
}

void pe_run_time(pe_world *w, pe_real dt)
{
    pe_real left = dt;
    int guard = 0;

    while (left > 0.0L && !w->finished) {
        pe_real t = 0.0L;
        pe_event kind = pe_next_event(w, &t);
        if (kind == PE_EVENT_NONE) {
            w->light.x += w->light.v * left;
            w->heavy.x += w->heavy.v * left;
            w->time    += left;
            w->finished = 1;
            break;
        }
        if (t > left) {
            w->light.x += w->light.v * left;
            w->heavy.x += w->heavy.v * left;
            w->time    += left;
            left = 0.0L;
            break;
        }
        pe_apply_event(w, kind, t);
        left -= t;
        if (++guard > 100000000) break;   /* 防御性保护，正常永不触发 */
    }
}

int64_t pe_run_to_end(pe_world *w, int64_t max_events)
{
    int64_t total = 0;
    while (!w->finished && total < max_events) {
        int64_t step = pe_run_events(w, 1000000);
        if (step == 0) break;
        total += step;
    }
    return w->collisions;
}
