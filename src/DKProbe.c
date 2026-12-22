// DKProbe.c — 弹壳战机 (com.survivor.acecn) IL2CPP 探针
// v0.1: il2cpp API bridge + command channel, READ-ONLY (no game state touched)
//
// 事实 (2026-12-21 静态):
//   Unity 2022.3 IL2CPP, arm64 thin, metadata v31 (明文)
//   241 il2cpp_* exports present -> resolve by name at runtime
//   images: HotFix.dll(7526) HotFixBattle.dll(4769) Assembly-CSharp.dll(282) ...

#include <stdio.h>
#include <stdarg.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <pthread.h>
#include <dlfcn.h>

#define RTLD_DEF ((void *)-2)
extern uint32_t _dyld_image_count(void);
extern const char *_dyld_get_image_name(uint32_t index);
extern const void *_dyld_get_image_header(uint32_t index);
#define PROBE_VERSION "v0.1"

// ---------- il2cpp opaque types ----------
typedef struct Il2CppDomain Il2CppDomain;
typedef struct Il2CppAssembly Il2CppAssembly;
typedef struct Il2CppImage Il2CppImage;
typedef struct Il2CppClass Il2CppClass;
typedef struct MethodInfo MethodInfo;
typedef struct FieldInfo FieldInfo;
typedef struct Il2CppObject { void *klass; void *monitor; } Il2CppObject;

// ---------- paths / logging ----------
static const char *home_dir(void) {
    const char *h = getenv("HOME");
    return (h && *h) ? h : "/var/mobile";
}
static void mkpath(char *out, size_t n, const char *f) {
    snprintf(out, n, "%s/Documents/%s", home_dir(), f);
}
static void lg(const char *fmt, ...) { (void)fmt; }   // 去探针: 不写日志

// ---------- output buffer ----------
typedef struct { char *b; int cap; int off; } Buf;
static void ap(Buf *o, const char *fmt, ...) {
    if (o->off >= o->cap - 1) return;
    va_list a; va_start(a, fmt);
    int n = vsnprintf(o->b + o->off, o->cap - o->off, fmt, a);
    va_end(a);
    if (n < 0) return;
    o->off += n;
    if (o->off >= o->cap) o->off = o->cap - 1;
}

// ---------- il2cpp API ----------
static Il2CppDomain *(*p_domain_get)(void);
static const Il2CppAssembly **(*p_domain_get_assemblies)(const Il2CppDomain *, size_t *);
static Il2CppImage *(*p_assembly_get_image)(const Il2CppAssembly *);
static const Il2CppAssembly *(*p_domain_assembly_open)(Il2CppDomain *, const char *);
static const char *(*p_image_get_name)(Il2CppImage *);
static size_t (*p_image_get_class_count)(Il2CppImage *);
static Il2CppClass *(*p_image_get_class)(Il2CppImage *, size_t);
static Il2CppClass *(*p_class_from_name)(const Il2CppImage *, const char *, const char *);
static const char *(*p_class_get_name)(Il2CppClass *);
static const char *(*p_class_get_namespace)(Il2CppClass *);
static Il2CppClass *(*p_class_get_parent)(Il2CppClass *);
static int (*p_class_instance_size)(Il2CppClass *);
static FieldInfo *(*p_class_get_fields)(Il2CppClass *, void **);
static const char *(*p_field_get_name)(FieldInfo *);
static const void *(*p_field_get_type)(FieldInfo *);
static size_t (*p_field_get_offset)(FieldInfo *);
static const MethodInfo *(*p_class_get_methods)(Il2CppClass *, void **);
static const char *(*p_method_get_name)(const MethodInfo *);
static uint32_t (*p_method_get_param_count)(const MethodInfo *);
static const void *(*p_method_get_param)(const MethodInfo *, uint32_t);
static const void *(*p_method_get_return_type)(const MethodInfo *);
static char *(*p_type_get_name)(const void *);
static uint32_t (*p_method_get_flags)(const MethodInfo *, uint32_t *);
static const MethodInfo *(*p_class_get_method_from_name)(Il2CppClass *, const char *, int);
static Il2CppClass *(*p_object_get_class)(Il2CppObject *);
static int (*p_class_is_assignable_from)(Il2CppClass *, Il2CppClass *);
static void *(*p_thread_attach)(Il2CppDomain *);
static int (*p_class_is_enum)(Il2CppClass *);
static int (*p_class_is_valuetype)(Il2CppClass *);

static int g_api = 0;
static int resolve_api(void) {
    if (g_api) return 1;
    void *h = RTLD_DEF;
#define R(f, n) (*(void **)&f = dlsym(h, n))
    R(p_domain_get, "il2cpp_domain_get");
    R(p_domain_get_assemblies, "il2cpp_domain_get_assemblies");
    R(p_assembly_get_image, "il2cpp_assembly_get_image");
    R(p_domain_assembly_open, "il2cpp_domain_assembly_open");
    R(p_image_get_name, "il2cpp_image_get_name");
    R(p_image_get_class_count, "il2cpp_image_get_class_count");
    R(p_image_get_class, "il2cpp_image_get_class");
    R(p_class_from_name, "il2cpp_class_from_name");
    R(p_class_get_name, "il2cpp_class_get_name");
    R(p_class_get_namespace, "il2cpp_class_get_namespace");
    R(p_class_get_parent, "il2cpp_class_get_parent");
    R(p_class_instance_size, "il2cpp_class_instance_size");
    R(p_class_get_fields, "il2cpp_class_get_fields");
    R(p_field_get_name, "il2cpp_field_get_name");
    R(p_field_get_type, "il2cpp_field_get_type");
    R(p_field_get_offset, "il2cpp_field_get_offset");
    R(p_class_get_methods, "il2cpp_class_get_methods");
    R(p_method_get_name, "il2cpp_method_get_name");
    R(p_method_get_param_count, "il2cpp_method_get_param_count");
    R(p_method_get_param, "il2cpp_method_get_param");
    R(p_method_get_return_type, "il2cpp_method_get_return_type");
    R(p_type_get_name, "il2cpp_type_get_name");
    R(p_method_get_flags, "il2cpp_method_get_flags");
    R(p_class_get_method_from_name, "il2cpp_class_get_method_from_name");
    R(p_object_get_class, "il2cpp_object_get_class");
    R(p_class_is_assignable_from, "il2cpp_class_is_assignable_from");
    R(p_thread_attach, "il2cpp_thread_attach");
    R(p_class_is_enum, "il2cpp_class_is_enum");
    R(p_class_is_valuetype, "il2cpp_class_is_valuetype");
#undef R
    if (p_domain_get && p_domain_get_assemblies && p_assembly_get_image &&
        p_image_get_name && p_class_from_name && p_class_get_methods &&
        p_class_get_fields && p_method_get_name) {
        g_api = 1;
    }
    return g_api;
}

// ---------- runtime lookup helpers ----------
static Il2CppDomain *g_dom = NULL;
static const Il2CppAssembly **g_asm = NULL;
static size_t g_nasm = 0;
static Il2CppImage *g_img[512];
static size_t g_nimg = 0;

static void build_imgs(void) {
    g_nimg = 0;
    for (size_t i = 0; i < g_nasm && g_nimg < 512; i++) {
        Il2CppImage *im = p_assembly_get_image(g_asm[i]);
        if (im) g_img[g_nimg++] = im;
    }
}

static int ensure_domain(void) {
    if (g_dom) return 1;
    if (!resolve_api()) return 0;
    Il2CppDomain *d = p_domain_get();
    if (!d) return 0;
    g_dom = d;
    g_asm = p_domain_get_assemblies(d, &g_nasm);
    if (p_thread_attach) p_thread_attach(d);
    return 1;
}
static Il2CppImage *find_image(const char *name) {
    for (size_t i = 0; i < g_nimg; i++) {
        Il2CppImage *im = g_img[i];
        if (!im) continue;
        const char *n = p_image_get_name(im);
        if (n && !strcmp(n, name)) return im;
    }
    return NULL;
}
// search all images for ns.name
static Il2CppClass *find_class(const char *ns, const char *name) {
    for (size_t i = 0; i < g_nimg; i++) {
        Il2CppImage *im = g_img[i];
        if (!im) continue;
        Il2CppClass *k = p_class_from_name(im, ns, name);
        if (k) return k;
    }
    return NULL;
}
static const char *kname(Il2CppClass *k) {
    if (!k) return "(null)";
    const char *n = p_class_get_name(k);
    return n ? n : "?";
}
static const char *kns(Il2CppClass *k) {
    if (!k) return "";
    const char *n = p_class_get_namespace(k);
    return n ? n : "";
}

static void *mi_ptr(const MethodInfo *m) {
    // Il2Cpp MethodInfo: methodPointer @0, virtualMethodPointer @8 (2022.2+)
    return m ? *(void **)m : NULL;
}
static void *mi_vptr(const MethodInfo *m) {
    return m ? *((void **)m + 1) : NULL;
}

// ---------- commands ----------
static void cmd_stats(Buf *o) {
    ap(o, "DKProbe %s pid=%d\n", PROBE_VERSION, (int)getpid());
    ap(o, "domain=%p asm=%zu\n", (void *)g_dom, g_nasm);
    size_t total = 0;
    char names[8192]; names[0] = 0;
    for (size_t i = 0; i < g_nimg; i++) {
        Il2CppImage *im = g_img[i];
        if (!im) continue;
        const char *n = p_image_get_name(im);
        size_t c = p_image_get_class_count ? p_image_get_class_count(im) : 0;
        total += c;
        if (n && (strstr(n, "HotFix") || strstr(n, "Assembly") || strstr(n, "quantum") || strstr(n, "Quantum"))) {
            int l = strlen(names);
            if (l < (int)sizeof(names) - 80) snprintf(names + l, sizeof(names) - l, " [%zu] %s=%zu", i, n, c);
        }
    }
    ap(o, "types_total=%zu\n", total);
    ap(o, "hot images:%s\n", names);
}

static void cmd_cls(Buf *o, const char *ns, const char *name, int with_methods) {
    Il2CppClass *k = find_class(ns, name);
    if (!k) { ap(o, "NOT FOUND %s.%s\n", ns, name); return; }
    ap(o, "class %s.%s ptr=%p size=%d\n", kns(k), kname(k), (void *)k,
       p_class_instance_size ? p_class_instance_size(k) : -1);
    Il2CppClass *par = p_class_get_parent ? p_class_get_parent(k) : NULL;
    ap(o, "parent %s.%s\n", kns(par), kname(par));
    int nf = 0;
    void *it = NULL;
    FieldInfo *f;
    while ((f = p_class_get_fields(k, &it))) {
        ap(o, "  F %3d +0x%03zx %s\n", nf, p_field_get_offset(f), p_field_get_name(f));
        nf++;
    }
    ap(o, "fields=%d\n", nf);
    if (with_methods) {
        int nm = 0;
        it = NULL;
        const MethodInfo *m;
        while ((m = p_class_get_methods(k, &it))) {
            const char *mn = p_method_get_name(m);
            ap(o, "  M %3d pc=%2u %p %p %s\n", nm, p_method_get_param_count ? p_method_get_param_count(m) : 0,
               mi_ptr(m), mi_vptr(m), mn ? mn : "?");
            nm++;
        }
        ap(o, "methods=%d\n", nm);
    }
}

static void cmd_meth(Buf *o, const char *ns, const char *name, const char *filter) {
    Il2CppClass *k = find_class(ns, name);
    if (!k) { ap(o, "NOT FOUND %s.%s\n", ns, name); return; }
    int nm = 0, hit = 0;
    void *it = NULL;
    const MethodInfo *m;
    while ((m = p_class_get_methods(k, &it))) {
        const char *mn = p_method_get_name(m);
        if (!mn) mn = "?";
        if (!filter || !*filter || strstr(mn, filter)) {
            ap(o, "%s.%s pc=%2u ptr=%p vptr=%p\n", name, mn,
               p_method_get_param_count ? p_method_get_param_count(m) : 0, mi_ptr(m), mi_vptr(m));
            hit++;
        }
        nm++;
    }
    ap(o, "-- scanned %d methods, %d hit\n", nm, hit);
}

static void cmd_imgs(Buf *o) {
    for (size_t i = 0; i < g_nimg; i++) {
        Il2CppImage *im = g_img[i];
        if (!im) continue;
        size_t cc = p_image_get_class_count ? p_image_get_class_count(im) : 0;
        ap(o, "%3zu %-48s %zu\n", i, p_image_get_name(im), cc);
    }
    ap(o, "asm=%zu imgs=%zu\n", g_nasm, g_nimg);
}

static Il2CppImage *open_asm(const char *name) {
    if (!p_domain_assembly_open) return NULL;
    const Il2CppAssembly *a = p_domain_assembly_open(g_dom, name);
    if (!a) return NULL;
    Il2CppImage *im = p_assembly_get_image(a);
    if (im) {
        for (size_t i = 0; i < g_nimg; i++) if (g_img[i] == im) return im;
        if (g_nimg < 512) g_img[g_nimg++] = im;
    }
    return im;
}

static void cmd_open(Buf *o, const char *name) {
    if (!p_domain_assembly_open) { ap(o, "no il2cpp_domain_assembly_open export\n"); return; }
    Il2CppImage *im = open_asm(name);
    if (!im) { ap(o, "open FAILED: %s\n", name); return; }
    size_t cc = p_image_get_class_count ? p_image_get_class_count(im) : 0;
    ap(o, "opened %s image=%p classes=%zu\n", name, (void *)im, cc);
}

static void cmd_base(Buf *o) {
    uint32_t n = _dyld_image_count();
    for (uint32_t i = 0; i < n; i++) {
        const char *nm = _dyld_get_image_name(i);
        if (!nm) continue;
        if (strstr(nm, "UnityFramework") || strstr(nm, "ProductName") || strstr(nm, "DKProbe"))
            ap(o, "%s hdr=%p\n", nm, _dyld_get_image_header(i));
    }
}

static void cmd_sig(Buf *o, const char *ns, const char *cls, const char *mfilter) {
    Il2CppClass *k = find_class(ns, cls);
    if (!k) { ap(o, "NOT FOUND %s.%s\n", ns, cls); return; }
    void *it = NULL; const MethodInfo *m; int hit = 0, scanned = 0;
    while ((m = p_class_get_methods(k, &it))) {
        const char *mn = p_method_get_name(m); scanned++;
        if (!mn || !strcmp(mn, mfilter) || strstr(mn, mfilter)) {
            ap(o, "%s.%s pc=%u ptr=%p\n", cls, mn, p_method_get_param_count ? p_method_get_param_count(m) : 0, mi_ptr(m));
            if (p_method_get_return_type && p_type_get_name) {
                char *rn = p_type_get_name(p_method_get_return_type(m));
                ap(o, "   ret: %s\n", rn ? rn : "?");
            }
            uint32_t pc = p_method_get_param_count ? p_method_get_param_count(m) : 0;
            for (uint32_t i = 0; i < pc && p_method_get_param && p_type_get_name; i++) {
                char *pn = p_type_get_name(p_method_get_param(m, i));
                ap(o, "   p%u: %s\n", i, pn ? pn : "?");
            }
            hit++;
        }
    }
    ap(o, "-- scanned %d, hit %d\n", scanned, hit);
}

static void cmd_findcls(Buf *o, const char *sub) {
    int n = 0, total = 0;
    for (size_t i = 0; i < g_nimg; i++) {
        Il2CppImage *im = g_img[i];
        if (!im) continue;
        size_t cc = p_image_get_class_count ? p_image_get_class_count(im) : 0;
        for (size_t j = 0; j < cc; j++) {
            Il2CppClass *k = p_image_get_class(im, j);
            if (!k) continue;
            const char *cn = p_class_get_name(k);
            if (cn && strstr(cn, sub)) {
                total++;
                if (n < 120) { ap(o, "%s.%s  [%s]\n", kns(k), cn, p_image_get_name(im)); n++; }
            }
        }
    }
    ap(o, "-- %d hit total, %d shown, sub=%s\n", total, n, sub);
}

static void cmd_mem(Buf *o, const char *addr_s, const char *len_s) {
    unsigned long long a = strtoull(addr_s, NULL, 16);
    int len = (int)strtol(len_s, NULL, 0);
    if (len <= 0) len = 64;
    if (len > 1024) len = 1024;
    unsigned char *p = (unsigned char *)a;
    for (int i = 0; i < len; i += 16) {
        ap(o, "%016llx:", a + i);
        for (int j = 0; j < 16 && i + j < len; j++) ap(o, " %02x", p[i + j]);
        ap(o, "\n");
    }
}

// ---------- ChangeHp hook (A3: observe only) ----------
typedef void (*MSHookFn)(void *, void *, void **);
static void (*orig_changehp)(void *, long, int, void *, void *);
static volatile unsigned long g_hp_cnt = 0;
static volatile int g_hp_log = 0;
static int g_hp_hooked = 0;

static void hook_changehp(void *self, long a1, int a2, void *a3, void *x4) {
    g_hp_cnt++;
    if (g_hp_log > 0) {
        g_hp_log--;
        Il2CppClass *k = NULL;
        if (self && p_object_get_class) k = p_object_get_class((Il2CppObject *)self);
        lg("HPHOOK self=%p k=%s.%s a1=%ld a2=%d a3=%p x4=%p",
           self, kns(k), kname(k), a1, a2, a3, x4);
    }
    orig_changehp(self, a1, a2, a3, x4);
}

static void cmd_hphook(Buf *o, const char *arg) {
    if (!g_hp_hooked) {
        void *msh = dlsym(RTLD_DEF, "MSHookFunction");
        if (!msh) { ap(o, "no MSHookFunction\n"); return; }
        Il2CppClass *k = find_class("HotFix.BattleLogic", "EntityCharacter");
        if (!k) { ap(o, "class EntityCharacter not found\n"); return; }
        const MethodInfo *m = p_class_get_method_from_name(k, "ChangeHp", 3);
        if (!m) { ap(o, "method ChangeHp not found\n"); return; }
        void *fp = mi_ptr(m);
        ((MSHookFn)msh)(fp, (void *)hook_changehp, (void **)&orig_changehp);
        g_hp_hooked = 1;
        ap(o, "HOOKED ChangeHp fp=%p orig=%p\n", fp, (void *)orig_changehp);
    } else ap(o, "already hooked\n");
    g_hp_log = arg ? atoi(arg) : 10;
    ap(o, "log_budget=%d count=%lu\n", g_hp_log, g_hp_cnt);
}

static void cmd_hpstat(Buf *o) {
    ap(o, "hook=%d count=%lu log_left=%d\n", g_hp_hooked, g_hp_cnt, g_hp_log);
}


// ---------- v0.4 observe hooks: UpdateHp / set_CurrentHp / get_IsInvincible ----------
static void *g_msh = NULL;
static Il2CppClass *g_hero_klass = NULL;
static volatile unsigned long c_atk = 0, c_movespd = 0, c_aspd = 0, c_crit = 0, c_sk = 0, c_exp = 0;
static volatile unsigned long c_heroUpdateHp = 0, c_heroSetCHp = 0, c_heroSetHHp = 0, c_heroGetInv = 0;
static volatile int g_god = 0;
static volatile int g_dmg_mult = 1;
static int l_dmg = 0;
static void *g_hero_obj_klass = NULL;
static void *g_blw_klass = NULL;
static void *g_tdd_klass = NULL;
static void *g_ec_klass = NULL;
static void note_hero(void *self);
static int is_hero_obj(void *self) {
    if (!self || !g_hero_klass || !p_object_get_class) return 0;
    void *ok = (void *)p_object_get_class((Il2CppObject *)self);
    if (!ok) return 0;
    if (ok == (void *)g_hero_klass || ok == g_hero_obj_klass) return 1;
    if (p_class_is_assignable_from) return p_class_is_assignable_from(g_hero_klass, (Il2CppClass *)ok);
    return 0;
}
static void (*orig_UpdateHp)(void *, void *, void *);
static volatile unsigned long c_UpdateHp = 0; static volatile int l_UpdateHp = 0;
static void hook_UpdateHp(void *self, void *data, void *rg) {
    c_UpdateHp++;
    if (is_hero_obj(self)) {
        c_heroUpdateHp++;
        note_hero(self);
        if (l_UpdateHp > 0) {
            l_UpdateHp--;
            Il2CppClass *k = self ? p_object_get_class((Il2CppObject *)self) : NULL;
            lg("HK HERO UpdateHp self=%p k=%s.%s data=%p rg=%p", self, kns(k), kname(k), data, rg);
        }
    } else if (data && g_tdd_klass && p_object_get_class &&
               (void *)p_object_get_class((Il2CppObject *)data) == g_tdd_klass) {
        long *hv = (long *)((char *)data + 0x30);
        if (l_dmg > 0) {
            l_dmg--;
            Il2CppClass *k = self ? p_object_get_class((Il2CppObject *)self) : NULL;
            lg("DMG tdd self=%p k=%s.%s hv=%ld", self, kns(k), kname(k), *hv);
        }
        if (g_dmg_mult > 1 && *hv > 0) *hv = *hv * g_dmg_mult;
    }
    orig_UpdateHp(self, data, rg);
}

static volatile int g_sgold_mult = 1, g_sexp_mult = 1;
static void dlogf(const char *s) {
    char pp[600]; mkpath(pp, sizeof pp, "dk_dbg.log");
    FILE *f = fopen(pp, "a"); if (!f) return;
    fprintf(f, "%s\n", s); fclose(f);
}
static long (*orig_spbe_gold)(void *, void *);
static long hook_spbe_gold(void *self, void *rg) {
    long v = orig_spbe_gold(self, rg);
    { char b[96]; snprintf(b, sizeof b, "GOLD v=%ld mult=%d", v, g_sgold_mult); dlogf(b); }
    if (g_sgold_mult > 1 && v > 0 && v < (1L << 50)) v *= g_sgold_mult;
    return v;
}
static long (*orig_spbe_exp)(void *, void *);
static long hook_spbe_exp(void *self, void *rg) {
    long v = orig_spbe_exp(self, rg);
    { char b[96]; snprintf(b, sizeof b, "EXP v=%ld mult=%d", v, g_sexp_mult); dlogf(b); }
    if (g_sexp_mult > 1 && v > 0 && v < (1L << 50)) v *= g_sexp_mult;
    return v;
}
static long (*orig_nbe_gold)(void *, void *);
static long hook_nbe_gold(void *self, void *rg) {
    long v = orig_nbe_gold(self, rg);
    { char b[96]; snprintf(b, sizeof b, "NBGOLD v=%ld mult=%d", v, g_sgold_mult); dlogf(b); }
    if (g_sgold_mult > 1 && v > 0 && v < (1L << 50)) v *= g_sgold_mult;
    return v;
}
static long (*orig_nbe_dgold)(void *, void *);
static long hook_nbe_dgold(void *self, void *rg) {
    long v = orig_nbe_dgold(self, rg);
    { char b[96]; snprintf(b, sizeof b, "NBDGOLD v=%ld mult=%d", v, g_sgold_mult); dlogf(b); }
    if (g_sgold_mult > 1 && v > 0 && v < (1L << 50)) v *= g_sgold_mult;
    return v;
}
static int (*orig_getexpadd)(void *, void *, void *);
static int hook_getexpadd(void *self, void *message, void *rg) {
    int v = orig_getexpadd(self, message, rg);
    { char b[96]; snprintf(b, sizeof b, "EXPADD v=%d mult=%d", v, g_sexp_mult); dlogf(b); }
    if (g_sexp_mult > 1 && v > 0 && v < (1 << 29)) v *= g_sexp_mult;
    return v;
}
static void (*orig_setCHp)(void *, long, void *);
static volatile unsigned long c_setCHp = 0; static volatile int l_setCHp = 0;
static void hook_setCHp(void *self, long v, void *rg) {
    c_setCHp++;
    if (is_hero_obj(self)) {
        c_heroSetCHp++;
        note_hero(self);
        if (l_setCHp > 0) {
            l_setCHp--;
            Il2CppClass *k = self ? p_object_get_class((Il2CppObject *)self) : NULL;
            lg("HK HERO setCHp self=%p k=%s.%s v=%ld", self, kns(k), kname(k), v);
        }
    } else if (self && g_ec_klass && p_object_get_class && p_class_is_assignable_from) {
        Il2CppClass *k = p_object_get_class((Il2CppObject *)self);
        if (k && p_class_is_assignable_from((Il2CppClass *)g_ec_klass, k)) {
            long cur = *(long *)((char *)self + 0x1a8);
            if (l_dmg > 0) { l_dmg--; lg("DMG setCHp k=%s.%s cur=%ld v=%ld", kns(k), kname(k), cur, v); }
            if (g_dmg_mult > 1 && v < cur && cur > 0) {
                long dmg = cur - v;
                v = cur - dmg * g_dmg_mult;
                if (v < 0) v = 0;
            }
        }
    }
    orig_setCHp(self, v, rg);
}

static void (*orig_setHHp)(void *, long, void *);
static volatile unsigned long c_setHHp = 0; static volatile int l_setHHp = 0;
static void hook_setHHp(void *self, long v, void *rg) {
    c_setHHp++;
    if (is_hero_obj(self)) {
        c_heroSetHHp++;
        note_hero(self);
        if (g_god && v < *(long *)((char *)self + 0x1a8)) v = *(long *)((char *)self + 0x1a8);
        if (l_setHHp > 0) {
            l_setHHp--;
            Il2CppClass *k = self ? p_object_get_class((Il2CppObject *)self) : NULL;
            lg("HK HERO setHHp self=%p k=%s.%s v=%ld", self, kns(k), kname(k), v);
        }
    }
    orig_setHHp(self, v, rg);
}

static int (*orig_getInv)(void *, void *);
static volatile unsigned long c_getInv = 0; static volatile int l_getInv = 0;
static int hook_getInv(void *self, void *rg) {
    c_getInv++;
    if (is_hero_obj(self)) {
        c_heroGetInv++;
        note_hero(self);
        if (l_getInv > 0) {
            l_getInv--;
            Il2CppClass *k = self ? p_object_get_class((Il2CppObject *)self) : NULL;
            lg("HK HERO getIsInvincible self=%p k=%s.%s rg=%p", self, kns(k), kname(k), rg);
        }
    }
    return orig_getInv(self, rg);
}

static int g_hk_ok = 0;
static int g_hk_done = 0;
#define HK_INSTALL(cls_ns, cls_nm, meth_nm, pc, hookfn, origfn, tagname) do { \
    Il2CppClass *k_ = find_class(cls_ns, cls_nm); \
    if (!k_) { ap(o, "no class " cls_nm "\n"); } else { \
        const MethodInfo *m_ = p_class_get_method_from_name(k_, meth_nm, pc); \
        if (!m_) { ap(o, "no method " meth_nm "\n"); } else { \
            void *fp_ = mi_ptr(m_); \
            ((MSHookFn)g_msh)(fp_, (void *)(hookfn), (void **)&(origfn)); \
            ap(o, "HOOKED %s fp=%p orig=%p\n", tagname, fp_, (void *)(origfn)); \
            g_hk_ok++; \
        } \
    } \
} while (0)

static void cmd_hkall(Buf *o, const char *arg) {
    g_msh = dlsym(RTLD_DEF, "MSHookFunction");
    if (!g_msh) { ap(o, "no MSHookFunction\n"); return; }
    int budget = arg ? atoi(arg) : 10;
    if (!g_hero_klass) g_hero_klass = find_class("HotFix.BattleLogic", "EntityHero");
    ap(o, "hero_klass=%p\n", (void *)g_hero_klass);
    if (!g_hk_done) {
        g_hk_ok = 0;
        HK_INSTALL("HotFix.BattleLogic", "EntityCharacter", "UpdateHp", 1, hook_UpdateHp, orig_UpdateHp, "UpdateHp");
        HK_INSTALL("HotFix.BattleLogic", "EntityCharacter", "set_CurrentHp", 1, hook_setCHp, orig_setCHp, "setCHp");
        HK_INSTALL("HotFix.BattleLogic", "EntityHero", "set_CurrentHp", 1, hook_setHHp, orig_setHHp, "setHHp");
        HK_INSTALL("HotFix.BattleLogic", "EntityCharacter", "get_IsInvincible", 0, hook_getInv, orig_getInv, "getIsInv");
        if (g_hk_ok == 4) g_hk_done = 1;
        ap(o, "installed %d/4\n", g_hk_ok);
    } else ap(o, "already installed\n");
    l_UpdateHp = l_setCHp = l_setHHp = l_getInv = budget;
    ap(o, "log_budget=%d\n", budget);
}

static void cmd_hkstat(Buf *o) {
    ap(o, "all: UpdateHp=%lu setCHp=%lu setHHp=%lu getInv=%lu\n", c_UpdateHp, c_setCHp, c_setHHp, c_getInv);
    ap(o, "hero: UpdateHp=%lu setCHp=%lu setHHp=%lu getInv=%lu\n", c_heroUpdateHp, c_heroSetCHp, c_heroSetHHp, c_heroGetInv);
    ap(o, "attr: atk=%lu move=%lu aspd=%lu crit=%lu sk=%lu exp=%lu\n", c_atk, c_movespd, c_aspd, c_crit, c_sk, c_exp);
}


// ---------- v0.6 world hooks: BattleLogicWorld.Update / Update(Frame) / Tick ----------
static void *g_wc = NULL;
static void *g_hero = NULL;
static volatile int g_pick_mult = 1;
static volatile int g_vit_on = 0;
static volatile int g_noad = 0;




static void *g_rsr = NULL;
static int g_o_absorb = -1;
static void *g_drop_klass = NULL;

// memo for AbsorbRange base value (avoid compounding)
static void *g_pm_ptr[256]; static long g_pm_base[256]; static int g_pm_n = 0;

static void hook_drop_checkrange(void *self, void *rg);


static long g_last_hp = -1;
static int g_hpchg_log = 0;
static void *g_getplayer_fp = NULL;

static void note_hero(void *self) {
    if (g_hero || !self) return;
    g_hero = self;
    g_hero_obj_klass = *(void **)self;
    long hp = *(long *)((char *)self + 0x1a8);
    lg("HERO=%p klass=%p hp(+1a8)=%ld (0x%lx)", self, g_hero_obj_klass, hp, (unsigned long)hp);
    g_last_hp = hp;
}

static void watch_hp(void) {
    if (!g_hero) return;
    long hp = *(long *)((char *)g_hero + 0x1a8);
    if (hp != g_last_hp) {
        if (g_hpchg_log < 80) { lg("HPCHG %ld -> %ld", g_last_hp, hp); g_hpchg_log++; }
        g_last_hp = hp;
    }
}
static void (*orig_blwU0)(void *, void *);
static unsigned long c_blwU0 = 0; static int l_blwU0 = 0;
static volatile int g_instant = 0, g_instant_done = 0, g_instant_wait = 0;
static void *(*g_fn_get_bm)(void *, void *) = NULL;
void dk_set_instant(int v) { g_instant = v ? 1 : 0; }
static void hook_blwU0(void *self, void *rg) {
    c_blwU0++;
    if (self && *(void **)self == g_blw_klass) {
        void *wc = *(void **)((char *)self + 0x10);
        if (wc != g_wc) { g_wc = wc; g_instant_done = 0; g_instant_wait = 0; }
    }
    if (g_instant && g_wc && !g_instant_done) {
        if (g_instant_wait == 0) g_instant_wait = 120;
        else if (--g_instant_wait == 0) {
            void *mgr = g_fn_get_bm ? g_fn_get_bm(g_wc, NULL) : NULL;
            if (mgr) {
                Il2CppClass *mk = p_object_get_class((Il2CppObject *)mgr);
                const MethodInfo *mi = mk ? p_class_get_method_from_name(mk, "OnProgressFinish", 0) : NULL;
                dlogf(mi ? "INSTANT CALL" : "INSTANT no OnProgressFinish");
                if (mi) ((void (*)(void *, void *))mi_ptr(mi))(mgr, NULL);
                g_instant_done = 1;
            } else dlogf("INSTANT no mgr");
        }
    }
    if (g_wc) watch_hp();
    if (l_blwU0 > 0) {
        l_blwU0--;
        lg("HK BLW.Update self=%p", self);
    }
    orig_blwU0(self, rg);
}

static void (*orig_blwU1)(void *, void *, void *);
static unsigned long c_blwU1 = 0; static int l_blwU1 = 0;
static void hook_blwU1(void *self, void *frame, void *rg) {
    c_blwU1++;
    if (self && !g_wc && *(void **)self == g_blw_klass) {
        g_wc = *(void **)((char *)self + 0x10);
        if (g_wc) lg("BLW self=%p wc=%p", self, g_wc);
    }
    if (g_wc) watch_hp();
    if (l_blwU1 > 0) {
        l_blwU1--;
        lg("HK BLW.Update(Frame) self=%p frame=%p", self, frame);
    }
    orig_blwU1(self, frame, rg);
}

static void (*orig_blwTick)(void *, void *);
static unsigned long c_blwTick = 0; static int l_blwTick = 0;
static void hook_blwTick(void *self, void *rg) {
    c_blwTick++;
    if (l_blwTick > 0) {
        l_blwTick--;
        void *wc = self ? *(void **)((char *)self + 0x10) : NULL;
        lg("HK BLW.Tick self=%p wc=%p", self, wc);
    }
    orig_blwTick(self, rg);
}

static int g_wld_done = 0;
static void cmd_wldhook(Buf *o, const char *arg) {
    g_msh = dlsym(RTLD_DEF, "MSHookFunction");
    if (!g_msh) { ap(o, "no MSHookFunction\n"); return; }
    int budget = arg ? atoi(arg) : 10;
    if (!g_wld_done) {
        Il2CppClass *k = find_class("HotFix.BattleLogic", "BattleLogicWorld");
        if (!k) { ap(o, "no class BattleLogicWorld\n"); return; }
        const MethodInfo *m0 = p_class_get_method_from_name(k, "Update", 0);
        const MethodInfo *m1 = p_class_get_method_from_name(k, "Update", 1);
        const MethodInfo *mt = p_class_get_method_from_name(k, "Tick", 0);
        if (m0) { ((MSHookFn)g_msh)(mi_ptr(m0), (void *)hook_blwU0, (void **)&orig_blwU0); ap(o, "HOOKED Update() %p\n", mi_ptr(m0)); } else ap(o, "no Update()\n");
        if (m1) { ((MSHookFn)g_msh)(mi_ptr(m1), (void *)hook_blwU1, (void **)&orig_blwU1); ap(o, "HOOKED Update(Frame) %p\n", mi_ptr(m1)); } else ap(o, "no Update(Frame)\n");
        if (mt) { ((MSHookFn)g_msh)(mi_ptr(mt), (void *)hook_blwTick, (void **)&orig_blwTick); ap(o, "HOOKED Tick() %p\n", mi_ptr(mt)); } else ap(o, "no Tick()\n");
        g_wld_done = 1;
    } else ap(o, "already installed\n");
    l_blwU0 = l_blwU1 = l_blwTick = budget;
    ap(o, "log_budget=%d\n", budget);
}

static void cmd_wldstat(Buf *o) {
    ap(o, "blwU0=%lu blwU1=%lu blwTick=%lu\n", c_blwU0, c_blwU1, c_blwTick);
}


// ---------- v0.7 hero access via BattleWorldContext.GetPlayer(int) ----------
static void *call_getplayer(void *wc, int idx) {
    Il2CppClass *k = find_class("HotFix.BattleLogic", "BattleWorldContext");
    if (!k) return NULL;
    const MethodInfo *m = p_class_get_method_from_name(k, "GetPlayer", 1);
    if (!m) return NULL;
    void *fp = mi_ptr(m);
    return ((void *(*)(void *, int))fp)(wc, idx);
}

static void cmd_gp(Buf *o, const char *idx_s) {
    int idx = idx_s ? atoi(idx_s) : 0;
    if (!g_wc) { ap(o, "g_wc NULL (wldhook not hit yet)\n"); return; }
    void *h = call_getplayer(g_wc, idx);
    ap(o, "wc=%p GetPlayer(%d)=%p\n", g_wc, idx, h);
    if (h) {
        g_hero = h;
        Il2CppClass *k = p_object_get_class ? p_object_get_class((Il2CppObject *)h) : NULL;
        ap(o, "klass=%s.%s ptr=%p\n", kns(k), kname(k), (void *)k);
        long hp = *(long *)((char *)h + 0x1a8);
        ap(o, "field +0x1a8 (as long) = %ld (0x%lx)\n", hp, (unsigned long)hp);
        float hpf = *(float *)((char *)h + 0x1a8);
        ap(o, "field +0x1a8 (as float) = %f\n", (double)hpf);
    }
}




// ---------- v0.7 自动选技能 ----------
static volatile int g_autopick = 1;
static int g_o_show = -1;
static void *g_sel_base = NULL, *g_sel_danke = NULL, *g_kb_klass = NULL, *g_kd_klass = NULL;
typedef void (*OnOpenF)(void *, void *, void *);
static OnOpenF orig_base_open = NULL;
static int g_open_hooked = 0;

static int fld_off(Il2CppClass *k, const char *name) {
    void *it = NULL; FieldInfo *f;
    while ((f = p_class_get_fields(k, &it))) {
        const char *n = p_field_get_name(f);
        if (n && !strcmp(n, name)) return (int)p_field_get_offset(f);
    }
    return -1;
}
static void hook_base_open(void *self, void *data, void *rg) {
    orig_base_open(self, data, rg);
    if (data) g_rsr = data;
    if (!g_autopick || !self || !data || g_o_show < 0 || !g_sel_base) return;
    void *lst = *(void **)((char *)data + g_o_show);
    if (!lst) return;
    void *arr = *(void **)((char *)lst + 0x10);
    int sz = *(int *)((char *)lst + 0x18);
    if (!arr || sz <= 0) return;
    int id = *(int *)((char *)arr + 0x20);
    void *fn = (*(void **)self == g_kd_klass && g_sel_danke) ? g_sel_danke : g_sel_base;
    ((void (*)(void *, int, void *))fn)(self, id, NULL);
}

static void call_action(void *d) {
    if (!d) return;
    void *mp = *(void **)((char *)d + 0x10);
    void *tg = *(void **)((char *)d + 0x20);
    if (mp) ((void (*)(void *))mp)(tg);
}
typedef void (*SRA_FN)(void *, void *, void *, void *, void *, void *, void *, void *, void *, void *);
static SRA_FN orig_showreward = NULL;
static void hook_showreward(void *self, void *p0, void *p1, void *p2, void *p3, void *p4, void *p5, void *p6, void *p7, void *p8) {
    if (!g_noad) { orig_showreward(self, p0, p1, p2, p3, p4, p5, p6, p7, p8); return; }
    call_action(p1);   // onShowSuccess
    call_action(p4);   // onRewarded
    call_action(p3);   // onClose
}

typedef void (*ADMGR_FN)(void *, void *, void *, void *);
static ADMGR_FN orig_admgr_ck = NULL;
static void hook_admgr_ck(void *self, void *source, void *onClose, void *rg) {
    if (!g_noad || !onClose) { orig_admgr_ck(self, source, onClose, rg); return; }
    void *mp = *(void **)((char *)onClose + 0x10);
    void *tg = *(void **)((char *)onClose + 0x20);
    if (mp) ((void (*)(void *, int))mp)(tg, 1);
}

typedef int (*CKP_FN)(void *, void *, void *, void *, void *);
static CKP_FN orig_checkvideo = NULL;
static int hook_checkvideo(void *self, void *onClose, void *onShow, void *onPlayFail, void *getSource) {
    if (!g_noad || !onClose) return orig_checkvideo(self, onClose, onShow, onPlayFail, getSource);
    // 免广告: 直接调用 onClose(true)
    void *mptr = *(void **)((char *)onClose + 0x10);
    void *target = *(void **)((char *)onClose + 0x20);
    if (mptr) ((void (*)(void *, int))mptr)(target, 1);
    return 1;
}

static void (*orig_drop_checkrange)(void *, void *);
static void hook_drop_checkrange(void *self, void *rg) {
    if (g_pick_mult > 1 && self && g_o_absorb >= 0) {
        long *f = (long *)((char *)self + g_o_absorb);
        int found = -1;
        for (int i = 0; i < g_pm_n; i++) if (g_pm_ptr[i] == self) { found = i; break; }
        if (found < 0) {
            if (g_pm_n < 256) { g_pm_ptr[g_pm_n] = self; g_pm_base[g_pm_n] = *f; g_pm_n++; }
            *f = *f * g_pick_mult;
        } else {
            *f = g_pm_base[found] * g_pick_mult;
        }
    }
    orig_drop_checkrange(self, rg);
}

static void *(*orig_getvitality)(void *, void *);
static int g_o_vitval = -1, g_o_vitmax = -1;
static void *hook_getvitality(void *self, void *rg) {
    void *o = orig_getvitality(self, rg);
    if (g_vit_on && o) {
        if (g_o_vitval >= 0) *(int *)((char *)o + g_o_vitval) = 999;
        if (g_o_vitmax >= 0) *(int *)((char *)o + g_o_vitmax) = 999;
    }
    return o;
}


// ---------- v0.16 attribute getters + exp mult ----------
typedef long FPV;
static volatile int g_speed_mult = 1;
static volatile int g_aspd_mult = 1;
static volatile int g_crit_on = 0;
static volatile int g_seckill_on = 0;
static volatile int g_exp_mult = 1;
static volatile int g_atk_mult = 1;
static volatile int g_critv_mult = 1;
static volatile int g_supercrit_on = 0;
static volatile int g_hp_mult = 1;
static volatile int g_drop_mult = 1;
static volatile int g_bspd_mult = 1;
static volatile int g_range_mult = 1;
static volatile int g_hurtdec_mult = 1;
static volatile int g_back_mult = 1;
static volatile int g_life_mult = 1;
static volatile int g_scv_mult = 1;
static volatile int g_elrate_mult = 1, g_elval_mult = 1, g_lucky_mult = 1, g_heal_mult = 1, g_stop_mult = 1, g_spdpct_mult = 1, g_bspdpct_mult = 1;




static FPV (*orig_getElementCriRate)(void *, void *);
static FPV hook_getElementCriRate(void *self, void *rg) { FPV v = orig_getElementCriRate(self, rg); if (g_elrate_mult > 1) v *= g_elrate_mult; return v; }
static FPV (*orig_getElementCriValue)(void *, void *);
static FPV hook_getElementCriValue(void *self, void *rg) { FPV v = orig_getElementCriValue(self, rg); if (g_elval_mult > 1) v *= g_elval_mult; return v; }
static FPV (*orig_getLucky)(void *, void *);
static FPV hook_getLucky(void *self, void *rg) { FPV v = orig_getLucky(self, rg); if (g_lucky_mult > 1) v *= g_lucky_mult; return v; }
static FPV (*orig_getHealHp)(void *, FPV, void *);
static FPV hook_getHealHp(void *self, FPV arg, void *rg) { FPV v = orig_getHealHp(self, arg, rg); if (g_heal_mult > 1) v *= g_heal_mult; return v; }
static FPV (*orig_getStopTime)(void *, void *);
static FPV hook_getStopTime(void *self, void *rg) { FPV v = orig_getStopTime(self, rg); if (g_stop_mult > 1) v *= g_stop_mult; return v; }
static FPV (*orig_getMoveSpeedPercent)(void *, void *);
static FPV hook_getMoveSpeedPercent(void *self, void *rg) { FPV v = orig_getMoveSpeedPercent(self, rg); if (g_spdpct_mult > 1) v *= g_spdpct_mult; return v; }
static FPV (*orig_getOnlyBulletSpeedPercent)(void *, void *);
static FPV hook_getOnlyBulletSpeedPercent(void *self, void *rg) { FPV v = orig_getOnlyBulletSpeedPercent(self, rg); if (g_bspdpct_mult > 1) v *= g_bspdpct_mult; return v; }
static FPV (*orig_getHurtDecrease)(void *, void *);
static FPV hook_getHurtDecrease(void *self, void *rg) {
    FPV v = orig_getHurtDecrease(self, rg);
    if (g_hurtdec_mult > 1) v *= g_hurtdec_mult;
    return v;
}
static FPV (*orig_getHitBackPower)(void *, FPV, void *);
static FPV hook_getHitBackPower(void *self, FPV arg, void *rg) {
    FPV v = orig_getHitBackPower(self, arg, rg);
    if (g_back_mult > 1) v *= g_back_mult;
    return v;
}
static FPV (*orig_getBulletLifeRange)(void *, void *);
static FPV hook_getBulletLifeRange(void *self, void *rg) {
    FPV v = orig_getBulletLifeRange(self, rg);
    if (g_life_mult > 1) v *= g_life_mult;
    return v;
}
static FPV (*orig_getSuperCritValue)(void *, void *);
static FPV hook_getSuperCritValue(void *self, void *rg) {
    FPV v = orig_getSuperCritValue(self, rg);
    if (g_scv_mult > 1) v *= g_scv_mult;
    return v;
}
static FPV (*orig_getCritValue)(void *, void *);
static FPV hook_getCritValue(void *self, void *rg) {
    FPV v = orig_getCritValue(self, rg);
    if (g_critv_mult > 1) v *= g_critv_mult;
    return v;
}
static FPV (*orig_getSuperCritRate)(void *, void *);
static FPV hook_getSuperCritRate(void *self, void *rg) {
    FPV v = orig_getSuperCritRate(self, rg);
    if (g_supercrit_on) v = 65536;
    return v;
}
static FPV (*orig_getHpMax)(void *, void *);
static FPV hook_getHpMax(void *self, void *rg) {
    FPV v = orig_getHpMax(self, rg);
    if (g_hp_mult > 1) v *= g_hp_mult;
    return v;
}
static FPV (*orig_getSupperDrop)(void *, void *);
static FPV hook_getSupperDrop(void *self, void *rg) {
    FPV v = orig_getSupperDrop(self, rg);
    if (g_drop_mult > 1) v *= g_drop_mult;
    return v;
}
static FPV (*orig_getOnlyBulletSpeed)(void *, void *);
static FPV hook_getOnlyBulletSpeed(void *self, void *rg) {
    FPV v = orig_getOnlyBulletSpeed(self, rg);
    if (g_bspd_mult > 1) v *= g_bspd_mult;
    return v;
}
static FPV (*orig_getAttackDistance)(void *, void *);
static FPV hook_getAttackDistance(void *self, void *rg) {
    FPV v = orig_getAttackDistance(self, rg);
    if (g_range_mult > 1) v *= g_range_mult;
    return v;
}
static FPV (*orig_getAttack)(void *, void *);
static FPV hook_getAttack(void *self, void *rg) {
    c_atk++;
    FPV v = orig_getAttack(self, rg);
    if (g_atk_mult > 1) v *= g_atk_mult;
    return v;
}
static FPV (*orig_getMoveSpeed)(void *, void *);
static FPV hook_getMoveSpeed(void *self, void *rg) {
    c_movespd++;
    FPV v = orig_getMoveSpeed(self, rg);
    if (g_speed_mult > 1) v *= g_speed_mult;
    return v;
}
static FPV (*orig_getAttackSpeed)(void *, void *);
static FPV hook_getAttackSpeed(void *self, void *rg) {
    c_aspd++;
    FPV v = orig_getAttackSpeed(self, rg);
    if (g_aspd_mult > 1) v *= g_aspd_mult;
    return v;
}
static FPV (*orig_getCritRate)(void *, void *);
static FPV hook_getCritRate(void *self, void *rg) {
    c_crit++;
    FPV v = orig_getCritRate(self, rg);
    if (g_crit_on && v < 65536) v = 65536;
    return v;
}
static FPV (*orig_getSecKillRate)(void *, void *);
static FPV hook_getSecKillRate(void *self, void *rg) {
    c_sk++;
    FPV v = orig_getSecKillRate(self, rg);
    if (g_seckill_on && v < 65536) v = 65536;
    return v;
}
static void (*orig_AddExp)(void *, FPV, void *);
static void hook_AddExp(void *self, FPV fp, void *rg) {
    c_exp++;
    if (g_exp_mult > 1) fp *= g_exp_mult;
    orig_AddExp(self, fp, rg);
}
static int g_ai_attr = 0;

// ---------- v0.8 auto install ----------
static int g_ai_u0 = 0, g_ai_u1 = 0, g_ai_tk = 0, g_ai_hp = 0, g_ai_hk = 0, g_auto_done = 0;

static int g_ai_try = 0;
static int auto_install(void) {
    if (g_auto_done) return 1;
    g_ai_try++;
    if ((g_ai_try % 25) == 1)
        lg("AI try=%d herok=%p msh=%p u0=%d u1=%d tk=%d hp=%d hk=%d", g_ai_try, (void *)g_hero_klass, g_msh, g_ai_u0, g_ai_u1, g_ai_tk, g_ai_hp, g_ai_hk);
    if (!g_msh) g_msh = dlsym(RTLD_DEF, "MSHookFunction");
    if (!g_msh) return 0;
    if (!p_class_get_method_from_name) return 0;
    if (!g_hero_klass) g_hero_klass = find_class("HotFix.BattleLogic", "EntityHero");
    if (!g_hero_klass) return 0;

    Il2CppClass *bw = find_class("HotFix.BattleLogic", "BattleLogicWorld");
    if (bw) g_blw_klass = bw;
    if (!g_tdd_klass) g_tdd_klass = find_class("HotFix.BattleLogic", "TakeDamageData");
    if (!g_ec_klass) g_ec_klass = find_class("HotFix.BattleLogic", "EntityCharacter");
    if (!g_getplayer_fp) {
        Il2CppClass *wck = find_class("HotFix.BattleLogic", "BattleWorldContext");
        if (wck) {
            const MethodInfo *gm = p_class_get_method_from_name(wck, "GetPlayer", 1);
            if (gm) g_getplayer_fp = mi_ptr(gm);
        }
    }
    if (bw) {
        if (!g_ai_u0) { const MethodInfo *m = p_class_get_method_from_name(bw, "Update", 0);
            if (m) { ((MSHookFn)g_msh)(mi_ptr(m), (void *)hook_blwU0, (void **)&orig_blwU0); g_ai_u0 = 1; } }
        if (!g_ai_u1) { const MethodInfo *m = p_class_get_method_from_name(bw, "Update", 1);
            if (m) { ((MSHookFn)g_msh)(mi_ptr(m), (void *)hook_blwU1, (void **)&orig_blwU1); g_ai_u1 = 1; } }
        if (!g_ai_tk) { const MethodInfo *m = p_class_get_method_from_name(bw, "Tick", 0);
            if (m) { ((MSHookFn)g_msh)(mi_ptr(m), (void *)hook_blwTick, (void **)&orig_blwTick); g_ai_tk = 1; } }
    }
    if (!g_ai_hp) {
        Il2CppClass *ec = find_class("HotFix.BattleLogic", "EntityCharacter");
        if (ec) { const MethodInfo *m = p_class_get_method_from_name(ec, "ChangeHp", 3);
            if (m) { ((MSHookFn)g_msh)(mi_ptr(m), (void *)hook_changehp, (void **)&orig_changehp); g_ai_hp = 1; } }
    }
    if (!g_ai_hk) {
        Il2CppClass *ec = find_class("HotFix.BattleLogic", "EntityCharacter");
        Il2CppClass *eh = find_class("HotFix.BattleLogic", "EntityHero");
        if (ec && eh) {
            const MethodInfo *m;
            m = p_class_get_method_from_name(ec, "UpdateHp", 1);
            if (m) ((MSHookFn)g_msh)(mi_ptr(m), (void *)hook_UpdateHp, (void **)&orig_UpdateHp);
            m = p_class_get_method_from_name(ec, "set_CurrentHp", 1);
            if (m) ((MSHookFn)g_msh)(mi_ptr(m), (void *)hook_setCHp, (void **)&orig_setCHp);
            m = p_class_get_method_from_name(eh, "set_CurrentHp", 1);
            if (m) ((MSHookFn)g_msh)(mi_ptr(m), (void *)hook_setHHp, (void **)&orig_setHHp);
            m = p_class_get_method_from_name(ec, "get_IsInvincible", 0);
            if (m) ((MSHookFn)g_msh)(mi_ptr(m), (void *)hook_getInv, (void **)&orig_getInv);
            g_ai_hk = 1;
        }
    }
    if (!g_open_hooked) {
        Il2CppClass *spbe = find_class("HotFix.BattleLogic", "SinglePlayerBattleEndEvent");
        if (spbe) {
            char bb[128]; snprintf(bb, sizeof bb, "SPBE klass=%p", (void *)spbe); dlogf(bb);
            const MethodInfo *m = p_class_get_method_from_name(spbe, "get_Gold", 0);
            snprintf(bb, sizeof bb, "get_Gold=%p", (void *)m); dlogf(bb);
            if (m) ((MSHookFn)g_msh)(mi_ptr(m), (void *)hook_spbe_gold, (void **)&orig_spbe_gold);
            m = p_class_get_method_from_name(spbe, "get_Exp", 0);
            snprintf(bb, sizeof bb, "get_Exp=%p", (void *)m); dlogf(bb);
            if (m) ((MSHookFn)g_msh)(mi_ptr(m), (void *)hook_spbe_exp, (void **)&orig_spbe_exp);
        } else dlogf("SPBE NOT FOUND");
        Il2CppClass *nbe = find_class("HotFix.BattleLogic", "NormalBattleEndEvent");
        if (nbe) {
            const MethodInfo *m = p_class_get_method_from_name(nbe, "get_Gold", 0);
            if (m) ((MSHookFn)g_msh)(mi_ptr(m), (void *)hook_nbe_gold, (void **)&orig_nbe_gold);
            m = p_class_get_method_from_name(nbe, "get_DropGold", 0);
            if (m) ((MSHookFn)g_msh)(mi_ptr(m), (void *)hook_nbe_dgold, (void **)&orig_nbe_dgold);
            { char bb[128]; snprintf(bb, sizeof bb, "NBE gold=%p dgold=%p", (void *)p_class_get_method_from_name(nbe, "get_Gold", 0), (void *)p_class_get_method_from_name(nbe, "get_DropGold", 0)); dlogf(bb); }
        } else dlogf("NBE NOT FOUND");
        Il2CppClass *brvm = find_class("HotFix", "BattleResultViewMainModule");
        if (brvm) {
            const MethodInfo *m = p_class_get_method_from_name(brvm, "GetExpAdd", 1);
            if (m) ((MSHookFn)g_msh)(mi_ptr(m), (void *)hook_getexpadd, (void **)&orig_getexpadd);
            {
                char bb[128]; snprintf(bb, sizeof bb, "GetExpAdd=%p", (void *)m); dlogf(bb);
            }
        } else dlogf("BRVM NOT FOUND");
        Il2CppClass *bwc = find_class("HotFix.BattleLogic", "BattleWorldContext");
        if (bwc) {
            const MethodInfo *m = p_class_get_method_from_name(bwc, "get_BattleMgr", 0);
            if (m) { g_fn_get_bm = (void *(*)(void *, void *))mi_ptr(m); dlogf("get_BattleMgr ok"); }
            else dlogf("get_BattleMgr MISSING");
        } else dlogf("BWC NOT FOUND");
        Il2CppClass *kb = find_class("HotFix", "BaseSkillSelectViewModule");
        Il2CppClass *rsr = find_class("HotFix.BattleLogic", "RandomSkillResult");
        Il2CppClass *dk = find_class("HotFix", "DankeSkillSelectViewModule");
        if (rsr && g_o_show < 0) g_o_show = fld_off(rsr, "<ShowSkills>k__BackingField");
        if (kb) {
            const MethodInfo *m = p_class_get_method_from_name(kb, "OnOpen", 1);
            const MethodInfo *ms = p_class_get_method_from_name(kb, "OnSelectSkill", 2);
            if (m) { ((MSHookFn)g_msh)(mi_ptr(m), (void *)hook_base_open, (void **)&orig_base_open); g_open_hooked = 1; }
            if (ms) g_sel_base = mi_ptr(ms);
            g_kb_klass = kb;
        }
        if (dk) {
            const MethodInfo *ms2 = p_class_get_method_from_name(dk, "OnSelectSkill", 2);
            if (ms2) g_sel_danke = mi_ptr(ms2);
            g_kd_klass = dk;
        }
        Il2CppClass *de = find_class("HotFix.BattleLogic", "DropItemEntity");
        if (de) {
            g_drop_klass = de;
            if (g_o_absorb < 0) g_o_absorb = fld_off(de, "AbsorbRange");
            const MethodInfo *mc = p_class_get_method_from_name(de, "OnUpdateCheckRange", 0);
            if (mc) ((MSHookFn)g_msh)(mi_ptr(mc), (void *)hook_drop_checkrange, (void **)&orig_drop_checkrange);
        }
        // 无限体力已撤：服务器校验（VitalityIsNotEnough），客户端改数字无效

        if (!orig_checkvideo) {
            Il2CppClass *gam2 = find_class("Framework", "GameAdsManager");
            if (gam2) {
                const MethodInfo *m = p_class_get_method_from_name(gam2, "CheckAndPlayVideo", 4);
                if (m) ((MSHookFn)g_msh)(mi_ptr(m), (void *)hook_checkvideo, (void **)&orig_checkvideo);
            }
            Il2CppClass *ac2 = find_class("GorillaAd.Runtime", "AdController");
            if (ac2) {
                const MethodInfo *m9 = p_class_get_method_from_name(ac2, "ShowRewardAd", 9);
                if (m9) ((MSHookFn)g_msh)(mi_ptr(m9), (void *)hook_showreward, (void **)&orig_showreward);
            }
            // GetLeftAdCount→999 已撤：服务器 PurchaseCountFull 校验，客户端无效
            Il2CppClass *adm = find_class("HotFix", "ADModuleMgr");
            if (adm) {
                const MethodInfo *m2 = p_class_get_method_from_name(adm, "CheckAndPlayVideo", 2);
                if (m2) {
                    ((MSHookFn)g_msh)(mi_ptr(m2), (void *)hook_admgr_ck, (void **)&orig_admgr_ck);
                }
            }
        }

    }
    if (!g_ai_attr) {
        Il2CppClass *ad = find_class("HotFix.Common", "AttributeData");
        Il2CppClass *he = find_class("HotFix.BattleLogic", "HeroComponentExp");
        if (ad && he) {
            const MethodInfo *m;
            m = p_class_get_method_from_name(ad, "GetElementCriRate", 0);
            if (m) ((MSHookFn)g_msh)(mi_ptr(m), (void *)hook_getElementCriRate, (void **)&orig_getElementCriRate);
            m = p_class_get_method_from_name(ad, "GetElementCriValue", 0);
            if (m) ((MSHookFn)g_msh)(mi_ptr(m), (void *)hook_getElementCriValue, (void **)&orig_getElementCriValue);
            m = p_class_get_method_from_name(ad, "GetLucky", 0);
            if (m) ((MSHookFn)g_msh)(mi_ptr(m), (void *)hook_getLucky, (void **)&orig_getLucky);
            m = p_class_get_method_from_name(ad, "GetHealHp", 1);
            if (m) ((MSHookFn)g_msh)(mi_ptr(m), (void *)hook_getHealHp, (void **)&orig_getHealHp);
            m = p_class_get_method_from_name(ad, "GetStopTime", 0);
            if (m) ((MSHookFn)g_msh)(mi_ptr(m), (void *)hook_getStopTime, (void **)&orig_getStopTime);
            m = p_class_get_method_from_name(ad, "GetMoveSpeedPercent", 0);
            if (m) ((MSHookFn)g_msh)(mi_ptr(m), (void *)hook_getMoveSpeedPercent, (void **)&orig_getMoveSpeedPercent);
            m = p_class_get_method_from_name(ad, "GetOnlyBulletSpeedPercent", 0);
            if (m) ((MSHookFn)g_msh)(mi_ptr(m), (void *)hook_getOnlyBulletSpeedPercent, (void **)&orig_getOnlyBulletSpeedPercent);
            m = p_class_get_method_from_name(ad, "GetHurtDecrease", 0);
            if (m) { ((MSHookFn)g_msh)(mi_ptr(m), (void *)hook_getHurtDecrease, (void **)&orig_getHurtDecrease); }
            m = p_class_get_method_from_name(ad, "GetHitBackPower", 1);
            if (m) { ((MSHookFn)g_msh)(mi_ptr(m), (void *)hook_getHitBackPower, (void **)&orig_getHitBackPower); }
            m = p_class_get_method_from_name(ad, "GetBulletLifeRange", 0);
            if (m) { ((MSHookFn)g_msh)(mi_ptr(m), (void *)hook_getBulletLifeRange, (void **)&orig_getBulletLifeRange); }
            m = p_class_get_method_from_name(ad, "GetSuperCritValue", 0);
            if (m) { ((MSHookFn)g_msh)(mi_ptr(m), (void *)hook_getSuperCritValue, (void **)&orig_getSuperCritValue); }
            m = p_class_get_method_from_name(ad, "GetCritValue", 0);
            if (m) { ((MSHookFn)g_msh)(mi_ptr(m), (void *)hook_getCritValue, (void **)&orig_getCritValue); }
            m = p_class_get_method_from_name(ad, "GetSuperCritRate", 0);
            if (m) { ((MSHookFn)g_msh)(mi_ptr(m), (void *)hook_getSuperCritRate, (void **)&orig_getSuperCritRate); }
            m = p_class_get_method_from_name(ad, "GetHpMax", 0);
            if (m) { ((MSHookFn)g_msh)(mi_ptr(m), (void *)hook_getHpMax, (void **)&orig_getHpMax); }
            m = p_class_get_method_from_name(ad, "GetSupperDrop", 0);
            if (m) { ((MSHookFn)g_msh)(mi_ptr(m), (void *)hook_getSupperDrop, (void **)&orig_getSupperDrop); }
            m = p_class_get_method_from_name(ad, "GetOnlyBulletSpeed", 0);
            if (m) { ((MSHookFn)g_msh)(mi_ptr(m), (void *)hook_getOnlyBulletSpeed, (void **)&orig_getOnlyBulletSpeed); }
            m = p_class_get_method_from_name(ad, "GetAttackDistance", 0);
            if (m) { ((MSHookFn)g_msh)(mi_ptr(m), (void *)hook_getAttackDistance, (void **)&orig_getAttackDistance); }
            m = p_class_get_method_from_name(ad, "GetAttack", 0);
            if (m) { ((MSHookFn)g_msh)(mi_ptr(m), (void *)hook_getAttack, (void **)&orig_getAttack); }
            m = p_class_get_method_from_name(ad, "GetMoveSpeed", 0);
            if (m) { ((MSHookFn)g_msh)(mi_ptr(m), (void *)hook_getMoveSpeed, (void **)&orig_getMoveSpeed); }
            m = p_class_get_method_from_name(ad, "GetAttackSpeed", 0);
            if (m) { ((MSHookFn)g_msh)(mi_ptr(m), (void *)hook_getAttackSpeed, (void **)&orig_getAttackSpeed); }
            m = p_class_get_method_from_name(ad, "GetCritRate", 0);
            if (m) { ((MSHookFn)g_msh)(mi_ptr(m), (void *)hook_getCritRate, (void **)&orig_getCritRate); }
            m = p_class_get_method_from_name(ad, "GetSecKillRate", 0);
            if (m) { ((MSHookFn)g_msh)(mi_ptr(m), (void *)hook_getSecKillRate, (void **)&orig_getSecKillRate); }
            m = p_class_get_method_from_name(he, "AddExp", 1);
            if (m) { ((MSHookFn)g_msh)(mi_ptr(m), (void *)hook_AddExp, (void **)&orig_AddExp); }
            g_ai_attr = 1;
        }
    }
    if (g_ai_u0 && g_ai_u1 && g_ai_tk && g_ai_hp && g_ai_hk && g_ai_attr) {
        g_auto_done = 1; g_hk_done = 1; g_wld_done = 1; g_hp_hooked = 1;
        l_blwU0 = l_blwU1 = l_blwTick = 6; l_UpdateHp = l_setCHp = l_setHHp = l_getInv = 6; g_hp_log = 12;
        lg("AUTO install done: u0=%d u1=%d tk=%d hp=%d hk=%d attr=%d", g_ai_u0, g_ai_u1, g_ai_tk, g_ai_hp, g_ai_hk, g_ai_attr);
        return 1;
    }
    return 0;
}


// ---------- v0.3: 去探针 — UI 直调 setter ----------
void dk_set_god(int v) { g_god = v ? 1 : 0; }
void dk_set_sgold(int v) { g_sgold_mult = v < 1 ? 1 : v; }
void dk_set_sexp(int v) { g_sexp_mult = v < 1 ? 1 : v; }
void dk_set_dmg(int v) { g_dmg_mult = v < 1 ? 1 : v; }
void dk_set_atk(int v) { g_atk_mult = v < 1 ? 1 : v; }
void dk_set_speed(int v) { g_speed_mult = v < 1 ? 1 : v; }
void dk_set_aspd(int v) { g_aspd_mult = v < 1 ? 1 : v; }
void dk_set_exp(int v) { g_exp_mult = v < 1 ? 1 : v; }
void dk_set_crit(int v) { g_crit_on = v ? 1 : 0; }
void dk_set_seckill(int v) { g_seckill_on = v ? 1 : 0; }
void dk_set_critv(int v) { g_critv_mult = v < 1 ? 1 : v; }
void dk_set_supercrit(int v) { g_supercrit_on = v ? 1 : 0; }
void dk_set_hp(int v) { g_hp_mult = v < 1 ? 1 : v; }
void dk_set_drop(int v) { g_drop_mult = v < 1 ? 1 : v; }
void dk_set_bspd(int v) { g_bspd_mult = v < 1 ? 1 : v; }
void dk_set_range(int v) { g_range_mult = v < 1 ? 1 : v; }
void dk_set_hurtdec(int v) { g_hurtdec_mult = v < 1 ? 1 : v; }
void dk_set_back(int v) { g_back_mult = v < 1 ? 1 : v; }
void dk_set_life(int v) { g_life_mult = v < 1 ? 1 : v; }
void dk_set_scv(int v) { g_scv_mult = v < 1 ? 1 : v; }
void dk_set_autopick(int v) { g_autopick = v ? 1 : 0; }
void dk_set_pick(int v) { g_pick_mult = v < 1 ? 1 : v; }
void dk_set_vit(int v) { g_vit_on = v ? 1 : 0; }
void dk_set_noad(int v) { g_noad = v ? 1 : 0; }
void dk_set_elrate(int v) { g_elrate_mult = v < 1 ? 1 : v; }
void dk_set_elval(int v) { g_elval_mult = v < 1 ? 1 : v; }
void dk_set_lucky(int v) { g_lucky_mult = v < 1 ? 1 : v; }
void dk_set_heal(int v) { g_heal_mult = v < 1 ? 1 : v; }
void dk_set_stop(int v) { g_stop_mult = v < 1 ? 1 : v; }
void dk_set_spdpct(int v) { g_spdpct_mult = v < 1 ? 1 : v; }
void dk_set_bspdpct(int v) { g_bspdpct_mult = v < 1 ? 1 : v; }

static void run_cmd(char *line, Buf *o) {
    char *nl = strchr(line, '\n'); if (nl) *nl = 0;
    nl = strchr(line, '\r'); if (nl) *nl = 0;
    char *cmd = strtok(line, " \t");
    if (!cmd) return;
    if (!strcmp(cmd, "ping")) { ap(o, "pong\n"); return; }
    if (!ensure_domain()) { ap(o, "il2cpp not ready (domain=%p api=%d)\n", (void *)g_dom, g_api); return; }
    if (!strcmp(cmd, "stats")) { cmd_stats(o); return; }
    if (!strcmp(cmd, "imgs")) { cmd_imgs(o); return; }
    if (!strcmp(cmd, "base")) { cmd_base(o); return; }
    if (!strcmp(cmd, "hphook")) { cmd_hphook(o, strtok(NULL, " \t")); return; }
    if (!strcmp(cmd, "hpstat")) { cmd_hpstat(o); return; }
    if (!strcmp(cmd, "hkall")) { cmd_hkall(o, strtok(NULL, " \t")); return; }
    if (!strcmp(cmd, "hkstat")) { cmd_hkstat(o); return; }
    if (!strcmp(cmd, "wldhook")) { cmd_wldhook(o, strtok(NULL, " \t")); return; }
    if (!strcmp(cmd, "wldstat")) { cmd_wldstat(o); return; }
    if (!strcmp(cmd, "gp")) { cmd_gp(o, strtok(NULL, " \t")); return; }
    if (!strcmp(cmd, "god")) {
        char *a = strtok(NULL, " \t");
        g_god = a ? atoi(a) : 1;
        ap(o, "god=%d\n", g_god);
        return;
    }
    if (!strcmp(cmd, "dmg")) {
        char *a = strtok(NULL, " \t");
        g_dmg_mult = a ? atoi(a) : 1;
        if (g_dmg_mult < 1) g_dmg_mult = 1;
        l_dmg = 12;
        ap(o, "dmg_mult=%d\n", g_dmg_mult);
        return;
    }
    if (!strcmp(cmd, "atk")) { char *a = strtok(NULL, " \t"); g_atk_mult = a ? atoi(a) : 1; if (g_atk_mult < 1) g_atk_mult = 1; ap(o, "atk_mult=%d\n", g_atk_mult); return; }
    if (!strcmp(cmd, "speed")) { char *a = strtok(NULL, " \t"); g_speed_mult = a ? atoi(a) : 1; if (g_speed_mult < 1) g_speed_mult = 1; ap(o, "speed_mult=%d\n", g_speed_mult); return; }
    if (!strcmp(cmd, "aspd")) { char *a = strtok(NULL, " \t"); g_aspd_mult = a ? atoi(a) : 1; if (g_aspd_mult < 1) g_aspd_mult = 1; ap(o, "aspd_mult=%d\n", g_aspd_mult); return; }
    if (!strcmp(cmd, "crit")) { char *a = strtok(NULL, " \t"); g_crit_on = a ? atoi(a) : 1; ap(o, "crit=%d\n", g_crit_on); return; }
    if (!strcmp(cmd, "seckill")) { char *a = strtok(NULL, " \t"); g_seckill_on = a ? atoi(a) : 1; ap(o, "seckill=%d\n", g_seckill_on); return; }
    if (!strcmp(cmd, "exp")) { char *a = strtok(NULL, " \t"); g_exp_mult = a ? atoi(a) : 1; if (g_exp_mult < 1) g_exp_mult = 1; ap(o, "exp_mult=%d\n", g_exp_mult); return; }
    if (!strcmp(cmd, "sig")) {
        char *ns = strtok(NULL, " \t"); char *cls = strtok(NULL, " \t"); char *mf = strtok(NULL, " \t");
        if (!ns || !cls || !mf) { ap(o, "usage: sig <ns> <cls> <methodSubstr>\n"); return; }
        cmd_sig(o, ns, cls, mf);
        return;
    }
    if (!strcmp(cmd, "open")) {
        char *nm = strtok(NULL, " \t");
        if (!nm) { ap(o, "usage: open <assembly.dll>\n"); return; }
        cmd_open(o, nm);
        return;
    }
    if (!strcmp(cmd, "cls")) {
        char *ns = strtok(NULL, " \t"); char *nm = strtok(NULL, " \t"); char *wm = strtok(NULL, " \t");
        if (!ns || !nm) { ap(o, "usage: cls <ns> <name> [full]\n"); return; }
        cmd_cls(o, ns, nm, wm != NULL);
        return;
    }
    if (!strcmp(cmd, "meth")) {
        char *ns = strtok(NULL, " \t"); char *nm = strtok(NULL, " \t"); char *fl = strtok(NULL, " \t");
        if (!ns || !nm) { ap(o, "usage: meth <ns> <name> [filter]\n"); return; }
        cmd_meth(o, ns, nm, fl);
        return;
    }
    if (!strcmp(cmd, "findcls")) {
        char *sub = strtok(NULL, " \t");
        if (!sub) { ap(o, "usage: findcls <substr>\n"); return; }
        cmd_findcls(o, sub);
        return;
    }
    if (!strcmp(cmd, "mem")) {
        char *as = strtok(NULL, " \t"); char *ls = strtok(NULL, " \t");
        if (!as) { ap(o, "usage: mem <hexaddr> [len]\n"); return; }
        cmd_mem(o, as, ls ? ls : "64");
        return;
    }
    ap(o, "unknown: %s (try: ping stats cls meth findcls mem)\n", cmd);
}


// ---------- command channel thread ----------
static char g_res[512 * 1024];

static void *worker(void *arg) {
    (void)arg;
    lg("W0 start pid=%d", (int)getpid());
    sleep(2);
    lg("W1 woke");
    for (int i = 0; i < 900 && !g_dom; i++) {
        if (!g_api && resolve_api()) lg("W2 api ok i=%d", i);
        if (g_api) {
            Il2CppDomain *d = p_domain_get();
            if (d) {
                lg("W3 domain=%p i=%d", (void *)d, i);
                g_dom = d;
                g_asm = p_domain_get_assemblies(d, &g_nasm);
                build_imgs();
                lg("W4 asm=%zu imgs=%zu", g_nasm, g_nimg);
                Il2CppImage *h1 = open_asm("HotFix.dll");
                Il2CppImage *h2 = open_asm("HotFixBattle.dll");
                lg("W4b auto-open HotFix=%p HotFixBattle=%p now imgs=%zu MSHook=%p", (void *)h1, (void *)h2, g_nimg, dlsym(RTLD_DEF, "MSHookFunction"));
                if (p_thread_attach) { lg("W5 attach"); p_thread_attach(d); lg("W6 attached"); }
                break;
            }
        }
        usleep(200000);
    }
    if (g_dom) lg("il2cpp ready domain=%p asm=%zu", (void *)g_dom, g_nasm);
    else lg("il2cpp NOT ready after wait");

    sleep(18);   // game needs ~20s before il2cpp_class_from_name is safe (early call hangs)
    lg("AI start after 18s");
    for (int i = 0; i < 1200 && !g_auto_done; i++) {
        if (auto_install()) break;
        usleep(200000);
    }
    if (!g_auto_done) lg("AUTO install FAILED after wait");

    // 去探针: 不再轮询 dk_cmd.txt (UI 直接调 dk_set_*)
    return NULL;
}

__attribute__((constructor))
static void probe_init(void) {
    pthread_t th; pthread_attr_t at;
    pthread_attr_init(&at);
    pthread_attr_setdetachstate(&at, PTHREAD_CREATE_DETACHED);
    pthread_attr_setstacksize(&at, 512 * 1024);
    if (pthread_create(&th, &at, worker, NULL) != 0) lg("FATAL pthread_create");
}
