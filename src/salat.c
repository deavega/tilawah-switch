#include "salat.h"
#include <math.h>
#define D2R (3.14159265358979323846 / 180)
#define KA_LAT 21.4225                                      /* Ka'bah */
#define KA_LON 39.8262
long hari_jd(int y, int m, int d) { int a = (14 - m) / 12, Y = y + 4800 - a, M = m + 12 * a - 3; return d + (153 * M + 2) / 5 + 365L * Y + Y / 4 - Y / 100 + Y / 400 - 32045; }
void jd_tgl(long j, int *y, int *m, int *d) { long a = j + 32044, b = (4 * a + 3) / 146097, c = a - 146097 * b / 4, e = (4 * c + 3) / 1461, f = c - 1461 * e / 4, g = (5 * f + 2) / 153; *d = f - (153 * g + 2) / 5 + 1; *m = g + 3 - 12 * (g / 10); *y = 100 * b + e - 4800 + g / 10; }
static double wrap(double x) { x = fmod(x, 360); return x < 0 ? x + 360 : x; }
/* posisi matahari (Meeus, ketelitian ~0,01 derajat): deklinasi dan perata waktu (menit) */
static void surya(double jd, double *dec, double *eot) {
    double T = (jd - 2451545.0) / 36525, L0 = wrap(280.46646 + T * (36000.76983 + T * .0003032)), M = wrap(357.52911 + T * (35999.05029 - .0001537 * T)) * D2R, e = .016708634 - T * (.000042037 + .0000001267 * T);
    double C = (1.914602 - T * (.004817 + .000014 * T)) * sin(M) + (.019993 - .000101 * T) * sin(2 * M) + .000289 * sin(3 * M), om = (125.04 - 1934.136 * T) * D2R, lam = (L0 + C - .00569 - .00478 * sin(om)) * D2R;
    double ep = (23 + (26 + (21.448 - T * (46.815 + T * (.00059 - T * .001813))) / 60) / 60 + .00256 * cos(om)) * D2R, y = tan(ep / 2), l = L0 * D2R; y *= y;
    *dec = asin(sin(ep) * sin(lam)); *eot = 4 / D2R * (y * sin(2 * l) - 2 * e * sin(M) + 4 * e * y * sin(M) * cos(2 * l) - .5 * y * y * sin(4 * l) - 1.25 * e * e * sin(2 * M));
}
/* menit (pecahan) saat tinggi matahari = h derajat; arah -1 pagi, +1 sore; asar: h dihitung dari bayangan */
static double saat(double jd0, double lat, double lon, double tz, double h, int arah, int asar) {
    double t = arah < 0 ? 360 : arah ? 1080 : 720, dec, eq; if (asar) t = 930;
    for (int i = 0; i < 4; i++) {
        surya(jd0 - .5 + (t / 60 - tz) / 24, &dec, &eq); double noon = 720 - 4 * lon - eq + tz * 60, H = h * D2R; if (!arah) { t = noon; continue; }
        if (asar) H = atan(1 / (1 + tan(fabs(lat * D2R - dec)))); double c = (sin(H) - sin(lat * D2R) * sin(dec)) / (cos(lat * D2R) * cos(dec)); if (c > 1) c = 1; if (c < -1) c = -1; t = noon + arah * 4 * acos(c) / D2R;
    }
    return t;
}
#ifndef IH
#define IH 2                                                /* ihtiyat, menit */
#endif
static int naik(double t) { return (int)ceil(t - 1e-6) + IH; }
void waktu_salat(int y, int m, int d, double lat, double lon, double tz, double elv, int o[W_N]) {
    double j = hari_jd(y, m, d), h0 = -(.8333 + .0347 * sqrt(elv > 0 ? elv : 0)); o[W_SUBUH] = naik(saat(j, lat, lon, tz, -20, -1, 0)); o[W_IMSAK] = o[W_SUBUH] - 10; o[W_TERBIT] = (int)floor(saat(j, lat, lon, tz, h0, -1, 0)) - IH; o[W_DUHA] = naik(saat(j, lat, lon, tz, 4.5, -1, 0));
    o[W_ZUHUR] = naik(saat(j, lat, lon, tz, 0, 0, 0)) + 1; o[W_ASAR] = naik(saat(j, lat, lon, tz, 0, 1, 1)); o[W_MAGRIB] = naik(saat(j, lat, lon, tz, h0, 1, 0)); o[W_ISYA] = naik(saat(j, lat, lon, tz, -18, 1, 0));
}
double kiblat(double lat, double lon) { double p = lat * D2R, k = KA_LAT * D2R, dl = (KA_LON - lon) * D2R; return wrap(atan2(sin(dl), cos(p) * tan(k) - sin(p) * cos(dl)) / D2R); }
double jarak_kabah(double lat, double lon) { double p = lat * D2R, k = KA_LAT * D2R, a = sin((p - k) / 2), b = sin((KA_LON - lon) * D2R / 2); return 2 * 6371.0088 * asin(sqrt(a * a + cos(p) * cos(k) * b * b)); }
void matahari(double jd, double lat, double lon, double *az, double *alt) {
    double dec, eq, p = lat * D2R; surya(jd, &dec, &eq); double ut = (jd + .5 - floor(jd + .5)) * 1440, H = (ut + eq + 4 * lon - 720) / 4 * D2R;
    *alt = asin(sin(p) * sin(dec) + cos(p) * cos(dec) * cos(H)) / D2R; *az = wrap(atan2(-sin(H), cos(p) * tan(dec) - sin(p) * cos(H)) / D2R);
}
