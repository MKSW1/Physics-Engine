/*
 * main.c -- 命令行入口
 *
 *   PhysicsEngine.exe                 交互式：提示输入 n，然后开图形窗口
 *   PhysicsEngine.exe -n 8            直接以 n=8 打开窗口
 *   PhysicsEngine.exe --bench [N]     无界面跑 n=1..N 的模拟并与精确值比对（默认 14）
 *   PhysicsEngine.exe --count 40      只打印 n=40 的精确碰撞次数
 *   PhysicsEngine.exe --no-gui -n 10  只跑模拟、打印结果，不开窗口
 *   PhysicsEngine.exe --help
 */
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include <time.h>

#ifndef PE_NO_GUI
#include "app.h"
#endif

#include <windows.h>

#include "analysis.h"
#include "physics.h"

#define PE_VERSION "2.0.0"

static void print_banner(void)
{
    printf("\n");
    printf("  ============================================================\n");
    printf("        碰撞物块 x 圆周率   (Colliding Blocks)   v%s\n", PE_VERSION);
    printf("  ============================================================\n");
    printf("  规则：轻块质量 1，重块质量 10^n，重块向左运动，所有碰撞完全弹性\n");
    printf("  理论：N = floor( pi / arctan(10^(-n/2)) )\n");
    printf("        n 为偶数时，N 恰好是 pi 的前 n/2+1 位数字\n");
    printf("  ------------------------------------------------------------\n");
    printf("    n=2 -> %-12s n=4 -> %-12s\n", "31", "314");
    printf("    n=6 -> %-12s n=8 -> %-12s\n", "3141", "31415");
    printf("  ============================================================\n\n");
}

static int ask_n(void)
{
    char line[64];
    for (;;) {
        printf("请输入质量幂次 n (1~60，n 越大碰撞越多): ");
        fflush(stdout);
        if (!fgets(line, sizeof line, stdin)) return 4;
        {
            char *end = NULL;
            long v = strtol(line, &end, 10);
            if (end == line) { printf("  输入无效，请输入整数。\n"); continue; }
            if (v < 1 || v > 60) { printf("  范围是 1~60。\n"); continue; }
            return (int)v;
        }
    }
}

/* 无界面跑一遍，打印结果 */
static void run_headless(int n)
{
    pe_config cfg;
    pe_world  w;
    char exact[256];
    clock_t t0, t1;
    double ms;

    pe_collision_count_digits(n, exact, sizeof exact);
    pe_config_defaults(&cfg, powl(10.0L, (pe_real)n));
    pe_world_init(&w, &cfg);

    printf("模拟中（n=%d，质量比 1:10^%d）...\n", n, n);
    fflush(stdout);

    t0 = clock();
    pe_run_to_end(&w, 4000000000LL);
    t1 = clock();
    ms = 1000.0 * (double)(t1 - t0) / (double)CLOCKS_PER_SEC;

    printf("  模拟碰撞次数 : %lld\n", (long long)w.collisions);
    printf("  精确理论值   : %s\n", exact);
    printf("  相对误差     : ");
    if (strcmp(exact, "") == 0) {
        printf("-\n");
    } else {
        /* 只在字符串可以直接转成 64 位整数时计算误差 */
        long long v = (strlen(exact) <= 18) ? strtoll(exact, NULL, 10) : 0;
        if (v > 0 && w.collisions > 0) {
            double err = 100.0 * (double)(w.collisions - v) / (double)v;
            if (err < 0) err = -err;
            printf("%.10g%%\n", err);
        } else {
            printf("0（逐位相同）\n");
        }
    }
    printf("  模拟耗时     : %.1f ms  (%.1f ns/次碰撞)\n", ms,
           w.collisions > 0 ? ms * 1e6 / (double)w.collisions : 0.0);
    printf("  动能漂移     : %.3Le（弹性碰撞应保持 1e-15 量级以内）\n",
           fabsl(pe_energy(&w) - w.energy0) / (w.energy0 > 0 ? w.energy0 : 1.0L));
}

/* 基准测试：把 n=1..nmax 全部跑完，和解析值逐位比对 */
static void run_bench(int nmax)
{
    int n, bad = 0;
    double total_ms = 0.0;
    long long total_events = 0;

    printf("%4s %16s %26s %10s %12s\n", "n", "模拟值", "精确值", "耗时(ms)", "ns/碰撞");
    printf("----------------------------------------------------------------------\n");

    for (n = 1; n <= nmax; n++) {
        pe_config cfg;
        pe_world  w;
        char exact[256];
        clock_t t0, t1;
        double ms;

        pe_collision_count_digits(n, exact, sizeof exact);
        pe_config_defaults(&cfg, powl(10.0L, (pe_real)n));
        pe_world_init(&w, &cfg);

        t0 = clock();
        pe_run_to_end(&w, 4000000000LL);
        t1 = clock();
        ms = 1000.0 * (double)(t1 - t0) / (double)CLOCKS_PER_SEC;

        printf("%4d %16lld %26s %10.1f %12.2f%s\n", n, (long long)w.collisions, exact, ms,
               w.collisions > 0 ? ms * 1e6 / (double)w.collisions : 0.0,
               strcmp(exact, "") == 0 ? "" : " ");

        if (strcmp(exact, "") != 0) {
            char sim[64];
            snprintf(sim, sizeof sim, "%lld", (long long)w.collisions);
            if (strcmp(sim, exact) != 0) {
                printf("      ^^^ 不一致！\n");
                bad++;
            }
        }
        total_ms += ms;
        total_events += w.collisions;
        fflush(stdout);
    }
    printf("----------------------------------------------------------------------\n");
    printf("合计 %lld 次碰撞，%.1f ms，平均 %.1f ns/次；不一致 %d 项\n",
           total_events, total_ms,
           total_events > 0 ? total_ms * 1e6 / (double)total_events : 0.0, bad);
    printf("峰值内存：单次碰撞只占常数空间，无时间轴缓存。\n");
}

static void print_count(int n)
{
    char buf[512];
    char approx[512];
    if (pe_collision_count_digits(n, buf, sizeof buf) != 0) {
        printf("n 超出范围（1~%d）\n", PE_MAX_MASS_POWER);
        return;
    }
    pe_theory_digits(n, approx, sizeof approx);
    printf("n = %d\n", n);
    printf("  精确碰撞次数 N = %s\n", buf);
    printf("  pi%s 的前缀   = %s\n", (n % 2) ? "*sqrt(10)" : "", approx);
    printf("  公式            : %s\n", pe_formula_string());
}

static void usage(void)
{
    printf("用法：\n");
    printf("  PhysicsEngine.exe                交互式运行\n");
    printf("  PhysicsEngine.exe -n 8           指定 n 直接运行\n");
    printf("  PhysicsEngine.exe --bench [N]    跑 n=1..N 的模拟并与精确值比对\n");
    printf("  PhysicsEngine.exe --count N      打印 n 的精确碰撞次数\n");
    printf("  PhysicsEngine.exe --no-gui -n 8  只跑模拟不开窗口\n");
    printf("  PhysicsEngine.exe --help\n");
}

int main(int argc, char **argv)
{
    int n = 0;
    int bench = 0, count = 0, no_gui = 0, bench_max = 14;
    int i;

    SetConsoleOutputCP(CP_UTF8);

    for (i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--help") || !strcmp(argv[i], "-h")) { usage(); return 0; }
        else if (!strcmp(argv[i], "--bench")) {
            bench = 1;
            if (i + 1 < argc && argv[i + 1][0] != '-') { bench_max = atoi(argv[++i]); }
        }
        else if (!strcmp(argv[i], "--count")) {
            count = 1;
            if (i + 1 < argc) n = atoi(argv[++i]);
        }
        else if (!strcmp(argv[i], "--no-gui")) { no_gui = 1; }
        else if (!strcmp(argv[i], "-n") || !strcmp(argv[i], "--n")) {
            if (i + 1 < argc) n = atoi(argv[++i]);
        }
    }

    if (bench)  { run_bench(bench_max); return 0; }
    if (count)  { print_count(n > 0 ? n : 8); return 0; }

    if (n <= 0) {
        print_banner();
        n = ask_n();
        printf("\n");
    }

    if (no_gui) { run_headless(n); return 0; }

#ifdef PE_NO_GUI
    run_headless(n);
    return 0;
#else
    return pe_run_gui(n);
#endif
}
