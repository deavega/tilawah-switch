/* Simulator desktop satu layar lebar. host quran.dat simpan keluaran < skrip */
#include "gfx.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const char *svp; s64 host_t = 1798518000; int host_z = 420; double host_yaw; int host_sensor = 1;      /* 29 Des 2026 11.00 WIB */
static void nm(char *b, int id) { snprintf(b, 300, id ? "%s.salat" : "%s", svp); }
void plat_save(int id, const void *p, int n) { char b[300]; nm(b, id); FILE *f = fopen(b, "wb"); fwrite(p, 1, n, f); fclose(f); } int plat_load(int id, void *p, int n) { char b[300]; nm(b, id); FILE *f = fopen(b, "rb"); if (!f) return 0; n = fread(p, 1, n, f); fclose(f); return n; }
s64 plat_now(int *z) { *z = host_z; return host_t; } int plat_yaw(double *d) { *d = host_yaw; return host_sensor; }
static u32 ao[300]; static double ap; static int ak = -1, apz;
int aud_open(int s, int n) { char b[300]; if (s < 0) strcpy(b, "romfs/contoh.mur"); else snprintf(b, 300, "%s/%03d.mur", getenv("MUR") ? getenv("MUR") : "/tmp", s + 1); FILE *f = fopen(b, "rb"); if (!f) return 0; u32 h[2]; int ok = fread(h, 4, 2, f) == 2 && h[1] == (u32)n && fread(ao, 4, n + 2, f) == (size_t)n + 2; fclose(f); return ok; }
void aud_play(int k) { ak = k; ap = 0; } void aud_pause(int p) { apz = p; } void aud_stop(void) { ak = -1; } int aud_busy(void) { if (ak < 0) return 0; if (!apz) ap += 8000 / 60.; return ap < ao[ak + 1] - ao[ak]; } int aud_pm(void) { u32 z = ao[ak + 1] - ao[ak]; return z ? (int)(ap * 1000 / z) : 1000; }
const char *aud_why(void) { return "Murotal surah ini belum disalin"; }
static void shot(const char *d, const char *n) { char b[300]; snprintf(b, 300, "%s/%s.ppm", d, n); FILE *f = fopen(b, "wb"); fprintf(f, "P6 %d %d 255\n", FBW, FBH); for (int i = 0; i < FBW * FBH; i++) { u8 q[3] = {fb[i], fb[i] >> 8, fb[i] >> 16}; fwrite(q, 1, 3, f); } fclose(f); }
static void U(u32 k) { if (app_update(k)) app_draw(); }
extern void host_type(const char *), host_check(void); extern int host_nhit(void);
int main(int c, char **v) {
    FILE *D = fopen(v[1], "rb"); fseek(D, 0, 2); long dn = ftell(D); rewind(D); u8 *dt = malloc(dn); if (fread(dt, 1, dn, D) != (size_t)dn) return 1; svp = v[2]; SC = getenv("SC") ? atoi(getenv("SC")) : 2; fb = calloc(1920 * 1080, 4); const char *e = app_init(dt, dn); if (e) return puts(e), 1; char w[64]; const char *K = "udlrabxyLResf"; (void)c;
    while (scanf("%63s", w) == 1) {
        if (*w == '@') { app_draw(); shot(v[3], w + 1); continue; } if (*w == '.') { int k = atoi(w + 1); while (k--) { app_touch(0, 0, 0); U(0); } continue; } if (*w == '=') { host_type(w + 1); printf("cari %s: %d hasil\n", w + 1, host_nhit()); U(0); continue; } if (!strcmp(w, "CHECK")) { host_check(); continue; }
        if (*w == 'T') { host_t = atoll(w + 1); U(0); U(0); continue; } if (*w == 'Z') { host_z = atoi(w + 1); U(0); continue; } if (*w == 'Y') { host_yaw = atof(w + 1); U(0); continue; } if (*w == 'S') { app_scale(atoi(w + 1)); continue; }
        if (*w == '+' || *w == '>') { int x, y, X, Y; if (*w == '>') sscanf(w + 1, "%d,%d,%d,%d", &x, &y, &X, &Y); else sscanf(w + 1, "%d,%d", &x, &y), X = x, Y = y; int nf = *w == '+' ? 4 : 12; for (int i = 0; i <= nf; i++) { app_touch(1, x + (X - x) * i / nf, y + (Y - y) * i / nf); U(0); } for (int i = 0; i < 40; i++) { app_touch(0, 0, 0); U(0); } continue; }
        if (!strcmp(w, "RAND")) { srand(getenv("SEED") ? atoi(getenv("SEED")) : 5); int x = 0, y = 0, on = 0; for (int i = 0; i < 300000; i++) { host_t += rand() % 40; if (rand() % 20000 == 0) host_t += (rand() % 4000 - 1000) * 86400LL; host_yaw += rand() % 7 - 3; if (rand() % 3000 == 0) host_sensor = !host_sensor; if (rand() % 20000 == 0) app_scale(5 - SC); if (rand() % 9 == 0) { on = !on; if (on) x = rand() % 640, y = rand() % 360; } if (on && rand() % 2) x += rand() % 31 - 15, y += rand() % 41 - 20; if (x < 0) x = 0; if (y < 0) y = 0; if (x > 639) x = 639; if (y > 359) y = 359; app_touch(on, x, y); int m = app_update(rand() % 6 ? 0 : 1u << (rand() % 13)); if (m && rand() % 25 == 0) app_draw(); } continue; }
        int m = 1; char *p = w; if (*p >= '0' && *p <= '9') m = strtol(p, &p, 10); while (m--) { app_touch(0, 0, 0); U(1u << (strchr(K, *p) - K)); app_touch(0, 0, 0); U(0); } for (int i = 0; i < 30; i++) U(0);
    }
    app_flush(); return 0;
}
