/* Tilawah untuk Nintendo Switch. Panel kiri: mushaf; panel kanan: terjemahan, menu, tajwid, jadwal salat.
 * Turunan dari versi Nintendo 3DS (github.com/deavega/tilawah-3ds). */
#include "gfx.h"
#include "gen.h"
#include "contoh.h"
static int ex_ada(void);
#include "salat.h"
#include <math.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

/* ================= data ================= */
#define NA 6236
typedef struct { u16 first, n; u32 name, mean, key; u16 run; u8 place, _; } Sura;
typedef struct { u32 tok, find, txt; u16 len, note, no, page, theme; u8 sura, juz; } Aya;
typedef struct { u8 rule, w0, w1, kind, trig, tgt; } Find;
typedef struct { u32 off; u16 len, n; } Note;
typedef struct { u32 name; u16 from, to; } Theme;
typedef struct { u8 group, rule; u16 run; u32 title, brief, body; u16 ex, nex; } Guide;
typedef struct { u16 aya; u8 w0, w1; } GEx;
typedef struct { u16 u, v, w, h; s16 l, t; u8 page, _[3]; } AGl;
typedef struct { u16 u, v, w, h; s16 l, t; u16 adv; u8 page, _; } LGl;
typedef struct { u16 g; s16 x, y; u8 c, _; } ARun;
typedef struct { u32 name, prov, key; s32 lat, lon; s16 elv; u8 tz, _; u16 kode, __; } Kota;
static const Sura *SU; static const Aya *AY; static const Note *NO; static const Theme *TH; static const Guide *GU; static const GEx *GE; static const u32 *GR;
static const u16 *TK, *JZ, *NB, *GT; static const u8 *FO; static const LGl *LG; static const char *ST; static const u16 (*IC_RECT)[4]; static const Kota *KO; static Tex LX, TI, TP, TM;
#define S_(o) (ST + (o))
static struct { const AGl *g; const u16 *w; const u32 *o; const ARun *e; Tex t; int z; } AR = {.z = -1};
typedef struct { char tag[4]; u32 off, len, sc; } Sec; static const u8 *DT; static u32 DN;
static const Sec *sect(const char *t) { const Sec *s = (const Sec *)(DT + 16); int n = ((const u32 *)DT)[1]; for (int i = 0; i < n; i++) if (!memcmp(s[i].tag, t, 4) && (!s[i].sc || (int)s[i].sc == SC)) return &s[i]; static const Sec z; return &z; }
static const void *load(const char *t) { const Sec *s = sect(t); return s->len && s->off <= DN && s->len <= DN - s->off ? DT + s->off : 0; }
static int plat_read(u32 off, void *p, u32 n) { if (off > DN) return 0; if (n > DN - off) n = DN - off; memcpy(p, DT + off, n); return n; }
static u32 o_cold, o_find, o_strf, o_sltf, n_strf, n_sltf;

/* teks panjang: singgahan kecil, dibuang yang paling lama */
#define NCOLD 8
static struct { u32 off, len, t; char b[2700]; } cc[NCOLD]; static u32 cct; static int rderr;
static const char *cold(u32 off, u32 len) {
    int k = 0; for (int i = 0; i < NCOLD; i++) { if (cc[i].len == len && cc[i].off == off) { cc[i].t = ++cct; return cc[i].b; } if (cc[i].t < cc[k].t) k = i; }
    if (len > sizeof cc[k].b) len = sizeof cc[k].b; cc[k].off = off; cc[k].len = len; cc[k].t = ++cct;
    if (plat_read(o_cold + off, cc[k].b, len) != (int)len) { memset(cc[k].b, 0, sizeof cc[k].b); cc[k].len = 0; rderr = 1; } cc[k].b[len - 1] = 0; return cc[k].b;
}
static const char *a_tr(int i) { return cold(AY[i].txt, AY[i].len); }
static const char *a_lt(int i) { const char *s = a_tr(i); int n = strlen(s) + 1; return n < AY[i].len ? s + n : ""; }
static Find fi[256]; static int fi_n, fi_a = -1;
static void finds(int a) { if (fi_a == a) return; fi_a = a; fi_n = AY[a + 1].find - AY[a].find; if (fi_n > 256) fi_n = 256; if (fi_n && plat_read(o_find + AY[a].find * 6, fi, fi_n * 6) != fi_n * 6) { fi_n = 0; fi_a = -1; rderr = 1; } }

/* ================= simpanan ================= */
#define MAXBM 199
typedef struct { u32 magic; u16 last, nbm; u8 theme, ar, tr, tajwid, showtr, showlt, shownote, started; u16 bm[MAXBM]; u16 rep; u32 sum; } Save;      /* susunan sama dengan PSP/Vita */
static Save sv; static int sv_dirty;
typedef struct { u32 magic; u16 kode; u8 jam, pandu, penuh, _[3]; u32 sum; } Salat; static Salat sl; static int kt = -1;      /* kota jadwal salat; jam: 1 = pakai jam konsol apa adanya */
static u32 svsum(const Save *s) { u32 h = 2166136261u; const u8 *p = (const u8 *)s; for (u32 i = 0; i < sizeof(Save) - 4; i++) h = (h ^ p[i]) * 16777619u; return h; }
void app_flush(void) { if (sv_dirty) { sv.sum = svsum(&sv); plat_save(0, &sv, sizeof sv); sv_dirty = 0; } }
static void sl_simpan(void) { sl.magic = 0x314c5354; sl.sum = sl.magic ^ sl.kode * 2654435761u ^ sl.jam; plat_save(1, &sl, sizeof sl); }
#define TOUCH() (sv_dirty = 1)
static int bm_find(int a) { for (int i = 0; i < sv.nbm; i++) if (sv.bm[i] == a) return i; return -1; }

/* ================= palet ================= */
typedef struct { const char *name; u32 bg, card, sel, line, ink, mute, acc, onacc, gold, h1, h2, hink, hmute; } Pal;
static const Pal PAL[4] = {
 {"Daun",   HEX(0xF3F6EC), HEX(0xFFFFFA), HEX(0xE3EEDD), HEX(0xD5DFCB), HEX(0x1D2B25), HEX(0x5F7067), HEX(0x0E6B57), HEX(0xFFFFFF), HEX(0x9A6B12), HEX(0x12705C), HEX(0x0A443C), HEX(0xF6F3E1), HEX(0xB5D6C6)},
 {"Kertas", HEX(0xF8F1E1), HEX(0xFFFBF1), HEX(0xF0E3C8), HEX(0xE4D6B9), HEX(0x2E261B), HEX(0x75664F), HEX(0x8A4B1F), HEX(0xFFFFFF), HEX(0x9A6B12), HEX(0x8A5226), HEX(0x4E2C17), HEX(0xFBF1DC), HEX(0xE5C9A4)},
 {"Malam",  HEX(0x0F181B), HEX(0x182428), HEX(0x1F3236), HEX(0x2A3B3F), HEX(0xF1EBDC), HEX(0x93A6A2), HEX(0x6FD0B4), HEX(0x0B2420), HEX(0xE4BE78), HEX(0x15463F), HEX(0x0C2527), HEX(0xF6F0DE), HEX(0x9CC7B8)},
 {"Nila",   HEX(0x10152B), HEX(0x1A2140), HEX(0x262F58), HEX(0x303A63), HEX(0xF0EEF8), HEX(0x9CA3C6), HEX(0x9DB4FF), HEX(0x10152B), HEX(0xEBC27A), HEX(0x2C3A7C), HEX(0x151B3D), HEX(0xF5F1E6), HEX(0xB3BFEC)},
};
static const u32 TJ[R_COUNT][2] = {
 [R_GHUNNAH] = {HEX(0xC45A00), HEX(0xFFA552)}, [R_IDGHAM_BIGHUNNAH] = {HEX(0xB0207E), HEX(0xFF8AD0)}, [R_IDGHAM_BILAGHUNNAH] = {HEX(0x6B4BC4), HEX(0xBBA4FF)},
 [R_IKHFA] = {HEX(0x15803D), HEX(0x74DD8C)}, [R_IQLAB] = {HEX(0x0079A8), HEX(0x5CCBF5)}, [R_IKHFA_SYAFAWI] = {HEX(0x6C7A00), HEX(0xCFDC5A)}, [R_IDGHAM_MIMI] = {HEX(0xC2457A), HEX(0xFFA3C4)},
 [R_QALQALAH_SUGRA] = {HEX(0x1F55D6), HEX(0x86B0FF)}, [R_QALQALAH_KUBRA] = {HEX(0x1F55D6), HEX(0x86B0FF)},
 [R_MAD_WAJIB] = {HEX(0xCF1F35), HEX(0xFF7F86)}, [R_MAD_JAIZ] = {HEX(0xA8571C), HEX(0xF0A878)}, [R_MAD_LAZIM] = {HEX(0x8A0F33), HEX(0xFF5C8D)},
 [R_MAD_ARID] = {HEX(0x927000), HEX(0xEBCB55)}, [R_MAD_LIN] = {HEX(0x927000), HEX(0xEBCB55)}, [R_MAD_IWAD] = {HEX(0x927000), HEX(0xEBCB55)},
 [R_IDGHAM_LAIN] = {HEX(0x7C3AA8), HEX(0xD9A0F5)}, [R_SYAMSIYAH] = {HEX(0x8D9A92), HEX(0x73847F)},
 [R_NUN_WIQAYAH] = {HEX(0x00807A), HEX(0x5FE0D2)}, [R_SAKTAH] = {HEX(0x00807A), HEX(0x5FE0D2)}, [R_IMALAH] = {HEX(0x00807A), HEX(0x5FE0D2)}, [R_ISYMAM] = {HEX(0x00807A), HEX(0x5FE0D2)},
 [R_TASHIL] = {HEX(0x00807A), HEX(0x5FE0D2)}, [R_SIN_KECIL] = {HEX(0x00807A), HEX(0x5FE0D2)}, [R_SAJDAH] = {HEX(0x9A6B12), HEX(0xE4BE78)},
};
#define P (&PAL[sv.theme])
#define DARK (sv.theme >= 2)
static u32 rcol(int r) { u32 c = r < R_COUNT ? TJ[r][DARK] : 0; return c ? c : P->mute; }

/* ================= gambar dasar ================= */
enum { F10, F11, F13, F15, F11B, F13B, F16B, F24B, F44B };
static int minv(int a, int b) { return a < b ? a : b; }
static int maxv(int a, int b) { return a > b ? a : b; }
static int clampi(int v, int a, int b) { return v < a ? a : v > b ? b : v; }
static int S(int v) { return v * SC; }
#define UP(v) (((v) + SC - 1) / SC)                      /* piksel -> satuan, ke atas */
static void px_rect(int x, int y, int w, int h, u32 c) { if (w <= 0 || h <= 0) return; int X = S(x), Y = S(y); d_rect(X, Y, w == 1 ? 1 : S(x + w) - X, h == 1 ? 1 : S(y + h) - Y, c); }
static void px_grad(int x, int y, int w, int h, u32 a, u32 b) { d_grad(S(x), S(y), S(x + w) - S(x), S(y + h) - S(y), a, b); }
static void px_clip(int x, int y, int w, int h) { if (!w) d_clip(0, 0, 0, 0); else d_clip(S(x), S(y), S(x + w) - S(x), S(y + h) - S(y)); }
static void icon(int id, int x, int y, u32 c) { const u16 *r = IC_RECT[id]; d_spr(&TI, r[0], r[1], r[2], r[3], S(x), S(y), c); }
static void rrect(int x, int y, int w, int h, int r, u32 c) {
    if (w <= 0 || h <= 0) return; int X = S(x), Y = S(y), W = S(x + w) - X, H = S(y + h) - Y, k = N_DISC - 1; r = minv(r, minv(w, h) / 2); while (k && DISC_R[k] > r) k--;
    r = S(DISC_R[k]); if (W < 2 * r || H < 2 * r) { d_rect(X, Y, W, H, c); return; } const u16 *q = IC_RECT[IC_DISC1 + k];
    d_spr(&TI, q[0], q[1], r, r, X, Y, c); d_spr(&TI, q[0] + r, q[1], r, r, X + W - r, Y, c); d_spr(&TI, q[0], q[1] + r, r, r, X, Y + H - r, c); d_spr(&TI, q[0] + r, q[1] + r, r, r, X + W - r, Y + H - r, c);
    d_rect(X + r, Y, W - 2 * r, r, c); d_rect(X, Y + r, W, H - 2 * r, c); d_rect(X + r, Y + H - r, W - 2 * r, r, c);
}
static const LGl *lg(int f, u8 c) { return &LG[f * 256 + c]; }
static int glyph(int f, u8 c, int x, int y, u32 col) { const LGl *g = lg(f, c); if (g->w && y > -20 && y < SH + 30) d_spr(&LX, g->u, g->v, g->w, g->h, x + g->l, S(y) - g->t, col); return g->adv; }      /* x: piksel */
static int twp(int f, const char *s) { int w = 0; for (; *s; s++) w += lg(f, *s)->adv; return w; }
static int tw(int f, const char *s) { return UP(twp(f, s)); }
static int txt(int f, int x, int y, const char *s, u32 c) { x = S(x); for (; *s; s++) x += glyph(f, *s, x, y, c); return UP(x); }
static void txtr(int f, int x, int y, const char *s, u32 c) { int p = S(x) - twp(f, s); for (; *s; s++) p += glyph(f, *s, p, y, c); }
static void txtc(int f, int x, int y, const char *s, u32 c) { int p = S(x) - twp(f, s) / 2; for (; *s; s++) p += glyph(f, *s, p, y, c); }
static int txtw(int f, int x, int y, int w, const char *s, u32 c) {        /* dipotong dengan elipsis */
    if (twp(f, s) <= S(w)) return txt(f, x, y, s, c); int e = lg(f, *CH_ELL)->adv, x0 = x = S(x); for (; *s && x - x0 + lg(f, *s)->adv + e <= S(w); s++) x += glyph(f, *s, x, y, c); return UP(x + glyph(f, *CH_ELL, x, y, c));
}
static int para(int f, int x, int y, int w, int lh, const char *s, u32 col, int draw, const u8 *mask, int maxl) {
    int lines = 0; const char *b = s; w = S(w);
    while (*b) {
        const char *p = b, *brk = 0; int cw = 0, sup = 0;
        for (; *p && *p != '\n'; p++) { if (*p == 1) { sup = 1; continue; } if (*p == 2) { sup = 0; continue; } int a = lg(sup ? F10 : f, *p)->adv; if (cw + a > w && *p != ' ') break; cw += a; if (*p == ' ' || *p == '-') brk = p + 1; }
        const char *e = (!*p || *p == '\n') ? p : brk && brk > b ? brk : p > b ? p : p + 1;
        if (draw && y > -lh && y < SH + lh) {
            int cx = S(x); sup = 0;
            for (const char *q = b; q < e; q++) {
                if (*q == 1) { sup = 1; continue; } if (*q == 2) { sup = 0; continue; } if (sup) { cx += glyph(F10, *q, cx, y - 5, P->gold); continue; }
                if (mask && mask[q - s]) { int t = S(y - lh * 3 / 4 + 1); d_rect(cx, t, lg(f, *q)->adv, S(y - lh * 3 / 4 + 1 + lh - 2) - t, ALPHA(P->gold, DARK ? 90 : 70)); } cx += glyph(f, *q, cx, y, col);
            }
        }
        y += lh; lines++; b = e; if (*b == '\n') b++; if (maxl && lines >= maxl) break;
    }
    return lines;
}
/* ---- Arab ---- */
static const int ASP[3] = {6, 7, 9}, ALH[3] = {44, 51, 71}, ABASE[3] = {31, 36, 50}, ANL[3] = {8, 7, 5};
static int font(int z) {
    const char *T[5] = {"ARW", "ARO", "ARG", "AGL", "ATX"}; const void *p[5]; for (int i = 0; i < 5; i++) { char t[5]; snprintf(t, 5, "%s%d", T[i], z); if (!(p[i] = load(t))) return 0; }
    AR.w = p[0]; AR.o = p[1]; AR.e = p[2]; AR.g = p[3]; char t[5]; snprintf(t, 5, "ATX%d", z); AR.t = (Tex){p[4], 512 * SC, sect(t)->len / (512 * SC)}; AR.z = z; return 1;
}
#define Z (AR.z)
static int aw(int id) { return UP(AR.w[id]); }
static void arun(int id, int xr, int base, u32 force) {
    if (base < -80 || base > SH + 80) return; int x0 = S(xr) - AR.w[id], by = S(base); u32 ink = P->ink, sign = P->gold;
    for (const ARun *e = AR.e + AR.o[id], *z = AR.e + AR.o[id + 1]; e < z; e++) { const AGl *g = &AR.g[e->g]; int k = e->c; d_spr(&AR.t, g->u, g->v, g->w, g->h, x0 + e->x + g->l, by - e->y - g->t, force ? force : k == 31 ? sign : k && sv.tajwid ? rcol(k) : ink); }
}
/* token a..b dibungkus dari kanan; kembali: jumlah baris. h0..h1 = kata yang disorot */
static int apara(int a, int b, int xr, int y, int w, int endno, int draw, u32 force, int h0, int h1, int maxl) {
    int x = 0, lines = 1, sp = ASP[Z];
    for (int i = a; i < b + (endno >= 0); i++) {
        int id = i < b ? TK[i] : NB[endno], ww = aw(id); if (x && x + ww > w) { x = 0; if (maxl && lines >= maxl) return lines; lines++; }
        if (draw) { int yy = y + (lines - 1) * ALH[Z]; if (i - a >= h0 && i - a <= h1) rrect(xr - x - ww - 2, yy + 3, ww + 4, ALH[Z] - 5, 6, P->sel); arun(id, xr - x, yy + ABASE[Z], i < b ? force : P->gold); }
        x += ww + sp;
    }
    return lines;
}
static int arange_w(int a, int b) { int w = 0; for (int i = a; i <= b; i++) w += aw(TK[i]) + (i < b ? ASP[Z] : 0); return w; }
static void arange(int a, int b, int xr, int base, u32 force) { for (int i = a; i <= b; i++) { arun(TK[i], xr, base, force); xr -= aw(TK[i]) + ASP[Z]; } }

/* ================= status ================= */
enum { HOME, SURAH, JUZ, SEARCH, RESULT, MARKS, GUIDE, GDET, TAJ, SET, READER, MENU, JUMP, ABOUT, SALAT, KIBLAT, KOTA, PANDU, NSCR };
static int stack[16], sp_, dirty, frame; enum { TOP = 1, BOT = 2, ALL = 3 };
#define SCR (stack[sp_])
static u32 held, down, rep; static int rept, t_free; static char toast[64]; static int toast_t;
typedef struct { int sel, sc; } List; static List L[NSCR]; static int gd_id, gd_ex, gd_h, ab_h;
static void push(int s) { if (sp_ < 15) stack[++sp_] = s; t_free = 0; dirty = ALL; }
static void pop(void) { if (sp_) sp_--; t_free = 0; dirty = ALL; }
static void say(const char *s) { snprintf(toast, sizeof toast, "%s", s); toast_t = 100; dirty |= BOT; }
static void ref(char *b, int n, int i) { snprintf(b, n, "%s : %d", S_(SU[AY[i].sura - 1].name), AY[i].no); }

/* ================= pembaca: mushaf mengalir di atas, satu ayat di bawah ================= */
#define HEAD 0xffff
#define BASM 0xfffe
#define AMX 9
#define AWD (TW - 2 * AMX)
#define PENUH (sl.penuh)                                /* mushaf memakai seluruh lebar layar */
#define MW (PENUH ? 640 : TW)                           /* lebar mushaf */
#define AWM (MW - 2 * AMX)
#define PBH 28                                         /* bilah bawah saat layar penuh */
static const int ANF[3] = {7, 6, 4};
#define BRS (PENUH ? ANF[Z] : ANL[Z])                   /* baris per halaman */
typedef struct { u16 it, ay; } Ln; static Ln ln[4096]; static int nln; static u16 aln[288];
static struct { int s, cur, pg, track, moved, sc, tg, h; } R; static int lay_s = -1, lay_z = -1, lay_w;
static struct { int on, paused, s, k, r, hold, away; } pl; static const u8 REPN[5] = {1, 2, 3, 5, 0};
#define LOC(i) ((i) - SU[R.s].first)
#define NPG ((nln + BRS - 1) / BRS)
static int nitem(int i) { return AY[i + 1].tok - AY[i].tok + 1; }        /* kata + nomor ayat */
static int item(int i, int k) { return k < nitem(i) - 1 ? TK[AY[i].tok + k] : NB[AY[i].no]; }
static void layout(void) {
    if (lay_s == R.s && lay_z == Z && lay_w == MW) return; lay_s = R.s; lay_z = Z; lay_w = MW; const Sura *s = &SU[R.s]; int x = 0, sp = ASP[Z]; nln = 0;
    ln[nln++] = (Ln){HEAD, 0}; if (R.s && R.s != 8) ln[nln++] = (Ln){BASM, 0};
    for (int k = 0; k < s->n; k++) { int i = s->first + k, n = nitem(i);
        for (int j = 0; j < n; j++) { int w = aw(item(i, j)), need = w; if (j == n - 2 && w + sp + aw(NB[k + 1]) <= AWM) need += sp + aw(NB[k + 1]);      /* nomor ayat tidak terpisah dari kata terakhir */
            if (!x || x + need > AWM) { if (nln < 4095) ln[nln++] = (Ln){j, k}; x = 0; } if (!j) aln[k] = nln - 1; x += w + sp; } }
    ln[nln] = (Ln){0, s->n};
}
static void setlast(void) { if (R.track && (sv.last != R.cur || !sv.started)) { sv.last = R.cur; sv.started = 1; TOUCH(); } }
static int body(int y, int draw);
static void newcur(int i) { R.cur = i; R.sc = R.tg = 0; R.h = body(0, 0); dirty = ALL; }
static void focus(int i) { newcur(i); int k = LOC(i); R.pg = k ? aln[k] / BRS : 0; setlast(); }
static void load_surah(int s, int aya) { R.s = s; layout(); focus(SU[s].first + aya); }
static void moved(void) { if (++R.moved >= 5) R.track = 1; setlast(); }
static void pl_stop(void);
static void open_reader(int i, int track) { if (pl.on) pl_stop(); R.track = track; R.moved = 0; push(READER); load_surah(AY[i].sura - 1, i - SU[AY[i].sura - 1].first); }
static int in_page(int k) {                            /* apakah ayat k tampak di halaman ini */
    int a = R.pg * BRS, b = a + BRS - 1, e = k + 1 < SU[R.s].n ? aln[k + 1] : nln - 1; return aln[k] <= b && e >= a;
}
static void page(int d) {
    if (d > 0 && R.pg + 1 >= NPG) { if (R.s < 113) { load_surah(R.s + 1, 0); moved(); } else say("Akhir Al-Qur" CH_APOS "an"); return; }
    if (d < 0 && !R.pg) { if (!R.s) return; R.s--; layout(); R.pg = NPG; page(-1); return; }
    R.pg += d; int a = R.pg * BRS, b = a + BRS - 1, n = SU[R.s].n, k = 0; while (k + 1 < n && aln[k + 1] <= a) k++;
    if (aln[k] < a && k + 1 < n && aln[k + 1] <= b) k++; else if (aln[k] == a && ln[a].ay < k && 0) k = ln[a].ay;
    if (SU[R.s].first + k != R.cur) newcur(SU[R.s].first + k); dirty = ALL; moved();
}
static const int TF[3] = {F11, F13, F15}, TL[3] = {17, 19, 23};
#define BH0 28                                         /* tinggi kepala dan bilah tombol panel kanan */
#define TBH 40
#define BVH (SH - BH0 - TBH)
static char q_fold[8][24]; static int q_n, in_hl; static u8 mask[2700];
static const u8 *mkmask(const char *s, int n) {
    static char fb_[2700]; static u16 ix[2700]; int k = 0, skip = 0, any = 0; if (n > 2699) n = 2699; memset(mask, 0, n + 1);
    for (int i = 0; i < n; i++) { u8 c = s[i]; if (c == 1) skip = 1; else if (c == 2) skip = 0; else if (!skip && FO[c]) { if (FO[c] == ' ' && k && fb_[k - 1] == ' ') continue; fb_[k] = FO[c]; ix[k++] = i; } }
    fb_[k] = 0; for (int t = 0; t < q_n; t++) for (char *p = fb_; (p = strstr(p, q_fold[t])); p += strlen(q_fold[t])) { any = 1; int a = ix[p - fb_], b = ix[p - fb_ + strlen(q_fold[t]) - 1]; memset(mask + a, 1, b - a + 1); }
    return any ? mask : 0;
}
static int body(int y, int draw) {
    const Aya *a = &AY[R.cur]; int y0 = y, f = TF[sv.tr], lh = TL[sv.tr]; const int X = 12, W = SW - 28; y += 7;
    if (a->theme) { const char *s = S_(TH[a->theme - 1].name); int n = para(F11B, X + 9, y + 11, W - 9, 14, s, P->gold, draw, 0, 0); if (draw) px_rect(X, y + 1, 3, n * 14 - 1, P->gold); y += n * 14 + 6; }
    if (sv.showlt) y += para(f, X, y + lh * 3 / 4, W, lh, a_lt(R.cur), P->acc, draw, 0, 0) * lh + 4;
    if (sv.showtr) {
        const char *s = a_tr(R.cur); y += para(f, X, y + lh * 3 / 4, W, lh, s, P->ink, draw, draw && in_hl && q_n ? mkmask(s, strlen(s)) : 0, 0) * lh;
        if (sv.shownote) for (int k = a->note; k < AY[R.cur + 1].note; k++) { char b[8]; snprintf(b, sizeof b, "%d", NO[k].n); int nw = tw(F10, b) + 5; y += 5; if (draw) txt(F10, X, y + 9, b, P->gold); y += para(F11, X + nw, y + 11, W - nw, 15, cold(NO[k].off, NO[k].len), P->mute, draw, 0, 0) * 15; }
    }
    if (!sv.showtr && !sv.showlt && draw) txtc(F11, SW / 2, y0 + 50, "Terjemahan disembunyikan di Pengaturan.", P->mute);
    return y + 8 - y0;
}
static void pattern(int x, int y, int w, int h, int a) { px_clip(x, y, w, h); int t = 64 * SC; for (int j = S(y); j < S(y + h); j += t) for (int i = S(x); i < S(x + w); i += t) d_spr(&TP, 0, 0, t, t, i, j, ALPHA(P->hink, a)); px_clip(0, 0, 0, 0); }
static struct { s16 x0, x1; u8 l; int a; } hb[256]; static int nhb;      /* kotak kata di halaman, untuk sentuhan */
static void draw_mushaf(void) {
    nhb = 0; int N = BRS, a = R.pg * N, k0 = LOC(R.cur); const Sura *s = &SU[R.s]; px_rect(0, 0, MW, SH, P->bg);
    for (int pass = 0; pass < 2; pass++) for (int l = a; l < a + N && l < nln; l++) {
        int y = (l - a) * ALH[Z] + 1, base = y + ABASE[Z]; Ln q = ln[l], e = ln[l + 1];
        if (q.it == HEAD) { if (pass) { arun(s->run, MW - 20, y + ALH[Z] / 2 + ABASE[Z] / 4 + 1, P->hink); char b[48]; txtw(F16B, 18, y + ALH[Z] / 2 + 1, MW - 48 - aw(s->run), S_(s->name), P->hink); snprintf(b, sizeof b, "%s " CH_DOT " %d ayat", s->place ? "Madaniyah" : "Makkiyah", s->n); txt(F10, 18, y + ALH[Z] / 2 + 14, b, P->hmute); }
            else { rrect(4, y + 3, MW - 8, ALH[Z] - 6, 8, P->h1); pattern(8, y + 3, MW - 16, ALH[Z] - 6, 20); } continue; }
        if (q.it == BASM) { if (pass) { int w = arange_w(AY[0].tok, AY[1].tok - 1); arange(AY[0].tok, AY[1].tok - 1, MW / 2 + w / 2, base, P->acc); } continue; }
        int n = 0, w = 0, i = s->first + q.ay, j = q.it; while (LOC(i) < e.ay || (LOC(i) == e.ay && LOC(i) < s->n && j < e.it)) { w += aw(item(i, j)); n++; if (++j >= nitem(i)) j = 0, i++; }
        int free_ = AWM - w - (n - 1) * ASP[Z], just = n > 1 && l + 1 < nln && free_ < AWM * 2 / 5, x = free_ < 0 ? MW - AMX - free_ / 2 : MW - AMX, c = 0; i = s->first + q.ay; j = q.it; int hx = -1, hend = 0;
        for (int m = 0; m < n; m++) {
            int id = item(i, j), num = j == nitem(i) - 1, wd = aw(id), nx = x - wd - ASP[Z]; if (just) { c += free_; nx -= c / (n - 1); c %= n - 1; }
            if (!pass && nhb < 256) { hb[nhb].x0 = x - wd - ASP[Z] / 2; hb[nhb].x1 = x + ASP[Z] / 2; hb[nhb].l = l - a; hb[nhb++].a = i; }
            if (pass) arun(id, x, base, num ? P->gold : 0); else if (LOC(i) == k0) { if (hx < 0) hx = x; hend = x - wd; }
            x = nx; if (++j >= nitem(i)) j = 0, i++;
        }
        if (!pass && hx >= 0) rrect(hend - 4, y + 1, hx - hend + 8, ALH[Z] - 2, 8, P->sel);
    }
    int py = PENUH ? SH - PBH : SH - 2; px_rect(0, py, MW, 2, P->line); int p = MW * AY[R.cur].no / s->n; px_rect(MW - p, py, p, 2, P->gold);
}
/* ---- murotal ---- */
static void pl_stop(void) { if (pl.on) { aud_stop(); pl.on = 0; dirty |= BOT; } }
static void pl_play(int k) {
    if (!pl.on || pl.s != R.s) { if (!aud_open(R.s, SU[R.s].n)) { pl_stop(); say(aud_why()); return; } }
    pl.on = 1; pl.s = R.s; pl.k = k; pl.r = pl.paused = pl.hold = pl.away = 0; aud_play(k + 1); aud_pause(0); dirty = ALL;
}
static void pl_from(int k) { pl_play(k == 0 && R.s != 0 && R.s != 8 ? -1 : k); }
static void pl_toggle(void) { int k = LOC(R.cur); if (!pl.on || pl.s != R.s) pl_from(k); else if (pl.paused && pl.k >= 0 && pl.k != k) pl_play(k); else { pl.paused = !pl.paused; aud_pause(pl.paused); } dirty |= BOT; }
static void pl_tick(void) {
    if (!pl.on) return; if (SCR != READER) { if (!pl.away) { pl.away = 1; aud_pause(1); } return; }
    if (pl.s != R.s) { pl_stop(); return; } if (pl.away) { pl.away = 0; aud_pause(pl.paused); } if (pl.paused) return;
    int f = SU[R.s].first, n = SU[R.s].n;
    if (!aud_busy()) {
        if (pl.k >= 0 && (!REPN[sv.rep] || ++pl.r < REPN[sv.rep])) { aud_play(pl.k + 1); return; }
        if (pl.k + 1 < n) { pl.k++; pl.r = pl.hold = 0; aud_play(pl.k + 1); if (R.cur != f + pl.k) { int pg = R.pg; newcur(f + pl.k); R.pg = in_page(pl.k) && aln[pl.k] / BRS == pg ? pg : pl.k ? aln[pl.k] / BRS : 0; moved(); } dirty = ALL; }
        else if (R.s < 113 && aud_open(R.s + 1, SU[R.s + 1].n)) { load_surah(R.s + 1, 0); moved(); pl.s = -1; pl_from(0); }
        else pl_stop();
        return;
    }
    if (!pl.hold && pl.k >= 0 && frame % 15 == 0) {    /* ayat panjang: halaman mengikuti perkiraan baris yang dibaca */
        int l0 = aln[pl.k], l1 = pl.k + 1 < n ? aln[pl.k + 1] : nln - 1, l = l0 + aud_pm() * (l1 - l0 + 1) / 1000, pg = minv(l, l1) / BRS; if (pg > R.pg) { R.pg = pg; dirty |= TOP; }
    }
}
static void toggle_bm(int i) {
    int k = bm_find(i); if (k >= 0) { memmove(sv.bm + k, sv.bm + k + 1, (sv.nbm - k - 1) * 2); sv.nbm--; say("Penanda dihapus"); }
    else if (sv.nbm >= MAXBM) { say("Penanda penuh (maksimal 199)"); return; } else { memmove(sv.bm + 1, sv.bm, sv.nbm * 2); sv.bm[0] = i; sv.nbm++; say("Penanda disimpan"); }
    TOUCH(); app_flush();
}
static void step(int d) {                              /* gulir terjemahan yang panjang dulu, baru pindah ayat */
    int k = LOC(R.cur), m = maxv(0, R.h - BVH); dirty = ALL; pl.hold = 0; if (PENUH) R.tg = d > 0 ? m : 0;
    if (d > 0 && R.tg < m) { R.tg = minv(m, R.tg + BVH - 34); return; } if (d < 0 && R.tg > 0) { R.tg = maxv(0, R.tg - BVH + 34); return; }
    if (d > 0) { if (k + 1 < SU[R.s].n) focus(R.cur + 1); else if (R.s < 113) load_surah(R.s + 1, 0); else return; } else { if (k) focus(R.cur - 1); else if (R.s) load_surah(R.s - 1, SU[R.s - 1].n - 1); else return; }
    moved();
}

/* ================= pencarian ================= */
typedef struct { u8 kind; u16 idx; } Hit; static Hit hits[NA + 200]; static int nhit, full; static char qb[2][32]; static int ql[2], smode, kx, ky = 1;      /* 0 surah, 1 ayat, 2 juz, 3 ayat via Latin */
#define qs qb[smode]                                   /* smode 0 = cari Al-Qur'an, 1 = cari kota */
#define qlen ql[smode]
static const char *KB[4] = {"1234567890", "qwertyuiop", "asdfghjkl:", "zxcvbnm\x1e\x1f\x1d"};
static void loose(const char *s, char *o, int max) {   /* samakan ragam ejaan nama surah */
    int n = 0; char p = 0;
    for (; *s && n < max - 1; s++) {
        char c = *s, d = s[1];
        if (c == ' ') { p = 0; continue; }
        if (c == 'q') c = 'k'; if (c == 'v') c = 'f'; if (c == 'z') c = 's';
        if (c == 'd' && d == 'z') { c = 's'; s++; } else if ((c == 's' || c == 't') && (d == 'h' || d == 'y' || d == 's')) { c = c == 't' && d == 'h' ? 't' : 's'; s++; }
        else if ((c == 'k' || c == 'd' || c == 'g') && d == 'h') { s++; }
        if (c == 'o') c = 'u'; if (c == 'e') c = 'i';
        if (c != p) o[n++] = c; p = c;
    }
    o[n] = 0;
}
static int name_hit(int s, const char *lq, int pass) {
    char k[160]; const char *p = S_(SU[s].key), *m; loose(p, k, sizeof k); m = strstr(k, lq);
    int early = m && m - k <= 3; return pass == 0 ? early : m && !early;
}
static void addhit(int k, int i) { if (nhit < NA + 200) { hits[nhit].kind = k; hits[nhit++].idx = i; } }
static u8 sb[16384 + 4096]; static u8 st_[NA];
static void scan(u32 off, u32 len, int lat, const char *f) {      /* baca teks lipat berurutan dari kartu */
    u32 have = 0; int i = 0; memset(st_, 0, NA);
    while ((len || have) && i < NA) {
        int n = minv(len, 16384); if (n && plat_read(off, sb + have, n) != n) { rderr = 1; return; } off += n; len -= n; have += n; const char *p = (char *)sb, *e = p + have;
        while (i < NA) { const char *z = memchr(p, 0, e - p); if (!z) break;
            if (lat) st_[i] = strstr(p, f) ? 2 : 0; else { int ok = 1; for (int j = 0; j < q_n && ok; j++) ok = strstr(p, q_fold[j]) != 0; if (ok) { const char *m = strstr(p, f); st_[i] = m && (m == p || m[-1] == ' ') ? 2 : 1; } }
            i++; p = z + 1; }
        have = e - p; if (have > 4096 || !n) return; memmove(sb, p, have);
    }
}
static void search(int deep) {
    nhit = q_n = 0; full = deep; L[RESULT].sel = L[RESULT].sc = 0; char f[40], *tk[8], raw[40]; int n = 0, k = 0;
    for (int i = 0; i < qlen; i++) { u8 c = FO[(u8)qs[i]]; if (!c) continue; if (c == ' ' && (!k || f[k - 1] == ' ')) continue; f[k++] = c; }
    while (k && f[k - 1] == ' ') k--; f[k] = 0; strcpy(raw, f);
    if (!k) { static const u16 pop_[][2] = {{2, 255}, {36, 0}, {67, 0}, {18, 0}, {56, 0}, {55, 0}, {2, 286}, {59, 22}}; for (int i = 0; i < 8; i++) { int s = pop_[i][0] - 1; if (pop_[i][1]) addhit(1, SU[s].first + pop_[i][1] - 1); else addhit(0, s); } return; }
    for (char *p = strtok(raw, " "); p && n < 8; p = strtok(0, " ")) tk[n++] = p;
    int num = 0, isnum[8]; for (int i = 0; i < n; i++) { isnum[i] = strspn(tk[i], "0123456789") == strlen(tk[i]); num += isnum[i]; }
    if (n && isnum[0]) { int a = atoi(tk[0]); if (a >= 1 && a <= 114) { if (n >= 2 && isnum[1]) { int b = atoi(tk[1]); if (b >= 1 && b <= SU[a - 1].n) addhit(1, SU[a - 1].first + b - 1); } else if (n == 1) { addhit(0, a - 1); if (a <= 30) addhit(2, a - 1); } } }
    else if (n == 2 && !strcmp(tk[0], "juz") && isnum[1]) { int a = atoi(tk[1]); if (a >= 1 && a <= 30) addhit(2, a - 1); }
    else {
        char nm[48] = "", lq[48]; int nn = num && isnum[n - 1] ? n - 1 : n, s0 = nn > 1 && (!strcmp(tk[0], "surat") || !strcmp(tk[0], "surah") || !strcmp(tk[0], "qs")); for (int i = s0; i < nn; i++) strcat(nm, tk[i]); loose(nm, lq, sizeof lq);
        if (strlen(lq) >= 2) for (int p = 0, c = 0; p < 2; p++) for (int s = 0; s < 114 && c < 8; s++) if (name_hit(s, lq, p)) { if (nn < n) { int b = atoi(tk[n - 1]); if (b >= 1 && b <= SU[s].n) { addhit(1, SU[s].first + b - 1); c++; } } else { addhit(0, s); c++; } }
    }
    if (deep && k >= 3 && num < n) {
        for (int i = 0; i < n; i++) if (strlen(tk[i]) >= 2 || n == 1) snprintf(q_fold[q_n++], 24, "%s", tk[i]);
        int nav = nhit; static char lf[48]; loose(f, lf, sizeof lf);
        for (int lat = 0; lat < 2 && nhit == nav; lat++) { if (lat) { q_n = 0; if (!*lf) break; } scan(lat ? o_sltf : o_strf, lat ? n_sltf : n_strf, lat, lat ? lf : f); for (int w = 2; w; w--) for (int i = 0; i < NA; i++) if (st_[i] == w) addhit(lat ? 3 : 1, i); }
    }
}

/* ================= komponen ================= */
static int keycap(int x, int y, const char *k) { int w = maxv(15, tw(F10, k) + 8); rrect(x, y, w, 15, 6, P->line); txtc(F10, x + w / 2, y + 11, k, P->acc); return x + w + 5; }
typedef struct { const char *k, *t; } Hint;
static void hints(const Hint *h, int n) { int w = 0; for (int i = 0; i < n; i++) w += maxv(15, tw(F10, h[i].k) + 8) + 5 + tw(F10, h[i].t) + 12; int x = maxv(6, (TW - w + 12) / 2); for (int i = 0; i < n; i++) x = txt(F10, keycap(x, SH - 19, h[i].k), SH - 8, h[i].t, P->mute) + 12; }
#define HINTS(...) do { static const Hint h_[] = {__VA_ARGS__}; hints(h_, sizeof h_ / sizeof *h_); } while (0)
static void header(const char *t, const char *r) { px_rect(0, 0, SW, BH0, P->bg); icon(IC_LEFT, 9, 8, P->acc); int w = r ? tw(F11, r) + 8 : 0; txtw(F13B, 26, 19, SW - 38 - w, t, P->ink); if (r) txtr(F11, SW - 12, 19, r, P->mute); px_rect(0, BH0 - 1, SW, 1, P->line); }
#define LVH (SH - BH0)
static int ltop(int s) { return s == SALAT ? BH0 + 18 : BH0; }
static int lvh(int s) { return SH - ltop(s) - (s == SALAT || s == KOTA ? TBH : 0); }
static int hari_bln, nkf;
static void bar(int y, int vh, int sc, int tot) { if (tot <= vh) return; int h = maxv(14, vh * vh / tot); rrect(SW - 4, y + (vh - h) * clampi(sc, 0, tot - vh) / (tot - vh), 3, h, 2, ALPHA(P->acc, 140)); }
static int guide_y[N_GUIDE + 1];
static void lsize(int s, int *n, int *rh) {            /* isi dan tinggi baris tiap daftar */
    *n = 0; *rh = 34; switch (s) { case SURAH: *n = 114; break; case JUZ: *n = 30; break; case RESULT: *n = nhit; *rh = 42; break; case MARKS: *n = sv.nbm; *rh = 42; break; case TAJ: finds(R.cur); *n = fi_n; break; case SET: *n = 12; *rh = 27; break; case MENU: *n = 9; *rh = 36; break; case SALAT: *n = hari_bln; *rh = 20; break; case KOTA: *n = nkf; *rh = 34; break; case GUIDE: *n = N_GUIDE; *rh = 32; }
}
static int ltotal(int s) { if (s == GUIDE) return guide_y[N_GUIDE]; if (s == GDET) return gd_h; if (s == ABOUT) return ab_h; int n, rh; lsize(s, &n, &rh); return n * rh; }
static int rowy(int s, int i) { int n, rh; lsize(s, &n, &rh); return ltop(s) + (s == GUIDE ? guide_y[i] : i * rh) - L[s].sc; }
static void nav(int s) {                               /* tombol untuk daftar */
    int n, rh; lsize(s, &n, &rh); List *l = &L[s]; int o = l->sel, pg = maxv(1, lvh(s) / rh - 1); if (!n) { l->sel = 0; return; }
    if (rep & K_DOWN) l->sel = l->sel + 1 < n ? l->sel + 1 : (down & K_DOWN) ? 0 : l->sel; if (rep & K_UP) l->sel = l->sel ? l->sel - 1 : (down & K_UP) ? n - 1 : 0;
    if (s != SET && s != MENU && s != SALAT) { if (rep & (K_R | K_RIGHT)) l->sel = minv(n - 1, l->sel + pg); if (rep & (K_L | K_LEFT)) l->sel = maxv(0, l->sel - pg); }
    if (l->sel >= n) l->sel = n - 1; if (o != l->sel) { dirty = ALL; t_free = 0; }
    if (!t_free) { int t = clampi((s == GUIDE ? guide_y[l->sel] : l->sel * rh) - (lvh(s) - rh) / 2, 0, maxv(0, ltotal(s) - lvh(s))); if (t != l->sc) { int d = t - l->sc; l->sc += abs(d) < 4 ? d : abs(d) > 700 ? d : d / 3; dirty |= BOT; } }
}
static int rowvis(int y, int rh) { return y + rh > BH0 && y < SH; }
static void selbox(int y, int rh) { rrect(4, y + 1, SW - 12, rh - 2, 8, P->sel); }
static void badge(int x, int y, int n, int se) { char b[8]; snprintf(b, sizeof b, "%d", n); icon(IC_STAR, x, y, se ? P->acc : ALPHA(P->gold, 170)); txtc(F10, x + 15, y + 19, b, P->ink); }
static const char *LN[] = {"", "alif", "ba", "ta", CH_TS "a", "jim", CH_HH "a", "kha", "dal", CH_ZH "al", "ra", "zai", "sin", "syin", CH_SS "ad", CH_DD "ad", CH_TT "a", CH_ZZ "a", CH_AIN "ain", "gain", "fa", "qaf", "kaf", "lam", "mim", "nun", "ha", "wau", "ya", "hamzah", "ta marbu" CH_TT "ah"};
static void reason(const Find *f, char *b, int n) {
    const char *t = f->tgt < 31 ? LN[f->tgt] : "", *g = f->trig < 31 ? LN[f->trig] : "", *k = f->kind ? "Tanwin" : "Nun sukun";
    switch (f->rule) {
    case R_IZHAR: case R_IDGHAM_BIGHUNNAH: case R_IDGHAM_BILAGHUNNAH: case R_IQLAB: case R_IKHFA: snprintf(b, n, "%s bertemu %s", k, t); break;
    case R_IKHFA_SYAFAWI: case R_IDGHAM_MIMI: case R_IZHAR_SYAFAWI: snprintf(b, n, "Mim sukun bertemu %s", t); break;
    case R_GHUNNAH: snprintf(b, n, "%s bertasydid", f->tgt == 25 ? "Nun" : "Mim"); break;
    case R_QALQALAH_SUGRA: snprintf(b, n, "Huruf %s sukun", g); break;
    case R_QALQALAH_KUBRA: snprintf(b, n, "Huruf %s di akhir ayat, saat berhenti", g); break;
    case R_MAD_WAJIB: snprintf(b, n, "Mad bertemu hamzah dalam satu kata"); break;
    case R_MAD_JAIZ: snprintf(b, n, "Mad bertemu hamzah di kata berikutnya"); break;
    case R_MAD_LAZIM: snprintf(b, n, f->tgt == 99 ? "Huruf pembuka surah, 6 harakat" : "Mad bertemu huruf bertasydid atau sukun"); break;
    case R_MAD_ARID: snprintf(b, n, "Mad sebelum huruf %s yang diwaqafkan", t); break;
    case R_MAD_LIN: snprintf(b, n, "%s sukun sesudah fathah, saat berhenti", f->trig == 27 ? "Wau" : "Ya"); break;
    case R_MAD_IWAD: snprintf(b, n, "Tanwin fathah di akhir ayat, saat berhenti"); break;
    case R_IDGHAM_LAIN: snprintf(b, n, "%s: %s bertemu %s", f->trig == f->tgt ? "Mutama" CH_TS "ilain" : (f->trig == 23 && f->tgt == 10) || f->trig == 21 ? "Mutaqaribain" : "Mutajanisain", g, t); break;
    case R_SYAMSIYAH: case R_QAMARIYAH: snprintf(b, n, "Alif lam bertemu %s", t); break;
    case R_NUN_WIQAYAH: snprintf(b, n, "Tanwin bertemu alif wasal"); break;
    case R_SAJDAH: snprintf(b, n, "Ayat sajdah"); break;
    default: snprintf(b, n, "Bacaan khusus riwayat Hafs");
    }
}
static int guide_of(int rule) { for (int i = 0; i < N_GUIDE; i++) if (GU[i].rule == rule) return i; return 0; }
/* ayat di layar atas sebagai pratinjau */
static void top_aya(int a, int w0, int w1) {
    char b[48]; const Aya *A = &AY[a]; ref(b, sizeof b, a); txt(F13B, 12, 19, b, P->acc); snprintf(b, sizeof b, "Juz %d " CH_DOT " Hal %d", A->juz, A->page); txtr(F11, TW - 12, 19, b, P->mute); px_rect(0, 27, TW, 1, P->line);
    int t = A->tok, e = AY[a + 1].tok, ml = (SH - 52) / ALH[Z], nl; if (w0 > 0) for (; w0 >= 0; ) {      /* mulai dari baris yang memuat kata yang disorot */
        int s = t, x = 0, line = 0, lw = 0; for (int i = t; i <= t + w1 && i < e; i++) { int w = aw(TK[i]); if (x && x + w > AWD) { line++; x = 0; } if (!x && line - lw >= ml - 1) { s = i; break; } x += w + ASP[Z]; } if (s == t) break; w0 -= s - t; w1 -= s - t; t = s; if (w0 <= 0) break; }
    nl = apara(t, e, TW - AMX, 30, AWD, A->no, 0, 0, -1, -1, ml); int y = 30 + (nl < ml ? (ml - nl) * ALH[Z] / 3 : 0); apara(t, e, TW - AMX, y, AWD, A->no, 1, 0, w0, w1, ml);
}
static void hero(void) { px_grad(0, 0, TW, SH, P->h1, P->h2); pattern(0, 0, TW, SH, 16); }

/* ================= panel kiri ================= */
/* ================= jadwal salat dan kiblat ================= */
static const char *WN[W_N] = {"Imsak", "Subuh", "Terbit", "Duha", "Zuhur", "Asar", "Magrib", "Isya"}, *HR[7] = {"Senin", "Selasa", "Rabu", "Kamis", "Jumat", "Sabtu", "Minggu"};
static const char *BL[12] = {"Januari", "Februari", "Maret", "April", "Mei", "Juni", "Juli", "Agustus", "September", "Oktober", "November", "Desember"};
static const char *zona(int z) { return z == 7 ? "WIB" : z == 8 ? "WITA" : "WIT"; }
static struct { long jd; int menit, det, w[W_N], esok, beda; s64 utc; } J;      /* hari ini di kota terpilih; menit sejak 00.00 */
static struct { int y, m, k, t[31][W_N]; } bln = {.k = -1};                    /* tabel sebulan */
#define KLA (KO[kt].lat / 1e5)
#define KLO (KO[kt].lon / 1e5)
static void hisab(long jd, int k, int *o) { int y, m, d; jd_tgl(jd, &y, &m, &d); waktu_salat(y, m, d, KO[k].lat / 1e5, KO[k].lon / 1e5, KO[k].tz, KO[k].elv, o); }
static void jam(char *b, int m) { m = (m % 1440 + 1440) % 1440; sprintf(b, "%02d.%02d", m / 60, m % 60); }
static void bulan(int y, int m) {
    if (bln.y == y && bln.m == m && bln.k == kt) return; bln.y = y; bln.m = m; bln.k = kt; long a = hari_jd(y, m, 1); hari_bln = hari_jd(m == 12 ? y + 1 : y, m == 12 ? 1 : m + 1, 1) - a;
    for (int i = 0; i < hari_bln; i++) hisab(a + i, kt, bln.t[i]); if (L[SALAT].sel >= hari_bln) L[SALAT].sel = hari_bln - 1;
}
static int berikut(int *mnt) {                             /* salat berikutnya dan waktunya (bisa lewat 24.00) */
    static const u8 S5[5] = {W_SUBUH, W_ZUHUR, W_ASAR, W_MAGRIB, W_ISYA}; for (int i = 0; i < 5; i++) if (J.w[S5[i]] > J.menit) { *mnt = J.w[S5[i]]; return S5[i]; } *mnt = J.esok + 1440; return W_SUBUH;
}
static void lagi(char *b, int d) { if (d >= 60) d % 60 ? sprintf(b, "%d jam %d menit lagi", d / 60, d % 60) : sprintf(b, "%d jam lagi", d / 60); else sprintf(b, "%d menit lagi", d); }
static void jam_tick(void) {                               /* sekali tiap bingkai */
    static int km = -1, kk = -2; static long kj; int z = 0; s64 t = plat_now(&z); if (kt < 0) { if (kk != -1) { kk = -1; dirty = ALL; } return; } J.utc = t; J.beda = z - KO[kt].tz * 60; t += (sl.jam ? z : KO[kt].tz * 60) * 60;
    long jd = (long)(t / 86400) + 2440588; int d = t % 86400; J.det = d % 60; J.menit = d / 60; if (jd != J.jd || kk != kt) { J.jd = jd; int o[W_N]; hisab(jd, kt, J.w); hisab(jd + 1, kt, o); J.esok = o[W_SUBUH]; }
    if (J.menit == km && jd == kj && kk == kt) return; if (kk == kt && jd == kj && J.menit == km + 1) for (int i = 0; i < W_N; i++) if (i != W_TERBIT && i != W_DUHA && i != W_IMSAK && J.w[i] == J.menit) { char b[48]; snprintf(b, sizeof b, "Masuk waktu %s", WN[i]); say(b); toast_t = 900; }
    km = J.menit; kj = jd; kk = kt; dirty = ALL;
}
static void ke_hari_ini(void) { int y, m, d; jd_tgl(J.jd, &y, &m, &d); bulan(y, m); L[SALAT].sel = d - 1; t_free = 0; dirty = ALL; }
static void ganti_bulan(int d) { int m = bln.m + d, y = bln.y; if (!m) m = 12, y--; if (m > 12) m = 1, y++; bulan(y, m); t_free = 0; dirty = ALL; }
static void tanggal(char *b, long jd) { int y, m, d; jd_tgl(jd, &y, &m, &d); sprintf(b, "%s, %d %s %d", HR[jd % 7], d, BL[m - 1], y); }
/* ---- pilih kota ---- */
static u16 kf[N_KOTA];
static void saring(void) {
    char f[40], *tk[8]; int n = 0, k = 0; for (int i = 0; i < ql[1]; i++) f[k++] = FO[(u8)qb[1][i]] ? FO[(u8)qb[1][i]] : ' '; f[k] = 0; for (char *p = strtok(f, " "); p && n < 8; p = strtok(0, " ")) tk[n++] = p;
    nkf = 0; for (int i = 0; i < N_KOTA; i++) { int ok = 1; for (int j = 0; j < n && ok; j++) { const char *q = S_(KO[i].key), *m = q; ok = 0; while ((m = strstr(m, tk[j]))) { if (m == q || m[-1] == ' ') { ok = 1; break; } m++; } } if (ok) kf[nkf++] = i; }
    L[KOTA] = (List){0, 0}; if (!n) for (int i = 0; i < nkf; i++) if (kf[i] == kt) L[KOTA].sel = i;
}
static void set_kota(int k) { kt = k; sl.kode = KO[k].kode; sl_simpan(); bln.k = -1; J.jd = 0; jam_tick(); }
#define PX(lo) (8 + ((lo) / 1e5 - 94.6) * 368 / 46.8)
#define PY(la) (64 + (6.6 - (la) / 1e5) * 368 / 46.8)
static int kota_dekat(int x, int y) { int b = -1; double bd = 200; for (int i = 0; i < nkf; i++) { double a = PX(KO[kf[i]].lon) - x, c = PY(KO[kf[i]].lat) - y, d = a * a + c * c; if (d < bd) bd = d, b = i; } return b; }
static void lima(const int *w, int x, int y, int lebar, int mark, u32 c, u32 cm) {      /* lima waktu berjajar */
    static const u8 S5[5] = {W_SUBUH, W_ZUHUR, W_ASAR, W_MAGRIB, W_ISYA}; char b[16]; for (int i = 0; i < 5; i++) { int cx = x + lebar * (2 * i + 1) / 10; int on = S5[i] == mark; jam(b, w[S5[i]]); txtc(on ? F11B : F11, cx, y, WN[S5[i]], on ? c : cm); txtc(on ? F16B : F15, cx, y + 20, b, c); }
}
/* ---- kiblat ---- */
static struct { int on, ep; s64 t; double h0, y0, h; } K_;       /* kunci arah: h = arah sisi atas konsol, derajat dari utara */
static double sudut(double d) { d = fmod(d, 360); return d > 180 ? d - 360 : d <= -180 ? d + 360 : d; }
static void surya_kini(double *az, double *al) { matahari((double)J.utc / 86400 + 2440587.5, KLA, KLO, az, al); }
static void kunci(int pakai_matahari) {
    double y, az = 0, al = 0; int ep; surya_kini(&az, &al); if (pakai_matahari && al < 1) { say("Matahari sedang di bawah ufuk"); return; } if (!(ep = plat_yaw(&y))) { say("Perlu mode genggam dengan Joy-Con"); return; }
    K_.on = 1; K_.ep = ep; K_.t = J.utc; K_.y0 = y; K_.h0 = K_.h = pakai_matahari ? az : 0; say(pakai_matahari ? "Terkunci ke matahari" : "Terkunci ke utara"); dirty = ALL;
}
#define LAMA (K_.on && llabs((long long)(J.utc - K_.t)) >= 180)      /* sensor bergeser perlahan: sarankan kunci ulang */
static void kiblat_tick(void) {                             /* kunci berlaku di semua layar selama aplikasi terbuka */
    static int lm; if (!K_.on) return; double y; if (plat_yaw(&y) != K_.ep) { K_.on = 0; dirty = ALL; if (SCR == KIBLAT) say("Kunci lepas, kunci ulang arahnya"); return; }
    if (LAMA != lm) { lm = LAMA; dirty = ALL; } double h = K_.h0 + y - K_.y0; if (SCR == KIBLAT && fabs(h - K_.h) > .15) { K_.h = h; dirty |= TOP; }
}
static int bayang[2]; static long by_jd; static int by_k = -1;
static void cari_bayang(void) {                             /* menit saat matahari searah kiblat [0] dan berlawanan [1], bila ada hari ini */
    if (by_jd == J.jd && by_k == kt) return; by_jd = J.jd; by_k = kt; bayang[0] = bayang[1] = -1; double q = kiblat(KLA, KLO), a, al, p[2] = {0, 0}; for (int m = 0; m < 1440; m++) { matahari(J.jd - .5 + (m / 60. - KO[kt].tz) / 24, KLA, KLO, &a, &al); for (int i = 0; i < 2; i++) { double d = sudut(a - q - 180 * i); if (m && al > 4 && fabs(d) < 90 && d * p[i] <= 0 && fabs(p[i]) < 90) bayang[i] = m; p[i] = d; } }
}
static void panah(double cx, double cy, double a, double r0, double r1, double w, u32 c) { double s = sin(a * M_PI / 180), k = cos(a * M_PI / 180); float p[8] = {(cx + s * r1) * SC, (cy - k * r1) * SC, (cx + k * w) * SC, (cy + s * w) * SC, (cx + s * r0) * SC, (cy - k * r0) * SC, (cx - k * w) * SC, (cy - s * w) * SC}; d_poly(p, 4, c); }
static void garis(double cx, double cy, double a, double r0, double r1, double w, u32 c) { double s = sin(a * M_PI / 180), k = cos(a * M_PI / 180); w /= 2; float p[8] = {(cx + s * r1 + k * w) * SC, (cy - k * r1 + s * w) * SC, (cx + s * r0 + k * w) * SC, (cy - k * r0 + s * w) * SC, (cx + s * r0 - k * w) * SC, (cy - k * r0 - s * w) * SC, (cx + s * r1 - k * w) * SC, (cy - k * r1 - s * w) * SC}; d_poly(p, 4, c); }
static void ikon_di(int ic, double cx, double cy, double a, double r, u32 bg, u32 c) { double x = cx + sin(a * M_PI / 180) * r, y = cy - cos(a * M_PI / 180) * r; d_ring(x * SC, y * SC, 0, 15 * SC, bg); const u16 *q = IC_RECT[ic]; d_spr(&TI, q[0], q[1], q[2], q[3], (int)(x * SC) - q[2] / 2, (int)(y * SC) - q[3] / 2, c); }
static void komas(char *b, double v) { int t = (int)lround(v * 10); sprintf(b, "%d,%d", t / 10, abs(t % 10)); }
static void draw_kompas(void) {
    char b[80], c[24]; double q = kiblat(KLA, KLO), rot = K_.on ? -K_.h : 0, az, al, d = sudut(q + rot); surya_kini(&az, &al); int pas = K_.on && fabs(d) < 3; const double cx = TW / 2, cy = 172, R = 126; u32 a = pas ? P->gold : P->acc;
    txt(F13B, 12, 19, S_(KO[kt].name), P->acc); snprintf(b, sizeof b, "%s", S_(KO[kt].prov)); txtr(F11, TW - 12, 19, b, P->mute); px_rect(0, 27, TW, 1, P->line);
    d_ring(cx * SC, cy * SC, 0, R * SC, P->card); d_ring(cx * SC, cy * SC, (R - (pas ? 4 : 2)) * SC, R * SC, pas ? P->gold : P->line);
    for (int i = 0; i < 72; i++) garis(cx, cy, i * 5 + rot, R - (i % 18 ? i % 6 ? 9 : 13 : 16), R - 5, i % 6 ? .8 : 1.6, i % 6 ? P->line : P->mute);
    static const char *MT[4] = {"U", "T", "S", "B"}; for (int i = 0; i < 4; i++) { double t = (i * 90 + rot) * M_PI / 180; int x = (int)lround(cx + sin(t) * (R - 28)), y = (int)lround(cy - cos(t) * (R - 28)); txtc(F16B, x, y + 6, MT[i], i ? P->mute : P->ink); }
    panah(cx, cy, q + rot + 180, 0, 62, 7, P->line); panah(cx, cy, q + rot, 0, R - 20, 10, a); d_ring(cx * SC, cy * SC, 0, 6 * SC, P->card); d_ring(cx * SC, cy * SC, 0, 3.4f * SC, a);
    if (al > 0) ikon_di(IC_SUN, cx, cy, az + rot, R, P->bg, P->gold); ikon_di(IC_KABAH, cx, cy, q + rot, R, P->bg, a);
    if (K_.on) { float t[6] = {(cx - 7) * SC, 33 * SC, (cx + 7) * SC, 33 * SC, cx * SC, 43 * SC}; if (fabs(d) > 9) d_poly(t, 3, P->ink); }
    komas(c, q); snprintf(b, sizeof b, "%s\260", c); int w = tw(F24B, c) + 9; txt(F24B, TW / 2 - w / 2, 337, c, P->ink); d_ring((TW / 2 - w / 2 + tw(F24B, c) + 5) * SC, 322 * SC, 2.6f * SC, 4.2f * SC, P->ink);
    if (pas) snprintf(b, sizeof b, "Menghadap kiblat"); else if (K_.on) snprintf(b, sizeof b, "Putar konsol %d derajat ke %s", (int)lround(fabs(d)), d > 0 ? "kanan" : "kiri"); else { komas(c, q - 270); snprintf(b, sizeof b, "%s derajat dari barat ke utara", c); } txtc(F13B, TW / 2, 354, b, pas ? P->gold : P->mute);
}
static int kbtn(int i) { return SH - 92 + i * 44; }          /* dua tombol di panel kiblat */
static void draw_kiblat(void) {
    char b[200], c[24]; double q = kiblat(KLA, KLO), az, al; surya_kini(&az, &al); cari_bayang(); komas(c, q); int y = BH0 + 8, W = SW - 28, X = 12;
#define KP(f, lh, col) y += para(f, X, y + lh * 3 / 4, W, lh, b, col, 1, 0, 0) * lh
    snprintf(b, sizeof b, "%s derajat dari utara sejati. Jarak ke Ka" CH_APOS "bah %d km.", c, (int)lround(jarak_kabah(KLA, KLO))); KP(F11, 16, P->ink); y += 6;
    snprintf(b, sizeof b, "Dengan matahari"); KP(F13B, 19, P->acc);
    if (al > 2) { double d = sudut(q - az); snprintf(b, sizeof b, "Hadapkan badan ke arah matahari, lalu putar %d derajat ke %s.", (int)lround(fabs(d)), d > 0 ? "kanan" : "kiri"); } else snprintf(b, sizeof b, "Matahari sedang di bawah ufuk."); KP(F11, 16, P->ink);
    if (bayang[1] >= 0) { jam(c, bayang[1]); snprintf(b, sizeof b, "Pukul %s: bayangan benda tegak jatuh ke arah kiblat.", c); y += 3; KP(F11, 16, P->ink); } if (bayang[0] >= 0) { jam(c, bayang[0]); snprintf(b, sizeof b, "Pukul %s: matahari tepat di arah kiblat.", c); y += 3; KP(F11, 16, P->ink); } y += 6;
    snprintf(b, sizeof b, "Dengan memutar konsol"); KP(F13B, 19, P->acc);
    if (K_.on) snprintf(b, sizeof b, "%s", LAMA ? "Sudah beberapa menit sejak dikunci. Kunci ulang supaya tetap teliti." : "Putar konsol mendatar sampai lambang Ka" CH_APOS "bah berada di atas. Tekan Y untuk melepas kunci."); else snprintf(b, sizeof b, "Kunci arah sekali di awal, lalu jarum mengikuti putaran konsol. Tekan Y untuk panduan bergambar."); KP(F11, 16, LAMA ? P->gold : P->ink);
#ifdef HOST
    if (y > kbtn(0) + 2) printf("teks kiblat kepanjangan %d\n", y);
#endif
    for (int i = 0; i < 2; i++) { int yy = kbtn(i), on = i || al >= 1; rrect(10, yy, SW - 20, 38, 11, i ? P->card : on ? P->acc : P->sel); u32 k = i ? P->ink : on ? P->onacc : P->mute; icon(i ? IC_KIBLAT : IC_SUN, 22, yy + 8, k); txt(F13B, 54, yy + 24, i ? "Kunci ke utara" : "Kunci ke matahari", k); txtr(F13B, SW - 26, yy + 24, i ? "X" : "A", ALPHA(k, 160)); }
    header("Arah kiblat", "Panduan");
}
/* ---- panduan kiblat bergambar ---- */
#define NPD 4
static int pd;
static void buka_pandu(void) { pd = 0; if (!sl.pandu) { sl.pandu = 1; sl_simpan(); } push(PANDU); }
typedef struct { double cx, cy, s, a; } Bid;                 /* bidang gambar: pusat, skala, putaran (derajat, searah jarum jam) */
static void titik(const Bid *b, double x, double y, float *o) { double t = b->a * M_PI / 180, c = cos(t), n = sin(t); x *= b->s; y *= b->s; o[0] = (b->cx + x * c - y * n) * SC; o[1] = (b->cy + x * n + y * c) * SC; }
static void kotak(const Bid *b, double x, double y, double w, double h, double r, u32 c) {      /* kotak membulat yang bisa diputar */
    float p[48]; int n = 0; for (int q = 0; q < 4; q++) for (int i = 0; i < 6; i++) { double t = (q * 90 + i * 18 - 90) * M_PI / 180; titik(b, (q == 0 || q == 1 ? x + w - r : x + r) + cos(t) * r, (q == 1 || q == 2 ? y + h - r : y + r) + sin(t) * r, p + 2 * n++); } d_poly(p, 24, c);
}
static void bulat(const Bid *b, double x, double y, double r, u32 c) { float p[2]; titik(b, x, y, p); d_ring(p[0], p[1], 0, r * b->s * SC, c); }
static void konsol(const Bid *b, double ki) {                /* Switch dari atas; jarum di layarnya menunjuk ki derajat dari sisi atas */
    kotak(b, -64, -27, 128, 54, 13, P->acc); kotak(b, -45, -27, 90, 54, 3, HEX(0x20282B)); kotak(b, -39, -21, 78, 42, 2, P->bg); bulat(b, -55, -13, 5, HEX(0x20282B)); bulat(b, 55, 8, 5, HEX(0x20282B)); for (int i = 0; i < 4; i++) { static const s8 D[4][2] = {{0, -4}, {4, 0}, {0, 4}, {-4, 0}}; bulat(b, -55 + D[i][0], 9 + D[i][1], 1.7, HEX(0x20282B)); bulat(b, 55 + D[i][0], -13 + D[i][1], 1.7, HEX(0x20282B)); }
    d_ring(b->cx * SC, b->cy * SC, 16.6f * b->s * SC, 18 * b->s * SC, P->line); panah(b->cx, b->cy, ki + b->a, -8 * b->s, 15 * b->s, 3.4 * b->s, P->gold);
}
static void anak_panah(double x, double y, double a, double l, u32 c) { double t = a * M_PI / 180, X = x + sin(t) * l, Y = y - cos(t) * l; garis(x, y, a, 0, l - 8, 3, c); float p[6] = {X * SC, Y * SC, (X - sin(t) * 11 + cos(t) * 6.5) * SC, (Y + cos(t) * 11 + sin(t) * 6.5) * SC, (X - sin(t) * 11 - cos(t) * 6.5) * SC, (Y + cos(t) * 11 - sin(t) * 6.5) * SC}; d_poly(p, 3, c); }
static void ikon_besar(int ic, double x, double y, double r, u32 bg, u32 c) { d_ring(x * SC, y * SC, 0, r * SC, bg); const u16 *q = IC_RECT[ic]; d_spr(&TI, q[0], q[1], q[2], q[3], (int)(x * SC) - q[2] / 2, (int)(y * SC) - q[3] / 2, c); }
static void draw_pandu(void) {
    const double cx = TW / 2; px_rect(0, 0, TW, SH, P->bg); rrect(14, 14, TW - 28, SH - 28, 16, P->card);
    switch (pd) {
    case 0: { char b[64]; snprintf(b, sizeof b, "%s", kt < 0 ? "" : S_(KO[kt].name)); static const char *T[2] = {"Kota", "Arah"}, *U[2] = {"Sekali seterusnya", "Sekali tiap buka aplikasi"}; for (int i = 0; i < 2; i++) { int y = 50 + i * 136; rrect(34, y, TW - 68, 120, 14, i ? P->sel : P->bg); ikon_besar(i ? IC_KIBLAT : IC_PIN, 82, y + 60, 28, P->acc, P->onacc); txt(F24B, 128, y + 48, T[i], P->ink); txt(F13B, 128, y + 70, U[i], P->acc); txtw(F11, 128, y + 90, TW - 172, i ? "Kunci, lalu jarum mengikuti sendiri" : b, P->mute); } break; }
    case 1: { double a = 32, t = a * M_PI / 180; Bid k = {cx - 48, 214, 1.12, a}; double tx = 278, ty = 200; ikon_besar(IC_SUN, cx + 88, 62, 24, HEX(0xF3D9A0), HEX(0x9A6B12)); for (int i = 0; i < 3; i++) { double q = 34 + i * 17; garis(cx + 88 - sin(t) * q, 62 + cos(t) * q, a, 0, 9, 2.4, P->gold); }
        garis(tx, ty, a + 180, 0, 86, 7, ALPHA(P->ink, 90)); d_ring(tx * SC, ty * SC, 0, 7 * SC, P->ink); d_ring(tx * SC, ty * SC, 0, 3 * SC, P->card); txt(F11, 292, 197, "pensil", P->mute); txt(F11, 292, 210, "tegak", P->mute); txt(F11, 242, 284, "bayangan", P->mute);
        konsol(&k, 295 - 155); anak_panah(k.cx + sin(t) * 38, k.cy - cos(t) * 38, a, 58, P->gold); txtc(F13B, cx, 330, "Sisi atas konsol ke arah matahari", P->ink); break; }
    case 2: { Bid k = {cx - 44, 196, 1.2, 0}, h = {cx + 104, 190, 1.2, 0}; kotak(&h, -21, -42, 42, 84, 7, HEX(0x20282B)); kotak(&h, -18, -36, 36, 72, 3, P->bg); d_ring(h.cx * SC, h.cy * SC, 14.6f * 1.2f * SC, 16 * 1.2f * SC, P->line); panah(h.cx, h.cy, 0, 0, 17, 4, HEX(0xCF1F35)); panah(h.cx, h.cy, 180, 0, 17, 4, P->line); txtc(F11B, (int)h.cx, 170, "U", P->ink);
        konsol(&k, 295); anak_panah(k.cx, 152, 0, 56, P->gold); anak_panah(h.cx, 134, 0, 38, P->gold); txtc(F24B, (int)k.cx, 84, "U", P->ink); txtc(F24B, (int)h.cx, 84, "U", P->ink); txtc(F11, (int)h.cx, 262, "kompas HP", P->mute); txtc(F11, (int)k.cx, 262, "konsol", P->mute); txtc(F13B, cx, 330, "HP dan konsol sama-sama ke utara", P->ink); break; }
    default: { Bid k0 = {cx, 206, 1.15, 0}, k = {cx, 206, 1.35, -38}; (void)k0; double t = k.a * M_PI / 180; ikon_besar(IC_KABAH, cx + sin(t) * 142, 206 - cos(t) * 142, 24, HEX(0xF3D9A0), HEX(0x4E2C17)); konsol(&k, 0); anak_panah(cx + sin(t) * 42, 206 - cos(t) * 42, k.a, 66, P->gold);
        for (int i = 0; i < 13; i++) { double q = (58 - i * 5) * M_PI / 180; garis(cx + sin(q) * 122, 206 - cos(q) * 122, 58 - i * 5 - 90, 0, 7, 2.6, P->acc); } { double q = -8 * M_PI / 180; anak_panah(cx + sin(q) * 122 + 8, 206 - cos(q) * 122 - 1, -96, 16, P->acc); } txtc(F13B, cx, 330, "Putar sampai Ka" CH_APOS "bah di atas", P->ink); }
    }
}
static const char *PJ[NPD] = {"Cukup sekali di awal", "Siang: pakai matahari", "Malam: pakai kompas HP", "Lalu putar konsol"};
static const char *PT[NPD] = {
    "Switch tidak punya kompas seperti HP, jadi arah awalnya perlu dikunci dulu.\nKota: pilih sekali, tersimpan terus.\nArah: kunci sekali tiap membuka aplikasi. Jarumnya lalu mengikuti putaran konsol sendiri.\nKunci lepas bila konsol tidur, masuk dok, atau Anda menekan tombol HOME.",
    "1. Tegakkan pensil di lantai yang kena matahari.\n2. Letakkan konsol mendatar di sampingnya, sejajar dengan bayangan. Sisi atas konsol mengarah ke matahari.\n3. Tekan A, Kunci ke matahari.\nTidak perlu alat lain: posisi matahari dihitung dari jam dan kota. Jangan menatap matahari langsung.",
    "1. Buka aplikasi kompas di HP, lalu putar HP sampai menunjuk utara.\n2. Letakkan konsol mendatar di sampingnya, sisi atas searah dengan HP.\n3. Tekan X, Kunci ke utara.\nBeri jarak sekitar 30 cm. Magnet di Joy-Con dan speaker bisa mengganggu kompas HP.",
    "1. Angkat konsol, tetap mendatar.\n2. Putar pelan sampai lambang Ka" CH_APOS "bah berada di atas dan lingkarannya berwarna emas.\n3. Sisi atas konsol sekarang menghadap kiblat.\nSensor bergeser perlahan. Bila sudah beberapa menit, kunci ulang supaya tetap teliti."};
static void draw_pandu_teks(void) {
    header(PJ[pd], 0); int y = BH0 + 10, X = 14, W = SW - 28; const char *s = PT[pd]; static char l[400];
    while (*s) { int n = strcspn(s, "\n"); memcpy(l, s, n); l[n] = 0; s += n; if (*s) s++; int nm = l[0] >= '1' && l[0] <= '9' && l[1] == '.'; if (nm) { char d[2] = {l[0], 0}; rrect(X, y + 1, 18, 18, 8, P->acc); txtc(F11B, X + 9, y + 14, d, P->onacc); y += para(F13, X + 26, y + 14, W - 26, 18, l + 3, P->ink, 1, 0, 0) * 18 + 8; } else y += para(F13, X, y + 14, W, 18, l, P->ink, 1, 0, 0) * 18 + 8; }
#ifdef HOST
    if (y > SH - 78) printf("panduan %d kepanjangan %d\n", pd, y);
#endif
    for (int i = 0; i < NPD; i++) rrect(SW / 2 - 27 + i * 15 - (i > pd ? -6 : 0), SH - 70, i == pd ? 14 : 8, 6, 3, i == pd ? P->acc : P->line);
    int kiri = pd > 0; if (kiri) { rrect(10, SH - 52, 112, 40, 12, P->card); txtc(F13B, 66, SH - 27, "Sebelumnya", P->ink); } int x = kiri ? 130 : 10, w = SW - 10 - x; rrect(x, SH - 52, w, 40, 12, P->acc); txtc(F13B, x + w / 2, SH - 27, pd < NPD - 1 ? "Lanjut" : "Mulai", P->onacc);
}
static void draw_salat(void) {                              /* panel kiri: satu hari */
    char b[80], c[40]; int s = L[SALAT].sel; long jd = hari_jd(bln.y, bln.m, 1) + s; int ini = jd == J.jd; const int *w = bln.t[s]; int m, n = berikut(&m); px_grad(0, 0, TW, 112, P->h1, P->h2); pattern(0, 0, TW, 112, 16);
    icon(IC_PIN, 14, 14, P->hmute); txtw(F16B, 42, 31, 200, S_(KO[kt].name), P->hink); snprintf(b, sizeof b, "%s " CH_DOT " %s", S_(KO[kt].prov), zona(KO[kt].tz)); txt(F11, 42, 46, b, P->hmute); jam(c, J.menit); txtr(F24B, TW - 18, 38, c, P->hink);
    tanggal(b, jd); txt(F13B, 18, 78, b, P->hink); if (ini) { jam(c, m); lagi(b, m - J.menit); char d[80]; snprintf(d, sizeof d, "%s %s, %s", WN[n], c, b); txt(F13, 18, 97, d, HEX(0xF0D493)); } else txt(F13, 18, 97, jd < J.jd ? "Sudah lewat" : "Akan datang", P->hmute);
    for (int i = 0; i < W_N; i++) { int y = 118 + i * 28, on = ini && i == n && m < 1440, salat = i != W_IMSAK && i != W_TERBIT && i != W_DUHA; u32 k = on ? P->onacc : ini && w[i] <= J.menit ? P->mute : P->ink; if (on) rrect(10, y, TW - 20, 26, 8, P->acc); txt(salat ? F15 : F13, 24, y + 18, WN[i], salat ? k : on ? k : P->mute); jam(c, w[i]); txtr(salat ? F16B : F13, TW - 24, y + 19, c, salat ? k : P->mute); if (i && !on) px_rect(24, y - 1, TW - 48, 1, ALPHA(P->line, 150)); }
    if (J.beda && !sl.jam) { snprintf(b, sizeof b, "Zona jam konsol berbeda %d jam dari kota ini", abs(J.beda) / 60); txtc(F10, TW / 2, SH - 6, b, P->gold); }
}
static const char *TBL[2][4] = {{"Bulan lalu", "Bulan depan", "Hari ini", "Ganti kota"}, {"Cari kota", "Pilih", "", ""}};
static void bilah(int j) {                                  /* bilah tombol bawah untuk jadwal dan kota */
    int y = SH - TBH, n = j ? 2 : 4; static const u8 IK[2][4] = {{IC_LEFT, IC_RIGHT, IC_SALAT, IC_PIN}, {IC_SEARCH, IC_CHECK, 0, 0}}; px_rect(0, y, SW, TBH, P->card); px_rect(0, y, SW, 1, P->line);
    for (int i = 0; i < n; i++) { int cx = SW * (2 * i + 1) / (2 * n), ic = IK[j][i], u = IC_U[ic]; icon(ic, cx - u / 2, y + 15 - (u < 20 ? 7 : 11), P->acc); txtc(F10, cx, y + 35, TBL[j][i], P->mute); }
}
static void draw_peta(void) {
    char b[80]; txt(F16B, 14, 30, "Kota untuk jadwal salat", P->ink); txt(F11, 14, 48, "Sentuh peta, atau pilih dari daftar.", P->mute); d_spr(&TM, 0, 0, TM.w, TM.h, S(8), S(64), P->line);
    for (int i = 0; i < nkf; i++) { const Kota *k = &KO[kf[i]]; d_ring(PX(k->lon) * SC, PY(k->lat) * SC, 0, 1.1f * SC, ALPHA(P->acc, 130)); } if (!nkf) return;
    const Kota *k = &KO[kf[minv(L[KOTA].sel, nkf - 1)]]; float x = PX(k->lon) * SC, y = PY(k->lat) * SC; d_ring(x, y, 0, 7 * SC, ALPHA(P->gold, 80)); d_ring(x, y, 0, 3.2f * SC, P->gold);
    rrect(10, 222, TW - 20, 116, 12, P->card); txt(F16B, 24, 247, S_(k->name), P->ink); int la = abs(k->lat) + 500, lo = k->lon + 500; snprintf(b, sizeof b, "%s " CH_DOT " %s", S_(k->prov), zona(k->tz)); txt(F11, 24, 264, b, P->mute); snprintf(b, sizeof b, "%d,%02d %s   %d,%02d BT", la / 100000, la / 1000 % 100, k->lat < 0 ? "LS" : "LU", lo / 100000, lo / 1000 % 100); txtr(F11, TW - 24, 264, b, P->mute);
    int z, w[W_N]; s64 t = plat_now(&z) + k->tz * 3600; hisab((long)(t / 86400) + 2440588, k - KO, w); px_rect(24, 275, TW - 48, 1, P->line); lima(w, 14, 296, TW - 28, -1, P->ink, P->mute);
}
static void hit_top(const Hit *h) {
    char b[64]; int k = h->idx; if (h->kind == 1 || h->kind == 3) { top_aya(k, -1, -1); return; }
    if (h->kind == 2) { top_aya(JZ[k], -1, -1); return; }
    const Sura *s = &SU[k]; hero(); arun(s->run, TW / 2 + aw(s->run) / 2, 142, P->hink); txtc(F24B, TW / 2, 200, S_(s->name), P->hink); txtc(F15, TW / 2, 224, S_(s->mean), P->hink);
    snprintf(b, sizeof b, "%s " CH_DOT " %d ayat", s->place ? "Madaniyah" : "Makkiyah", s->n); txtc(F13, TW / 2, 248, b, P->hmute); snprintf(b, sizeof b, "Surah ke-%d " CH_DOT " Juz %d " CH_DOT " Hal %d", k + 1, AY[s->first].juz, AY[s->first].page); txtc(F13, TW / 2, 267, b, P->hmute);
}
#define HITH 35
#define HITN 8
static void draw_top(void) {
    char b[80]; int s = SCR; if (s == READER || s == MENU || s == JUMP) { draw_mushaf(); return; } px_rect(0, 0, TW, SH, P->bg);
    switch (s) {
    case HOME: { int i = sv.started ? sv.last : 0; const Aya *a = &AY[i]; const Sura *u = &SU[a->sura - 1]; hero(); txt(F24B, 24, 48, "Tilawah", P->hink); txt(F13, 25, 68, "Al-Qur" CH_APOS "an & terjemahan Kemenag", P->hmute); txtr(F11, TW - 26, 44, "+ Keluar", P->hmute); arun(u->run, TW - 26, 140, P->hink);
        txt(F11, 25, 150, sv.started ? "Terakhir dibaca" : "Mulai membaca", P->hmute); txt(F16B, 25, 173, S_(u->name), P->hink); snprintf(b, sizeof b, "Ayat %d dari %d " CH_DOT " Juz %d", a->no, u->n, a->juz); txt(F13, 25, 192, b, P->hmute); rrect(25, 204, TW - 50, 4, 2, ALPHA(P->hink, 50)); rrect(25, 204, maxv(4, (TW - 50) * a->no / u->n), 4, 2, HEX(0xE9C46A));
        rrect(14, 232, TW - 28, 114, 14, ALPHA(HEX(0x000000), 60)); if (kt < 0) { icon(IC_SALAT, 30, 262, P->hink); txt(F16B, 66, 279, "Jadwal salat", P->hink); txt(F13, 30, 312, "Pilih kabupaten atau kota Anda dulu.", P->hmute); break; }
        int m, n = berikut(&m); char c[40], d[16]; lagi(c, m - J.menit); jam(d, m); snprintf(b, sizeof b, "%s %s", WN[n], d); txt(F16B, 30, 258, b, HEX(0xF0D493)); txt(F13, 30, 277, c, P->hink); txtr(F13B, TW - 30, 256, S_(KO[kt].name), P->hink); jam(d, J.menit); snprintf(b, sizeof b, "Sekarang %s %s", d, zona(KO[kt].tz)); txtr(F11, TW - 30, 274, b, P->hmute);
        px_rect(30, 288, TW - 60, 1, ALPHA(P->hink, 40)); lima(J.w, 18, 308, TW - 36, m < 1440 ? n : -1, P->hink, P->hmute); break; }
    case SURAH: hit_top(&(Hit){0, L[SURAH].sel}); break;
    case JUZ: hit_top(&(Hit){2, L[JUZ].sel}); HINTS({"A", "Buka"}, {"L/R", "Loncat"}, {"B", "Kembali"}); break;
    case MARKS: if (sv.nbm) { top_aya(sv.bm[minv(L[MARKS].sel, sv.nbm - 1)], -1, -1); HINTS({"A", "Buka"}, {"Y", "Hapus"}, {"B", "Kembali"}); } else { hero(); txtc(F16B, TW / 2, 172, "Belum ada penanda", P->hink); txtc(F13, TW / 2, 194, "Saat membaca, tekan Y untuk menyimpan ayat.", P->hmute); } break;
    case RESULT: if (nhit) { Hit h = hits[minv(L[RESULT].sel, nhit - 1)]; hit_top(&h); if (h.kind) HINTS({"A", "Buka"}, {"L/R", "Loncat"}, {"B", "Ubah kata"}); } else HINTS({"B", "Ubah kata"}); break;
    case SEARCH: if (smode) { draw_peta(); break; } txt(F16B, 14, 24, qlen ? "Surah & rujukan" : "Sering dicari", P->ink); px_rect(0, 35, TW, 1, P->line);
        for (int i = 0; i < nhit && i < HITN; i++) { const Hit *h = &hits[i]; int y = 40 + i * HITH, k = h->idx; icon(h->kind == 0 ? IC_SURAH : h->kind == 2 ? IC_JUZ : IC_MARK, 14, y + 5, P->acc); if (h->kind == 0) { txt(F13B, 46, y + 15, S_(SU[k].name), P->ink); txtw(F11, 46, y + 29, TW - 70 - aw(SU[k].run), S_(SU[k].mean), P->mute); arun(SU[k].run, TW - 14, y + 23, P->ink); }
            else { if (h->kind == 2) snprintf(b, sizeof b, "Juz %d", k + 1); else ref(b, sizeof b, k); txt(F13B, 46, y + 15, b, P->ink); if (h->kind == 1) txtw(F11, 46, y + 29, TW - 64, a_tr(k), P->mute); else { ref(b, sizeof b, JZ[k]); txt(F11, 46, y + 29, b, P->mute); } } }
        if (!nhit) { txtc(F13, TW / 2, 160, "Tekan Cari untuk mencari", P->mute); txtc(F13, TW / 2, 180, "di seluruh terjemahan.", P->mute); } HINTS({"+", "Cari"}, {"Y", "Hapus"}, {"X", "Spasi"}, {"B", "Kembali"}); break;
    case TAJ: finds(R.cur); if (fi_n) { const Find *f = &fi[minv(L[TAJ].sel, fi_n - 1)]; top_aya(R.cur, f->w0, f->w1); } else top_aya(R.cur, -1, -1); HINTS({"A", "Penjelasan"}, {"L/R", "Loncat"}, {"B", "Kembali"}); break;
    case GUIDE: case GDET: { const Guide *g = &GU[s == GUIDE ? L[GUIDE].sel : gd_id]; u32 c = g->rule == R_SYAMSIYAH ? P->mute : g->rule && TJ[g->rule][0] ? rcol(g->rule) : P->acc; txtw(F24B, 14, 36, TW - 28, S_(g->title), P->ink); rrect(12, 48, minv(TW - 24, tw(F13B, S_(g->brief)) + 18), 22, 8, ALPHA(c, DARK ? 50 : 32)); txt(F13B, 21, 63, S_(g->brief), c); int y = 80;
        if (g->run != 0xffff) { int n = g->run & 15, q = g->run >> 4, sp = 12, x = 0; for (int i = 0; i < n; i++) { int w = aw(GT[q + i]); if (x && x + w > TW - 32) { x = 0; y += ALH[Z] * 3 / 4; } arun(GT[q + i], TW - 16 - x, y + ABASE[Z], c); x += w + sp; } y += ALH[Z] + 8; }
        if (g->nex) { const GEx *e = &GE[g->ex + gd_ex % g->nex]; const Aya *a = &AY[e->aya]; int h = SH - 26 - y; if (h > 150) h = 150; if (h > ALH[Z] + 14) { rrect(10, y, TW - 20, h, 12, P->card); snprintf(b, sizeof b, "Contoh %d dari %d", gd_ex % g->nex + 1, g->nex); txt(F11, 22, y + 19, b, P->mute); ref(b, sizeof b, e->aya); txtr(F13B, TW - 22, y + 19, b, P->acc); int w = arange_w(a->tok + e->w0, a->tok + e->w1), yy = y + 22 + (h - 22 - ALH[Z]) / 2 + ABASE[Z]; if (w < TW - 32) arange(a->tok + e->w0, a->tok + e->w1, TW / 2 + w / 2, yy, 0); else arun(TK[a->tok + e->w0], TW / 2 + aw(TK[a->tok + e->w0]) / 2, yy, 0); } }
        if (s == GDET && ex_ada()) HINTS({"X", "Dengar"}, {"<>", "Contoh"}, {"A", "Buka"}, {"L/R", "Materi"}); else if (s == GDET) HINTS({"<>", "Contoh"}, {"A", "Buka"}, {"L/R", "Materi"}, {"B", "Kembali"}); else HINTS({"A", "Pelajari"}, {"L/R", "Loncat"}, {"B", "Kembali"}); break; }
    case SET: top_aya(5, -1, -1); HINTS({"<>", "Ubah"}, {"B", "Selesai"}); break;
    case ABOUT: hero(); icon(IC_SURAH, TW / 2 - 11, 122, P->hink); txtc(F24B, TW / 2, 178, "Tilawah", P->hink); txtc(F13, TW / 2, 202, "Versi 1.8 untuk Nintendo Switch", P->hmute); txtc(F13, TW / 2, 221, "Al-Qur" CH_APOS "an & terjemahan Kemenag", P->hmute); break;
    case SALAT: draw_salat(); break; case KIBLAT: draw_kompas(); break; case PANDU: draw_pandu(); break; case KOTA: draw_peta();
    }
}

/* ================= panel kanan ================= */
static const struct { int ic; const char *t; int scr; } HM[8] = {{IC_SURAH, "Surah", SURAH}, {IC_JUZ, "Juz", JUZ}, {IC_SEARCH, "Cari", SEARCH}, {IC_MARK, "Penanda", MARKS}, {IC_SALAT, "Jadwal salat", SALAT}, {IC_KIBLAT, "Arah kiblat", KIBLAT}, {IC_TAJ, "Tajwid", GUIDE}, {IC_GEAR, "Pengaturan", SET}};
static void draw_home(void) {
    int on = !L[HOME].sel; rrect(12, 14, SW - 24, 58, 14, on ? P->acc : P->sel); u32 c = on ? P->onacc : P->ink; char b[48]; const Aya *a = &AY[sv.started ? sv.last : 0]; txtc(F16B, SW / 2, 40, sv.started ? "Lanjut baca" : "Mulai baca", c); ref(b, sizeof b, a - AY); txtc(F11, SW / 2, 58, b, ALPHA(c, 200));
    for (int k = 0; k < 8; k++) { int x = 12 + (k & 1) * 119, y = 82 + (k >> 1) * 67, se = L[HOME].sel == k + 1; rrect(x, y, 113, 59, 12, se ? P->sel : P->card); if (se) rrect(x + 12, y + 53, 89, 2, 1, P->acc); icon(HM[k].ic, x + 12, y + 9, se ? P->acc : P->mute); txt(F13, x + 12, y + 47, HM[k].t, P->ink); }
}
static void aya_row(int i, int y, int rh, int lat) {
    char b[48]; ref(b, sizeof b, i); txt(F11B, 12, y + 13, b, P->acc); const char *s = lat ? a_lt(i) : a_tr(i); int n = strlen(s), st = 0; const u8 *m = q_n && SCR == RESULT ? mkmask(s, n) : 0;
    if (m) { while (!m[st]) st++; if (st < 45) st = 0; else { st -= 18; while (st && s[st - 1] != ' ') st--; } }
    int x = 12; if (st) x = txt(F11, x, y + 26, CH_ELL, P->mute); para(F11, x, y + 26, SW - 30 - (x - 12), 12, s + st, P->ink, 1, m ? m + st : 0, 2);
}
static const char *SN[12] = {"Tema", "Huruf Arab", "Huruf terjemahan", "Warna tajwid", "Terjemahan", "Transliterasi Latin", "Catatan kaki", "Ulang murotal", "Tentang & sumber", "Kota jadwal salat", "Ikuti jam konsol", "Mushaf layar penuh"}, *SZ[3] = {"Kecil", "Sedang", "Besar"};
static const u8 SO[12] = {0, 11, 1, 2, 3, 4, 5, 6, 7, 9, 10, 8};      /* urutan tampil */
static u8 *SVAL(int i) { if (i == 10) return &sl.jam; if (i == 11) return &sl.penuh; u8 *v[] = {&sv.theme, &sv.ar, &sv.tr, &sv.tajwid, &sv.showtr, &sv.showlt, &sv.shownote}; return v[i]; }
static void repname(char *b) { if (REPN[sv.rep]) sprintf(b, "%d" CH_TIMES, REPN[sv.rep]); else strcpy(b, "terus"); }
static int prose(const char *s, int y, int draw) {     /* baris '#' = subjudul */
    static char l[1000]; while (*s) { int n = strcspn(s, "\n"), m = minv(n, 999); memcpy(l, s, m); l[m] = 0; s += n; if (*s) s++; if (*l == '#') { y += 6; if (draw) txt(F13B, 12, y + 14, l + 1, P->acc); y += 20; } else y += para(TF[sv.tr], 12, y + 14, SW - 28, TL[sv.tr], l, P->ink, draw, 0, 0) * TL[sv.tr]; } return y;
}
static const char ABT[] = "Teks Arab, terjemahan, transliterasi, dan catatan kaki: Al-Qur" CH_APOS "an dan Terjemahannya, Kementerian Agama RI, Edisi Penyempurnaan 2019 (quran.kemenag.go.id).\n#Dataset\nDihimpun dan diverifikasi silang oleh proyek haidarhafiz21/alquran-terjemahan.\n#Huruf\nLPMQ Isep Misbah, " CH_COPY " Lajnah Pentashihan Mushaf Al-Qur" CH_APOS "an. Huruf Latin: Inter (SIL OFL).\n#Murotal\nSyekh Mahmud Khalil Al-Husary, rekaman per ayat dari everyayah.com. Pemutar MP3: minimp3 (CC0).\n#Tajwid\nDihitung otomatis dari harakat Mushaf Standar Indonesia, lalu dibandingkan dengan data cpfair/quran-tajweed (CC BY 4.0). Pakailah sebagai alat bantu; talaqqi dengan guru tetap yang utama.\n#Jadwal salat & kiblat\nDihitung di konsol memakai kriteria Kementerian Agama RI: Subuh 20 derajat, Isya 18 derajat, Asar bayangan satu kali, ihtiyat 2 menit, dan ketinggian tempat. Hasilnya bisa berbeda sekitar 1 menit dari jadwal resmi; ikuti jadwal setempat bila berbeda.\n#Data kota\ncahyadsn/wilayah (MIT).\n#Pustaka\nlibnx (switchbrew).\n#Catatan\nAplikasi ini bukan produk resmi Kementerian Agama dan belum melalui tashih LPMQ. Beberapa spasi yang salah ketik di sumber dirapikan tanpa mengubah huruf atau harakat.";
static int ex_on;                                      /* suara contoh tajwid sedang diputar */
static void ex_stop(void) { if (ex_on) { aud_stop(); ex_on = 0; dirty |= BOT; } }
static int ex_ada(void) { const Guide *g = &GU[gd_id]; return g->nex && ADA_CTH(g->ex + gd_ex); }
static void ex_play(void) { if (ex_on) { ex_stop(); return; } if (!ex_ada()) return; pl_stop(); if (!aud_open(-1, N_CONTOH)) { say(aud_why()); return; } aud_play(GU[gd_id].ex + gd_ex + 1); aud_pause(0); ex_on = 1; dirty |= BOT; }
static void open_g(int i, int p) { ex_stop(); gd_id = i; gd_ex = 0; for (int k = 0; k < GU[i].nex; k++) if (ADA_CTH(GU[i].ex + k)) { gd_ex = k; break; } L[GDET].sc = L[GDET].sel = 0; gd_h = prose(S_(GU[i].body), 6, 0) + 12; L[GUIDE].sel = i; if (p) push(GDET); dirty = ALL; }
static const struct { int ic; const char *t; } MN[9] = {{IC_TAJ, "Tajwid ayat ini"}, {IC_PLAY, "Putar murotal dari sini"}, {IC_REP, "Ulang tiap ayat"}, {IC_MARK, "Simpan penanda"}, {IC_LR, "Lompat ke ayat"}, {IC_SEARCH, "Cari"}, {IC_GEAR, "Pengaturan"}, {IC_SURAH, "Beranda"}, {IC_LR, "Mushaf layar penuh"}};
static const u8 MO[9] = {0, 1, 2, 3, 4, 8, 5, 6, 7};         /* urutan tampil */
static int jv, jd;                                     /* lompat: angka, sudah mengetik */
static const char *JK[12] = {"1", "2", "3", "4", "5", "6", "7", "8", "9", "\x1f", "0", "Buka"};
static void draw_list(void) {
    int s = SCR, n, rh; lsize(s, &n, &rh); char b[80]; px_clip(0, ltop(s), SW, lvh(s));
    for (int i = 0; i < n; i++) {
        int y = rowy(s, i), se = i == L[s].sel; if (s == GUIDE && (!i || GU[i].group != GU[i - 1].group) && rowvis(y - 20, 20)) txt(F11B, 12, y - 6, S_(GR[GU[i].group]), P->gold);
        if (!rowvis(y, rh)) continue; if (se) selbox(y, rh);
        switch (s) {
        case SURAH: { const Sura *u = &SU[i]; badge(8, y + 2, i + 1, se); int r = SW - 14 - aw(u->run); txt(F13B, 44, y + 15, S_(u->name), P->ink); snprintf(b, sizeof b, "%s " CH_DOT " %d ayat", S_(u->mean), u->n); txtw(F10, 44, y + 28, r - 54, b, P->mute); arun(u->run, SW - 14, y + 24, se ? P->acc : P->ink); break; }
        case JUZ: { char c[40], d[40]; int a = JZ[i], e = i < 29 ? JZ[i + 1] - 1 : NA - 1; badge(8, y + 2, i + 1, se); snprintf(b, sizeof b, "Juz %d", i + 1); txt(F13B, 44, y + 15, b, P->ink); ref(c, sizeof c, a); ref(d, sizeof d, e); snprintf(b, sizeof b, "%s " CH_DASH " %s", c, d); txtw(F10, 44, y + 28, SW - 58, b, P->mute); break; }
        case MARKS: aya_row(sv.bm[i], y, rh, 0); break;
        case RESULT: { const Hit *h = &hits[i]; int k = h->idx; if (h->kind == 1 || h->kind == 3) { aya_row(k, y, rh, h->kind == 3); break; } icon(h->kind ? IC_JUZ : IC_SURAH, 12, y + 10, P->acc); if (h->kind) { snprintf(b, sizeof b, "Juz %d", k + 1); txt(F13B, 44, y + 18, b, P->ink); ref(b, sizeof b, JZ[k]); txt(F11, 44, y + 32, b, P->mute); } else { txt(F13B, 44, y + 18, S_(SU[k].name), P->ink); snprintf(b, sizeof b, "%s " CH_DOT " %d ayat", S_(SU[k].mean), SU[k].n); txtw(F11, 44, y + 32, SW - 70 - aw(SU[k].run), b, P->mute); arun(SU[k].run, SW - 14, y + 29, P->ink); } break; }
        case TAJ: { const Find *f = &fi[i]; rrect(10, y + 7, 4, rh - 14, 2, TJ[f->rule][0] ? rcol(f->rule) : P->line); txtw(F13B, 22, y + 15, SW - 40, S_(GU[guide_of(f->rule)].title), P->ink); reason(f, b, sizeof b); txtw(F11, 22, y + 28, SW - 40, b, P->mute); break; }
        case GUIDE: { const Guide *g = &GU[i]; rrect(10, y + 7, 4, rh - 14, 2, g->rule && TJ[g->rule][0] ? rcol(g->rule) : P->line); txtw(F13, 22, y + 14, SW - 40, S_(g->title), P->ink); txtw(F10, 22, y + 26, SW - 40, S_(g->brief), P->mute); break; }
        case SET: { int o = SO[i]; y -= 1; txt(F13, 14, y + 19, SN[o], P->ink); if (o == 8) { icon(IC_RIGHT, SW - 26, y + 8, P->acc); break; } if (o == 9) { const char *t = kt < 0 ? "Pilih" : strchr(S_(KO[kt].name), ' ') + 1; txtw(F13B, SW - 22 - minv(108, tw(F13B, t)), y + 19, 110, t, P->acc); break; } if (o < 3 || o == 7) { if (o == 7) repname(b); const char *t = o == 7 ? b : o ? SZ[*SVAL(o)] : PAL[sv.theme].name; txtc(F13B, SW - 55, y + 19, t, P->acc); icon(IC_LEFT, SW - 98, y + 8, ALPHA(P->acc, se ? 255 : 110)); icon(IC_RIGHT, SW - 24, y + 8, ALPHA(P->acc, se ? 255 : 110)); }
            else { int v = *SVAL(o); rrect(SW - 54, y + 7, 34, 17, 8, v ? P->acc : P->line); rrect(v ? SW - 35 : SW - 52, y + 9, 13, 13, 6, v ? P->onacc : P->mute); } break; }
        case SALAT: { static const u8 W5[5] = {W_SUBUH, W_ZUHUR, W_ASAR, W_MAGRIB, W_ISYA}; int ini = hari_jd(bln.y, bln.m, 1) + i == J.jd; snprintf(b, sizeof b, "%d", i + 1); txtc(ini ? F13B : F11, 22, y + 14, b, ini ? P->gold : P->mute); for (int k = 0; k < 5; k++) { jam(b, bln.t[i][W5[k]]); txtc(ini ? F11B : F11, 61 + k * 42, y + 14, b, P->ink); } break; }
        case KOTA: { const Kota *k = &KO[kf[i]]; icon(kf[i] == kt ? IC_CHECK : IC_PIN, kf[i] == kt ? 15 : 11, y + (kf[i] == kt ? 10 : 6), se || kf[i] == kt ? P->acc : P->mute); txtw(F13B, 42, y + 15, SW - 60, S_(k->name), P->ink); snprintf(b, sizeof b, "%s " CH_DOT " %s", S_(k->prov), zona(k->tz)); txtw(F10, 42, y + 28, SW - 60, b, P->mute); break; }
        case MENU: { int o = MO[i], bk = o == 3 && bm_find(R.cur) >= 0, ic = bk ? IC_MARKF : o == 1 && pl.on && !pl.paused ? IC_PAUSE : MN[o].ic, sm = IC_U[ic] < 20 ? 4 : 0; icon(ic, 14 + sm, y + 7 + sm, se ? P->acc : P->mute); txt(F13, 48, y + 23, bk ? "Hapus penanda" : o == 1 && pl.on ? "Hentikan murotal" : o == 8 && PENUH ? "Tampilan dua panel" : MN[o].t, P->ink); if (o == 2) { repname(b); txtr(F13B, SW - 22, y + 23, b, P->acc); } }
        }
    }
    px_clip(0, 0, 0, 0); bar(ltop(s) + 3, lvh(s) - 6, L[s].sc, ltotal(s));
    switch (s) { case SALAT: { snprintf(b, sizeof b, "%s %d", BL[bln.m - 1], bln.y); header(b, 0); static const char *KH[6] = {"Tgl", "Subuh", "Zuhur", "Asar", "Magrib", "Isya"}; px_rect(0, BH0, SW, 18, P->bg); for (int k = 0; k < 6; k++) txtc(F10, k ? 19 + k * 42 : 22, BH0 + 13, KH[k], P->acc); bilah(0); break; }
    case KOTA: snprintf(b, sizeof b, "%d wilayah", nkf); header(ql[1] ? qb[1] : "Kabupaten & kota", b); if (!nkf) txtc(F13, SW / 2, 150, "Tidak ditemukan.", P->ink); bilah(1); break;
     case SURAH: header("Surah", "114"); break; case JUZ: header("Juz", "30"); break; case MARKS: snprintf(b, sizeof b, "%d ayat", sv.nbm); header("Penanda", b); break; case RESULT: snprintf(b, sizeof b, "%d hasil", nhit); header(qs, b); if (!nhit) { txtc(F13, SW / 2, 150, "Tidak ditemukan.", P->ink); txtc(F11, SW / 2, 170, "Coba kata dasar, misalnya sabar.", P->mute); } break;
        case TAJ: ref(b, sizeof b, R.cur); header("Tajwid ayat", b); if (!fi_n) txtc(F13, SW / 2, 150, "Tidak ada hukum khusus di ayat ini.", P->mute); break; case GUIDE: header("Belajar tajwid", "Riwayat Hafs"); break; case SET: header("Pengaturan", 0); break; case MENU: ref(b, sizeof b, R.cur); header(b, 0); }
}
static void draw_reader(void) {
    char b[64]; px_clip(0, BH0, SW, BVH); body(BH0 - R.sc, 1); px_clip(0, 0, 0, 0); bar(BH0 + 3, BVH - 6, R.sc, R.h);
    px_rect(0, 0, SW, BH0, P->bg); icon(IC_LEFT, 9, 8, P->acc); snprintf(b, sizeof b, "%s %d/%d", S_(SU[R.s].name), AY[R.cur].no, SU[R.s].n); int x = txtw(F13B, 26, 19, 172, b, P->ink); snprintf(b, sizeof b, "Juz %d " CH_DOT " %d", AY[R.cur].juz, AY[R.cur].page); if (x + 8 + tw(F10, b) < 200) txt(F10, x + 8, 19, b, P->mute);
    for (int k = 0; k < 2; k++) { int X = 204 + k * 25; rrect(X, 4, 22, 20, 6, P->sel); icon(k ? IC_RIGHT : IC_LEFT, X + 6, 7, P->acc); } px_rect(0, BH0 - 1, SW, 1, P->line);
    int y = SH - TBH; px_rect(0, y, SW, TBH, P->card); px_rect(0, y, SW, 1, P->line); static const char *TN[5] = {"Menu", "Tajwid", "Penanda", "Putar", "Setelan"}; static const int TI_[5] = {IC_JUZ, IC_TAJ, IC_MARK, IC_PLAY, IC_GEAR};
    for (int i = 0; i < 5; i++) { int ic = TI_[i], cx = 26 + i * 51; const char *t = TN[i]; u32 c = P->mute; if (i == 2 && bm_find(R.cur) >= 0) ic = IC_MARKF, c = P->gold; if (i == 3 && pl.on) { c = P->acc; ic = pl.paused ? IC_PLAY : IC_PAUSE; if (pl.k < 0) t = "Basmalah"; else { snprintf(b, sizeof b, "Ayat %d", pl.k + 1); t = b; } } int w = IC_U[ic]; icon(ic, cx - w / 2, y + 15 - w / 2, c); txtc(F10, cx, y + 35, t, c); }
}
#define KY0 78
#define KRH 46
static void draw_search(void) {
    char b[48]; header(smode ? "Cari kota" : "Cari", 0); rrect(8, 36, SW - 16, 32, 10, P->card); icon(IC_SEARCH, 15, 41, P->acc); if (qlen) { int o = 0; while (tw(F15, qs + o) > SW - 66) o++; int x = txt(F15, 44, 57, qs + o, P->ink); px_rect(x + 1, 43, 2, 18, P->acc); } else txt(F11, 44, 56, smode ? "Nama kota atau provinsi" : "Surah, 2:255, atau kata terjemahan", P->mute);
    for (int r = 0; r < 4; r++) for (int c = 0; c < 10; c++) { u8 ch = KB[r][c]; int x = 4 + c * 25, y = KY0 + r * KRH, se = kx == c && ky == r; rrect(x, y, 23, 42, 7, se ? P->acc : ch == 0x1d ? P->sel : P->card); u32 k = se ? P->onacc : P->ink;
        if (ch == 0x1e) px_rect(x + 5, y + 26, 13, 2, k); else if (ch == 0x1f) { icon(IC_LEFT, x + 3, y + 14, k); px_rect(x + 8, y + 20, 10, 2, k); } else if (ch == 0x1d) icon(IC_SEARCH, x + 1, y + 10, k); else { char t[2] = {ch, 0}; txtc(F15, x + 12, y + 27, t, k); } }
    rrect(10, 274, SW - 20, 40, 12, qlen ? P->acc : P->sel); u32 c = qlen ? P->onacc : P->mute; if (smode) snprintf(b, sizeof b, "Lihat %d wilayah", nkf); txtc(F13B, SW / 2, 299, smode ? b : "Cari di terjemahan", c); txtc(F11, SW / 2, 336, smode ? "Contoh: bekasi, aceh, jawa tengah" : "Contoh: yasin, 2:255, juz 30, orang tua", P->mute);
}
static void draw_jump(void) {
    char b[64]; header("Lompat ke ayat", S_(SU[R.s].name)); if (jv) { snprintf(b, sizeof b, "%d", jv); txtc(F44B, SW / 2, 88, b, P->ink); } else txtc(F44B, SW / 2, 88, CH_DASH, P->mute); snprintf(b, sizeof b, "dari %d ayat", SU[R.s].n); txtc(F13, SW / 2, 112, b, P->mute);
    for (int i = 0; i < 12; i++) { int x = 14 + i % 3 * 78, y = 128 + i / 3 * 56; rrect(x, y, 72, 50, 12, i == 11 ? P->acc : P->card); if (i == 9) { icon(IC_LEFT, x + 25, y + 18, P->ink); px_rect(x + 30, y + 24, 16, 2, P->ink); } else txtc(F16B, x + 36, y + 31, JK[i], i == 11 ? P->onacc : P->ink); }
}
static void draw_bot(void) {
    px_rect(0, 0, SW, SH, P->bg);
    switch (SCR) {
    case HOME: draw_home(); break; case READER: draw_reader(); break; case SEARCH: draw_search(); break; case JUMP: draw_jump(); break; case KIBLAT: draw_kiblat(); break; case PANDU: draw_pandu_teks(); break;
    case GDET: px_clip(0, BH0, SW, LVH); prose(S_(GU[gd_id].body), BH0 + 6 - L[GDET].sc, 1); px_clip(0, 0, 0, 0); bar(BH0 + 3, LVH - 6, L[GDET].sc, gd_h); header(S_(GU[gd_id].title), ex_ada() ? "     Berhenti" : 0); if (ex_ada()) { px_rect(SW - 100, 1, 100, BH0 - 3, P->bg); int w = tw(F11B, ex_on ? "Berhenti" : "Dengar") + 28; rrect(SW - 8 - w, 4, w, 20, 9, ex_on ? P->acc : P->sel); if (!ex_on) for (int k = 0; k < 8; k++) px_rect(SW + 2 - w + k, 10 + k / 2, k < 7 ? 2 : 1, 9 - k / 2 * 2, P->acc); else px_rect(SW + 2 - w, 10, 8, 8, P->onacc); txt(F11B, SW + 14 - w, 18, ex_on ? "Berhenti" : "Dengar", ex_on ? P->onacc : P->ink); } break;
    case ABOUT: px_clip(0, BH0, SW, LVH); prose(ABT, BH0 + 6 - L[ABOUT].sc, 1); px_clip(0, 0, 0, 0); bar(BH0 + 3, LVH - 6, L[ABOUT].sc, ab_h); header("Tentang & sumber", 0); break;
    default: draw_list();
    }
    px_rect(0, 0, 1, SH, P->line); if (toast_t) { int w = tw(F13B, toast) + 26; rrect((SW - w) / 2, SH - 82, w, 30, 11, P->ink); txtc(F13B, SW / 2, SH - 62, toast, P->bg); }
}
static int pbx(int i) { return 640 - 262 + i * 86; }         /* tiga tombol di bilah layar penuh */
static void draw_penuh(void) {
    char b[96]; int y = SH - PBH + 2; draw_mushaf(); px_rect(0, y, 640, PBH - 2, P->card); const Aya *a = &AY[R.cur]; snprintf(b, sizeof b, "%s %d/%d", S_(SU[R.s].name), a->no, SU[R.s].n); int x = txt(F13B, 14, y + 18, b, P->ink); snprintf(b, sizeof b, "Juz %d " CH_DOT " Hal %d", a->juz, a->page); x = txt(F11, x + 10, y + 18, b, P->mute);
    if (bm_find(R.cur) >= 0) icon(IC_MARKF, x + 8, y + 2, P->gold); if (pl.on) snprintf(b, sizeof b, pl.k < 0 ? "Basmalah" : "Ayat %d", pl.k + 1); const char *T[3] = {"Menu", pl.on ? b : "Putar", "Dua panel"}; for (int i = 0; i < 3; i++) { rrect(pbx(i), y + 3, 82, 20, 8, P->sel); txtc(F11B, pbx(i) + 41, y + 17, T[i], i == 1 && pl.on ? P->gold : P->acc); }
    if (SCR == READER && toast_t) { int w = tw(F13B, toast) + 26; rrect((640 - w) / 2, SH - 70, w, 30, 11, P->ink); txtc(F13B, 320, SH - 50, toast, P->bg); }
}
void app_draw(void) {
    int s = SCR; if (PENUH && (s == READER || s == MENU || s == JUMP)) { d_target(2); draw_penuh(); if (s == READER) return; } else { d_target(0); draw_top(); }
    d_target(1); draw_bot();
}

/* ================= masukan ================= */
static void reflow(void) { layout(); int k = LOC(R.cur); R.pg = k ? aln[k] / BRS : 0; R.h = body(0, 0); R.sc = R.tg = 0; dirty = ALL; }
static int k_lanjut;                                    /* layar yang dituju sesudah kota dipilih */
static void go(int s) {
    if ((s == SALAT || s == KIBLAT) && kt < 0) { k_lanjut = s; s = KOTA; } if (s == SALAT) ke_hari_ini(); if (s == KOTA) { ql[1] = 0; qb[1][0] = 0; saring(); } if (s == SEARCH) smode = 0, search(0);
    if (s == SURAH && sv.started) L[SURAH].sel = AY[sv.last].sura - 1; if (s == TAJ) L[TAJ] = (List){0, 0}; if (s == MENU) L[MENU].sel = 0; if (s == JUMP) { jv = AY[R.cur].no; jd = 0; } push(s); if (s == KIBLAT && !sl.pandu) buka_pandu(); }
static void pilih_kota(void) { if (!nkf) return; set_kota(kf[L[KOTA].sel]); int t = k_lanjut; k_lanjut = 0; pop(); if (t) go(t); else if (SCR == SALAT) ke_hari_ini(); char b[64]; snprintf(b, sizeof b, "%s dipakai", S_(KO[kt].name)); say(b); }
static void type(int ch) {
    if (smode && ch == 0x1d) { L[KOTA].sel = 0; pop(); return; }
    if (ch == 0x1f) { if (qlen) qs[--qlen] = 0; } else if (ch == 0x1d) { if (qlen) { search(1); push(RESULT); } return; } else { if (ch == 0x1e) ch = ' '; if (qlen < 28 && !(ch == ' ' && (!qlen || qs[qlen - 1] == ' '))) { qs[qlen++] = ch; qs[qlen] = 0; } }
    if (smode) saring(); else search(0); dirty = ALL;
}
static void set_val(int i, int d) {
    i = SO[i]; if (i == 9) { if (d > 0) k_lanjut = 0, go(KOTA); return; } if (i == 10) { sl.jam = !sl.jam; sl_simpan(); dirty = ALL; return; } if (i == 11) { sl.penuh = !sl.penuh; sl_simpan(); dirty = ALL; return; }
    if (i == 8) { if (d > 0) { L[ABOUT].sc = 0; ab_h = prose(ABT, 6, 0) + 12; push(ABOUT); } return; } if (i == 7) sv.rep = (sv.rep + d + 5) % 5; else { u8 *v = SVAL(i); int n = !i ? 4 : i < 3 ? 3 : 2; *v = (*v + d + n) % n; }
    if (i == 1) font(sv.ar); TOUCH(); dirty = ALL;
}
static void set_penuh(void) { sl.penuh = !sl.penuh; sl_simpan(); reflow(); if (SCR == READER) say(sl.penuh ? "Tekan stik untuk dua panel" : "Dua panel"); }
static void menu_do(int i) {
    i = MO[i]; if (i == 8) { pop(); set_penuh(); return; }
    if (i == 2) { sv.rep = (sv.rep + 1) % 5; pl.r = 0; TOUCH(); dirty = ALL; return; } if (i == 4) { sp_--; go(JUMP); return; } pop();
    switch (i) { case 0: go(TAJ); break; case 1: if (pl.on) pl_stop(); else pl_from(LOC(R.cur)); break; case 3: toggle_bm(R.cur); break; case 5: go(SEARCH); break; case 6: go(SET); break; case 7: if (pl.on) pl_stop(); app_flush(); sp_ = 0; L[HOME].sel = 0; }
}
static void jump_key(int i) { if (i == 9) { jv /= 10; jd = 1; } else if (i == 11) { if (jv < 1) return; pop(); focus(SU[R.s].first + minv(jv, SU[R.s].n) - 1); moved(); return; } else { int d = i == 10 ? 0 : i + 1; jv = jd ? jv * 10 + d : d; jd = 1; if (jv > SU[R.s].n) jv = SU[R.s].n; } dirty |= BOT; }
static void hit_open(void) { if (!nhit) return; Hit h = hits[L[RESULT].sel]; in_hl = h.kind == 1; open_reader(h.kind == 0 ? SU[h.idx].first : h.kind == 2 ? JZ[h.idx] : h.idx, 0); }
static int ease(int *v, int t) { int d = t - *v; if (!d) return 0; *v += abs(d) < 3 ? d : d / 3 ? d / 3 : d; dirty |= BOT; return 1; }
int app_keluar; static int g_tg;
static void prose_nav(int s) { int m = maxv(0, ltotal(s) - LVH); if (rep & K_DOWN) g_tg += 200; if (rep & K_UP) g_tg -= 200; g_tg = clampi(g_tg, 0, m); if (!t_free) ease(&L[s].sc, g_tg); else g_tg = L[s].sc; }
static void upd(void) {
    if (ex_on && (SCR != GDET || !aud_busy())) ex_stop();
    int s = SCR; if (s != HOME && s != READER && s != SEARCH && s != JUMP && s != GDET && s != ABOUT && s != KIBLAT && s != PANDU) nav(s); if (s != SEARCH) smode = 0;
    if (down & K_B && s != HOME && s != READER) { if (s == SET) { app_flush(); pop(); if (SCR == READER) reflow(); return; } pop(); return; }
    int n, rh; lsize(s, &n, &rh); int e = L[s].sel;
    switch (s) {
    case HOME: { int o = e; if (down & K_START) { app_flush(); app_keluar = 1; return; } if (rep & K_DOWN) e = !e ? 1 : e < 7 ? e + 2 : 0; if (rep & K_UP) e = !e ? 7 : e < 3 ? 0 : e - 2; if (rep & K_RIGHT) e = e ? (e & 1 ? e + 1 : e - 1) : 0; if (rep & K_LEFT) e = e ? (e & 1 ? e + 1 : e - 1) : 0; L[HOME].sel = e; if (o != e) dirty |= BOT; if (down & K_A) { if (e) go(HM[e - 1].scr); else { in_hl = 0; open_reader(sv.started ? sv.last : 0, 1); } } break; }
    case SURAH: if (down & K_A) in_hl = 0, open_reader(SU[e].first, 1); if (down & K_X) go(SEARCH); break;
    case SALAT: if (rep & (K_L | K_LEFT)) ganti_bulan(-1); if (rep & (K_R | K_RIGHT)) ganti_bulan(1); if (down & K_A) ke_hari_ini(); if (down & K_X) k_lanjut = 0, go(KOTA); if (down & K_Y) go(KIBLAT); break;
    case KIBLAT: if (down & K_A) kunci(1); if (down & K_X) kunci(0); if (down & K_Y) { if (K_.on) K_.on = 0, dirty = ALL; else buka_pandu(); } break;
    case PANDU: if (rep & (K_RIGHT | K_R) && pd < NPD - 1) pd++, dirty = ALL; if (rep & (K_LEFT | K_L) && pd) pd--, dirty = ALL; if (down & K_A) { if (pd < NPD - 1) pd++, dirty = ALL; else pop(); } break;
    case KOTA: if (down & K_A) pilih_kota(); if (down & (K_X | K_START)) { smode = 1; push(SEARCH); } break;
    case JUZ: if (down & K_A) in_hl = 0, open_reader(JZ[e], 1); break;
    case MARKS: if (down & K_A && n) in_hl = 0, open_reader(sv.bm[e], 1); if (down & K_Y && n) { toggle_bm(sv.bm[e]); if (e >= sv.nbm) L[MARKS].sel = maxv(0, sv.nbm - 1); dirty = ALL; } break;
    case RESULT: if (down & K_A) hit_open(); break;
    case SEARCH: { int o = kx + ky * 10; if (rep & K_LEFT) kx = (kx + 9) % 10; if (rep & K_RIGHT) kx = (kx + 1) % 10; if (rep & K_DOWN) ky = (ky + 1) % 4; if (rep & K_UP) ky = (ky + 3) % 4; if (o != kx + ky * 10) dirty |= BOT; if (rep & K_A) type(KB[ky][kx]); else if (rep & K_Y) type(0x1f); else if (rep & K_X) type(0x1e); else if (down & (K_START | K_R)) type(0x1d); break; }
    case GUIDE: if (down & K_A) open_g(e, 1), g_tg = 0; break;
    case GDET: { const Guide *g = &GU[gd_id]; prose_nav(s); if (g->nex) { if (down & K_RIGHT) ex_stop(), gd_ex = (gd_ex + 1) % g->nex, dirty = ALL; if (down & K_LEFT) ex_stop(), gd_ex = (gd_ex + g->nex - 1) % g->nex, dirty = ALL; if (down & (K_X | K_SELECT)) ex_play(); if (down & K_A) ex_stop(), in_hl = 0, open_reader(GE[g->ex + gd_ex].aya, 0); } if (down & K_R) open_g((gd_id + 1) % N_GUIDE, 0), g_tg = 0; if (down & K_L) open_g((gd_id + N_GUIDE - 1) % N_GUIDE, 0), g_tg = 0; break; }
    case ABOUT: prose_nav(s); break;
    case TAJ: if (down & K_A && n) open_g(guide_of(fi[e].rule), 1), g_tg = 0; if (down & K_X) pop(); break;
    case SET: if (down & (K_RIGHT | K_A)) set_val(e, 1); else if (down & K_LEFT) set_val(e, -1); if (SCR == SET && down & K_START) { app_flush(); pop(); if (SCR == READER) reflow(); } break;
    case MENU: if (down & K_A) menu_do(e); break;
    case JUMP: { int d = (rep & K_UP ? 1 : 0) - (rep & K_DOWN ? 1 : 0) + (rep & K_RIGHT ? 10 : 0) - (rep & K_LEFT ? 10 : 0) + (rep & K_R ? 50 : 0) - (rep & K_L ? 50 : 0), N = SU[R.s].n; if (d) { jv = abs(d) == 1 ? (jv + d < 1 ? N : jv + d > N ? 1 : jv + d) : clampi(jv + d, 1, N); jd = 0; dirty |= BOT; } if (down & K_A) jump_key(11); break; }
    case READER: {
        if (down & K_PENUH) { set_penuh(); return; }
        if (rep & (K_UP | K_DOWN)) { int c0 = R.cur, s0 = R.s; t_free = 0; step(rep & K_DOWN ? 1 : -1); if (pl.on && R.s == s0 && R.cur != c0 && !pl.paused) pl_play(LOC(R.cur)); }
        if (rep & (K_L | K_R)) page(rep & K_R ? 1 : -1), pl.hold = 1;
        if (down & K_RIGHT && R.s < 113) load_surah(R.s + 1, 0), moved(); if (down & K_LEFT && R.s) load_surah(R.s - 1, 0), moved();
        if (!t_free) ease(&R.sc, R.tg); else R.tg = R.sc;
        if (down & K_A) { go(MENU); return; } if (down & K_X) { go(TAJ); return; } if (down & K_Y) toggle_bm(R.cur); if (down & K_START) { go(SET); return; } if (down & K_SELECT) { pl_toggle(); return; }
        if (down & K_B) { if (pl.on) pl_stop(); else { app_flush(); in_hl = 0; pop(); if (SCR == HOME) L[HOME].sel = 0; } } }
    }
}
/* ---- sentuhan ---- */
static struct { int on, x0, y0, x, y, drag, v, kiri; } T_; static u32 inj;
static int *t_scroll(int *m) { int s = SCR; if (s == HOME || s == SEARCH || s == JUMP || s == KIBLAT || s == PANDU) return 0; if (s == READER) { *m = maxv(0, R.h - BVH); return &R.sc; } *m = maxv(0, ltotal(s) - lvh(s)); return &L[s].sc; }
static void t_move(int d) { int m, *s = t_scroll(&m); if (!s) return; int o = *s; *s = clampi(o + d, 0, m); if (*s == o) { T_.v = 0; return; } dirty |= BOT; t_free = 1; }
static void t_kiri(int x, int y) {                          /* ketuk di panel kiri */
    switch (SCR) {
    case READER: if (PENUH && y >= SH - PBH) { if (x >= pbx(0)) { static const u32 k[3] = {K_A, K_SELECT, K_PENUH}; inj = k[clampi((x - pbx(0)) / 86, 0, 2)]; } break; }
        for (int i = 0; i < nhb; i++) if (y / ALH[Z] == hb[i].l && x >= hb[i].x0 && x < hb[i].x1 && hb[i].a != R.cur && AY[hb[i].a].sura - 1 == R.s) { int pg = R.pg, k = LOC(hb[i].a); newcur(hb[i].a); R.pg = pg; moved(); if (pl.on && !pl.paused) pl_play(k); break; } break;
    case MENU: case JUMP: inj = K_B; break;
    case HOME: if (y > 228) go(SALAT); else { L[HOME].sel = 0; inj = K_A; } break;
    case SEARCH: if (smode) { int k = kota_dekat(x, y); if (k >= 0) { L[KOTA].sel = k; dirty = ALL; } break; } { int i = (y - 40) / HITH; if (y < 40 || i >= minv(nhit, HITN)) break; Hit h = hits[i]; in_hl = 0; open_reader(h.kind == 0 ? SU[h.idx].first : h.kind == 2 ? JZ[h.idx] : h.idx, 0); } break;
    case KOTA: { int k = kota_dekat(x, y); if (k >= 0) { L[KOTA].sel = k; t_free = 0; dirty = ALL; } else if (y > 222) inj = K_A; break; }
    case GDET: inj = K_RIGHT; break; case PANDU: inj = x < 60 && pd ? K_L : K_A; break;
    case SURAH: case JUZ: case MARKS: case RESULT: case GUIDE: case TAJ: inj = K_A; break;
    case SALAT: if (y < 60 && x < 250) inj = K_X;
    }
}
static void t_tap(int x, int y) {
    int s = SCR; if (s != HOME && y < BH0 && x < 60) { if (s == READER && pl.on) pl_stop(); inj = K_B; return; }
    switch (s) {
    case HOME: if (y < 76) L[HOME].sel = 0; else if (y < 346) L[HOME].sel = 1 + clampi((y - 78) / 67, 0, 3) * 2 + (x >= SW / 2); inj = K_A; break;
    case SEARCH: { if (y >= 270 && y < 318) { type(0x1d); break; } int r = (y - KY0 + 2) / KRH, c = (x - 3) / 25; if (y < KY0 - 2 || c < 0 || c > 9 || r > 3) return; ky = r; kx = c; inj = K_A; break; }
    case JUMP: { int c = (x - 11) / 78, r = (y - 125) / 56; if (x >= 11 && c < 3 && y >= 125 && r < 4) jump_key(r * 3 + c); break; }
    case READER: if (y < BH0) { if (x >= 202) { t_free = 0; R.tg = x >= 228 ? maxv(0, R.h - BVH) : 0; R.sc = R.tg; inj = x >= 228 ? K_DOWN : K_UP; } } else if (y >= SH - TBH) { static const u32 k[5] = {K_A, K_X, K_Y, K_SELECT, K_START}; inj = k[clampi(x / 51, 0, 4)]; } break;
    case PANDU: if (y >= SH - 62) inj = x < SW / 2 && pd ? K_L : K_A; break;
    case KIBLAT: if (y < BH0) { if (x > SW - 80) buka_pandu(); } else if (y >= kbtn(0) - 3 && y < kbtn(1) - 3) inj = K_A; else if (y >= kbtn(1) - 3) inj = K_X; else if (K_.on) inj = K_Y; break;
    case GDET: if (y < BH0 && x > SW - 100) inj = K_X; break;
    case ABOUT: break;
    default: { int n, rh; lsize(s, &n, &rh); if (y < ltop(s)) return; if ((s == SALAT || s == KOTA) && y >= SH - TBH) { static const u32 k[2][4] = {{K_L, K_R, K_A, K_X}, {K_X, K_X, K_A, K_A}}; inj = k[s == KOTA][clampi(x / 64, 0, 3)]; return; }
        for (int i = 0; i < n; i++) { int q = rowy(s, i); if (y >= q && y < q + rh) { int sama = L[s].sel == i; L[s].sel = i; t_free = 1; dirty = ALL; if (s == SALAT || (s == KOTA && !sama)) break; int o = s == SET ? SO[i] : 0; inj = s == SET && (o < 3 || o == 7) && x > SW - 110 && x < SW - 62 ? K_LEFT : K_A; } } }
    } dirty |= BOT;
}
void app_touch(int on, int x, int y) {                       /* satuan tata letak seluruh layar */
    if (on && !T_.on) { T_.on = 1; T_.kiri = x < TW || (PENUH && SCR == READER); T_.x0 = T_.x = x; T_.y0 = T_.y = y; T_.drag = T_.v = 0; return; }
    if (on) { if (!T_.drag && (abs(x - T_.x0) > 7 || abs(y - T_.y0) > 7)) { T_.drag = 1; T_.y = y; } if (T_.drag && !T_.kiri) { int d = T_.y - y; T_.v = (T_.v * 2 + d * 16 * 3) / 5; if (d) t_move(d); } T_.y = y; T_.x = x; return; }
    if (T_.on) { T_.on = 0; if (!T_.drag) { T_.v = 0; if (T_.kiri) t_kiri(T_.x0, T_.y0); else t_tap(T_.x0 - TW, T_.y0); } else if (T_.kiri && SCR == READER && abs(T_.x - T_.x0) > 40 && abs(T_.x - T_.x0) > abs(T_.y - T_.y0)) inj = T_.x > T_.x0 ? K_R : K_L; return; }      /* geser ke kanan = halaman berikut, seperti mushaf */
    if (abs(T_.v) > 12) { t_move(T_.v / 16); T_.v = T_.v * 15 / 16; } else T_.v = 0;
}
int app_update(u32 h) {
    if (h) T_.v = 0; down = h & ~held; rep = down; if (h && h == held) { if (++rept > 22 && rept % 5 == 0) rep = h & (K_UP | K_DOWN | K_LEFT | K_RIGHT | K_L | K_R | K_Y | K_A); } else rept = 0; if (rept && SCR != SEARCH) rep &= ~(K_Y | K_A);
    held = h; if (inj) { down = rep = inj; inj = 0; } frame++; if (toast_t && !--toast_t) dirty |= BOT;
    static int svt; if (sv_dirty) { if (++svt > 240) { app_flush(); svt = 0; } } else svt = 0;
    jam_tick(); upd(); pl_tick(); kiblat_tick(); if (rderr) { rderr = 0; say("Kartu gagal dibaca"); } int r = dirty; dirty = 0; return r;
}
static int muat(void) {                                     /* bagian yang bergantung pada resolusi */
    IC_RECT = load("ICRC"); LG = load("LGL_"); TI = (Tex){load("ICON"), 256 * SC, 128 * SC}; TP = (Tex){load("PATT"), 64 * SC, 64 * SC}; LX = (Tex){load("LTX_"), 512 * SC, sect("LTX_")->len / (512 * SC)}; TM = (Tex){load("PETA"), 368 * SC, sect("PETA")->len / (368 * SC)};
    return IC_RECT && LG && TI.px && TP.px && LX.px && TM.px && font(sv.ar);
}
void app_scale(int sc) { SC = sc; muat(); lay_s = -1; if (sv.started || sp_) { layout(); int k = LOC(R.cur); R.pg = k > 0 ? aln[k] / BRS : 0; R.h = body(0, 0); R.sc = R.tg = 0; } if (SCR == GDET) gd_h = prose(S_(GU[gd_id].body), 6, 0) + 12; if (SCR == ABOUT) ab_h = prose(ABT, 6, 0) + 12; dirty = ALL; }
const char *app_init(const u8 *data, u32 len) {
    DT = data; DN = len; if (len < 4096 || memcmp(DT, "QRS1", 4) || ((const u32 *)DT)[1] > 90) return "quran.dat tidak cocok.";
#define G(v, t) if (!(v = load(t))) return "quran.dat rusak: " t
    G(SU, "SURA"); G(AY, "AYAT"); G(NO, "NOTE"); G(TH, "THEM"); G(GU, "GUID"); G(GE, "GEXA"); G(GR, "GRUP"); G(GT, "GTOK"); G(TK, "TOKS"); G(JZ, "JUZ_"); G(NB, "NUMB"); G(FO, "FOLD"); G(ST, "STRS"); G(KO, "KOTA");
    o_cold = sect("COLD")->off; o_find = sect("FIND")->off; o_strf = sect("STRF")->off; n_strf = sect("STRF")->len; o_sltf = sect("SLTF")->off; n_sltf = sect("SLTF")->len;
    int got = plat_load(0, &sv, sizeof sv);
    if (got != sizeof sv || sv.magic != 0x31304c54 || sv.sum != svsum(&sv) || sv.last >= NA || sv.nbm > MAXBM || sv.theme > 3 || sv.ar > 2 || sv.tr > 2) { memset(&sv, 0, sizeof sv); sv.magic = 0x31304c54; sv.ar = 1; sv.tr = 1; sv.tajwid = sv.showtr = sv.shownote = 1; }
    for (int i = 0; i < sv.nbm; i++) if (sv.bm[i] >= NA) sv.nbm = 0; if (sv.rep > 4) sv.rep = 0;
    if (plat_load(1, &sl, sizeof sl) != sizeof sl || sl.magic != 0x314c5354 || sl.sum != (sl.magic ^ sl.kode * 2654435761u ^ sl.jam)) memset(&sl, 0, sizeof sl); else for (int i = 0; i < N_KOTA; i++) if (KO[i].kode == sl.kode) kt = i; sl.jam = !!sl.jam; sl.penuh = !!sl.penuh;
    if (!muat()) return "Huruf di quran.dat rusak.";
    int y = 0; for (int i = 0; i < N_GUIDE; i++) { if (!i || GU[i].group != GU[i - 1].group) y += 21; guide_y[i] = y; y += 32; } guide_y[N_GUIDE] = y; stack[0] = HOME; sp_ = 0; dirty = ALL; return 0;
}
#ifdef HOST
void host_type(const char *s) { qlen = 0; for (; *s && qlen < 28; s++) qs[qlen++] = *s == '_' ? ' ' : *s; qs[qlen] = 0; type(0x1d); }
int host_scr(void) { return SCR; } int host_nhit(void) { return nhit; }
void host_check(void) {                                /* setiap kata tampil tepat sekali, tidak ada yang keluar layar */
    for (int z = 0; z < 3; z++) { font(z); int pages = 0, wide = 0, bad = 0, mx = 0; for (int s = 0; s < 114; s++) { R.s = s; layout(); mx = maxv(mx, nln); pages += NPG; int i = SU[s].first, j = 0;
        for (int l = 0; l < nln; l++) { if (ln[l].it >= BASM) continue; if (SU[s].first + ln[l].ay != i || ln[l].it != j) bad++; int w = 0; Ln e = ln[l + 1]; while (LOC(i) < e.ay || (LOC(i) == e.ay && LOC(i) < SU[s].n && j < e.it)) { w += aw(item(i, j)) + ASP[z]; if (++j >= nitem(i)) j = 0, i++; } if (w - ASP[z] > AWM) wide++; }
        if (i != SU[s].first + SU[s].n) bad++; int n = 0; load_surah(s, 0); while (R.s == s) { n++; int p = R.pg; if (!in_page(LOC(R.cur))) bad++; page(1); if (R.s == s && R.pg == p) break; if (R.s == s && R.pg != p + 1) bad++; } R.s = s; layout(); if (n != NPG) bad++; }
        printf("ukuran %d: halaman %d, baris terbanyak %d, lebih lebar %d, salah %d\n", z, pages, mx, wide, bad); }
    font(sv.ar); int m = 0; for (int a = 0; a < NA; a++) { R.s = AY[a].sura - 1; R.cur = a; m = maxv(m, body(0, 0)); finds(a); if (AY[a + 1].find - AY[a].find > 256) printf("temuan > 256 di %d\n", a); } printf("terjemahan tertinggi %d px\n", m); fi_a = -1; R.s = 0; layout();
}
#endif
