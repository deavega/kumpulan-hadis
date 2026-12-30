/* Platform PSP (semua model): GU, tombol, berkas. Layar digambar hanya saat ada perubahan supaya hemat baterai. */
#include "plat.h"
#include <pspkernel.h>
#include <pspdebug.h>
#include <pspdisplay.h>
#include <pspgu.h>
#include <pspctrl.h>
#include <string.h>
#include <stdio.h>
#include <malloc.h>
PSP_MODULE_INFO("KumpulanHadis", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(PSP_THREAD_ATTR_USER | PSP_THREAD_ATTR_VFPU);
PSP_MAIN_THREAD_STACK_SIZE_KB(64);
PSP_HEAP_SIZE_KB(3072);                                     /* sengaja kecil: sisa RAM dibiarkan untuk sistem dan plugin */

static unsigned __attribute__((aligned(64))) list[1 << 16];
static u32 __attribute__((aligned(64))) clut[16];
static volatile int quit; static char dir[256];
typedef struct { u16 u, v; u32 c; s16 x, y, z, _; } VT;
#define MAXQ 256
#define VF (GU_TEXTURE_16BIT | GU_COLOR_8888 | GU_VERTEX_16BIT | GU_TRANSFORM_2D)
static VT q[MAXQ * 2]; static int nq, texon = -1; static const u8 *cur, *bound;
static void flush_(void) {
    if (!nq) return; int t = cur != 0; if (texon != t) { if (t) sceGuEnable(GU_TEXTURE_2D); else sceGuDisable(GU_TEXTURE_2D); texon = t; }
    VT *m = sceGuGetMemory(nq * 2 * sizeof(VT)); memcpy(m, q, nq * 2 * sizeof(VT)); sceGuDrawArray(GU_SPRITES, VF, nq * 2, 0, m); nq = 0;
}
static void use(const Tex *t) { const u8 *p = t ? t->px : 0; if (nq && (cur != p || nq >= MAXQ)) flush_(); cur = p; if (t && bound != p) { sceGuTexImage(0, t->w, t->h, t->w, p); bound = p; } }
void px_rect(int x, int y, int w, int h, u32 c) { if (w <= 0 || h <= 0) return; use(0); VT *a = &q[nq++ * 2]; a[0] = (VT){0, 0, c, x, y, 0, 0}; a[1] = (VT){0, 0, c, x + w, y + h, 0, 0}; }
void px_spr(const Tex *t, int u, int v, int w, int h, int x, int y, u32 c) { if (x >= SW || y >= SH || x + w <= 0 || y + h <= 0) return; use(t); VT *a = &q[nq++ * 2]; a[0] = (VT){u, v, c, x, y, 0, 0}; a[1] = (VT){u + w, v + h, c, x + w, y + h, 0, 0}; }
void px_grad(int x, int y, int w, int h, u32 t, u32 b) {
    flush_(); cur = 0; if (texon != 0) { sceGuDisable(GU_TEXTURE_2D); texon = 0; } VT *m = sceGuGetMemory(4 * sizeof(VT));
    m[0] = (VT){0, 0, t, x, y, 0, 0}; m[1] = (VT){0, 0, t, x + w, y, 0, 0}; m[2] = (VT){0, 0, b, x, y + h, 0, 0}; m[3] = (VT){0, 0, b, x + w, y + h, 0, 0};
    sceGuEnable(GU_DITHER); sceGuShadeModel(GU_SMOOTH); sceGuDrawArray(GU_TRIANGLE_STRIP, VF, 4, 0, m); sceGuShadeModel(GU_FLAT); sceGuDisable(GU_DITHER);
}
void px_clip(int x, int y, int w, int h) {
    flush_(); if (!w) { sceGuScissor(0, 0, SW, SH); return; } int x1 = x + w, y1 = y + h; if (x < 0) x = 0; if (y < 0) y = 0; if (x1 > SW) x1 = SW; if (y1 > SH) y1 = SH; sceGuScissor(x, y, x1 - x, y1 - y);
}
void plat_sync(const void *p, int n) { sceKernelDcacheWritebackRange(p, (n + 63) & ~63); }
u32 plat_seed(void) { return sceKernelGetSystemTimeLow(); }

/* hadis.dat tetap terbuka. Sesudah mode tidur pegangannya hangus: buka ulang, dengan jeda sampai media siap. */
static SceUID df = -1; static char dpath[300];
int plat_read(u32 off, void *p, int n) {
    for (int coba = 0; coba < 25; coba++) {
        if (df < 0) df = sceIoOpen(dpath, PSP_O_RDONLY, 0);
        if (df >= 0 && sceIoLseek32(df, off, PSP_SEEK_SET) == (int)off) { int r = 0, k = 0; while (r < n && (k = sceIoRead(df, (char *)p + r, n - r > 65536 ? 65536 : n - r)) > 0) r += k; if (r == n) return 1; }
        if (df >= 0) sceIoClose(df); df = -1; if (quit) return 0; sceKernelDelayThread(80000);
    }
    return 0;
}
/* tulis ke berkas sementara lalu ganti nama: penanda aman walau baterai habis */
static void nm(char *a, const char *b) { snprintf(a, 300, "%s%s", dir, b); }
void plat_save(const void *p, int n) { char a[300], b[300]; nm(a, "save.tmp"); nm(b, "save.dat"); SceUID f = sceIoOpen(a, PSP_O_WRONLY | PSP_O_CREAT | PSP_O_TRUNC, 0777); if (f < 0) return; int ok = sceIoWrite(f, p, n) == n; sceIoClose(f); if (ok) { sceIoRemove(b); sceIoRename(a, b); } }
int plat_load(void *p, int n) { for (int i = 0; i < 2; i++) { char a[300]; nm(a, i ? "save.tmp" : "save.dat"); SceUID f = sceIoOpen(a, PSP_O_RDONLY, 0); if (f < 0) continue; int r = sceIoRead(f, p, n); sceIoClose(f); if (r == n) return r; } return 0; }

static int exit_cb(int a, int b, void *c) { quit = 1; return 0; }
static int cbth(SceSize a, void *b) { sceKernelRegisterExitCallback(sceKernelCreateCallback("exit", exit_cb, 0)); sceKernelSleepThreadCB(); return 0; }
static void *fbp[2]; static int back = 1;
static void begin(void) {
    sceGuStart(GU_DIRECT, list); sceGuDrawBufferList(GU_PSM_8888, fbp[back], 512); texon = -1; cur = bound = 0; nq = 0; sceGuScissor(0, 0, SW, SH);
    sceGuTexMode(GU_PSM_T4, 0, 0, GU_TRUE); sceGuClutMode(GU_PSM_8888, 0, 0xff, 0); sceGuClutLoad(2, clut); sceGuTexFlush(); sceGuTexFunc(GU_TFX_MODULATE, GU_TCC_RGBA); sceGuTexFilter(GU_NEAREST, GU_NEAREST); sceGuTexWrap(GU_CLAMP, GU_CLAMP);
    sceGuEnable(GU_BLEND); sceGuBlendFunc(GU_ADD, GU_SRC_ALPHA, GU_ONE_MINUS_SRC_ALPHA, 0, 0); sceGuShadeModel(GU_FLAT);
}
static void end(void) { flush_(); sceGuFinish(); sceGuSync(0, 0); sceDisplayWaitVblankStart(); sceDisplaySetFrameBuf((void *)(0x44000000 + (u32)fbp[back]), 512, PSP_DISPLAY_PIXEL_FORMAT_8888, PSP_DISPLAY_SETBUF_NEXTFRAME); back ^= 1; }
static void message(const char *s) { pspDebugScreenInit(); pspDebugScreenPrintf("\n\n  %s\n\n  Tekan HOME untuk keluar.", s); while (!quit) sceDisplayWaitVblankStart(); sceKernelExitGame(); }

int main(int argc, char **argv) {
    int t = sceKernelCreateThread("cb", cbth, 0x11, 0x1000, 0, 0); if (t >= 0) sceKernelStartThread(t, 0, 0);
    if (argc && argv[0]) { snprintf(dir, sizeof dir, "%s", argv[0]); char *s = strrchr(dir, '/'); if (s) s[1] = 0; else dir[0] = 0; }
    fbp[0] = 0; fbp[1] = (void *)(512 * 272 * 4); { u32 *v = (u32 *)0x44000000; for (int i = 0; i < 512 * 272 * 2; i++) v[i] = HEX(0x0A443C); sceDisplaySetMode(0, SW, SH); sceDisplaySetFrameBuf(v, 512, PSP_DISPLAY_PIXEL_FORMAT_8888, PSP_DISPLAY_SETBUF_NEXTFRAME); }
    nm(dpath, "hadis.dat"); SceIoStat st; memset(&st, 0, sizeof st); if (sceIoGetstat(dpath, &st) < 0) message("hadis.dat tidak ditemukan. Salin seluruh folder KumpulanHadis.");
    for (int i = 0; i < 16; i++) clut[i] = 0xffffffu | ((u32)(i * 17) << 24);
    sceKernelDcacheWritebackAll(); const char *e = app_init(); if (e) message(e);
    sceGuInit(); sceGuStart(GU_DIRECT, list); sceGuDrawBuffer(GU_PSM_8888, fbp[1], 512); sceGuDispBuffer(SW, SH, fbp[0], 512); sceGuOffset(2048 - SW / 2, 2048 - SH / 2); sceGuViewport(2048, 2048, SW, SH);
    sceGuEnable(GU_SCISSOR_TEST); sceGuDisable(GU_DEPTH_TEST); sceGuDisable(GU_CULL_FACE); sceGuDisable(GU_DITHER); sceGuFinish(); sceGuSync(0, 0); sceGuDisplay(GU_TRUE);
    sceCtrlSetSamplingCycle(0); sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);
    static const u32 M[12] = {PSP_CTRL_UP, PSP_CTRL_DOWN, PSP_CTRL_LEFT, PSP_CTRL_RIGHT, PSP_CTRL_CROSS, PSP_CTRL_CIRCLE, PSP_CTRL_SQUARE, PSP_CTRL_TRIANGLE, PSP_CTRL_LTRIGGER, PSP_CTRL_RTRIGGER, PSP_CTRL_START, PSP_CTRL_SELECT};
#ifdef BENCH
    extern void bench(void); bench();
#endif
    while (!quit) {
        SceCtrlData c; sceCtrlPeekBufferPositive(&c, 1); u32 k = 0; for (int i = 0; i < 12; i++) if (c.Buttons & M[i]) k |= 1u << i;
        if (app_update(k, c.Ly - 128)) { begin(); app_draw(); end(); } else sceDisplayWaitVblankStart();
    }
    app_flush(); sceGuTerm(); sceKernelExitGame(); return 0;
}
