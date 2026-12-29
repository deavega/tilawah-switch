/* Perender piksel 32 bit untuk dua panel dalam satu layar. */
#include "gfx.h"
#include <math.h>
u32 *fb; int SC = 2; static u32 *F; static int ST, W, H, l0, l1, c0, c1;
void d_target(int s) { ST = FBW; F = fb + (s == 1 ? TW * SC : 0); W = (s == 2 ? 640 : s ? SW : TW) * SC; H = FBH; l0 = c0 = 0; l1 = W; c1 = H; }
void d_clip(int x, int y, int w, int h) { if (!w) { l0 = c0 = 0; l1 = W; c1 = H; return; } l0 = x < 0 ? 0 : x; c0 = y < 0 ? 0 : y; l1 = x + w > W ? W : x + w; c1 = y + h > H ? H : y + h; }
static inline u32 mix(u32 d, u32 c, u32 a) { u32 b = 256 - a, rb = ((d & 0xff00ff) * b + (c & 0xff00ff) * a) >> 8, g = ((d & 0xff00) * b + (c & 0xff00) * a) >> 8; return 0xff000000u | (rb & 0xff00ff) | (g & 0xff00); }      /* a: 0..256 */
void d_rect(int x, int y, int w, int h, u32 c) {
    if (x < l0) w -= l0 - x, x = l0; if (y < c0) h -= c0 - y, y = c0; if (x + w > l1) w = l1 - x; if (y + h > c1) h = c1 - y; if (w <= 0 || h <= 0) return;
    u32 a = c >> 24, *d = F + y * ST + x; if (a == 255) { for (; h--; d += ST) for (int i = 0; i < w; i++) d[i] = c; return; } a += a >> 7; for (; h--; d += ST) for (int i = 0; i < w; i++) d[i] = mix(d[i], c, a);
}
void d_grad(int x, int y, int w, int h, u32 t, u32 b) { for (int j = 0; j < h; j++) d_rect(x, y + j, w, 1, 0xff000000u | (mix(t, b, j * 256 / h) & 0xffffff)); }
void d_spr(const Tex *t, int u, int v, int w, int h, int x, int y, u32 c) {
    int d; if ((d = l0 - x) > 0) u += d, w -= d, x = l0; if ((d = c0 - y) > 0) v += d, h -= d, y = c0; if (x + w > l1) w = l1 - x; if (y + h > c1) h = c1 - y; if (w <= 0 || h <= 0) return;
    u32 al = c >> 24; al += al >> 7; const u8 *p = t->px + v * t->w + u; u32 *q = F + y * ST + x, k = c | 0xff000000u;
    for (; h--; p += t->w, q += ST) for (int i = 0; i < w; i++) { u32 a = p[i]; if (!a) continue; a = (a + (a >> 7)) * al >> 8; q[i] = a >= 256 ? k : mix(q[i], k, a); }
}
static void dot(int x, int y, float a, u32 c) { if (a <= 0) return; if (a > 1) a = 1; u32 *q = F + y * ST + x; *q = mix(*q, c | 0xff000000u, (u32)(a * ((c >> 24) + ((c >> 24) >> 7)))); }
void d_poly(const float *p, int n, u32 c) {                /* cakupan = jarak ke tiap sisi, dipotong 0..1 */
    float x0 = 1e9, x1 = -1e9, y0 = 1e9, y1 = -1e9, ar = 0; for (int i = 0; i < n; i++) { float x = p[2 * i], y = p[2 * i + 1], X = p[(2 * i + 2) % (2 * n)], Y = p[(2 * i + 3) % (2 * n)]; ar += x * Y - X * y; if (x < x0) x0 = x; if (x > x1) x1 = x; if (y < y0) y0 = y; if (y > y1) y1 = y; }
    int a = (int)floorf(x0) - 1, b = (int)ceilf(x1) + 1, e = (int)floorf(y0) - 1, f = (int)ceilf(y1) + 1; if (a < l0) a = l0; if (b > l1) b = l1; if (e < c0) e = c0; if (f > c1) f = c1; float sg = ar < 0 ? -1 : 1;
    for (int y = e; y < f; y++) for (int x = a; x < b; x++) { float k = 1; for (int i = 0; i < n && k > 0; i++) { float px = p[2 * i], py = p[2 * i + 1], dx = p[(2 * i + 2) % (2 * n)] - px, dy = p[(2 * i + 3) % (2 * n)] - py, L = sqrtf(dx * dx + dy * dy); if (L < 1e-3f) continue; float d = sg * (dx * (y + .5f - py) - dy * (x + .5f - px)) / L + .5f; if (d < k) k = d; } dot(x, y, k, c); }
}
void d_ring(float cx, float cy, float r0, float r1, u32 c) {
    int a = (int)(cx - r1) - 1, b = (int)(cx + r1) + 2, e = (int)(cy - r1) - 1, f = (int)(cy + r1) + 2; if (a < l0) a = l0; if (b > l1) b = l1; if (e < c0) e = c0; if (f > c1) f = c1;
    for (int y = e; y < f; y++) for (int x = a; x < b; x++) { float d = hypotf(x + .5f - cx, y + .5f - cy), k = r1 - d + .5f, i = d - r0 + .5f; if (r0 > 0 && i < k) k = i; dot(x, y, k, c); }
}
