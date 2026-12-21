// DKUI — 弹壳战机 悬浮设置面板（ObjC）v0.4 两页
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

// 去探针: 直接调用同 dylib 内 DKProbe.c 的 setter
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

static void V1i(void *o, const char *s, long a) {
    ((void (*)(void *, void *, long))objc_msgSend)(o, (void *)sel_registerName(s), a);
}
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

@interface DKUI : NSObject
+ (void)load;
+ (void)buildUI;
+ (void)rehost;
- (void)onTap:(id)sender;
- (void)onPan:(UIPanGestureRecognizer *)g;
- (void)onPage:(UIButton *)b;
- (void)onGodSwitch:(UISwitch *)s;
- (void)onCritSwitch:(UISwitch *)s;
- (void)onSeckillSwitch:(UISwitch *)s;
- (void)onSuperCritSwitch:(UISwitch *)s;
- (void)onDmgSlider:(UISlider *)s;
- (void)onAtkSlider:(UISlider *)s;
- (void)onSpeedSlider:(UISlider *)s;
- (void)onAspdSlider:(UISlider *)s;
- (void)onExpSlider:(UISlider *)s;
- (void)onCritvSlider:(UISlider *)s;
- (void)onHpSlider:(UISlider *)s;
- (void)onDropSlider:(UISlider *)s;
- (void)onBspdSlider:(UISlider *)s;
- (void)onRangeSlider:(UISlider *)s;
@end

static DKUI *g_ui = nil;
static UIView *g_ball = nil, *g_panel = nil;
static void *g_host = NULL;
static BOOL   g_open = NO;
static BOOL   g_page2 = NO;
static UIView *g_p1[40]; static int g_p1n = 0;
static UIView *g_p2[40]; static int g_p2n = 0;
static UILabel *g_dmgLbl = nil, *g_atkLbl = nil, *g_speedLbl = nil, *g_aspdLbl = nil, *g_expLbl = nil;
static UILabel *g_critvLbl = nil, *g_hpLbl = nil, *g_dropLbl = nil, *g_bspdLbl = nil, *g_rangeLbl = nil;

static void P1(UIView *v) { if (g_p1n < 40) g_p1[g_p1n++] = v; }
static void P2(UIView *v) { if (g_p2n < 40) g_p2[g_p2n++] = v; }

static UILabel *mk_lbl(UIView *panel, double y, const char *txt) {
    UILabel *l = [[UILabel alloc] initWithFrame:CGRectMake(14, y, 220, 26)];
    [l setText:ui_str(txt)];
    [l setTextColor:[UIColor whiteColor]];
    [l setFont:[UIFont systemFontOfSize:15]];
    [panel addSubview:l];
    return l;
}
static UISlider *mk_slider(UIView *panel, double y, float mn, float mx, id target, SEL act) {
    UISlider *s = [[UISlider alloc] initWithFrame:CGRectMake(14, y, 220, 31)];
    V1f(s, "setMinimumValue:", mn);
    V1f(s, "setMaximumValue:", mx);
    V1f(s, "setContinuous:", 1.0f);
    V1f(s, "setValue:", 1.0f);
    [s addTarget:target action:act forControlEvents:4096];
    [panel addSubview:s];
    return s;
}
static UISwitch *mk_switch(UIView *panel, double y, id target, SEL act) {
    UISwitch *s = [[UISwitch alloc] initWithFrame:CGRectMake(170, y, 60, 31)];
    [s setOn:NO];
    [s addTarget:target action:act forControlEvents:4096];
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
        UIView *panel = [[UIView alloc] initWithFrame:CGRectMake(12, 228, 250, 470)];
        [panel setBackgroundColor:[UIColor colorWithRed:0.07 green:0.07 blue:0.10 alpha:0.95]];
        [panel setHidden:YES];
        CALayer *pl = [panel layer];
        if (pl) [pl setCornerRadius:12.0];
        [root addSubview:panel];

        UILabel *title = [[UILabel alloc] initWithFrame:CGRectMake(14, 8, 150, 26)];
        [title setText:@"战机助手 v0.4"];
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
        P1(mk_switch(panel, 40, g_ui, @selector(onGodSwitch:)));

        g_dmgLbl = mk_lbl(panel, 80, "伤害倍率 x1"); P1(g_dmgLbl);
        P1(mk_slider(panel, 104, 1.0f, 50.0f, g_ui, @selector(onDmgSlider:)));

        g_atkLbl = mk_lbl(panel, 142, "攻击倍率 x1"); P1(g_atkLbl);
        P1(mk_slider(panel, 166, 1.0f, 20.0f, g_ui, @selector(onAtkSlider:)));

        g_speedLbl = mk_lbl(panel, 204, "移速 x1"); P1(g_speedLbl);
        P1(mk_slider(panel, 228, 1.0f, 5.0f, g_ui, @selector(onSpeedSlider:)));

        g_aspdLbl = mk_lbl(panel, 266, "攻速 x1"); P1(g_aspdLbl);
        P1(mk_slider(panel, 290, 1.0f, 5.0f, g_ui, @selector(onAspdSlider:)));

        g_expLbl = mk_lbl(panel, 328, "经验倍率 x1"); P1(g_expLbl);
        P1(mk_slider(panel, 352, 1.0f, 10.0f, g_ui, @selector(onExpSlider:)));

        P1(mk_lbl(panel, 392, "暴击 100%"));
        P1(mk_switch(panel, 390, g_ui, @selector(onCritSwitch:)));

        P1(mk_lbl(panel, 434, "秒杀 100%"));
        P1(mk_switch(panel, 432, g_ui, @selector(onSeckillSwitch:)));

        // ===== page 2 =====
        P2(mk_lbl(panel, 42, "超级暴击 100%"));
        P2(mk_switch(panel, 40, g_ui, @selector(onSuperCritSwitch:)));

        g_critvLbl = mk_lbl(panel, 80, "暴伤倍率 x1"); P2(g_critvLbl);
        P2(mk_slider(panel, 104, 1.0f, 10.0f, g_ui, @selector(onCritvSlider:)));

        g_hpLbl = mk_lbl(panel, 142, "血量上限 x1"); P2(g_hpLbl);
        P2(mk_slider(panel, 166, 1.0f, 10.0f, g_ui, @selector(onHpSlider:)));

        g_dropLbl = mk_lbl(panel, 204, "掉落倍率 x1"); P2(g_dropLbl);
        P2(mk_slider(panel, 228, 1.0f, 5.0f, g_ui, @selector(onDropSlider:)));

        g_bspdLbl = mk_lbl(panel, 266, "子弹速度 x1"); P2(g_bspdLbl);
        P2(mk_slider(panel, 290, 1.0f, 5.0f, g_ui, @selector(onBspdSlider:)));

        g_rangeLbl = mk_lbl(panel, 328, "攻击范围 x1"); P2(g_rangeLbl);
        P2(mk_slider(panel, 352, 1.0f, 5.0f, g_ui, @selector(onRangeSlider:)));

        for (int i = 0; i < g_p2n; i++) [g_p2[i] setHidden:YES];

        g_panel = panel;
        g_host = (void *)win;
        g_open = NO;
        g_page2 = NO;
    }
}

- (void)onTap:(id)sender {
    g_open = !g_open;
    [g_panel setHidden:(g_open ? NO : YES)];
}

- (void)onPage:(UIButton *)b {
    g_page2 = !g_page2;
    for (int i = 0; i < g_p1n; i++) [g_p1[i] setHidden:(g_page2 ? YES : NO)];
    for (int i = 0; i < g_p2n; i++) [g_p2[i] setHidden:(g_page2 ? NO : YES)];
    [b setTitle:ui_str(g_page2 ? "上一页" : "下一页") forState:0];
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

static void fmt_label(UILabel *lbl, const char *prefix, int n) {
    char lb[64];
    snprintf(lb, sizeof lb, "%s x%d", prefix, n);
    [lbl setText:ui_str(lb)];
}

- (void)onGodSwitch:(UISwitch *)s { dk_set_god([s isOn] ? 1 : 0); }
- (void)onCritSwitch:(UISwitch *)s { dk_set_crit([s isOn] ? 1 : 0); }
- (void)onSeckillSwitch:(UISwitch *)s { dk_set_seckill([s isOn] ? 1 : 0); }
- (void)onSuperCritSwitch:(UISwitch *)s { dk_set_supercrit([s isOn] ? 1 : 0); }

- (void)onDmgSlider:(UISlider *)s { int n = (int)(M1fval(s, "value") + 0.5f); if (n < 1) n = 1; dk_set_dmg(n); fmt_label(g_dmgLbl, "伤害倍率", n); }
- (void)onAtkSlider:(UISlider *)s { int n = (int)(M1fval(s, "value") + 0.5f); if (n < 1) n = 1; dk_set_atk(n); fmt_label(g_atkLbl, "攻击倍率", n); }
- (void)onSpeedSlider:(UISlider *)s { int n = (int)(M1fval(s, "value") + 0.5f); if (n < 1) n = 1; dk_set_speed(n); fmt_label(g_speedLbl, "移速", n); }
- (void)onAspdSlider:(UISlider *)s { int n = (int)(M1fval(s, "value") + 0.5f); if (n < 1) n = 1; dk_set_aspd(n); fmt_label(g_aspdLbl, "攻速", n); }
- (void)onExpSlider:(UISlider *)s { int n = (int)(M1fval(s, "value") + 0.5f); if (n < 1) n = 1; dk_set_exp(n); fmt_label(g_expLbl, "经验倍率", n); }
- (void)onCritvSlider:(UISlider *)s { int n = (int)(M1fval(s, "value") + 0.5f); if (n < 1) n = 1; dk_set_critv(n); fmt_label(g_critvLbl, "暴伤倍率", n); }
- (void)onHpSlider:(UISlider *)s { int n = (int)(M1fval(s, "value") + 0.5f); if (n < 1) n = 1; dk_set_hp(n); fmt_label(g_hpLbl, "血量上限", n); }
- (void)onDropSlider:(UISlider *)s { int n = (int)(M1fval(s, "value") + 0.5f); if (n < 1) n = 1; dk_set_drop(n); fmt_label(g_dropLbl, "掉落倍率", n); }
- (void)onBspdSlider:(UISlider *)s { int n = (int)(M1fval(s, "value") + 0.5f); if (n < 1) n = 1; dk_set_bspd(n); fmt_label(g_bspdLbl, "子弹速度", n); }
- (void)onRangeSlider:(UISlider *)s { int n = (int)(M1fval(s, "value") + 0.5f); if (n < 1) n = 1; dk_set_range(n); fmt_label(g_rangeLbl, "攻击范围", n); }

@end
