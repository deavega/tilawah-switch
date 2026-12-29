/* dibuat oleh tools/build.py */
#pragma once
enum {
  R_GHUNNAH = 1,
  R_IDGHAM_BIGHUNNAH = 2,
  R_IDGHAM_BILAGHUNNAH = 3,
  R_IKHFA = 4,
  R_IQLAB = 5,
  R_IZHAR = 6,
  R_IKHFA_SYAFAWI = 7,
  R_IDGHAM_MIMI = 8,
  R_IZHAR_SYAFAWI = 9,
  R_QALQALAH_SUGRA = 10,
  R_QALQALAH_KUBRA = 11,
  R_MAD_WAJIB = 12,
  R_MAD_JAIZ = 13,
  R_MAD_LAZIM = 14,
  R_MAD_ARID = 15,
  R_MAD_LIN = 16,
  R_MAD_IWAD = 17,
  R_IDGHAM_LAIN = 18,
  R_SYAMSIYAH = 19,
  R_QAMARIYAH = 20,
  R_NUN_WIQAYAH = 21,
  R_SAKTAH = 22,
  R_IMALAH = 23,
  R_ISYMAM = 24,
  R_TASHIL = 25,
  R_SIN_KECIL = 26,
  R_SAJDAH = 27,
  R_COUNT = 28, SIGN_COLOR = 63,
  N_GUIDE = 35, N_GROUP = 7, N_THEME = 1137, N_KOTA = 514
};
enum { IC_SURAH, IC_JUZ, IC_SEARCH, IC_MARK, IC_MARKF, IC_TAJ, IC_GEAR, IC_CHECK, IC_BX, IC_BO, IC_BS, IC_BT, IC_UD, IC_LR, IC_RIGHT, IC_LEFT, IC_STAR, IC_PLAY, IC_PAUSE, IC_REP, IC_SALAT, IC_KIBLAT, IC_PIN, IC_SUN, IC_KABAH, IC_DISC1, IC_DISC2, IC_DISC3, IC_DISC4, IC_DISC5, IC_DISC6, IC_DISC8, IC_DISC10, IC_DISC12, IC_DISC14, IC_DISC20, IC_COUNT };
static const unsigned char IC_U[IC_COUNT] = {22, 22, 22, 22, 22, 22, 22, 14, 14, 14, 14, 14, 14, 14, 10, 10, 30, 14, 14, 14, 22, 22, 22, 22, 22, 2, 4, 6, 8, 10, 12, 16, 20, 24, 28, 40};
static const unsigned char DISC_R[11] = {1, 2, 3, 4, 5, 6, 8, 10, 12, 14, 20};
#define N_DISC 11
#define CH_DOT "\233"
#define CH_DASH "\230"
#define CH_EMDASH "\231"
#define CH_BULLET "\232"
#define CH_APOS "\224"
#define CH_LQ "\225"
#define CH_RQ "\226"
#define CH_ELL "\227"
#define CH_AIN "\223"
#define CH_AA "\200"
#define CH_II "\201"
#define CH_TIMES "\237"
#define CH_DD "\212"
#define CH_TT "\206"
#define CH_SS "\205"
#define CH_TS "\210"
#define CH_ZH "\211"
#define CH_ZZ "\207"
#define CH_HH "\204"
#define CH_COPY "\242"
