/* Kumpulan Hadis. Inti aplikasi: data, tata letak, layar.
   Teks tetap di berkas; RAM hanya memegang indeks, huruf, dan dua blok yang sedang dibaca. */
#include "plat.h"
#include "gen.h"
#include <zlib.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

/* ================= berkas data ================= */
typedef struct { u16 blok, off, num, alt; u8 sub, fl; u16 _; } HI;                  /* num = nomor Indonesia, alt.sub = nomor internasional */
enum { F_AR = 1, F_ID = 2, F_ARPOT = 4, F_POTONG = 8, F_ACAK = 16 };
typedef struct { u16 u; u8 v, w, h; s8 l, t; u8 p; } GL;   /* glif Arab: halaman p; Latin: maju p */
typedef struct { u16 g; s16 adv; } CI; typedef struct { u16 g; s16 x, y; } CG;
static struct { char tag[4]; u32 off, len, _; } sect[24]; static int nsect;
static HI *hidx; static u32 *cidx; static CI *clui; static CG *clug;
static GL *agl, *lgl; static u8 *atx, *ltx; static Tex TA[4], TL, TI;
static int sfind(const char *t) { for (int i = 0; i < nsect; i++) if (!memcmp(sect[i].tag, t, 4)) return i; return -1; }
static u32 slen(const char *t) { int i = sfind(t); return i < 0 ? 0 : sect[i].len; }
static void *sload(const char *t, void *into) {
    int i = sfind(t); if (i < 0) return 0; void *p = into ? into : memalign(64, (sect[i].len + 127) & ~63); if (!p) return 0;
    if (!plat_read(sect[i].off, p, sect[i].len)) { if (!into) free(p); return 0; } plat_sync(p, sect[i].len); return p;
}
static u8 __attribute__((aligned(16))) bbuf[2][BLOK_MAX + 16]; static int bno[2] = {-1, -1}, bage[2], btick; static u8 zbuf[ZBLOK_MAX + 16]; static z_stream zs;
static const u8 *blok(int n) {
    int k = bno[0] == n ? 0 : bno[1] == n ? 1 : -1;
    if (k < 0) {
        k = bage[0] <= bage[1] ? 0 : 1; bno[k] = -1; int z = cidx[n + 1] - cidx[n]; if (z > ZBLOK_MAX || !plat_read(sect[sfind("CHNK")].off + cidx[n], zbuf, z)) return 0;
        inflateReset(&zs); zs.next_in = zbuf; zs.avail_in = z; zs.next_out = bbuf[k]; zs.avail_out = BLOK_MAX; if (inflate(&zs, Z_FINISH) != Z_STREAM_END) return 0; bno[k] = n;
    }
    bage[k] = ++btick; return bbuf[k];
}
typedef struct { const u16 *ar; const char *tx, *gr; int nar, ntx, ngr; } Hadis;
static int buka(int i, Hadis *h) {
    const u8 *b = blok(hidx[i].blok); if (!b) { memset(h, 0, sizeof *h); h->tx = ""; return 0; }
    b += hidx[i].off * 4; h->nar = ((const u16 *)b)[0]; h->ntx = ((const u16 *)b)[1]; h->ngr = b[4]; h->ar = (const u16 *)(b + 6); h->tx = (const char *)(h->ar + h->nar); h->gr = h->tx + h->ntx + 1; return 1;
}
static int kitab_of(int i) { int k = N_KITAB - 1; while (KITAB[k].awal > i) k--; return k; }
static int bab_of(int i) { int a = 0, b = sizeof BAB / sizeof *BAB - 2; while (a < b) { int m = (a + b + 1) / 2; if (BAB[m].awal <= i) a = m; else b = m - 1; } return a; }
static const char *nomor(int i) { static char s[12]; snprintf(s, 12, "%d", hidx[i].num); return s; }
static const char *inter(int i) {                           /* kosong bila tidak diketahui atau sama */
    static char s[24]; const HI *h = hidx + i; s[0] = 0; if (!h->alt || (h->alt == h->num && !h->sub)) return s;
    if (h->sub && kitab_of(i) == 1) snprintf(s, 24, "%d%c", h->alt, 'a' + h->sub - 1); else if (h->sub) snprintf(s, 24, "%d.%d", h->alt, h->sub); else snprintf(s, 24, "%d", h->alt); return s;
}
static const char *ribu(int n) { static char b[4][12]; static int k; char *s = b[k++ & 3]; if (n < 1000) snprintf(s, 12, "%d", n); else snprintf(s, 12, "%d.%03d", n / 1000 % 1000, n % 1000); return s; }

/* ================= simpanan & tema ================= */
#define MAXBM 300
static struct { char id[4]; u32 ver; int last, scr, pos[N_KITAB]; u8 mode, az, lz, tema; int nbm, bm[MAXBM]; } S;
static int dirty;
/* palet yang sama dengan Tilawah */
typedef struct { const char *nama; u32 bg, card, sel, line, ink, mute, acc, onacc, gold, h1, h2, hink, hmute; } Tema;
static const Tema TEMA[4] = {
 {"Daun",   HEX(0xF3F6EC), HEX(0xFFFFFA), HEX(0xE3EEDD), HEX(0xD5DFCB), HEX(0x1D2B25), HEX(0x5F7067), HEX(0x0E6B57), HEX(0xFFFFFF), HEX(0x9A6B12), HEX(0x12705C), HEX(0x0A443C), HEX(0xF6F3E1), HEX(0xB5D6C6)},
 {"Kertas", HEX(0xF8F1E1), HEX(0xFFFBF1), HEX(0xF0E3C8), HEX(0xE4D6B9), HEX(0x2E261B), HEX(0x75664F), HEX(0x8A4B1F), HEX(0xFFFFFF), HEX(0x9A6B12), HEX(0x8A5226), HEX(0x4E2C17), HEX(0xFBF1DC), HEX(0xE5C9A4)},
 {"Malam",  HEX(0x0F181B), HEX(0x182428), HEX(0x1F3236), HEX(0x2A3B3F), HEX(0xF1EBDC), HEX(0x93A6A2), HEX(0x6FD0B4), HEX(0x0B2420), HEX(0xE4BE78), HEX(0x15463F), HEX(0x0C2527), HEX(0xF6F0DE), HEX(0x9CC7B8)},
 {"Nila",   HEX(0x10152B), HEX(0x1A2140), HEX(0x262F58), HEX(0x303A63), HEX(0xF0EEF8), HEX(0x9CA3C6), HEX(0x9DB4FF), HEX(0x10152B), HEX(0xEBC27A), HEX(0x2C3A7C), HEX(0x151B3D), HEX(0xF5F1E6), HEX(0xB3BFEC)},
};
#define T (TEMA + S.tema)
#define GELAP (S.tema >= 2)
static Tex TP, TN;
/* ================= gambar ================= */
enum { FCAP, F13, F14, F16, F19, FUI, FTTL, FBIG };
static const u8 LH[] = {15, 18, 20, 23, 27, 18, 24, 34};
static inline const GL *lg(int f, u8 c) { return lgl + f * 112 + (c >= 32 && c < 144 ? c - 32 : 0); }
static int tw(int f, const char *s, int n) { int w = 0; for (; n && *s; n--, s++) if ((u8)*s >= 32) w += lg(f, *s)->p; return w; }
/* \1..\2 = nama perawi, \3..\4 = hasil cari */
static int txn(int f, int x, int y, const char *s, int n, u32 c, u32 hi, u32 hl, int st) {
    u32 k = st ? hi : c; int m = 0; for (; n && *s; n--, s++) { u8 ch = *s; if (ch < 32) { if (ch < 3) k = ch == 1 ? hi : c; else m = ch == 3; continue; } const GL *g = lg(f, ch); if (m && hl) px_rect(x, y - LH[f] * 3 / 4 + 1, g->p, LH[f] - 3, hl); if (g->w) px_spr(&TL, g->u, g->v, g->w, g->h, x + g->l, y - g->t, k); x += g->p; }
    return x;
}
static int tx(int f, int x, int y, const char *s, u32 c) { return txn(f, x, y, s, -1, c, c, 0, 0); }
static void txr(int f, int x, int y, const char *s, u32 c) { tx(f, x - tw(f, s, -1), y, s, c); }
static void txc(int f, int x, int y, const char *s, u32 c) { tx(f, x - tw(f, s, -1) / 2, y, s, c); }
static int txe(int f, int x, int y, const char *s, int w, u32 c, u32 hi, u32 hl) {              /* elipsis bila tak muat */
    if (tw(f, s, -1) <= w) return txn(f, x, y, s, -1, c, hi, hl, 0);
    int e = tw(f, CH_ELL, -1), a = 0, n = 0; while (s[n]) { int q = (u8)s[n] >= 32 ? lg(f, s[n])->p : 0; if (a + q + e > w) break; a += q; n++; } while (n && s[n - 1] == ' ') n--;
    x = txn(f, x, y, s, n, c, hi, hl, 0); return tx(f, x, y, CH_ELL, c);
}
static void ico(int i, int x, int y, u32 c) { const u8 *r = IC_RECT[i]; px_spr(&TI, r[0], r[1], r[2], r[3], x, y, c); }
static void rrect(int x, int y, int w, int h, int r, u32 c) {
    static const u8 R[] = {2, 3, 4, 6, 8, 10, 12}; int k = 0; while (k < 6 && R[k] < r) k++; r = R[k]; while (k && (2 * r > h || 2 * r > w)) r = R[--k];
    const u8 *q = IC_RECT[IC_DISC2 + k]; px_rect(x + r, y, w - 2 * r, h, c); px_rect(x, y + r, r, h - 2 * r, c); px_rect(x + w - r, y + r, r, h - 2 * r, c);
    for (int i = 0; i < 4; i++) { int a = i & 1, b = i >> 1; px_spr(&TI, q[0] + a * r, q[1] + b * r, r, r, a ? x + w - r : x, b ? y + h - r : y, c); }
}
/* Arab: digambar dari kanan ke kiri; posisi pecahan 1/4 piksel supaya sambungan huruf rapat */
#define FX(v, px) ((v) * (px) * 64 / UPEM)
static int arw(const u16 *a, int n) { int w = 0, px = APX[S.az]; for (int i = 0; i < n; i++) w += FX(clui[a[i]].adv, px); return w; }
static void ardraw(int xr, int y, const u16 *a, int n, u32 c, u32 hk) {
    int x = xr * 64, px = APX[S.az];
    for (int pg = 0; pg < 4 && TA[pg].px; pg++) { x = xr * 64;
        for (int i = 0; i < n; i++) { const CI *k = clui + a[i]; x -= FX(k->adv, px);
            for (int j = k[0].g; j < k[1].g; j++) { const CG *q = clug + j; int X = x + FX(q->x, px) + 8; const GL *g = agl + (q->g & 0x7fff) * 4 + ((X & 63) >> 4); if (g->p != pg || !g->w) continue; px_spr(TA + pg, g->u, g->v, g->w, g->h, (X >> 6) + g->l, y - g->t - ((FX(q->y, px) + 32) >> 6), q->g & 0x8000 ? hk : c); } } }
}
static int load_arab(void) {
    char a[5] = "AGL0", b[5] = "ATX0"; a[3] = b[3] = '0' + S.az; memset(TA, 0, sizeof TA); if (!sload(a, agl) || !sload(b, atx)) return 0;
    for (int i = 0; i < (int)(slen(b) / 65536); i++) TA[i] = (Tex){atx + i * 65536, 512, 256}; return 1;
}

/* ================= pencarian ================= */
static char *vocb; static u32 *voff; static u16 *vcnt; static u32 vspa[N_KATA / 64 + 2];
#define NB ((N_HADIS + 31) / 32)
static u32 res[NB], tmpb[NB]; static int nres, rk = -1, nk[N_KITAB], angka;        /* rk = saringan kitab */
static char qry[40]; static int nq; static char tok[6][24]; static int ntok;
static struct { int w, n; } sug[6]; static int nsug;
static int ishuruf(u8 c) { return isalnum(c) && c < 128 || c == '\'' || c == 128 || c == 129 || c == 137 || c == 138; }
/* harus sama dengan lipat() di tools/build.py */
static void ganti(char *s, const char *a, char b) { char *o = s; while (*s) if (s[0] == a[0] && s[1] == a[1]) { *o++ = b; s += 2; } else *o++ = *s++; *o = 0; }
static int lipat(const char *s, int n, char *o, int max) {
    int k = 0, d = 1; for (; n-- && *s && k < max - 1; s++) { u8 c = *s; if (c < 128 && isalnum(c)) { o[k++] = tolower(c); d &= !!isdigit(c); } } o[k] = 0; if (d) return k;
    ganti(o, "dl", 'd'); ganti(o, "dh", 'd'); ganti(o, "dz", 'z'); ganti(o, "zh", 'z'); ganti(o, "sh", 's'); ganti(o, "th", 't'); ganti(o, "ts", 's');
    char *p = o, *q = o; for (; *p; p++) if (q == o || q[-1] != *p) *q++ = *p; *q = 0; if (!strncmp(o, "solat", 5)) o[1] = 'a'; return strlen(o);
}
static int cari_buka(void) {
    if (vocb) return 1; vocb = sload("VOCB", 0); voff = sload("VOFF", 0); vcnt = sload("VCNT", 0); if (!vocb || !voff || !vcnt) { free(vocb); free(voff); free(vcnt); vocb = 0; voff = 0; vcnt = 0; return 0; }
    char *p = vocb; for (int i = 0; i < N_KATA; i++) { if (!(i & 63)) vspa[i / 64] = p - vocb; p += strlen(p) + 1; p += strlen(p) + 1; } return 1;
}
static void cari_tutup(void) { free(vocb); free(voff); free(vcnt); vocb = 0; voff = 0; vcnt = 0; }
static char *next(char *p) { p += strlen(p) + 1; return p + strlen(p) + 1; }
static void rentang(const char *t, int pre, int *lo, int *hi, char **pl) {
    int a = 0, b = (N_KATA - 1) / 64; while (a < b) { int m = (a + b + 1) / 2; if (strcmp(vocb + vspa[m], t) < 0) a = m; else b = m - 1; }
    int i = a * 64; char *p = vocb + vspa[a]; while (i < N_KATA && strcmp(p, t) < 0) { p = next(p); i++; } *lo = i; if (pl) *pl = p; int n = strlen(t);
    while (i < N_KATA && (pre ? !strncmp(p, t, n) : !strcmp(p, t))) { p = next(p); i++; } *hi = i;
}
static void gabung(int lo, int hi, u32 *bits) {                                      /* OR semua daftar hadis untuk kata lo..hi-1 */
    static u8 b[8192]; u32 at = voff[lo], end = voff[hi], base = sect[sfind("POST")].off; int n = 0, k = 0, w = lo, p = -1, v = 0, sh = 0; u32 pos = at;
    while (pos < end) { if (k == n) { n = MIN(8192u, end - at); if (!plat_read(base + at, b, n)) return; at += n; k = 0; }
        while (pos == voff[w + 1]) { w++; p = -1; } if (sh == 0 && pos == voff[w]) p = -1;
        u8 c = b[k++]; pos++; v |= (c & 127) << sh; if (c & 128) { sh += 7; continue; } p += v + 1; v = sh = 0; if (p < N_HADIS) bits[p >> 5] |= 1u << (p & 31); }
}
static int cocok(const char *f) { for (int i = 0; i < ntok; i++) { int n = strlen(tok[i]); if (n >= 4 ? !strncmp(f, tok[i], n) : !strcmp(f, tok[i])) return 1; } return 0; }
static void hitung(void) { nres = 0; for (int k = 0; k < N_KITAB; k++) nk[k] = 0; for (int i = 0; i < NB; i++) for (u32 b = res[i]; b; b &= b - 1) { nk[kitab_of(i * 32 + __builtin_ctz(b))]++; nres++; } if (rk >= 0 && !nk[rk]) rk = -1; }
static void cari(void) {
    ntok = 0; nsug = 0; memset(res, 0, sizeof res); const char *p = qry; angka = nq > 0; for (int i = 0; i < nq; i++) if (!isdigit((u8)qry[i])) angka = 0;
    if (angka) { int n = atoi(qry); for (int i = 0; i < N_HADIS; i++) if (n && (hidx[i].num == n || hidx[i].alt == n)) res[i >> 5] |= 1u << (i & 31); hitung(); return; }
    const char *last = 0; while (*p) { while (*p == ' ') p++; const char *s = p; while (*p && *p != ' ') p++; if (p > s) { if (ntok < 6 && lipat(s, p - s, tok[ntok], 21) >= 2) ntok++; if (!*p) last = s; } }
    for (int i = 0; i < ntok; i++) { int lo, hi; rentang(tok[i], strlen(tok[i]) >= 4, &lo, &hi, 0); u32 *d = i ? tmpb : res; if (i) memset(tmpb, 0, sizeof tmpb); if (lo < hi) gabung(lo, hi, d); if (i) for (int j = 0; j < NB; j++) res[j] &= tmpb[j]; }
    hitung();
    if (last) { char t[24]; if (lipat(last, strlen(last), t, 21) >= 1) { int lo, hi; rentang(t, 1, &lo, &hi, 0);
        for (int w = lo; w < hi; w++) { int n = vcnt[w], j = nsug; if (j == 6) { if (n <= sug[5].n) continue; j = 5; } else nsug++; while (j && sug[j - 1].n < n) { sug[j] = sug[j - 1]; j--; } sug[j].w = w; sug[j].n = n; } } }
}
static const char *kata(int w) { char *p = vocb + vspa[w / 64]; for (int i = w & 63; i; i--) p = next(p); char *d = p + strlen(p) + 1; return *d ? d : p; }
static int nhasil(void) { return rk < 0 ? nres : nk[rk]; }
static int hasil(int n) { int i = 0; if (rk >= 0) for (int k = 0; k < rk; k++) n += nk[k]; for (; i < NB; i++) { int c = __builtin_popcount(res[i]); if (n < c) break; n -= c; } if (i == NB) return 0; u32 b = res[i]; while (n--) b &= b - 1; return i * 32 + __builtin_ctz(b); }

/* ================= baris daftar hadis (hasil cari, penanda) ================= */
static struct { int i; char s[200]; } rc[8]; static int rcn;
static int rc_miss;                                         /* ada kutipan yang belum dimuat */
static void kutip(int i, int hl, char *o, int max) {        /* potongan teks yang relevan */
    Hadis h; if (!buka(i, &h)) { snprintf(o, max, "Data tidak terbaca"); return; } if (!h.ntx) { o[0] = 0; return; }
    const char *t = h.tx, *s = t; char f[24]; int ada = 0;
    if (hl && !angka) for (const char *p = t; *p && !ada; ) { if (!ishuruf(*p)) { p++; continue; } const char *a = p; while (ishuruf(*p)) p++; lipat(a, p - a, f, 21); if (cocok(f)) { s = a; ada = 1; } }
    if (ada) { const char *a = s; int n = 26; while (a > t && n--) a--; while (a > t && a[-1] != ' ') a--; s = a; }
    else { const char *q = strchr(t, '"'), *r = strrchr(t, 2); if (q && q[1]) s = q; else if (r && strlen(r) > 30) { s = r + 1; while (*s == ' ' || *s == ',' || *s == ';' || *s == '.') s++; } }
    int k = 0; if (s > t && *s != '"') { o[k++] = CH_ELL[0]; }
    while (*s && k < max - 4) { if ((u8)*s < 32) { s++; continue; } if (hl && !angka && ishuruf(*s)) { const char *a = s; while (ishuruf(*s)) s++; int n = s - a; if (k + n > max - 5) break; lipat(a, n, f, 21); int c = cocok(f); if (c) o[k++] = 3; memcpy(o + k, a, n); k += n; if (c) o[k++] = 4; } else o[k++] = *s++; } o[k] = 0;
}
static const char *kut(int i, int hl) { for (int j = 0; j < 8; j++) if (rc[j].i == i + 1) return rc[j].s; if (rc_miss) return ""; rc_miss = 1; int j = rcn++ & 7; rc[j].i = i + 1; kutip(i, hl, rc[j].s, 200); return rc[j].s; }
static void rc_clear(void) { memset(rc, 0, sizeof rc); }

#define BRH 38
#define HRH 44
#define KRH 44
/* ================= keadaan layar ================= */
enum { L_RUMAH, L_KITAB, L_BAB, L_BACA, L_CARI, L_HASIL, L_TANDA, L_TENTANG };
static int scr, redraw = 1, foc, ksel, kt, bsel, hsel, tsel, from, sheet, ssel, dial, dsel, dval; static float ly, lty;   /* ly = gulir daftar */
static char toast[64]; static int toastt;
static void pesan(const char *s) { snprintf(toast, sizeof toast, "%s", s); toastt = 100; redraw = 1; }

/* ---- pembaca ---- */
typedef struct { int y; u16 s, e; u8 k, h, st; } Ln; enum { B_JUDUL, B_PIL, B_ARAB, B_TEKS, B_CATAT, B_GJUDUL, B_G };
#define MAXLN 1600
static Ln ln[MAXLN]; static int nln, cur, tinggi; static float ry, rty; static int cek; 
#define RT 25
#define RB (SH - 22)
#define JH 78
#define VH (RB - RT)
#define MX 20
static const u8 ALH[3] = {44, 51, 60};
static int maxy(void) { return MAX(0, tinggi - VH); }
static void add(int k, int s, int e, int h, int st) { if (nln < MAXLN) ln[nln++] = (Ln){tinggi, s, e, k, h, st}; tinggi += h; }
static void susun(void) {                                   /* pecah hadis menjadi baris */
    Hadis h; int ok = buka(cur, &h); nln = 0; tinggi = 0; add(B_JUDUL, 0, 0, JH, 0); if (h.ngr) add(B_PIL, 0, 0, 24, 0); if (!ok) { add(B_CATAT, 0, 0, 24, 0); return; }
    int ar = S.mode != 1 && h.nar, id = S.mode != 2 && h.ntx; if (!ar && !id) ar = h.nar, id = !ar;
    if (ar) { int W = (SW - 2 * MX) * 64, px = APX[S.az], s = 0, w = 0, sp = -1; for (int i = 0; i <= h.nar; i++) { if (i == h.nar) { if (i > s) add(B_ARAB, s, i, ALH[S.az], 0); break; } int a = FX(clui[h.ar[i]].adv, px); if (!h.ar[i]) sp = i;
            if (w + a > W && h.ar[i]) { int e = sp > s ? sp : i; add(B_ARAB, s, e, ALH[S.az], 0); s = sp > s ? e + 1 : e; w = arw(h.ar + s, i - s) + a; sp = -1; } else w += a; } tinggi += 8; }
    int f = F14 + S.lz;
    if (id && h.ntx) { int s = 0, w = 0, sp = -1, st = 0, st0 = 0, stp = 0; for (int i = 0; i <= h.ntx; i++) { u8 c = h.tx[i]; if (i == h.ntx) { if (i > s) add(B_TEKS, s, i, LH[f], st0); break; } if (c < 32) { st = c == 1; continue; } int a = lg(f, c)->p; if (c == ' ') { sp = i; stp = st; }
            if (w + a > SW - 2 * MX && c != ' ') { int e = sp > s ? sp : i; add(B_TEKS, s, e, LH[f], st0); st0 = sp > s ? stp : st; s = sp > s ? e + 1 : e; w = tw(f, h.tx + s, i - s) + a; sp = -1; } else w += a; } tinggi += 6; }
    int fl = hidx[cur].fl; if ((fl & F_ARPOT) && ar) add(B_CATAT, 1, 0, 24, 0); if ((fl & F_POTONG) && id) add(B_CATAT, 2, 0, 24, 0);
    if (h.ngr) { tinggi += 4; add(B_GJUDUL, 0, 0, 24, 0); const char *g = h.gr; for (int i = 0; i < h.ngr; i++) { add(B_G, g - h.tx, *g, 19, 0); g++; g += strlen(g) + 1; g += strlen(g) + 1; } }
    tinggi += 14;
}
static void posisi(void) { S.last = cur; S.scr = (int)rty; S.pos[kitab_of(cur)] = cur + 1; dirty = 1; }
static void baca(int i, int end) {
    cur = MAX(0, MIN(N_HADIS - 1, i)); kt = kitab_of(cur); susun(); ry = rty = end ? maxy() : 0; scr = L_BACA; redraw = 1; posisi();
}
static void ke_cocok(void) {                                /* dari hasil cari: gulir ke kata pertama yang cocok */
    if (angka || !ntok) return; Hadis h; buka(cur, &h); for (int i = 0; i < nln; i++) if (ln[i].k == B_TEKS) for (int p = ln[i].s; p < ln[i].e; ) { if (!ishuruf(h.tx[p])) { p++; continue; } int a = p; char f[24]; while (p < h.ntx && ishuruf(h.tx[p])) p++; lipat(h.tx + a, p - a, f, 21); if (cocok(f)) { if (ln[i].y + ln[i].h > VH - 10) ry = rty = MIN(maxy(), MAX(0, ln[i].y - 40)); posisi(); return; } }
}
static int ditandai(int i) { for (int j = 0; j < S.nbm; j++) if (S.bm[j] == i) return j + 1; return 0; }
static void tandai(int i) {
    int j = ditandai(i); if (j) { memmove(S.bm + j - 1, S.bm + j, (S.nbm - j) * sizeof(int)); S.nbm--; pesan("Penanda dihapus"); } else if (S.nbm == MAXBM) { pesan("Penanda penuh (300)"); return; } else { memmove(S.bm + 1, S.bm, S.nbm * sizeof(int)); S.bm[0] = i; S.nbm++; pesan("Hadis ditandai"); } dirty = 1;
}
static void halaman(int d) {                                /* L/R: selalu berhenti di baris utuh */
    int y = (int)rty, v = VH - 8;                           /* 4 px ruang di atas baris pertama */
    if (d > 0) { if (y >= maxy()) { if (cur < N_HADIS - 1) baca(cur + 1, 0); return; } int n = y + v; for (int i = 0; i < nln; i++) if (ln[i].y + ln[i].h > y + 4 + v) { n = ln[i].y - 4; break; } if (n <= y) n = y + v; rty = MIN(maxy(), n); }
    else { if (y <= 0) { if (cur > 0) baca(cur - 1, 1); return; } int n = y - v; for (int i = 0; i < nln; i++) if (ln[i].y >= y + 4 - v) { n = ln[i].y - 4; break; } if (n >= y) n = y - v; rty = MAX(0, n); }
    posisi(); redraw = 1;
}

/* ================= komponen ================= */
#define SOROT ALPHA(T->gold, GELAP ? 90 : 70)
static void latar(void) { px_rect(0, 0, SW, SH, T->bg); }
static void pola(int x, int y, int w, int h, int top, int bot, int a) { px_clip(x, MAX(top, y), w, MAX(1, MIN(bot, y + h) - MAX(top, y))); if (y + h > top && y < bot) for (int j = y; j < y + h; j += 64) for (int i = x; i < x + w; i += 64) px_spr(&TP, 0, 0, 64, 64, i, j, ALPHA(T->hink, a)); }
typedef struct { int ic; const char *s; } Hint;                /* ic: -1 L/R, -2 START, -3 SELECT */
static void hints(const Hint *h, int n) {
    px_rect(0, SH - 22, SW, 22, T->bg); int x = 14;
    for (int i = 0; i < n; i++) { if (h[i].ic >= 0) { ico(h[i].ic, x, SH - 18, T->acc); x += 18; } else { const char *l = h[i].ic == -1 ? "L/R" : h[i].ic == -3 ? "SELECT" : "START"; int w = tw(FCAP, l, -1) + 8; rrect(x, SH - 18, w, 14, 4, T->line); tx(FCAP, x + 4, SH - 7, l, T->acc); x += w + 4; } x = tx(FCAP, x, SH - 7, h[i].s, T->mute) + 13; }
}
#define HINTS(...) do { static const Hint h_[] = {__VA_ARGS__}; hints(h_, sizeof h_ / sizeof *h_); } while (0)
static void kepala(const char *s, const char *kanan) { px_rect(0, 0, SW, 30, T->bg); tx(FTTL, 16, 22, s, T->ink); if (kanan) txr(F13, SW - 16, 21, kanan, T->mute); px_rect(16, 30, SW - 32, 1, T->line); }
#define LT 32
#define LV (SH - LT - 22)
static void bintang(int x, int y, int n, int f) { char b[8]; snprintf(b, 8, "%d", n); ico(IC_STAR, x, y, f ? T->acc : T->gold); txc(FCAP, x + 15, y + 19, b, T->ink); }
static void gulung(int n, int rh, int top, int h) { if (n * rh <= h) return; int b = MAX(18, h * h / (n * rh)), y = top + (int)((h - b) * ly / (n * rh - h)); rrect(SW - 5, MAX(top, MIN(top + h - b, y)), 3, b, 2, ALPHA(T->acc, 130)); }
static void gulung_px(float at, int total, int top, int h) { if (total <= h + 8) return; int b = MAX(18, h * h / total), y = top + (int)((h - b) * at / MAX(1, total - h - 8)); rrect(SW - 5, MAX(top, MIN(top + h - b, y)), 3, b, 2, ALPHA(T->acc, 130)); }
static void ikut(int sel, int n, int rh, int h) { int y = sel * rh; if (y < lty) lty = y; if (y + rh > lty + h) lty = y + rh - h; lty = MAX(0, MIN(lty, MAX(0, n * rh - h))); }
static void barish(int i, int y, int f, int hl) {           /* satu hadis dalam daftar, tinggi 44 */
    int k = kitab_of(i); if (f) rrect(10, y + 1, SW - 24, 42, 10, T->sel); char b[80]; snprintf(b, 64, "%s %s", KITAB[k].nama, nomor(i)); if (hl && angka && *inter(i)) snprintf(b + strlen(b), 24, " (internasional %s)", inter(i));
    int x = tx(FUI, 22, y + 18, b, T->acc); txe(FCAP, x + 9, y + 18, BAB[bab_of(i)].nama, SW - 34 - x, T->mute, 0, 0); txe(F13, 22, y + 35, kut(i, hl), SW - 50, T->ink, T->ink, SOROT);
}
static void kosong(int ic, const char *a, const char *b) { ico(ic, SW / 2 - 9, 92, T->acc); txc(F16, SW / 2, 130, a, T->ink); txc(F13, SW / 2, 150, b, T->mute); }

/* ================= layar ================= */
static const char *PENDEK[] = {"Semua", "Bukhari", "Muslim", "Abu Dawud", "Tirmidzi", "Nasa" CH_APOS "i", "Ibnu Majah", "Malik", "Ahmad", "Darimi"};
static const struct { int ic; const char *t, *d; } MENU[6] = {{IC_SURAH, "Kitab", "sembilan kitab hadis"}, {IC_SEARCH, "Cari", "kata terjemahan atau nomor"}, {IC_MARK, "Penanda", 0}, {IC_DICE, "Hadis acak", "dari Bukhari dan Muslim"}, {IC_GEAR, "Pengaturan", "tema, huruf, tampilan"}, {IC_INFO, "Tentang", "sumber data dan catatan"}};
static void d_rumah(void) {
    latar(); const int W = 214; int ada = S.last >= 0, i = ada ? S.last : 0, k = kitab_of(i); const Kitab *q = KITAB + k; char b[96];
    px_grad(0, 0, W, SH, T->h1, T->h2); pola(0, 0, W, SH, 0, SH, 16); px_clip(0, 0, 0, 0);
    tx(FTTL, 18, 34, "Kumpulan Hadis", T->hink); tx(FCAP, 18, 50, "Nabi Muhammad saw.", T->hmute); px_spr(&TN, NAMA_R[k][0], NAMA_R[k][1], NAMA_R[k][2], 64, W - 14 - NAMA_R[k][2], 76, T->hink);
    tx(F13, 18, 160, ada ? "Lanjutkan membaca" : "Mulai membaca", T->hmute); tx(FTTL, 18, 181, q->nama, T->hink); snprintf(b, 96, "No. %s " CH_DOT " %s", nomor(i), BAB[bab_of(i)].nama); txe(F13, 18, 199, b, W - 36, T->hmute, 0, 0);
    rrect(18, 209, W - 36, 4, 2, ALPHA(T->hink, 50)); rrect(18, 209, MAX(4, (W - 36) * (i - q->awal + 1) / q->n), 4, 2, HEX(0xE9C46A));
    int on = foc == 0; rrect(18, 225, W - 36, 30, 8, on ? T->hink : ALPHA(T->hink, 45)); u32 c = on ? T->h2 : T->hink; const char *t = ada ? "Lanjut baca" : "Buka hadis pertama"; int w = tw(FUI, t, -1); tx(FUI, W / 2 - w / 2 - 9, 245, t, c); ico(IC_BX, W / 2 + w / 2 - 3, 233, c);
    for (int m = 0; m < 6; m++) { int y = 13 + m * 41, f = foc == m + 1, o = (22 - IC_RECT[MENU[m].ic][2]) / 2; if (f) rrect(W + 12, y, SW - W - 24, 40, 10, T->sel); ico(MENU[m].ic, W + 24 + o, y + 9 + o, f ? T->acc : T->mute); tx(F16, W + 58, y + 18, MENU[m].t, T->ink); snprintf(b, 96, S.nbm ? "%d hadis tersimpan" : "belum ada", S.nbm); tx(FCAP, W + 58, y + 32, MENU[m].d ? MENU[m].d : b, T->mute); if (f) ico(IC_RIGHT, SW - 32, y + 13, T->acc); }
}
static void d_kitab(void) {
    latar(); px_clip(0, LT, SW, LV); char b[96];
    for (int i = 0; i < N_KITAB; i++) { int y = LT + i * KRH - (int)ly, f = i == ksel; if (y > SH || y + KRH < LT) continue; const Kitab *q = KITAB + i; if (f) rrect(10, y + 2, SW - 24, KRH - 4, 10, T->sel); bintang(20, y + 7, i + 1, f); tx(F16, 62, y + 20, q->nama, T->ink); snprintf(b, 96, "%s, wafat %s " CH_DOT " %s hadis", q->imam, q->wafat, ribu(q->n)); tx(FCAP, 62, y + 35, b, T->mute); ico(IC_K0 + i, SW - 24 - IC_RECT[IC_K0 + i][2], y + 2, f ? T->acc : T->ink); }
    gulung(N_KITAB, KRH, LT + 4, LV - 8); px_clip(0, 0, 0, 0); snprintf(b, 96, "%s hadis", ribu(N_HADIS)); kepala("Kitab", b); HINTS({IC_BX, "Buka"}, {-1, "Loncat"}, {IC_BT, "Cari"}, {IC_BO, "Kembali"});
}
static void d_bab(void) {
    latar(); const Kitab *q = KITAB + kt; char b[64]; px_clip(0, LT, SW, LV);
    for (int i = 0; i < q->nbab; i++) { int y = LT + i * BRH - (int)ly; if (y > SH || y + BRH < LT) continue; const Bab *a = BAB + q->bab + i; int f = i == bsel; if (f) rrect(10, y + 1, SW - 24, BRH - 2, 10, T->sel); bintang(20, y + 4, kt == 7 ? i + 1 : a->bab, f); snprintf(b, 64, "%s hadis", ribu(a[1].awal - a->awal)); int w = tw(FCAP, b, -1); txr(FCAP, SW - 26, y + 24, b, T->mute); txe(F16, 62, y + 25, a->nama, SW - 26 - 62 - w - 12, T->ink, 0, 0); }
    gulung(q->nbab, BRH, LT + 4, LV - 8); px_clip(0, 0, 0, 0); snprintf(b, 64, "%s hadis", ribu(q->n)); kepala(q->nama, b);
    if (S.pos[kt]) HINTS({IC_BX, "Buka"}, {-1, "Loncat"}, {IC_BS, "Ke nomor"}, {IC_BT, "Cari"}, {-3, "Lanjutkan"}, {IC_BO, "Kembali"}); else HINTS({IC_BX, "Buka"}, {-1, "Loncat"}, {IC_BS, "Ke nomor"}, {IC_BT, "Cari"}, {IC_BO, "Kembali"});
}
static const u32 DRJ[4] = {HEX(0x2E9E77), HEX(0xD09A2C), HEX(0xC9583A), HEX(0x8A9490)};       /* shahih, hasan, lemah, lain */
static void d_baca(void) {
    latar(); Hadis h; buka(cur, &h); u32 hl = SOROT, hk = ALPHA(T->ink, 205); int cari_ = from == L_HASIL && !angka && ntok; static char tmp[1200]; char b[96]; px_clip(0, RT, SW, VH);
    for (int i = 0; i < nln; i++) { const Ln *l = ln + i; int y = RT + l->y - (int)ry; if (y > RB) break; if (y + l->h + 14 < RT) continue; int f = F14 + S.lz;
        switch (l->k) {
        case B_JUDUL: { const u8 *q = IC_RECT[IC_K0 + kt]; rrect(MX, y + 8, SW - 2 * MX - 4, JH - 18, 10, T->h1); pola(MX + 4, y + 8, SW - 2 * MX - 12, JH - 18, RT, RB, 20); px_clip(0, RT, SW, VH);
            snprintf(b, 96, "No. %s", nomor(cur)); tx(FTTL, MX + 16, y + 34, b, T->hink); const char *it = inter(cur); snprintf(b, 96, *it ? "%s " CH_DOT " internasional %s" : "%s", BAB[bab_of(cur)].nama, it); txe(F13, MX + 16, y + 53, b, SW - 2 * MX - 60 - q[2], T->hmute, 0, 0); ico(IC_K0 + kt, SW - MX - 18 - q[2], y + 17, T->hink); break; }
        case B_PIL: { const char *g = h.gr; int x = MX, pil = 0; for (int j = 0; j < h.ngr; j++) { int k = *g++; const char *n = g; g += strlen(g) + 1; if (!pil && (!strcmp(n, "Al-Albani") || j == h.ngr - 1)) { char p[96]; snprintf(p, 96, "%s " CH_DOT " %s", g, n); int w = MIN(tw(FCAP, p, -1), SW - 2 * MX - 26); u32 q = DRJ[k]; rrect(x, y, w + 24, 19, 8, T->sel); rrect(x + 8, y + 7, 6, 6, 3, q); txe(FCAP, x + 18, y + 13, p, w, T->ink, 0, 0); pil = 1; } g += strlen(g) + 1; } break; }
        case B_ARAB: ardraw(SW - MX, y + l->h * 66 / 100, h.ar + l->s, l->e - l->s, T->ink, hk); break;
        case B_TEKS: { const char *t = h.tx + l->s; int n = l->e - l->s;
            if (cari_) { int k = 0; for (int p = 0; p < n && k < 1180; ) { if (!ishuruf(t[p])) { tmp[k++] = t[p++]; continue; } int a = p; char w[24]; while (p < n && ishuruf(t[p])) p++; lipat(t + a, p - a, w, 21); int m = cocok(w); if (m) tmp[k++] = 3; memcpy(tmp + k, t + a, p - a); k += p - a; if (m) tmp[k++] = 4; } tmp[k] = 0; t = tmp; n = k; }
            txn(f, MX, y + LH[f] - 5, t, n, T->ink, T->acc, hl, l->st); break; }
        case B_CATAT: { static const char *N[] = {"Data tidak terbaca. Salin ulang hadis.dat.", "Teks Arab hadis yang sangat panjang ini terpotong di sumber data.", "Terjemahan ini terpotong di sumber data."}; txe(F13, MX, y + 17, N[l->s], SW - 2 * MX, T->gold, 0, 0); break; }
        case B_GJUDUL: px_rect(MX, y, SW - 2 * MX, 1, T->line); tx(FCAP, MX, y + 18, "DERAJAT HADIS MENURUT PARA ULAMA", T->mute); break;
        case B_G: { const char *g = h.tx + l->s + 1; int k = l->e; u32 q = DRJ[k]; rrect(MX, y + 7, 6, 6, 3, q); tx(F13, MX + 14, y + 14, g, T->mute); txe(F13, 210, y + 14, g + strlen(g) + 1, SW - MX - 210, T->ink, 0, 0); break; }
        } }
    if (ry < maxy() - 1) px_grad(0, RB - 12, SW, 12, ALPHA(T->bg, 0), T->bg); px_clip(0, 0, 0, 0);
    gulung_px(ry, tinggi, RT + 4, VH - 8); px_rect(0, 0, SW, RT - 1, T->bg); px_rect(0, RT - 1, SW, 1, T->line); int x = tx(FUI, MX, 16, KITAB[kt].nama, T->acc); snprintf(b, 96, "%s / %s", ribu(cur - KITAB[kt].awal + 1), ribu(KITAB[kt].n)); x = tx(F13, x + 10, 16, b, T->mute) + 14; int tl = SW - MX; if (ditandai(cur)) { ico(IC_MARKF, SW - MX - 16, 3, T->gold); tl -= 22; }
    const char *bb = BAB[bab_of(cur)].nama; int w = MIN(tw(F13, bb, -1), tl - x); txe(F13, tl - w, 16, bb, w, T->mute, 0, 0); px_rect(0, RT - 2, MAX(3, SW * (cur - KITAB[kt].awal + 1) / KITAB[kt].n), 2, T->gold);
    if (ditandai(cur)) HINTS({-1, "Halaman"}, {IC_LR, "Hadis lain"}, {IC_BS, "Hapus tanda"}, {IC_BT, "Tampilan"}, {IC_BO, "Kembali"}); else HINTS({-1, "Halaman"}, {IC_LR, "Hadis lain"}, {IC_BS, "Tandai"}, {IC_BT, "Tampilan"}, {IC_BO, "Kembali"});
}
static const char KB[4][11] = {"1234567890", "qwertyuiop", "asdfghjkl<", "zxcvbnm__>"};
static int kx, ky = 1, sg = -1;                             /* sg >= 0: fokus di saran kata */
static void d_cari(void) {
    latar(); rrect(12, 8, SW - 24, 32, 8, T->card); px_rect(20, 39, SW - 40, 1, T->line); ico(IC_SEARCH, 22, 15, T->acc); int x = 50; if (nq) { int w = tw(F16, qry, -1), o = MAX(0, w - 300); px_clip(48, 8, 306, 32); x = tx(F16, 50 - o, 30, qry, T->ink); px_clip(0, 0, 0, 0); } else tx(F14, 52, 29, "Kata terjemahan, atau nomor hadis", T->mute); px_rect(x + 1, 16, 2, 17, T->acc);
    char b[48]; if (nq > 1 || angka) { snprintf(b, 48, "%s hadis", ribu(nres)); txr(F13, SW - 24, 29, b, nres ? T->mute : T->gold); }
    for (int r = 0; r < 4; r++) for (int k = 0; k < 10; k++) { char ch = KB[r][k]; int X = 14 + k * 29, Y = 52 + r * 49, W = 26, f = sg < 0 && ky == r && (kx == k || (ch == '_' && KB[ky][kx] == '_')); if (ch == '_') { if (k == 8) continue; W = 55; } rrect(X, Y, W, 45, 6, f ? T->acc : T->sel); u32 c = f ? T->onacc : T->ink; if (ch == '<') ico(IC_BKSP, X + 4, Y + 15, c); else if (ch == '>') ico(IC_SEARCH, X + 4, Y + 13, c); else if (ch == '_') txc(FCAP, X + W / 2, Y + 26, "Spasi", c); else { b[0] = ch; b[1] = 0; txc(F16, X + W / 2, Y + 28, b, c); } }
    tx(FCAP, 318, 64, angka ? "NOMOR HADIS" : nsug ? "SARAN KATA" : "CONTOH", T->mute);
    if (angka) { int y = 84; for (int k = 0; k < N_KITAB; k++) if (nk[k]) { tx(F13, 318, y, KITAB[k].nama, T->ink); y += 19; } if (!nres) tx(F13, 318, 84, "Tidak ada nomor ini", T->mute); }
    else if (nsug) for (int i = 0; i < nsug; i++) { int y = 72 + i * 28, f = sg == i; if (f) rrect(310, y, 156, 26, 6, T->sel); snprintf(b, 48, "%s", ribu(sug[i].n)); int w = tw(FCAP, b, -1); txr(FCAP, 458, y + 17, b, T->mute); txe(F14, 318, y + 18, kata(sug[i].w), 128 - w, f ? T->ink : T->mute, 0, 0); }
    else { static const char *C[] = {"niat", "sabar", "birul walidain", "shalat malam", "1504  (nomor hadis)"}; for (int i = 0; i < 5; i++) tx(F13, 318, 86 + i * 21, C[i] , T->mute); }
    HINTS({IC_BX, "Ketik"}, {IC_BS, "Hapus"}, {IC_BT, "Spasi"}, {-1, "Saran"}, {-2, "Lihat hasil"}, {IC_BO, "Kembali"});
}

#define HV (SH - 56 - 22)
static void d_hasil(void) {
    latar(); int top = 56, n = nhasil(); px_clip(0, top, SW, HV); for (int i = MAX(0, (int)ly / HRH); i < n; i++) { int y = top + i * HRH - (int)ly; if (y > SH) break; barish(hasil(i), y, i == hsel, 1); } gulung(n, HRH, top + 2, HV - 4); px_clip(0, 0, 0, 0);
    char b[64]; snprintf(b, 64, angka ? "Nomor %s" : CH_LQ "%s" CH_RQ, qry); char s[24]; snprintf(s, 24, "%s hadis", ribu(n)); kepala(b, s); px_rect(0, 31, SW, top - 31, T->bg);
    const char **N = PENDEK; int x = 12, m = 0, aw = 0; for (int k = -1; k < N_KITAB; k++) { int w = tw(FCAP, N[k + 1], -1) + 14; if (k == rk) aw = m + w / 2; m += w; } x -= MAX(0, MIN(m + 24 - SW, aw - SW / 2));
    for (int k = -1; k < N_KITAB; k++) { int w = tw(FCAP, N[k + 1], -1), a = k == rk, z = k >= 0 && !nk[k]; if (a) rrect(x, 35, w + 14, 18, 8, T->acc); tx(FCAP, x + 7, 48, N[k + 1], a ? T->onacc : z ? ALPHA(T->mute, 110) : T->mute); x += w + 14; }
    if (!n) kosong(IC_SEARCH, "Tidak ditemukan", "Coba kata lain atau kurangi jumlah katanya"); HINTS({IC_BX, "Buka"}, {IC_LR, "Kitab"}, {-1, "Loncat"}, {IC_BO, "Ubah kata"});
}
static void d_tanda(void) {
    latar(); px_clip(0, LT, SW, LV); for (int i = MAX(0, (int)ly / HRH); i < S.nbm; i++) { int y = LT + i * HRH - (int)ly; if (y > SH) break; barish(S.bm[i], y, i == tsel, 0); } gulung(S.nbm, HRH, LT + 4, LV - 8); px_clip(0, 0, 0, 0); char s[24]; snprintf(s, 24, "%d hadis", S.nbm); kepala("Penanda", S.nbm ? s : 0);
    if (!S.nbm) { kosong(IC_MARK, "Belum ada penanda", "Tekan kotak saat membaca untuk menandai hadis"); HINTS({IC_BO, "Kembali"}); } else HINTS({IC_BX, "Buka"}, {IC_BS, "Hapus"}, {-1, "Loncat"}, {IC_BO, "Kembali"});
}
static const char *INFO[] = {
    "\1Isi", "62.169 hadis dari sembilan kitab, semua nomornya lengkap, dengan teks Arab dan terjemahan Indonesia. Tersimpan di perangkat dan tidak memerlukan internet.",
    "\1Sumber", "Arab dan terjemahan: hadits-database (Irsyadul Ibad, dari carihadis.com). Teks yang terpotong dilengkapi dari hadits-dataset (edi-mj, dari hadits.tazkia.ac.id) dan Hadith-Data-Sets (abdelrahmaan). Naskah terjemahannya sepadan dengan Ensiklopedi Hadits 9 Imam, Lidwa Pusaka.",
    "\1Bab dan derajat", "Derajat, bab, dan nomor internasional: hadith-api (fawazahmed0) dan hadith-json (Ahmed Baset). Musnad Ahmad dikelompokkan menurut nomor. Huruf Scheherazade New dan Inter, lisensi OFL.",
    "\1Teks", "Isi terjemahan tidak diubah; hanya spasi dan tanda baca yang dirapikan.",
    "\1Derajat hadis", "Penilaian tiap ulama ditampilkan apa adanya dan bisa berbeda-beda. Label di samping nomor memuat satu penilaian; daftar lengkapnya ada di bawah hadis. Penilaian tidak tersedia untuk Bukhari, Muslim, Ahmad, dan Darimi.",
    "\1Nomor hadis", "Nomor utama mengikuti penomoran sumber Indonesia. Nomor internasional ditautkan otomatis lewat kecocokan teks Arab, jadi mungkin ada yang meleset.",
    "\1Catatan", "Aplikasi ini alat baca, belum ditashih lembaga mana pun. Untuk dalil dan hukum, rujuk kitab aslinya dan bertanyalah kepada ahlinya.", 0};
static int info(int draw) { int y = 34 - (int)ly; for (int i = 0; INFO[i]; i++) { const char *s = INFO[i]; if (*s == 1) { y += 8; if (draw) tx(FUI, MX, y + 13, s + 1, T->gold); y += 20; continue; } while (*s) { int n = 0, sp = 0, w = 0; while (s[n]) { w += lg(F13, s[n])->p; if (w > SW - 2 * MX) break; if (s[n] == ' ') sp = n; n++; } if (s[n]) n = sp; if (draw && y > 10 && y < SH) txn(F13, MX, y + 13, s, n, T->ink, 0, 0, 0); y += 18; s += n; while (*s == ' ') s++; } } return y + (int)ly - (SH - 30); }
static void d_tentang(void) { latar(); px_clip(0, LT, SW, LV); info(1); px_clip(0, 0, 0, 0); kepala("Tentang & sumber", "Kumpulan Hadis 1.3"); HINTS({IC_UD, "Gulir"}, {IC_BO, "Kembali"}); }
static void d_sheet(void) {
    static const char *M[] = {"Arab & terjemahan", "Terjemahan saja", "Arab saja"}, *Z[] = {"Kecil", "Sedang", "Besar"}, *J[] = {"Tema", "Tampilan", "Huruf Arab", "Huruf terjemahan", "Tentang & sumber"}; const char *V[] = {T->nama, M[S.mode], Z[S.az], Z[S.lz], ""};
    px_rect(0, 0, SW, SH, ALPHA(HEX(0), 120)); int w = 332, h = 196, X = (SW - w) / 2, Y = (SH - h) / 2 - 4; rrect(X, Y, w, h, 12, T->card); tx(FUI, X + 18, Y + 22, "Pengaturan", T->gold);
    for (int i = 0; i < 5; i++) { int y = Y + 32 + i * 31, f = i == ssel; if (f) rrect(X + 8, y, w - 16, 30, 8, T->sel); tx(F14, X + 20, y + 20, J[i], T->ink); if (i == 4) { ico(IC_RIGHT, X + w - 28, y + 8, T->acc); continue; } txc(FUI, X + w - 90, y + 20, V[i], T->acc); if (f) { ico(IC_LEFT, X + w - 168, y + 8, T->acc); ico(IC_RIGHT, X + w - 28, y + 8, T->acc); } }
}
static void d_dial(void) {
    px_rect(0, 0, SW, SH, ALPHA(HEX(0), 120)); int w = 240, h = 146, X = (SW - w) / 2, Y = (SH - h) / 2 - 4; rrect(X, Y, w, h, 12, T->card); txc(FUI, SW / 2, Y + 24, "Ke nomor hadis", T->gold); int p = 10000; char b[96] = {0};
    for (int i = 0; i < 5; i++, p /= 10) { int x = X + 24 + i * 39, f = i == dsel; rrect(x, Y + 38, 35, 48, 8, f ? T->acc : T->sel); b[0] = '0' + dval / p % 10; b[1] = 0; txc(FBIG, x + 17, Y + 72, b, f ? T->onacc : T->ink); }
    const Kitab *q = KITAB + kt; snprintf(b, 96, "%s, sampai nomor %s", q->nama, ribu(hidx[q->awal + q->n - 1].num)); txc(F13, SW / 2, Y + 106, b, T->mute); int x = X + 28; ico(IC_UD, x, Y + 117, T->acc); x = tx(FCAP, x + 18, Y + 128, "Ubah angka", T->mute) + 13; ico(IC_BX, x, Y + 117, T->acc); x = tx(FCAP, x + 18, Y + 128, "Buka", T->mute) + 13; ico(IC_BO, x, Y + 117, T->acc); tx(FCAP, x + 18, Y + 128, "Batal", T->mute);
}
void app_draw(void) {
    rc_miss = 0; static void (*const D[])(void) = {d_rumah, d_kitab, d_bab, d_baca, d_cari, d_hasil, d_tanda, d_tentang}; D[scr](); if (sheet) d_sheet(); if (dial) d_dial();
    if (toastt) { int w = tw(F13, toast, -1); rrect((SW - w) / 2 - 14, SH - 58, w + 28, 28, 10, T->h2); txc(F13, SW / 2, SH - 40, toast, T->hink); }
}

/* ================= masukan ================= */
static void ke_rumah(void) { scr = L_RUMAH; cari_tutup(); redraw = 1; }
static void ke_kitab(void) { scr = L_KITAB; lty = 0; ikut(ksel, N_KITAB, KRH, LV); ly = lty; redraw = 1; }
static void ke_tentang(void) { cek = scr; scr = L_TENTANG; ly = lty = 0; redraw = 1; }
static void ke_bab(int k) { ksel = k; kt = k; int last = S.pos[k] ? S.pos[k] - 1 : KITAB[k].awal; bsel = bab_of(last) - KITAB[k].bab; scr = L_BAB; lty = bsel * BRH - 90; ikut(bsel, KITAB[k].nbab, BRH, LV); ly = lty; redraw = 1; }
static void ke_cari(void) { if (!cari_buka()) { pesan("Indeks pencarian tidak terbaca"); return; } scr = L_CARI; sg = -1; cari(); redraw = 1; }
static void ke_tanda(void) { scr = L_TANDA; tsel = MIN(tsel, MAX(0, S.nbm - 1)); rc_clear(); ntok = 0; lty = 0; ikut(tsel, S.nbm, HRH, LV); ly = lty; redraw = 1; }
static void ke_hasil(int r) { while (nq && qry[nq - 1] == ' ') qry[--nq] = 0; scr = L_HASIL; rc_clear(); if (r) hsel = 0, rk = -1; lty = 0; ikut(hsel, nhasil(), HRH, HV); ly = lty; redraw = 1; }
static void kembali(void) { if (from == L_HASIL) ke_hasil(0); else if (from == L_TANDA) ke_tanda(); else if (from == L_BAB) ke_bab(kt); else ke_rumah(); }
static void ketik(char c) { if (c == '<') { if (nq) qry[--nq] = 0; } else if (c == '_') { if (nq && qry[nq - 1] != ' ' && nq < 34) qry[nq++] = ' '; } else if (nq < 34) qry[nq++] = c; qry[nq] = 0; cari(); if (sg >= nsug) sg = -1; }
static void pilih(int i) { while (nq && qry[nq - 1] != ' ') nq--; const char *w = kata(sug[i].w); while (*w && nq < 33) { if ((u8)*w < 128) qry[nq++] = *w; w++; } qry[nq++] = ' '; qry[nq] = 0; sg = -1; cari(); }
static void acak(void) { static u32 r; if (!r) r = plat_seed() | 1; int i; do { r = r * 1664525 + 1013904223; i = (r >> 8) % KITAB[2].awal; } while (!(hidx[i].fl & F_ACAK)); from = L_RUMAH; baca(i, 0); }
static void nav(int *s, int n, u32 k, int pg) { if (!n) return; int o = *s; if (k & K_UP) *s = *s ? *s - 1 : n - 1; if (k & K_DOWN) *s = *s < n - 1 ? *s + 1 : 0; if (k & K_L) *s = MAX(0, *s - pg); if (k & K_R) *s = MIN(n - 1, *s + pg); if (o != *s) redraw = 1; }
static void lebih(int n) { S.az = (S.az + 3 + n) % 3; load_arab(); }
int app_update(u32 held, int ay) {
    static u32 prev = 0xffffffff; static int hold; u32 k = held & ~prev; if (held && held == prev) hold++; else hold = 0; prev = held; u32 rep = k; if (hold > 20 && hold % 4 == 0) rep |= held & (K_UP | K_DOWN | K_LEFT | K_RIGHT | K_L | K_R | (scr == L_CARI ? K_S : 0));
    if (toastt && !--toastt) redraw = 1; if (rc_miss) redraw = 1;
    if (sheet) {
        int o = ssel; if (rep & K_UP) ssel = (ssel + 4) % 5; if (rep & K_DOWN) ssel = (ssel + 1) % 5; if (o != ssel) redraw = 1; int d = k & (K_RIGHT | (ssel < 4 ? K_X : 0)) ? 1 : k & K_LEFT ? -1 : 0;
        if (d && ssel < 4) { float r = tinggi ? ry / tinggi : 0; if (ssel == 0) S.tema = (S.tema + 4 + d) % 4; if (ssel == 1) S.mode = (S.mode + 3 + d) % 3; if (ssel == 2) lebih(d); if (ssel == 3) S.lz = (S.lz + 3 + d) % 3; if (scr == L_BACA) { susun(); ry = rty = MIN(maxy(), r * tinggi); } dirty = 1; redraw = 1; }
        else if (k & K_X) { sheet = 0; ke_tentang(); } else if (k & (K_O | K_START | K_T)) { sheet = 0; redraw = 1; app_flush(); }
    } else if (dial) {
        static const int P[] = {10000, 1000, 100, 10, 1}; int p = P[dsel], g = dval / p % 10; if (rep & K_UP) dval += g < 9 ? p : -9 * p; if (rep & K_DOWN) dval += g ? -p : 9 * p; if (rep & K_LEFT) dsel = (dsel + 4) % 5; if (rep & K_RIGHT) dsel = (dsel + 1) % 5; if (rep) redraw = 1; if (k & K_O) dial = 0;
        if (k & K_X) { const Kitab *q = KITAB + kt; int b = -1, bd = 1 << 30; for (int i = q->awal; i < q->awal + q->n; i++) if (hidx[i].num) { int d = abs(hidx[i].num - dval); if (d < bd) { bd = d; b = i; } } dial = 0; from = L_BAB; if (b >= 0) { baca(b, 0); if (bd) pesan("Nomor itu tidak ada, dibuka yang terdekat"); } }
    } else switch (scr) {
    case L_RUMAH: { static int me = 1; int o = foc; if (rep & (K_LEFT | K_L)) { if (foc) me = foc; foc = 0; } if (rep & (K_RIGHT | K_R)) { if (!foc) foc = me; } if (foc) { if (rep & K_UP) foc = foc > 1 ? foc - 1 : 6; if (rep & K_DOWN) foc = foc < 6 ? foc + 1 : 1; } else if (rep & (K_UP | K_DOWN)) foc = me; if (o != foc) redraw = 1;
        if (k & K_X) switch (foc) { case 0: { from = L_RUMAH; int s = S.scr; if (S.last < 0) baca(0, 0); else { baca(S.last, 0); ry = rty = MIN(maxy(), s); posisi(); } break; } case 1: ke_kitab(); break; case 2: ke_cari(); break; case 3: ke_tanda(); break; case 4: acak(); break; case 5: sheet = 1; ssel = 0; redraw = 1; break; case 6: ke_tentang(); }
        else if (k & K_T) ke_cari(); else if (k & K_S) ke_tanda(); else if (k & K_START) sheet = 1, redraw = 1; break; }
    case L_KITAB: { nav(&ksel, N_KITAB, rep, 4); if (redraw) ikut(ksel, N_KITAB, KRH, LV); if (k & K_X) ke_bab(ksel); else if (k & K_T) ke_cari(); else if (k & K_START) sheet = 1, redraw = 1; else if (k & K_O) ke_rumah(); break; }
    case L_BAB: { const Kitab *q = KITAB + kt; nav(&bsel, q->nbab, rep, 6); if (redraw) ikut(bsel, q->nbab, BRH, LV); if (k & K_X) { from = L_BAB; baca(BAB[q->bab + bsel].awal, 0); } else if (k & K_SELECT) { if (S.pos[kt]) { from = L_BAB; baca(S.pos[kt] - 1, 0); } } else if (k & K_S) { dial = 1; dsel = kt == 7 ? 0 : 1; dval = 1; redraw = 1; } else if (k & K_T) ke_cari(); else if (k & K_START) sheet = 1, redraw = 1; else if (k & K_O) ke_kitab(); break; }
    case L_BACA: { if (rep & K_R) halaman(1); else if (rep & K_L) halaman(-1); else if (rep & K_RIGHT) { if (cur < N_HADIS - 1) baca(cur + 1, 0); } else if (rep & K_LEFT) { if (cur) baca(cur - 1, 0); } else if (k & K_S) tandai(cur); else if (k & (K_T | K_START)) sheet = 1, ssel = 0, redraw = 1; else if (k & K_O) { posisi(); app_flush(); kembali(); break; }
        if (scr != L_BACA) break; int v = held & K_DOWN ? 4 : held & K_UP ? -4 : abs(ay) > 40 ? (ay > 0 ? ay - 30 : ay + 30) / 14 : 0; if (v) { float o = rty; rty = MAX(0, MIN(maxy(), rty + v)); if (o != rty) { ry = rty; posisi(); redraw = 1; } } break; }
    case L_CARI: { if (sg >= 0) { if (rep & K_UP) sg = sg ? sg - 1 : 0; if (rep & K_DOWN) sg = MIN(nsug - 1, sg + 1); if (k & (K_LEFT | K_L)) sg = -1, kx = 9; if (rep & K_R) sg = (sg + 1) % nsug; if (k & K_X) pilih(sg); }
        else { char c = KB[ky][kx]; if (rep & K_UP) ky = (ky + 3) % 4; if (rep & K_DOWN) ky = (ky + 1) % 4; if (rep & K_LEFT) { kx = (c == '_' ? 7 : kx) - 1; if (kx < 0) kx = 9; } if (rep & K_RIGHT) { int n = c == '_' ? 9 : kx + 1; if (n > 9) { if (nsug) sg = 0; else kx = 0; } else kx = n; } if ((k & K_R) && nsug) sg = 0; if (k & K_X) { c = KB[ky][kx]; if (c == '>') k |= K_START; else ketik(c); } }
        if (rep & K_S) ketik('<'); if (k & K_T) ketik('_'); if (rep) redraw = 1; if (k & K_START) { if (nres) ke_hasil(1); else pesan(nq ? "Tidak ada hadis yang cocok" : "Ketik kata atau nomor dulu"); } else if (k & K_O) ke_rumah(); break; }
    case L_HASIL: { int n = nhasil(); nav(&hsel, n, rep, 4); int d = rep & K_RIGHT ? 1 : rep & K_LEFT ? -1 : 0; if (d) { int r = rk; do { r += d; if (r > N_KITAB - 1) r = -1; if (r < -1) r = N_KITAB - 1; } while (r >= 0 && !nk[r]); if (r != rk) { rk = r; hsel = 0; ly = lty = 0; redraw = 1; } } if (redraw) ikut(hsel, nhasil(), HRH, HV); if ((k & K_X) && n) { from = L_HASIL; baca(hasil(hsel), 0); ke_cocok(); } else if (k & (K_O | K_T)) { scr = L_CARI; redraw = 1; } else if (k & K_START) sheet = 1, redraw = 1; break; }
    case L_TANDA: { nav(&tsel, S.nbm, rep, 4); if (redraw) ikut(tsel, S.nbm, HRH, LV); if ((k & K_X) && S.nbm) { from = L_TANDA; baca(S.bm[tsel], 0); } else if ((k & K_S) && S.nbm) { tandai(S.bm[tsel]); tsel = MIN(tsel, MAX(0, S.nbm - 1)); ikut(tsel, S.nbm, HRH, LV); } else if (k & K_O) { app_flush(); ke_rumah(); } else if (k & K_START) sheet = 1, redraw = 1; break; }
    case L_TENTANG: { int m = MAX(0, info(0)); int v = held & K_DOWN ? 4 : held & K_UP ? -4 : rep & K_R ? 150 : rep & K_L ? -150 : abs(ay) > 40 ? ay / 18 : 0; if (v) { lty = MAX(0, MIN(m, lty + v)); if (!(rep & (K_L | K_R))) ly = lty; redraw = 1; } if (k & K_O) { scr = cek; lty = ly = 0; if (scr == L_BAB) ke_bab(kt); if (scr == L_KITAB) ke_kitab(); if (scr == L_TANDA) ke_tanda(); if (scr == L_HASIL) ke_hasil(0); redraw = 1; } break; }
    }
    float d = lty - ly; if (d) { ly += d * .35f; if (d < 1 && d > -1) ly = lty; redraw = 1; } d = rty - ry; if (d) { ry += d * .35f; if (d < 1 && d > -1) ry = rty; redraw = 1; }
    int r = redraw; redraw = 0; return r;
}
void app_flush(void) { if (dirty) { plat_save(&S, sizeof S); dirty = 0; } }
static void bawaan(u32 v) { memset(&S, 0, sizeof S); memcpy(S.id, "RWTS", 4); S.ver = v; S.last = -1; S.az = 1; S.lz = 1; }
const char *app_init(void) {
    u32 h[4]; if (!plat_read(0, h, 16) || memcmp(h, "RWT4", 4) || h[2] != N_HADIS || h[1] > 24) return "hadis.dat tidak cocok dengan versi aplikasi ini."; nsect = h[1]; if (!plat_read(16, sect, nsect * 16)) return "hadis.dat rusak.";
    if (plat_load(&S, sizeof S) != sizeof S || memcmp(S.id, "RWTS", 4) || (S.ver != h[3] && S.ver != 1100907878u && S.ver != 2553613359u) || S.mode > 2 || S.az > 2 || S.lz > 2 || S.tema > 3 || S.nbm < 0 || S.nbm > MAXBM || S.last < -1 || S.last >= N_HADIS) bawaan(h[3]);
    if (S.ver != h[3]) { u16 *m = sload("LAMA", 0); int n = slen("LAMA") / 2; if (!m) return "hadis.dat tidak terbaca utuh."; if (S.last >= 0) S.last = S.last < n ? m[S.last] : -1; for (int i = 0; i < N_KITAB; i++) if (S.pos[i]) S.pos[i] = S.pos[i] > 0 && S.pos[i] <= n ? m[S.pos[i] - 1] + 1 : 0; for (int i = 0; i < S.nbm; i++) S.bm[i] = S.bm[i] >= 0 && S.bm[i] < n ? m[S.bm[i]] : 0; free(m); dirty = 1; }   /* 1.1 dan 1.2: nomor urut lama ke baru */
    S.ver = h[3];
    for (int i = 0; i < S.nbm; i++) if (S.bm[i] < 0 || S.bm[i] >= N_HADIS) S.bm[i] = 0; for (int i = 0; i < N_KITAB; i++) if (S.pos[i] < 0 || S.pos[i] > N_HADIS) S.pos[i] = 0;
    memset(&zs, 0, sizeof zs); if (inflateInit2(&zs, -15) != Z_OK) return "Memori tidak cukup.";
    agl = memalign(64, slen("AGL2") + 64); atx = memalign(64, slen("ATX2")); if (!agl || !atx) return "Memori tidak cukup.";
    if (!(hidx = sload("HIDX", 0)) || !(cidx = sload("CIDX", 0)) || !(clui = sload("CLUI", 0)) || !(clug = sload("CLUG", 0)) || !(lgl = sload("LGL_", 0)) || !(ltx = sload("LTX_", 0)) || !load_arab()) return "hadis.dat tidak terbaca utuh. Salin ulang berkasnya.";
    TL = (Tex){ltx, 512, 256}; TP = (Tex){sload("PATT", 0), 64, 64}; TN = (Tex){sload("NAMA", 0), 512, 256}; if (!TP.px || !TN.px) return "hadis.dat tidak terbaca utuh."; TI = (Tex){sload("ICON", 0), 256, 256}; return TI.px ? 0 : "hadis.dat tidak terbaca utuh.";
}
#ifdef BENCH
void bench(void) {
    extern int sceIoOpen(const char *, int, int), sceIoWrite(int, const void *, unsigned), sceIoClose(int); extern int sceKernelMaxFreeMemSize(void), sceKernelTotalFreeMemSize(void);
    static char o[2000]; int n = 0; u32 t; struct mallinfo m = mallinfo(); n += sprintf(o + n, "heap terpakai %d K, RAM bebas %d K\n", m.uordblks / 1024, sceKernelTotalFreeMemSize() / 1024);
    t = plat_seed(); for (int i = 0; i < 40; i++) blok(i * 39); n += sprintf(o + n, "buka blok rata2 %u us\n", (unsigned)(plat_seed() - t) / 40);
    t = plat_seed(); int big = 0, bi = 0; for (int i = 0; i < N_HADIS; i++) { if (i % 37) continue; cur = i; susun(); if (nln > big) big = nln, bi = i; } n += sprintf(o + n, "susun rata2 %u us, baris terbanyak %d (%d)\n", (unsigned)(plat_seed() - t) / (N_HADIS / 37), big, bi);
    t = plat_seed(); cari_buka(); n += sprintf(o + n, "buka indeks %u us\n", (unsigned)(plat_seed() - t)); m = mallinfo(); n += sprintf(o + n, "heap saat cari %d K\n", m.uordblks / 1024);
    static const char *Q[] = {"niat", "yang", "sabar ketika musibah", "rasulullah shallallahu alaihi", "s"}; for (int i = 0; i < 5; i++) { nq = sprintf(qry, "%s", Q[i]); t = plat_seed(); cari(); n += sprintf(o + n, "cari '%s' %u us -> %d\n", qry, (unsigned)(plat_seed() - t), nres); } nq = 0; qry[0] = 0; cari_tutup(); cur = 0;
    int f = sceIoOpen("ms0:/bench.txt", 0x602, 0777); sceIoWrite(f, o, n); sceIoClose(f);
}
#endif
