#pragma once
#include <stdint.h>
#ifndef HOST
#include <switch/types.h>
#else
typedef uint64_t u64; typedef uint32_t u32; typedef uint16_t u16; typedef uint8_t u8; typedef int8_t s8; typedef int16_t s16; typedef int32_t s32; typedef int64_t s64;
#endif
/* Satuan tata letak: layar 640x360 = panel kiri 384 (mushaf) + panel kanan 256. SC piksel per satuan: 2 = 720p, 3 = 1080p. */
#define TW 384
#define SW 256
#define SH 360
extern int SC;
#define FBW (640 * SC)
#define FBH (360 * SC)
/* warna: 0xAABBGGRR */
#define HEX(h) (0xff000000u | (((h) & 0xff) << 16) | ((h) & 0xff00) | (((h) >> 16) & 0xff))
#define ALPHA(c, a) (((c) & 0xffffffu) | ((u32)(a) << 24))
typedef struct { const u8 *px; u16 w, h; } Tex;            /* A8 lurus */
/* gambar.c: perender piksel, dipakai bersama simulator */
extern u32 *fb;
void d_target(int s);                                      /* 0 = panel kiri, 1 = panel kanan, 2 = seluruh layar */
void d_rect(int x, int y, int w, int h, u32 c);
void d_grad(int x, int y, int w, int h, u32 top, u32 bot);
void d_spr(const Tex *t, int u, int v, int w, int h, int x, int y, u32 c);
void d_clip(int x, int y, int w, int h);                   /* w = 0: seluruh panel */
void d_poly(const float *p, int n, u32 c);                 /* segi-n cembung, tepi halus */
void d_ring(float cx, float cy, float r0, float r1, u32 c);
enum { K_UP = 1, K_DOWN = 2, K_LEFT = 4, K_RIGHT = 8, K_A = 16, K_B = 32, K_X = 64, K_Y = 128, K_L = 256, K_R = 512, K_START = 1024, K_SELECT = 2048, K_PENUH = 4096 };
/* platform */
void plat_save(int id, const void *p, int n);              /* 0 = save.dat, 1 = salat.dat */
int plat_load(int id, void *p, int n);
s64 plat_now(int *zona);                                   /* detik Unix (UTC) dan selisih zona jam konsol, menit */
int plat_yaw(double *deg);                                 /* putaran mendatar kumulatif, searah jarum jam; 0 bila tanpa sensor, selain itu nomor sesi (berubah bila sempat terputus) */
int aud_open(int surah, int n);
void aud_play(int k);
void aud_pause(int p);
void aud_stop(void);
int aud_busy(void);
int aud_pm(void);
const char *aud_why(void);                                 /* alasan aud_open gagal */
/* aplikasi */
const char *app_init(const u8 *data, u32 len);             /* 0 bila berhasil, atau pesan kesalahan */
void app_scale(int sc);                                    /* ganti 720p/1080p */
void app_touch(int on, int x, int y);                      /* satuan tata letak, seluruh layar */
int app_update(u32 held);                                  /* 60x/detik; 1 = gambar ulang */
void app_draw(void);
void app_flush(void);
extern int app_keluar;                                     /* 1 setelah + ditekan di beranda */
