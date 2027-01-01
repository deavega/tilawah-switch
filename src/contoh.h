/* dibuat oleh tools/contoh_suara.py: contoh tajwid yang punya suara */
#pragma once
#define N_CONTOH 172
static const unsigned char CTH[22] = {255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,243,255,3,138,254,244,0};
#define ADA_CTH(i) (CTH[(i) >> 3] >> ((i) & 7) & 1)
