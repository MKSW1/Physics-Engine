/*
 * analysis.h -- 精确碰撞计数（十进制大数，不依赖模拟）
 *
 *   N = floor( pi / arctan(10^(-n/2)) )
 *
 * n 为偶数时该值是 pi*10^(n/2) 的整数部分，也就是"碰撞次数正好是 pi 的数字"；
 * n 为奇数时为 pi*sqrt(10)*10^((n-1)/2) 的整数部分（9.934588...）。
 */
#ifndef PE_ANALYSIS_H
#define PE_ANALYSIS_H

#include <stddef.h>
#include <stdint.h>

#include "physics.h"

#ifdef __cplusplus
extern "C" {
#endif

/* 支持的最大质量幂次（受内嵌 pi 数字位数限制：400 位 -> n <= 300） */
#define PE_MAX_MASS_POWER 300

/* 高精度 pi（long double，18 位有效数字，够用于角度/几何） */
#define PE_PI 3.141592653589793238462643383279502884L

/* 内嵌常数的数字串（不含小数点） */
const char *pe_pi_digits(void);
const char *pe_pi_sqrt10_digits(void);

/*
 * 把质量比 1:10^n 对应的精确碰撞次数写成十进制字符串。
 * out 需要能容纳 n/2 + 2 个字符以上，建议 256。
 * 返回 0 成功，-1 参数越界，-2 缓冲区不足。
 */
int pe_collision_count_digits(int n, char *out, size_t out_size);

/*
 * 渐近式 pi*10^(n/2)（n 为偶数）的整数部分，即"pi 的数字"本身。
 * 与精确值最多相差 1，用于界面上的 pi 数字对照。
 */
int pe_theory_digits(int n, char *out, size_t out_size);

/* n <= 18 时的便捷整数接口，超出范围返回 -1 */
int64_t pe_collision_count(int n);

/* 碰撞角 theta = arctan(10^(-n/2)) */
pe_real pe_theta_for_power(int n);

/* 公式的可读形式 */
const char *pe_formula_string(void);

#ifdef __cplusplus
}
#endif

#endif /* PE_ANALYSIS_H */
