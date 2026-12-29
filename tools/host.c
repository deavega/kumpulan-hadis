/* Uji di komputer: gambar perangkat lunak + skrip tombol. host "x w5 shot:/tmp/a.ppm" */
#include "../src/plat.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static u8 fb[SH][SW][3]; static int cx0, cy0, cx1 = SW, cy1 = SH; static FILE *f; int nspr, nread; long bread;
static void P(int x, int y, u32 c, int a) { if (x < cx0 || y < cy0 || x >= cx1 || y >= cy1) return; a = a * (c >> 24) / 255; for (int i = 0; i < 3; i++) fb[y][x][i] += ((int)(c >> (8 * i) & 255) - fb[y][x][i]) * a / 255; }
void px_rect(int x, int y, int w, int h, u32 c) { nspr++; for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) P(x + i, y + j, c, 255); }
void px_grad(int x, int y, int w, int h, u32 t, u32 b) { for (int j = 0; j < h; j++) { u32 c = 0; for (int s = 0; s < 32; s += 8) c |= (u32)((int)(t >> s & 255) + ((int)(b >> s & 255) - (int)(t >> s & 255)) * j / h) << s; for (int i = 0; i < w; i++) P(x + i, y + j, c, 255); } }
void px_spr(const Tex *t, int u, int v, int w, int h, int x, int y, u32 c) { nspr++; if (u + w > t->w || v + h > t->h) { printf("UV %d %d\n", u, v); exit(1); } for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) { int U = u + i, V = v + j, bx = U / 2; int o = (V / 8) * (t->w / 2) * 8 + (bx / 16) * 128 + (V & 7) * 16 + (bx & 15); int q = t->px[o] >> (U & 1 ? 4 : 0) & 15; if (q) P(x + i, y + j, c, q * 17); } }
void px_clip(int x, int y, int w, int h) { if (!w) { cx0 = cy0 = 0; cx1 = SW; cy1 = SH; } else { cx0 = x < 0 ? 0 : x; cy0 = y < 0 ? 0 : y; cx1 = x + w > SW ? SW : x + w; cy1 = y + h > SH ? SH : y + h; } }
int plat_read(u32 o, void *p, int n) { nread++; bread += n; return !fseek(f, o, 0) && fread(p, 1, n, f) == (size_t)n; }
void plat_sync(const void *p, int n) {}
void plat_save(const void *p, int n) { FILE *s = fopen("/tmp/rw.sav", "wb"); fwrite(p, 1, n, s); fclose(s); }
int plat_load(void *p, int n) { FILE *s = fopen("/tmp/rw.sav", "rb"); if (!s) return 0; int r = fread(p, 1, n, s); fclose(s); return r; }
u32 plat_seed(void) { return 12345; }
#ifndef NOMAIN
int main(int c, char **v) {
    f = fopen("hadis.dat", "rb"); const char *e = app_init(); if (e) { puts(e); return 1; } const char *N = "udlrxostLR"; static const int M[] = {K_UP, K_DOWN, K_LEFT, K_RIGHT, K_X, K_O, K_S, K_T, K_L, K_R}; app_update(0, 0); app_draw();
    for (int i = 1; i < c; i++) { char *a = v[i]; u32 k = 0; int n = 1;
        if (!strncmp(a, "shot:", 5)) { for (int q = 0; q < 60; q++) if (app_update(0, 0)) { nspr = 0; app_draw(); } FILE *o = fopen(a + 5, "wb"); fprintf(o, "P6 %d %d 255\n", SW, SH); fwrite(fb, 1, sizeof fb, o); fclose(o); continue; }
        if (!strcmp(a, "START")) k = K_START; else if (!strcmp(a, "SEL")) k = K_SELECT; else { k = M[strchr(N, a[0]) - N]; if (a[1]) n = atoi(a + 1); }
        while (n--) { if (app_update(k, 0)) app_draw(); for (int q = 0; q < 3; q++) if (app_update(0, 0)) app_draw(); } }
    app_flush(); return 0; }
#endif
