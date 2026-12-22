// DKUI — 弹壳战机 悬浮设置面板（ObjC）v0.5：两页 + NSUserDefaults 持久化
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <pthread.h>
#include <unistd.h>
#import "mini_uikit.h"

extern void *objc_msgSend(void *, const char *, ...);
extern void *sel_registerName(const char *);
extern void *objc_getClass(const char *);

extern void dk_set_god(int v);
extern void dk_set_dmg(int v);
extern void dk_set_atk(int v);
extern void dk_set_speed(int v);
extern void dk_set_aspd(int v);
extern void dk_set_exp(int v);
extern void dk_set_crit(int v);
extern void dk_set_seckill(int v);
extern void dk_set_critv(int v);
extern void dk_set_supercrit(int v);
extern void dk_set_hp(int v);
extern void dk_set_drop(int v);
extern void dk_set_bspd(int v);
extern void dk_set_range(int v);
extern void dk_set_hurtdec(int v);
extern void dk_set_back(int v);
extern void dk_set_life(int v);
extern void dk_set_scv(int v);
extern void dk_set_elrate(int v);
extern void dk_set_elval(int v);
extern void dk_set_lucky(int v);
extern void dk_set_heal(int v);
extern void dk_set_stop(int v);
extern void dk_set_spdpct(int v);
extern void dk_set_bspdpct(int v);
extern void dk_set_autopick(int v);
extern void dk_set_pick(int v);
extern void dk_set_sgold(int v);
extern void dk_set_sexp(int v);
extern void dk_set_noad(int v);
extern void dk_set_instant(int v);

static void *ui_str(const char *utf8) {
    return ((void *(*)(void *, void *, void *))objc_msgSend)(
        ((void *(*)(void *, void *))objc_msgSend)(objc_getClass("NSString"), (void *)sel_registerName("alloc")),
        (void *)sel_registerName("initWithUTF8String:"), (void *)utf8);
}
static void V1f(void *o, const char *s, float a) {
    ((void (*)(void *, void *, float))objc_msgSend)(o, (void *)sel_registerName(s), a);
}
static float M1fval(void *o, const char *s) {
    return ((float (*)(void *, void *))objc_msgSend)(o, (void *)sel_registerName(s));
}

// ---------- NSUserDefaults 持久化 ----------
static void *ud_defaults(void) {
    static void *u = NULL;
    if (!u)
        u = ((void *(*)(void *, void *))objc_msgSend)(objc_getClass("NSUserDefaults"),
                                                       (void *)sel_registerName("standardUserDefaults"));
    return u;
}
static long pref_get(const char *k, long def) {
    void *u = ud_defaults(); if (!u) return def;
    void *ns = ui_str(k);
    void *obj = ((void *(*)(void *, void *, void *))objc_msgSend)(u, (void *)sel_registerName("objectForKey:"), ns);
    if (!obj) return def;
    return ((long (*)(void *, void *, void *))objc_msgSend)(u, (void *)sel_registerName("integerForKey:"), ns);
}
static void pref_set(const char *k, long v) {
    void *u = ud_defaults(); if (!u) return;
    ((void (*)(void *, void *, long, void *))objc_msgSend)(u, (void *)sel_registerName("setInteger:forKey:"),
                                                             v, ui_str(k));
}

@interface DKUI : NSObject
+ (void)load;
+ (void)buildUI;
+ (void)rehost;
- (void)onTap:(id)sender;
- (void)onPan:(UIPanGestureRecognizer *)g;
- (void)onPage:(UIButton *)b;
- (void)onSwitch:(UISwitch *)s;
- (void)onSlider:(UISlider *)s;
- (void)onAllOn:(UIButton *)b;
- (void)onAllOff:(UIButton *)b;
@end

static DKUI *g_ui = nil;
static UIView *g_ball = nil, *g_panel = nil;
static void *g_host = NULL;
static BOOL   g_open = NO;
static int    g_page = 0;
static UIView *g_p1[48]; static int g_p1n = 0;
static UIView *g_p2[48]; static int g_p2n = 0;
static UIView *g_p3[48]; static int g_p3n = 0;
static UIView *g_p4[48]; static int g_p4n = 0;

#define N_SW 7
#define N_SL 24

static UISwitch *g_sw[N_SW];
static UISlider *g_sl[N_SL];
static UILabel  *g_slLbl[N_SL];

static const char *k_sw[N_SW] = { "dk_god", "dk_crit", "dk_seckill", "dk_supercrit", "dk_autopick", "dk_noad", "dk_instant" };
static const char *k_sl[N_SL] = { "dk_dmg", "dk_atk", "dk_speed", "dk_aspd", "dk_exp",
                                  "dk_critv", "dk_scv", "dk_hp", "dk_drop", "dk_bspd",
                                  "dk_range", "dk_hurtdec", "dk_back", "dk_life",
                                  "dk_elrate", "dk_elval", "dk_lucky", "dk_heal", "dk_stop",
                                  "dk_spdpct", "dk_bspdpct", "dk_pick",
                                  "dk_sgold", "dk_sexp" };
static const char *t_sl[N_SL] = { "伤害倍率", "攻击倍率", "移速", "攻速", "经验倍率",
                                  "暴伤倍率", "超暴伤", "血量上限", "掉落倍率", "子弹速度",
                                  "攻击范围", "减伤", "击退", "子弹寿命",
                                  "元素暴击率", "元素暴伤", "幸运", "回血量", "受击硬直",
                                  "移速%", "子弹速度%", "拾取范围",
                                  "金币", "战斗经验" };

static void (*g_set_sw[N_SW])(int) = { dk_set_god, dk_set_crit, dk_set_seckill, dk_set_supercrit, dk_set_autopick, dk_set_noad, dk_set_instant };
static void (*g_set_sl[N_SL])(int) = { dk_set_dmg, dk_set_atk, dk_set_speed, dk_set_aspd, dk_set_exp,
                                       dk_set_critv, dk_set_scv, dk_set_hp, dk_set_drop, dk_set_bspd,
                                       dk_set_range, dk_set_hurtdec, dk_set_back, dk_set_life,
                                       dk_set_elrate, dk_set_elval, dk_set_lucky, dk_set_heal, dk_set_stop,
                                       dk_set_spdpct, dk_set_bspdpct, dk_set_pick,
                                       dk_set_sgold, dk_set_sexp };

static void P1(UIView *v) { if (g_p1n < 48) g_p1[g_p1n++] = v; }
static void P2(UIView *v) { if (g_p2n < 48) g_p2[g_p2n++] = v; }
static void P3(UIView *v) { if (g_p3n < 48) g_p3[g_p3n++] = v; }
static void P4(UIView *v) { if (g_p4n < 48) g_p4[g_p4n++] = v; }

static UILabel *mk_lbl(UIView *panel, double y, const char *txt) {
    UILabel *l = [[UILabel alloc] initWithFrame:CGRectMake(14, y, 220, 26)];
    [l setText:ui_str(txt)];
    [l setTextColor:[UIColor whiteColor]];
    [l setFont:[UIFont systemFontOfSize:15]];
    [panel addSubview:l];
    return l;
}
static UISlider *mk_slider(UIView *panel, double y, float mn, float mx, int idx) {
    UISlider *s = [[UISlider alloc] initWithFrame:CGRectMake(14, y, 220, 31)];
    V1f(s, "setMinimumValue:", mn);
    V1f(s, "setMaximumValue:", mx);
    V1f(s, "setContinuous:", 1.0f);
    V1f(s, "setValue:", 1.0f);
    [s setTag:idx];
    [s addTarget:g_ui action:@selector(onSlider:) forControlEvents:4096];
    [panel addSubview:s];
    return s;
}
static UISwitch *mk_switch(UIView *panel, double y, int idx) {
    UISwitch *s = [[UISwitch alloc] initWithFrame:CGRectMake(170, y, 60, 31)];
    [s setOn:NO];
    [s setTag:idx];
    [s addTarget:g_ui action:@selector(onSwitch:) forControlEvents:4096];
    [panel addSubview:s];
    return s;
}

static void *wait_thread(void *arg) {
    (void)arg;
    for (int i = 0; i < 240; i++) {
        usleep(500 * 1000);
        if (g_ui) return NULL;
        UIApplication *app = [UIApplication sharedApplication];
        if (!app) continue;
        UIWindow *w = [app keyWindow];
        if (!w) { id ws = [app windows]; if (ws && [(NSArray *)ws count] > 0) w = [(NSArray *)ws lastObject]; }
        if (w) {
            [DKUI performSelectorOnMainThread:@selector(buildUI) withObject:nil waitUntilDone:NO];
            return NULL;
        }
    }
    return NULL;
}
static void ensure_ui(void) { if (!g_ui) g_ui = [[DKUI alloc] init]; }

static void *rehost_thread(void *arg) {
    (void)arg;
    for (;;) {
        usleep(800 * 1000);
        if (g_ui) [DKUI performSelectorOnMainThread:@selector(rehost) withObject:nil waitUntilDone:NO];
    }
    return NULL;
}

static void fmt_label(UILabel *lbl, const char *prefix, int n) {
    char lb[64];
    snprintf(lb, sizeof lb, "%s x%d", prefix, n);
    [lbl setText:ui_str(lb)];
}

@implementation DKUI

+ (void)load {
    pthread_t th;
    pthread_create(&th, NULL, wait_thread, NULL);
    pthread_create(&th, NULL, rehost_thread, NULL);
}

+ (void)rehost {
    @autoreleasepool {
        UIApplication *app = [UIApplication sharedApplication];
        if (!app || !g_ball) return;
        UIWindow *w = [app keyWindow];
        if (!w) return;
        if ((void *)w == g_host) return;
        [w addSubview:g_ball];
        [w addSubview:g_panel];
        g_host = (void *)w;
    }
}

+ (void)buildUI {
    @autoreleasepool {
        ensure_ui();
        UIApplication *app = [UIApplication sharedApplication];
        UIWindow *win = nil;
        if (app) win = [app keyWindow];
        if (!win && app) {
            id ws = [app windows];
            if (ws && [(NSArray *)ws count] > 0) win = [(NSArray *)ws lastObject];
        }
        if (!win) return;
        UIView *root = win;

        // ---- 球 ----
        UIView *ball = [[UIView alloc] initWithFrame:CGRectMake(12, 160, 60, 60)];
        [ball setBackgroundColor:[UIColor colorWithRed:1.0 green:0.84 blue:0.2 alpha:0.9]];
        CALayer *layer = [ball layer];
        if (layer) [layer setCornerRadius:30.0];
        UILabel *icon = [[UILabel alloc] initWithFrame:CGRectMake(0, 0, 60, 60)];
        [icon setText:@"✈️"];
        [icon setFont:[UIFont systemFontOfSize:28]];
        [icon setTextAlignment:1];
        [ball addSubview:icon];
        UITapGestureRecognizer *tap = [[UITapGestureRecognizer alloc] initWithTarget:g_ui action:@selector(onTap:)];
        UIPanGestureRecognizer *pan = [[UIPanGestureRecognizer alloc] initWithTarget:g_ui action:@selector(onPan:)];
        if (tap) [ball addGestureRecognizer:tap];
        if (pan) [ball addGestureRecognizer:pan];
        g_ball = ball;
        [root addSubview:ball];

        // ---- 面板 ----
        UIView *panel = [[UIView alloc] initWithFrame:CGRectMake(12, 228, 250, 580)];
        [panel setBackgroundColor:[UIColor colorWithRed:0.07 green:0.07 blue:0.10 alpha:0.95]];
        [panel setHidden:YES];
        CALayer *pl = [panel layer];
        if (pl) [pl setCornerRadius:12.0];
        [root addSubview:panel];

        UILabel *title = [[UILabel alloc] initWithFrame:CGRectMake(14, 8, 150, 26)];
        [title setText:@"战机助手 v0.26"];
        [title setTextColor:[UIColor colorWithRed:1.0 green:0.84 blue:0.2 alpha:1.0]];
        [title setFont:[UIFont boldSystemFontOfSize:16]];
        [panel addSubview:title];

        UIButton *pgb = [UIButton buttonWithType:1];
        [pgb setFrame:CGRectMake(170, 6, 70, 30)];
        [pgb setTitle:ui_str("下一页") forState:0];
        [pgb addTarget:g_ui action:@selector(onPage:) forControlEvents:64];
        [panel addSubview:pgb];

        // ===== page 1 =====
        P1(mk_lbl(panel, 42, "无敌锁血"));
        g_sw[0] = mk_switch(panel, 40, 0); P1(g_sw[0]);

        g_slLbl[0] = mk_lbl(panel, 80, "伤害倍率 x1"); P1(g_slLbl[0]);
        g_sl[0] = mk_slider(panel, 104, 1.0f, 50.0f, 0); P1(g_sl[0]);

        g_slLbl[1] = mk_lbl(panel, 142, "攻击倍率 x1"); P1(g_slLbl[1]);
        g_sl[1] = mk_slider(panel, 166, 1.0f, 20.0f, 1); P1(g_sl[1]);

        g_slLbl[2] = mk_lbl(panel, 204, "移速 x1"); P1(g_slLbl[2]);
        g_sl[2] = mk_slider(panel, 228, 1.0f, 5.0f, 2); P1(g_sl[2]);

        g_slLbl[3] = mk_lbl(panel, 266, "攻速 x1"); P1(g_slLbl[3]);
        g_sl[3] = mk_slider(panel, 290, 1.0f, 5.0f, 3); P1(g_sl[3]);

        g_slLbl[4] = mk_lbl(panel, 328, "经验倍率 x1"); P1(g_slLbl[4]);
        g_sl[4] = mk_slider(panel, 352, 1.0f, 10.0f, 4); P1(g_sl[4]);

        P1(mk_lbl(panel, 392, "暴击 100%"));
        g_sw[1] = mk_switch(panel, 390, 1); P1(g_sw[1]);

        P1(mk_lbl(panel, 434, "秒杀 100%"));
        g_sw[2] = mk_switch(panel, 432, 2); P1(g_sw[2]);

        // ===== page 2 (紧凑) =====
        P2(mk_lbl(panel, 42, "超级暴击 100%"));
        g_sw[3] = mk_switch(panel, 40, 3); P2(g_sw[3]);

        g_slLbl[5] = mk_lbl(panel, 78, "暴伤倍率 x1"); P2(g_slLbl[5]);
        g_sl[5] = mk_slider(panel, 100, 1.0f, 10.0f, 5); P2(g_sl[5]);

        g_slLbl[6] = mk_lbl(panel, 132, "超暴伤 x1"); P2(g_slLbl[6]);
        g_sl[6] = mk_slider(panel, 154, 1.0f, 10.0f, 6); P2(g_sl[6]);

        g_slLbl[7] = mk_lbl(panel, 186, "血量上限 x1"); P2(g_slLbl[7]);
        g_sl[7] = mk_slider(panel, 208, 1.0f, 10.0f, 7); P2(g_sl[7]);

        g_slLbl[8] = mk_lbl(panel, 240, "掉落倍率 x1"); P2(g_slLbl[8]);
        g_sl[8] = mk_slider(panel, 262, 1.0f, 10.0f, 8); P2(g_sl[8]);

        g_slLbl[9] = mk_lbl(panel, 294, "子弹速度 x1"); P2(g_slLbl[9]);
        g_sl[9] = mk_slider(panel, 316, 1.0f, 5.0f, 9); P2(g_sl[9]);

        g_slLbl[10] = mk_lbl(panel, 348, "攻击范围 x1"); P2(g_slLbl[10]);
        g_sl[10] = mk_slider(panel, 370, 1.0f, 5.0f, 10); P2(g_sl[10]);

        g_slLbl[11] = mk_lbl(panel, 402, "减伤 x1"); P2(g_slLbl[11]);
        g_sl[11] = mk_slider(panel, 424, 1.0f, 10.0f, 11); P2(g_sl[11]);

        g_slLbl[12] = mk_lbl(panel, 456, "击退 x1"); P2(g_slLbl[12]);
        g_sl[12] = mk_slider(panel, 478, 1.0f, 5.0f, 12); P2(g_sl[12]);

        g_slLbl[13] = mk_lbl(panel, 510, "子弹寿命 x1"); P2(g_slLbl[13]);
        g_sl[13] = mk_slider(panel, 532, 1.0f, 5.0f, 13); P2(g_sl[13]);

        // ===== page 3 =====
        g_slLbl[14] = mk_lbl(panel, 42, "元素暴击率 x1"); P3(g_slLbl[14]);
        g_sl[14] = mk_slider(panel, 64, 1.0f, 5.0f, 14); P3(g_sl[14]);

        g_slLbl[15] = mk_lbl(panel, 116, "元素暴伤 x1"); P3(g_slLbl[15]);
        g_sl[15] = mk_slider(panel, 138, 1.0f, 10.0f, 15); P3(g_sl[15]);

        g_slLbl[16] = mk_lbl(panel, 190, "幸运 x1"); P3(g_slLbl[16]);
        g_sl[16] = mk_slider(panel, 212, 1.0f, 10.0f, 16); P3(g_sl[16]);

        g_slLbl[17] = mk_lbl(panel, 264, "回血量 x1"); P3(g_slLbl[17]);
        g_sl[17] = mk_slider(panel, 286, 1.0f, 10.0f, 17); P3(g_sl[17]);

        g_slLbl[18] = mk_lbl(panel, 338, "受击硬直 x1"); P3(g_slLbl[18]);
        g_sl[18] = mk_slider(panel, 360, 1.0f, 5.0f, 18); P3(g_sl[18]);

        g_slLbl[19] = mk_lbl(panel, 412, "移速% x1"); P3(g_slLbl[19]);
        g_sl[19] = mk_slider(panel, 434, 1.0f, 5.0f, 19); P3(g_sl[19]);

        g_slLbl[20] = mk_lbl(panel, 486, "子弹速度% x1"); P3(g_slLbl[20]);
        g_sl[20] = mk_slider(panel, 508, 1.0f, 5.0f, 20); P3(g_sl[20]);

        P3(mk_lbl(panel, 545, "自动选技能"));
        g_sw[4] = mk_switch(panel, 542, 4); P3(g_sw[4]);

        // page1 全开/还原 按钮
        UIButton *bon = [UIButton buttonWithType:1];
        [bon setFrame:CGRectMake(14, 492, 105, 36)];
        [bon setTitle:ui_str("全开") forState:0];
        [bon addTarget:g_ui action:@selector(onAllOn:) forControlEvents:64];
        [panel addSubview:bon];
        P1(bon);
        UIButton *boff = [UIButton buttonWithType:1];
        [boff setFrame:CGRectMake(128, 492, 105, 36)];
        [boff setTitle:ui_str("还原") forState:0];
        [boff addTarget:g_ui action:@selector(onAllOff:) forControlEvents:64];
        [panel addSubview:boff];
        P1(boff);

        // ===== page 4 =====
        g_slLbl[21] = mk_lbl(panel, 42, "拾取范围 x1"); P4(g_slLbl[21]);
        g_sl[21] = mk_slider(panel, 64, 1.0f, 5.0f, 21); P4(g_sl[21]);

        P4(mk_lbl(panel, 120, "免广告领奖"));
        g_sw[5] = mk_switch(panel, 118, 5); P4(g_sw[5]);

        g_slLbl[22] = mk_lbl(panel, 162, "金币 x1"); P4(g_slLbl[22]);
        g_sl[22] = mk_slider(panel, 184, 1.0f, 100.0f, 22); P4(g_sl[22]);

        g_slLbl[23] = mk_lbl(panel, 240, "战斗经验 x1"); P4(g_slLbl[23]);
        g_sl[23] = mk_slider(panel, 262, 1.0f, 100.0f, 23); P4(g_sl[23]);

        P4(mk_lbl(panel, 306, "开局结算"));
        g_sw[6] = mk_switch(panel, 304, 6); P4(g_sw[6]);



        for (int i = 0; i < g_p2n; i++) [g_p2[i] setHidden:YES];
        for (int i = 0; i < g_p3n; i++) [g_p3[i] setHidden:YES];
        for (int i = 0; i < g_p4n; i++) [g_p4[i] setHidden:YES];

        // ---- 恢复上次状态 ----
        for (int i = 0; i < N_SW; i++) {
            long v = pref_get(k_sw[i], (i == 4) ? 1 : 0);
            [g_sw[i] setOn:(v ? YES : NO)];
            g_set_sw[i]((int)(v ? 1 : 0));
        }
        for (int i = 0; i < N_SL; i++) {
            long v = pref_get(k_sl[i], 1);
            if (v < 1) v = 1;
            V1f(g_sl[i], "setValue:", (float)v);
            g_set_sl[i]((int)v);
            fmt_label(g_slLbl[i], t_sl[i], (int)v);
        }

        g_panel = panel;
        g_host = (void *)win;
        g_open = NO;
        g_page = 0;
    }
}

- (void)onTap:(id)sender {
    g_open = !g_open;
    [g_panel setHidden:(g_open ? NO : YES)];
}

- (void)onPage:(UIButton *)b {
    g_page = (g_page + 1) % 4;
    for (int i = 0; i < g_p1n; i++) [g_p1[i] setHidden:(g_page != 0)];
    for (int i = 0; i < g_p2n; i++) [g_p2[i] setHidden:(g_page != 1)];
    for (int i = 0; i < g_p4n; i++) [g_p4[i] setHidden:(g_page != 3)];
    for (int i = 0; i < g_p3n; i++) [g_p3[i] setHidden:(g_page != 2)];
    char tb[32];
    snprintf(tb, sizeof tb, "下一页 %d/4", g_page + 1);
    [b setTitle:ui_str(tb) forState:0];
}

- (void)onPan:(UIPanGestureRecognizer *)g {
    UIView *v = g_ball;
    if (!v || !g) return;
    CGPoint t = [g translationInView:v];
    CGRect f = [v frame];
    f.origin.x += t.x;
    f.origin.y += t.y;
    [v setFrame:f];
    [g setTranslation:CGPointZero inView:v];
    CGRect pf = [g_panel frame];
    pf.origin.x = f.origin.x;
    pf.origin.y = f.origin.y + 68;
    [g_panel setFrame:pf];
}

- (void)onSwitch:(UISwitch *)s {
    int idx = (int)[s tag];
    int on = [s isOn] ? 1 : 0;
    if (idx >= 0 && idx < N_SW) {
        g_set_sw[idx](on);
        pref_set(k_sw[idx], on);
    }
}

- (void)onSlider:(UISlider *)s {
    int idx = (int)[s tag];
    int n = (int)(M1fval(s, "value") + 0.5f);
    if (n < 1) n = 1;
    if (idx >= 0 && idx < N_SL) {
        g_set_sl[idx](n);
        fmt_label(g_slLbl[idx], t_sl[idx], n);
        pref_set(k_sl[idx], n);
    }
}

- (void)onAllOn:(UIButton *)b {
    for (int i = 0; i < N_SW; i++) { [g_sw[i] setOn:YES]; g_set_sw[i](1); pref_set(k_sw[i], 1); }
    for (int i = 0; i < N_SL; i++) {
        float mx = M1fval(g_sl[i], "maximumValue");
        int n = (int)(mx + 0.5f);
        V1f(g_sl[i], "setValue:", mx);
        g_set_sl[i](n);
        fmt_label(g_slLbl[i], t_sl[i], n);
        pref_set(k_sl[i], n);
    }
}

- (void)onAllOff:(UIButton *)b {
    for (int i = 0; i < N_SW; i++) { [g_sw[i] setOn:NO]; g_set_sw[i](0); pref_set(k_sw[i], 0); }
    for (int i = 0; i < N_SL; i++) {
        V1f(g_sl[i], "setValue:", 1.0f);
        g_set_sl[i](1);
        fmt_label(g_slLbl[i], t_sl[i], 1);
        pref_set(k_sl[i], 1);
    }
}

@end
