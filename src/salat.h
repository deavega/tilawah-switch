/* Waktu salat (kriteria Kemenag RI) dan arah kiblat. Mandiri, tanpa ketergantungan. */
#pragma once
enum { W_IMSAK, W_SUBUH, W_TERBIT, W_DUHA, W_ZUHUR, W_ASAR, W_MAGRIB, W_ISYA, W_N };
long hari_jd(int y, int m, int d);                          /* nomor hari Julian (siang) */
void jd_tgl(long j, int *y, int *m, int *d);
void waktu_salat(int y, int m, int d, double lat, double lon, double tz, double elv, int out[W_N]);      /* menit sejak 00.00 */
double kiblat(double lat, double lon);                      /* derajat dari utara sejati, searah jarum jam */
double jarak_kabah(double lat, double lon);                 /* km */
void matahari(double ut_jd, double lat, double lon, double *az, double *alt);                /* derajat */
