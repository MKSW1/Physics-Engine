/*
 * app_easyx.c -- 交互式演示的调度层
 *
 * 三种播放模式（详见 README）：
 *   1) 时间轴回放：碰撞次数 <= 50 万时，先把整段轨迹跑完并录成关键帧，
 *      再按 6 秒匀速回放，画面平滑且与 n 无关。
 *   2) 实时事件流：50 万 ~ 2000 万次碰撞，每帧推一批事件，不做插值。
 *   3) 解析模式：更多碰撞（n >= 14）直接给出精确解，不浪费 CPU。
 */
#include "app.h"

#include <conio.h>
#include <graphics.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

#include "analysis.h"
#include "physics.h"
#include "render.h"

#define TIMELINE_LIMIT 500000LL        /* 可录制上限 */
#define LIVE_LIMIT     400000000LL     /* 可实时模拟上限 */
#define FRAME_MS       16
#define PLAY_FRAMES    360.0           /* 回放时长（帧数） */

typedef struct { float t, xa, xb; } pe_key;

typedef struct {
    int      n;
    int64_t  target;          /* 精确碰撞次数；超出 2^53 时为 0 */
    char     exact[256];
    char     pi_ref[256];
    int      pi_ref_odd;

    pe_world world;
    pe_key  *keys;
    size_t   nkeys;
    size_t   cap;
    pe_real  t_end;

    int      mode;            /* 1=时间轴 2=实时 3=解析 */
    int      paused;
    int      finished;
    int      intro;
    int64_t  shown;           /* 当前显示用的碰撞次数 */
    double   play_t;
    double   step_t;
    double   speed;
    pe_real  intro_step;
    wchar_t  status[160];
} pe_app;

static int64_t parse_count(const char *s)
{
    int64_t v = 0;
    for (int i = 0; s[i]; i++) {
        if (s[i] < '0' || s[i] > '9') return 0;
        v = v * 10 + (s[i] - '0');
        if (v < 0) return 0;          /* 溢出则放弃整数比较 */
    }
    return v;
}

static void app_load(pe_app *a, int n)
{
    pe_config cfg;
    int64_t n_live;

    if (n < 1) n = 1;
    if (n > 60) n = 60;
    a->n = n;

    pe_collision_count_digits(n, a->exact, sizeof a->exact);
    pe_theory_digits(n, a->pi_ref, sizeof a->pi_ref);
    a->pi_ref_odd = (n % 2 != 0);
    a->target = parse_count(a->exact);

    free(a->keys);
    a->keys  = NULL;
    a->nkeys = 0;
    a->cap   = 0;
    a->paused = 0;
    a->finished = 0;
    a->intro = 0;
    a->shown = 0;
    a->play_t = 0.0;
    a->speed = 0.0;
    a->intro_step = 0.0L;

    pe_config_defaults(&cfg, powl(10.0L, (pe_real)n));
    pe_world_init(&a->world, &cfg);

    n_live = a->target;

    if (n_live > 0 && n_live <= TIMELINE_LIMIT) {
        /* ---- 模式 1：先跑完，再回放 ---- */
        pe_world sim = a->world;
        a->mode = 1;
        a->cap  = (size_t)n_live + 2;
        a->keys = static_cast<pe_key *>(malloc(sizeof(pe_key) * a->cap));

        if (!a->keys) {
            a->mode = 3;
        } else {
            a->keys[0].t = 0.0f;
            a->keys[0].xa = (float)sim.light.x;
            a->keys[0].xb = (float)sim.heavy.x;
            a->nkeys = 1;
            while (!sim.finished && a->nkeys < a->cap) {
                pe_real t = 0.0L;
                pe_event k = pe_next_event(&sim, &t);
                if (k == PE_EVENT_NONE) break;
                pe_apply_event(&sim, k, t);
                a->keys[a->nkeys].t  = (float)sim.time;
                a->keys[a->nkeys].xa = (float)sim.light.x;
                a->keys[a->nkeys].xb = (float)sim.heavy.x;
                a->nkeys++;
            }
            a->t_end = sim.time;
            if (a->nkeys == 0) a->mode = 3;
            a->step_t = (a->t_end > 0.0L) ? (double)a->t_end / PLAY_FRAMES : 0.0;
        }
    } else if (n_live > 0 && n_live <= LIVE_LIMIT) {
        a->mode = 2;
        a->step_t = 0.0;
        {
            pe_real first_event_time = 0.0L;
            if (pe_next_event(&a->world, &first_event_time) != PE_EVENT_NONE &&
                first_event_time > 0.0L) {
                a->intro = 1;
                a->intro_step = first_event_time / 120.0L;
            }
        }
    } else {
        a->mode = 3;
        a->step_t = 0.0;
    }

    switch (a->mode) {
    case 1:
        swprintf(a->status, sizeof a->status / sizeof a->status[0],
                 L"时间轴回放：全程 %.1f 秒模拟已录制，正在用 6 秒匀速回放", (double)a->t_end);
        break;
    case 2:
        swprintf(a->status, sizeof a->status / sizeof a->status[0],
                 L"实时事件流：每帧最多推进 %lld 次碰撞",
                 (long long)((n_live / (int64_t)PLAY_FRAMES > 200000)
                                 ? 200000
                                 : (n_live / (int64_t)PLAY_FRAMES < 200
                                        ? 200
                                        : n_live / (int64_t)PLAY_FRAMES)));
        break;
    default:
        swprintf(a->status, sizeof a->status / sizeof a->status[0],
                 L"解析模式：碰撞次数太多，直接用十进制大数给出精确值（与模拟逐一相同）");
        if (a->mode == 3) {
            a->shown = a->target;
            a->finished = 1;
        }
        break;
    }
}

/* 时间轴回放：按 play_t 求出位置与已发生的碰撞数 */
static void playback_sample(pe_app *a)
{
    pe_key *k = a->keys;
    size_t  i = 0;

    if (a->nkeys == 0) return;
    while (i + 1 < a->nkeys && k[i + 1].t <= a->play_t) i++;
    a->shown = (int64_t)i;
    a->world.light.x = (pe_real)k[i].xa;
    a->world.heavy.x = (pe_real)k[i].xb;

    if (i + 1 < a->nkeys) {
        double t0 = k[i].t, t1 = k[i + 1].t;
        double u  = (t1 > t0) ? (a->play_t - t0) / (t1 - t0) : 1.0;
        if (u < 0.0) u = 0.0;
        if (u > 1.0) u = 1.0;
        a->world.light.x = (pe_real)(k[i].xa + (k[i + 1].xa - k[i].xa) * u);
        a->world.heavy.x = (pe_real)(k[i].xb + (k[i + 1].xb - k[i].xb) * u);
        /* 关键帧之间速度恒定，用斜率还原本帧速度（画面上的速度箭头才正确） */
        if (t1 - t0 > 1e-12) {
            a->world.light.v = (pe_real)((k[i + 1].xa - k[i].xa) / (t1 - t0));
            a->world.heavy.v = (pe_real)((k[i + 1].xb - k[i].xb) / (t1 - t0));
        }
    }

    if (a->play_t >= a->t_end) {
        a->finished = 1;
        a->shown = (int64_t)a->nkeys - 1;
    }
}

/* 主循环 */
int pe_run_gui(int n)
{
    pe_app app;
    memset(&app, 0, sizeof app);
    app_load(&app, n);

    initgraph(1280, 760);
    render_scene_init();
    setbkcolor(RGB(11, 15, 25));
    cleardevice();

    DWORD last = GetTickCount();
    double fps = 60.0;

    for (;;) {
        /* ---- 输入 ---- */
        while (kbhit()) {
            int ch = _getch();
            if (ch == 0 || ch == 224) {          /* 方向键 */
                int code = _getch();
                if (code == 75 && app.n > 1)  { app_load(&app, app.n - 1); }
                if (code == 77 && app.n < 60) { app_load(&app, app.n + 1); }
                continue;
            }
            if (ch == 27) { closegraph(); free(app.keys); return 0; }
            if (ch == ' ') { app.paused = !app.paused; }
            if (ch == 'r' || ch == 'R') { app_load(&app, app.n); }
            if (ch == 'e' || ch == 'E') {
                if (app.mode == 1) { app.play_t = (double)app.t_end + 1.0; playback_sample(&app); }
                else if (app.mode == 2) { pe_run_to_end(&app.world, LIVE_LIMIT * 2); }
            }
            if ((ch == '+' || ch == '=') && app.n < 60) { app_load(&app, app.n + 1); }
            if ((ch == '-' || ch == '_') && app.n > 1)  { app_load(&app, app.n - 1); }
        }

        /* ---- 推进 ---- */
        if (!app.paused && !app.finished) {
            if (app.mode == 1) {
                app.play_t += app.step_t;
                playback_sample(&app);
            } else if (app.mode == 2) {
                if (app.intro) {
                    pe_run_time(&app.world, app.intro_step);
                    if (app.world.collisions > 0) app.intro = 0;
                } else {
                    int64_t budget = app.target / (int64_t)PLAY_FRAMES;
                    if (budget < 200) budget = 200;
                    if (budget > 200000) budget = 200000;
                    pe_run_events(&app.world, budget);
                    app.speed = (double)budget * fps;
                }
                app.shown = app.world.collisions;
                if (app.world.finished) app.finished = 1;
            }
        }

        /* ---- 组装视图 ---- */
        pe_view v;
        memset(&v, 0, sizeof v);
        v.n          = app.n;
        v.collisions = app.shown;
        v.exact      = app.exact;
        v.pi_ref     = app.pi_ref;
        v.pi_ref_odd = app.pi_ref_odd;
        v.paused     = app.paused;
        v.finished   = app.finished;
        v.analytic   = (app.mode == 3);
        v.speed      = app.speed;
        v.progress   = (app.target > 0) ? (double)app.shown / (double)app.target : 1.0;
        {
            v.status = app.status;
        }
        if (app.target > 0 && app.target <= (int64_t)9007199254740992LL && app.shown > 0) {
            long long diff = (long long)(app.shown - app.target);
            if (diff < 0) diff = -diff;
            v.error_percent = 100.0 * (double)diff / (double)app.target;
            v.has_error = 1;
        }

        render_frame(&app.world, &v);

        /* ---- 帧率控制 ---- */
        {
            DWORD now = GetTickCount();
            DWORD dt  = now - last;
            last = now;
            if (dt > 0) fps = fps * 0.9 + (1000.0 / (double)dt) * 0.1;
            if (dt < FRAME_MS) Sleep((DWORD)(FRAME_MS - dt));
        }
    }
}
