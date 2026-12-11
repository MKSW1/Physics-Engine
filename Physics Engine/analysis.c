/*
 * analysis.c -- 精确碰撞次数（不靠模拟，直接用十进制大数推出来）
 *
 * 理论上（Galperin 撞块问题）：
 *
 *      N = floor( pi / arctan( sqrt(m1/m2) ) ) = floor( pi / arctan(10^(-n/2)) )
 *
 * 令 eps = 10^(-n/2)，用反正切的级数展开：
 *
 *      1/arctan(eps) = 1/eps + eps/3 - 4 eps^3/45 + 44 eps^5/945 - ...
 *
 * 于是 pi/arctan(eps) = pi/eps + O(eps)，而 pi/eps 只比 pi 的小数点位置挪一下：
 *
 *      n 为偶数：pi/eps = pi * 10^(n/2)
 *      n 为奇数：pi/eps = pi*sqrt(10) * 10^((n-1)/2)
 *
 * 因此只要预先存下 pi 和 pi*sqrt(10) 的十进制数字串，"取整"就退化成
 * "截断字符串"，再加一个 < 0.11 的修正项即可得到严格的整数结果。
 * 这样 n 想取多大都不损失精度（本实现支持 n <= 300）。
 */
#include "analysis.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define PE_DIGITS  400
#define PE_FRAC_LIMIT 24   /* 修正项参与比较的十进制位数 */

/* pi 的前 400 位（去掉小数点，首位为整数部分） */
static const char PE_PI_DIGITS[] =
    "3141592653589793238462643383279502884197169399375105820974944592"
    "3078164062862089986280348253421170679821480865132823066470938446"
    "0955058223172535940812848111745028410270193852110555964462294895"
    "4930381964428810975665933446128475648233786783165271201909145648"
    "5669234603486104543266482133936072602491412737245870066063155881"
    "7488152092096282925409171536436789259036001133053054882046652138"
    "4146951941511609";

/* pi*sqrt(10) 的前 400 位，用于 n 为奇数的情况 */
static const char PE_PI_SQRT10_DIGITS[] =
    "9934588265796101234433550670320351124771143722743173468796842708"
    "2350082270671222073823437722344620904448419316519827559549867780"
    "0471928673027028203715123390084821990040147789182026544469434726"
    "9277172569939439614224528007479227363917714722371270361455944550"
    "8671203496818733039464164405066521831135692434271752483866818353"
    "5476332762582042986376203571212284542306225912341117722039638706"
    "8882912848434524";

const char *pe_pi_digits(void)        { return PE_PI_DIGITS; }
const char *pe_pi_sqrt10_digits(void) { return PE_PI_SQRT10_DIGITS; }

/* 十进制整数字符串 +1（原地），返回新的位数 */
static int dec_increment(char *s, int len)
{
    int i = len - 1;
    while (i >= 0) {
        if (s[i] < '9') { s[i]++; return len; }
        s[i] = '0';
        i--;
    }
    /* 全部为 9：整体右移一位并补 1（缓冲区必须留出这一位） */
    memmove(s + 1, s, (size_t)len);
    s[0] = '1';
    s[len + 1] = '\0';
    return len + 1;
}

/* 判断 0.f + c 是否 >= 1，f 为小数部分的数字串 */
static int frac_crosses_one(const char *f, int flen, pe_real c)
{
    int cd[PE_FRAC_LIMIT];
    pe_real r = c;
    int i, carry = 0;

    if (c <= 0.0L) return 0;
    if (c >= 1.0L) return 1;

    for (i = 0; i < PE_FRAC_LIMIT; i++) {
        r *= 10.0L;
        cd[i] = (int)r;
        r -= (pe_real)cd[i];
    }

    for (i = PE_FRAC_LIMIT - 1; i >= 0; i--) {
        int fd = (i < flen) ? (f[i] - '0') : 0;
        int s = fd + cd[i] + carry;
        carry = s / 10;
    }
    return carry;
}

int pe_collision_count_digits(int n, char *out, size_t out_size)
{
    const char *src;
    int k, intlen;
    pe_real eps, c;

    if (n < 1 || n > PE_MAX_MASS_POWER) return -1;
    if (!out || out_size < 8) return -2;

    src    = (n % 2 == 0) ? PE_PI_DIGITS : PE_PI_SQRT10_DIGITS;
    k      = n / 2;
    intlen = k + 1;                        /* 整数部分位数 */
    if ((size_t)intlen + 2 > out_size) return -2;

    memcpy(out, src, (size_t)intlen);
    out[intlen] = '\0';

    /* 修正项：pi/arctan(eps) 与 pi/eps 之差，量级 pi*eps/3（最大 0.33，n=1） */
    eps = powl(10.0L, -0.5L * (pe_real)n);
    c   = PE_PI * (eps / 3.0L
                 - 4.0L * eps * eps * eps / 45.0L
                 + 44.0L * eps * eps * eps * eps * eps / 945.0L);

    if (frac_crosses_one(src + intlen, PE_DIGITS - intlen, c)) {
        dec_increment(out, intlen);   /* 进位后位数 +1，out 已预留两字节 */
    }
    return 0;
}

int pe_theory_digits(int n, char *out, size_t out_size)
{
    const char *src;
    int k, intlen;

    if (n < 1 || n > PE_MAX_MASS_POWER) return -1;
    src    = (n % 2 == 0) ? PE_PI_DIGITS : PE_PI_SQRT10_DIGITS;
    k      = n / 2;
    intlen = k + 1;
    if (!out || (size_t)intlen + 1 > out_size) return -2;
    memcpy(out, src, (size_t)intlen);
    out[intlen] = '\0';
    return 0;
}

int64_t pe_collision_count(int n)
{
    char buf[64];
    if (n < 1 || n > 18) return -1;      /* 超过 64 位整数范围请用字符串版本 */
    if (pe_collision_count_digits(n, buf, sizeof(buf)) != 0) return -1;
    return (int64_t)strtoll(buf, NULL, 10);
}

pe_real pe_theta_for_power(int n)
{
    return atanl(powl(10.0L, -0.5L * (pe_real)n));
}

const char *pe_formula_string(void)
{
    return "N = floor( pi / arctan(10^(-n/2)) )";
}
