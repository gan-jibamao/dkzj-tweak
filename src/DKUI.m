// DKUI — 弹壳战机 悬浮设置面板（ObjC）
// 与 DKProbe.c 同进程：写 HOME/Documents/dk_cmd.txt 下发命令
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <pthread.h>
#include <unistd.h>
#import "mini_uikit.h"

#define CMD_PATH_FMT "%s/Documents/dk_cmd.txt"

static char g_home[256];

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

static void ui_log(const char *fmt, ...) { (void)fmt; }   // 去探针: 不写日志

@interface DKUI : NSObject
+ (void)load;
+ (void)buildUI;
+ (void)rehost;
- (void)onTap:(id)sender;
- (void)onPan:(UIPanGestureRecognizer *)g;
- (void)onGodSwitch:(UISwitch *)s;
- (void)onCritSwitch:(UISwitch *)s;
- (void)onSeckillSwitch:(UISwitch *)s;
- (void)onDmgSlider:(UISlider *)s;
- (void)onAtkSlider:(UISlider *)s;
- (void)onSpeedSlider:(UISlider *)s;
- (void)onAspdSlider:(UISlider *)s;
- (void)onExpSlider:(UISlider *)s;
@end

static DKUI *g_ui = nil;
static UIView *g_ball = nil, *g_panel = nil;
static void *g_host = NULL;
static BOOL   g_open = NO;
static UILabel *g_dmgLbl = nil, *g_atkLbl = nil, *g_speedLbl = nil, *g_aspdLbl = nil, *g_expLbl = nil;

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
    const char *home = getenv("HOME");
    if (!home) home = "/var/mobile";
    strncpy(g_home, home, sizeof g_home - 1);
    ui_log("=== DKUI +load pid=%d home=%s ===", (int)getpid(), g_home);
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
        ui_log("rehost -> %p", w);
    }
}

+ (void)buildUI {
    @autoreleasepool {
        ui_log("buildUI enter");
        ensure_ui();
        UIApplication *app = [UIApplication sharedApplication];
        UIWindow *win = nil;
        if (app) win = [app keyWindow];
        if (!win && app) {
            id ws = [app windows];
            if (ws && [(NSArray *)ws count] > 0) win = [(NSArray *)ws lastObject];
        }
        if (!win) { ui_log("no window"); return; }
        UIView *root = win;
        ui_log("window=%p", win);

        // ---- 悬浮球 ----
        UIView *ball = [[UIView alloc] initWithFrame:CGRectMake(12, 160, 60, 60)];
        [ball setBackgroundColor:[UIColor colorWithRed:1.0 green:0.84 blue:0.2 alpha:0.9]];
        [ball setTag:1001];
        CALayer *layer = [ball layer];
        if (layer) [layer setCornerRadius:30.0];

        UILabel *icon = [[UILabel alloc] initWithFrame:CGRectMake(0, 0, 60, 60)];
        [icon setText:@"✈️"];
        [icon setFont:[UIFont systemFontOfSize:28]];
        [icon setTextAlignment:1];
        [ball addSubview:icon];

        UITapGestureRecognizer *tap =
            [[UITapGestureRecognizer alloc] initWithTarget:g_ui action:@selector(onTap:)];
        UIPanGestureRecognizer *pan =
            [[UIPanGestureRecognizer alloc] initWithTarget:g_ui action:@selector(onPan:)];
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

        UILabel *title = [[UILabel alloc] initWithFrame:CGRectMake(14, 8, 220, 26)];
        [title setText:@"战机助手 v0.3"];
        [title setTextColor:[UIColor colorWithRed:1.0 green:0.84 blue:0.2 alpha:1.0]];
        [title setFont:[UIFont boldSystemFontOfSize:16]];
        [panel addSubview:title];

        // 无敌
        UILabel *l1 = [[UILabel alloc] initWithFrame:CGRectMake(14, 42, 150, 26)];
        [l1 setText:@"无敌锁血"];
        [l1 setTextColor:[UIColor whiteColor]];
        [l1 setFont:[UIFont systemFontOfSize:15]];
        [panel addSubview:l1];
        UISwitch *s1 = [[UISwitch alloc] initWithFrame:CGRectMake(170, 40, 60, 31)];
        [s1 setOn:NO];
        [s1 addTarget:g_ui action:@selector(onGodSwitch:) forControlEvents:4096];
        [panel addSubview:s1];

        // 伤害倍率
        UILabel *l2 = [[UILabel alloc] initWithFrame:CGRectMake(14, 80, 220, 26)];
        [l2 setText:@"伤害倍率 x1"];
        [l2 setTextColor:[UIColor whiteColor]];
        [l2 setFont:[UIFont systemFontOfSize:15]];
        [panel addSubview:l2];
        g_dmgLbl = l2;
        UISlider *sd = [[UISlider alloc] initWithFrame:CGRectMake(14, 104, 220, 31)];
        V1f(sd, "setMinimumValue:", 1.0f);
        V1f(sd, "setMaximumValue:", 50.0f);
        V1f(sd, "setContinuous:", 1.0f);
        V1f(sd, "setValue:", 1.0f);
        [sd addTarget:g_ui action:@selector(onDmgSlider:) forControlEvents:4096];
        [panel addSubview:sd];

        // 攻击倍率
        UILabel *l3 = [[UILabel alloc] initWithFrame:CGRectMake(14, 142, 220, 26)];
        [l3 setText:@"攻击倍率 x1"];
        [l3 setTextColor:[UIColor whiteColor]];
        [l3 setFont:[UIFont systemFontOfSize:15]];
        [panel addSubview:l3];
        g_atkLbl = l3;
        UISlider *sa = [[UISlider alloc] initWithFrame:CGRectMake(14, 166, 220, 31)];
        V1f(sa, "setMinimumValue:", 1.0f);
        V1f(sa, "setMaximumValue:", 20.0f);
        V1f(sa, "setContinuous:", 1.0f);
        V1f(sa, "setValue:", 1.0f);
        [sa addTarget:g_ui action:@selector(onAtkSlider:) forControlEvents:4096];
        [panel addSubview:sa];

        // 移速
        UILabel *l4 = [[UILabel alloc] initWithFrame:CGRectMake(14, 204, 220, 26)];
        [l4 setText:@"移速 x1"];
        [l4 setTextColor:[UIColor whiteColor]];
        [l4 setFont:[UIFont systemFontOfSize:15]];
        [panel addSubview:l4];
        g_speedLbl = l4;
        UISlider *ss = [[UISlider alloc] initWithFrame:CGRectMake(14, 228, 220, 31)];
        V1f(ss, "setMinimumValue:", 1.0f);
        V1f(ss, "setMaximumValue:", 5.0f);
        V1f(ss, "setContinuous:", 1.0f);
        V1f(ss, "setValue:", 1.0f);
        [ss addTarget:g_ui action:@selector(onSpeedSlider:) forControlEvents:4096];
        [panel addSubview:ss];

        // 攻速
        UILabel *l5 = [[UILabel alloc] initWithFrame:CGRectMake(14, 266, 220, 26)];
        [l5 setText:@"攻速 x1"];
        [l5 setTextColor:[UIColor whiteColor]];
        [l5 setFont:[UIFont systemFontOfSize:15]];
        [panel addSubview:l5];
        g_aspdLbl = l5;
        UISlider *sas = [[UISlider alloc] initWithFrame:CGRectMake(14, 290, 220, 31)];
        V1f(sas, "setMinimumValue:", 1.0f);
        V1f(sas, "setMaximumValue:", 5.0f);
        V1f(sas, "setContinuous:", 1.0f);
        V1f(sas, "setValue:", 1.0f);
        [sas addTarget:g_ui action:@selector(onAspdSlider:) forControlEvents:4096];
        [panel addSubview:sas];

        // 经验倍率
        UILabel *l6 = [[UILabel alloc] initWithFrame:CGRectMake(14, 328, 220, 26)];
        [l6 setText:@"经验倍率 x1"];
        [l6 setTextColor:[UIColor whiteColor]];
        [l6 setFont:[UIFont systemFontOfSize:15]];
        [panel addSubview:l6];
        g_expLbl = l6;
        UISlider *se = [[UISlider alloc] initWithFrame:CGRectMake(14, 352, 220, 31)];
        V1f(se, "setMinimumValue:", 1.0f);
        V1f(se, "setMaximumValue:", 10.0f);
        V1f(se, "setContinuous:", 1.0f);
        V1f(se, "setValue:", 1.0f);
        [se addTarget:g_ui action:@selector(onExpSlider:) forControlEvents:4096];
        [panel addSubview:se];

        // 暴击
        UILabel *l7 = [[UILabel alloc] initWithFrame:CGRectMake(14, 392, 150, 26)];
        [l7 setText:@"暴击 100%"];
        [l7 setTextColor:[UIColor whiteColor]];
        [l7 setFont:[UIFont systemFontOfSize:15]];
        [panel addSubview:l7];
        UISwitch *s2 = [[UISwitch alloc] initWithFrame:CGRectMake(170, 390, 60, 31)];
        [s2 setOn:NO];
        [s2 addTarget:g_ui action:@selector(onCritSwitch:) forControlEvents:4096];
        [panel addSubview:s2];

        // 秒杀
        UILabel *l8 = [[UILabel alloc] initWithFrame:CGRectMake(14, 434, 150, 26)];
        [l8 setText:@"秒杀 100%"];
        [l8 setTextColor:[UIColor whiteColor]];
        [l8 setFont:[UIFont systemFontOfSize:15]];
        [panel addSubview:l8];
        UISwitch *s3 = [[UISwitch alloc] initWithFrame:CGRectMake(170, 432, 60, 31)];
        [s3 setOn:NO];
        [s3 addTarget:g_ui action:@selector(onSeckillSwitch:) forControlEvents:4096];
        [panel addSubview:s3];

        g_panel = panel;
        g_host = (void *)win;
        g_open = NO;
        ui_log("UI built ball=%p panel=%p host=%p", panel ? ball : ball, panel, win);
    }
}

- (void)onTap:(id)sender {
    g_open = !g_open;
    [g_panel setHidden:(g_open ? NO : YES)];
    ui_log("tap open=%d", (int)g_open);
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

- (void)onGodSwitch:(UISwitch *)s {
    dk_set_god([s isOn] ? 1 : 0);
    ui_log("god -> %d", (int)[s isOn]);
}
- (void)onCritSwitch:(UISwitch *)s {
    dk_set_crit([s isOn] ? 1 : 0);
    ui_log("crit -> %d", (int)[s isOn]);
}
- (void)onSeckillSwitch:(UISwitch *)s {
    dk_set_seckill([s isOn] ? 1 : 0);
    ui_log("seckill -> %d", (int)[s isOn]);
}

static void fmt_label(UILabel *lbl, const char *prefix, int n) {
    char lb[64];
    snprintf(lb, sizeof lb, "%s x%d", prefix, n);
    [lbl setText:ui_str(lb)];
}

- (void)onDmgSlider:(UISlider *)s {
    int n = (int)(M1fval(s, "value") + 0.5f); if (n < 1) n = 1;
    dk_set_dmg(n);
    fmt_label(g_dmgLbl, "伤害倍率", n);
    ui_log("dmg -> %d", n);
}
- (void)onAtkSlider:(UISlider *)s {
    int n = (int)(M1fval(s, "value") + 0.5f); if (n < 1) n = 1;
    dk_set_atk(n);
    fmt_label(g_atkLbl, "攻击倍率", n);
    ui_log("atk -> %d", n);
}
- (void)onSpeedSlider:(UISlider *)s {
    int n = (int)(M1fval(s, "value") + 0.5f); if (n < 1) n = 1;
    dk_set_speed(n);
    fmt_label(g_speedLbl, "移速", n);
    ui_log("speed -> %d", n);
}
- (void)onAspdSlider:(UISlider *)s {
    int n = (int)(M1fval(s, "value") + 0.5f); if (n < 1) n = 1;
    dk_set_aspd(n);
    fmt_label(g_aspdLbl, "攻速", n);
    ui_log("aspd -> %d", n);
}
- (void)onExpSlider:(UISlider *)s {
    int n = (int)(M1fval(s, "value") + 0.5f); if (n < 1) n = 1;
    dk_set_exp(n);
    fmt_label(g_expLbl, "经验倍率", n);
    ui_log("exp -> %d", n);
}

@end
