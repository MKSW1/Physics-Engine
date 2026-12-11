/*
 * tests/test_core.c -- 核心算法单元测试（Linux/Windows 均可编译）
 *
 * 覆盖：精确计数表、模拟与解析一致性、能量守恒、不穿墙、
 *       pi 数字串完整性、缓冲区边界、时间推进接口、渲染层冒烟测试。
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "analysis.h"
#include "physics.h"
#include "render.h"

static int g_pass = 0, g_fail = 0;

#define CHECK(cond, ...)                                                   \
    do {                                                                   \
        if (cond) { g_pass++; }                                            \
        else {                                                             \
            g_fail++;                                                      \
            printf("  [FAIL] %s:%d  ", __FILE__, __LINE__);                \
            printf(__VA_ARGS__);                                           \
            printf("\n");                                                  \
        }                                                                  \
    } while (0)

static void section(const char *name)
{
    printf("\n== %s ==\n", name);
}

/* 1. 已知的精确次数（前 20 项，可与 OEIS / 手算核对） */
static void test_known_counts(void)
{
    static const char *expect[] = {
        "", "10", "31", "99", "314", "993", "3141", "9934", "31415", "99345",
        "314159", "993458", "3141592", "9934588", "31415926", "99345882",
        "314159265", "993458826", "3141592653", "9934588265", "31415926535"
    };
    char buf[512];
    int n;

    section("精确计数表");
    for (n = 1; n <= 20; n++) {
        int rc = pe_collision_count_digits(n, buf, sizeof buf);
        CHECK(rc == 0, "n=%d 返回码 %d", n, rc);
        CHECK(strcmp(buf, expect[n]) == 0, "n=%d 期望 %s 实得 %s", n, expect[n], buf);
    }
}

/* 2. 偶数 n 时，碰撞次数就是 pi 的数字前缀 */
static void test_pi_prefix(void)
{
    char count[512], pi[512];
    int n;

    section("偶数 n 的 pi 前缀性质");
    for (n = 2; n <= 40; n += 2) {
        pe_collision_count_digits(n, count, sizeof count);
        pe_theory_digits(n, pi, sizeof pi);
        CHECK(strcmp(count, pi) == 0, "n=%d 计数 %s 与 pi 前缀 %s 不一致", n, count, pi);
    }
    /* 奇数 n 对应 pi*sqrt(10) 的前缀 */
    for (n = 3; n <= 39; n += 2) {
        pe_collision_count_digits(n, count, sizeof count);
        pe_theory_digits(n, pi, sizeof pi);
        CHECK(strcmp(count, pi) == 0, "n=%d 计数 %s 与 pi*sqrt(10) 前缀 %s 不一致", n, count, pi);
    }
}

/* 3. 模拟值与解析值逐一相同（这是整个项目的核心断言） */
static void test_sim_matches_analytic(void)
{
    char exact[512];
    int n;

    section("模拟 vs 解析（n=1..13）");
    for (n = 1; n <= 13; n++) {
        pe_config cfg;
        pe_world  w;
        char sim[64];

        pe_collision_count_digits(n, exact, sizeof exact);
        pe_config_defaults(&cfg, powl(10.0L, (pe_real)n));
        pe_world_init(&w, &cfg);
        pe_run_to_end(&w, 200000000LL);

        snprintf(sim, sizeof sim, "%lld", (long long)w.collisions);
        CHECK(strcmp(sim, exact) == 0, "n=%d 模拟 %s != 解析 %s", n, sim, exact);
    }
}

/* 4. 能量守恒（弹性碰撞的唯一不变量；动量会被墙改变，不能用来校验） */
static void test_energy(void)
{
    int n;

    section("能量守恒");
    for (n = 1; n <= 10; n++) {
        pe_config cfg;
        pe_world  w;
        pe_real e0, e1, drift;

        pe_config_defaults(&cfg, powl(10.0L, (pe_real)n));
        pe_world_init(&w, &cfg);
        e0 = w.energy0;
        pe_run_to_end(&w, 200000000LL);
        e1 = pe_energy(&w);
        drift = fabsl(e1 - e0) / (e0 > 0 ? e0 : 1.0L);
        CHECK(drift < 1e-13L, "n=%d 能量漂移 %.3Le", n, drift);
    }
}

/* 5. 不穿墙、不重叠 */
static void test_no_penetration(void)
{
    int n;

    section("不穿墙 / 不重叠");
    for (n = 1; n <= 8; n++) {
        pe_config cfg;
        pe_world  w;
        pe_real limit, min_x = 1e30L;
        int bad = 0;

        pe_config_defaults(&cfg, powl(10.0L, (pe_real)n));
        pe_world_init(&w, &cfg);
        limit = w.wall_x + w.light.half_width;

        while (!w.finished) {
            if (!pe_run_events(&w, 1)) break;
            if (w.light.x < min_x) min_x = w.light.x;
            if (w.light.x < limit - 1e-12L) bad = 1;
            if (w.light.x + w.light.half_width >
                w.heavy.x - w.heavy.half_width + 1e-12L) bad = 1;
        }
        CHECK(!bad, "n=%d 出现穿墙/重叠", n);
        CHECK(min_x >= limit - 1e-12L, "n=%d 最小位置 %.20Lf < 墙面 %.20Lf", n, min_x, limit);
    }
}

/* 6. 时间推进接口与事件推进接口结果一致 */
static void test_run_time(void)
{
    char exact[512];
    int n;

    section("pe_run_time 与 pe_run_events 等价");
    for (n = 1; n <= 6; n++) {
        pe_config cfg1, cfg2;
        pe_world  a, b;
        char sim[64];
        int i;

        pe_collision_count_digits(n, exact, sizeof exact);
        pe_config_defaults(&cfg1, powl(10.0L, (pe_real)n));
        pe_config_defaults(&cfg2, powl(10.0L, (pe_real)n));
        pe_world_init(&a, &cfg1);
        pe_world_init(&b, &cfg2);

        pe_run_to_end(&a, 200000000LL);
        for (i = 0; i < 4000 && !b.finished; i++) pe_run_time(&b, 0.05L);

        snprintf(sim, sizeof sim, "%lld", (long long)b.collisions);
        CHECK(strcmp(sim, exact) == 0, "n=%d 时间推进得到 %s，期望 %s", n, sim, exact);
        CHECK(fabsl(a.time - b.time) < 1e-6L, "n=%d 总时长不一致", n);
    }
}

/* 7. 数字表完整性 */
static void test_digit_tables(void)
{
    const char *pi = pe_pi_digits();
    const char *sq = pe_pi_sqrt10_digits();
    static const char *pi100 =
        "3141592653589793238462643383279502884197169399375105820974944592307816406286208998628034825342117067";

    section("内嵌常数");
    CHECK(strlen(pi) == 400, "pi 位数 %zu != 400", strlen(pi));
    CHECK(strlen(sq) == 400, "pi*sqrt(10) 位数 %zu != 400", strlen(sq));
    CHECK(strncmp(pi, pi100, 100) == 0, "pi 前 100 位不匹配");
    CHECK(strncmp(sq, "9934588265796101234433550670320351124771143722", 46) == 0,
          "pi*sqrt(10) 前 46 位不匹配");
    /* 两种常数必须自洽：pi*sqrt(10)/pi = sqrt(10) */
    {
        long double a = 0.0L, b = 0.0L;
        int i;
        for (i = 0; i < 18; i++) {
            a = a * 10.0L + (long double)(pi[i] - '0');
            b = b * 10.0L + (long double)(sq[i] - '0');
        }
        /* 前 18 位含整数部分，直接比较比值 */
        long double ratio = b / a;
        CHECK(fabsl(ratio - 3.16227766016837933L) < 1e-12L,
              "pi*sqrt(10)/pi = %.20Lf 偏离 sqrt(10)", ratio);
    }
}

/* 8. 参数与缓冲区边界 */
static void test_bounds(void)
{
    char small[4];
    char buf[512];

    section("边界条件");
    CHECK(pe_collision_count_digits(0, buf, sizeof buf) == -1, "n=0 未被拒绝");
    CHECK(pe_collision_count_digits(-3, buf, sizeof buf) == -1, "n=-3 未被拒绝");
    CHECK(pe_collision_count_digits(PE_MAX_MASS_POWER + 1, buf, sizeof buf) == -1, "n 超上限未被拒绝");
    CHECK(pe_collision_count_digits(8, small, sizeof small) == -2, "缓冲区过小未被拒绝");
    CHECK(pe_collision_count_digits(8, buf, sizeof buf) == 0, "正常调用失败");
    CHECK(pe_collision_count(30) == -1, "n>18 的整数接口应返回 -1");
    CHECK(pe_collision_count(8) == 31415, "n=8 整数接口 %lld", (long long)pe_collision_count(8));
    CHECK(pe_collision_count_digits(PE_MAX_MASS_POWER, buf, sizeof buf) == 0, "n=300 应可计算");
    CHECK(strlen(buf) == PE_MAX_MASS_POWER / 2 + 1, "n=300 位数为 %zu", strlen(buf));
}

/* 9. 大 n 的字符串 */
static void test_large_n(void)
{
    char buf[512];

    section("大 n");
    CHECK(pe_collision_count_digits(100, buf, sizeof buf) == 0, "n=100 失败");
    CHECK(strlen(buf) == 51, "n=100 位数 %zu", strlen(buf));
    CHECK(strncmp(buf, "314159265358979323846264338327950288419716939937510", 51) == 0,
          "n=100 数字错误: %s", buf);

    CHECK(pe_collision_count_digits(199, buf, sizeof buf) == 0, "n=199 失败");
    CHECK(strncmp(buf, "99345882657961012344335506703203511247711437227431", 50) == 0,
          "n=199 数字错误: %s", buf);
}

/* 10. 渲染层冒烟测试：用 mock graphics 跑几帧，确保不会崩 */
static void test_render_smoke(void)
{
    pe_config cfg;
    pe_world  w;
    pe_view   v;
    char exact[512];
    int i;

    section("渲染冒烟");
    pe_collision_count_digits(6, exact, sizeof exact);
    pe_config_defaults(&cfg, 1e6L);
    pe_world_init(&w, &cfg);
    pe_run_events(&w, 100);

    memset(&v, 0, sizeof v);
    v.n = 6;
    v.collisions = w.collisions;
    v.exact = exact;
    v.pi_ref = exact;
    v.progress = 0.3;
    v.speed = 12345.0;
    v.status = L"测试状态";
    v.has_error = 1;
    v.error_percent = 0.0;

    render_scene_init();
    for (i = 0; i < 3; i++) render_frame(&w, &v);
    for (i = 0; i < 3; i++) {
        v.paused = i % 2;
        v.analytic = i == 2;
        v.finished = i == 1;
        render_frame(&w, &v);
    }
    CHECK(1, "渲染层未崩溃");
}

int main(void)
{
    printf("Physics Engine 单元测试\n");

    test_known_counts();
    test_pi_prefix();
    test_sim_matches_analytic();
    test_energy();
    test_no_penetration();
    test_run_time();
    test_digit_tables();
    test_bounds();
    test_large_n();
    test_render_smoke();

    printf("\n----------------------------------------\n");
    printf("通过 %d 项，失败 %d 项\n", g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}
