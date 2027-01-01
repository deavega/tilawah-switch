/* Platform Nintendo Switch (libnx): framebuffer 720p/1080p, sentuh, sensor gerak, kartu SD, murotal lewat audren. */
#include <switch.h>
#include "gfx.h"
#include <malloc.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#define DIRS "sdmc:/switch/Tilawah/"

/* ================= berkas ================= */
static const char *const NM[2][2] = {{DIRS "save.dat", DIRS "save.tmp"}, {DIRS "salat.dat", DIRS "salat.tmp"}};
void plat_save(int id, const void *p, int n) { FILE *f = fopen(NM[id][1], "wb"); if (!f) return; int ok = (int)fwrite(p, 1, n, f) == n; if (fclose(f)) ok = 0; if (ok) { remove(NM[id][0]); rename(NM[id][1], NM[id][0]); } }
static int rd(const char *a, void *p, int n) { FILE *f = fopen(a, "rb"); if (!f) return 0; int r = fread(p, 1, n, f); fclose(f); return r; }
int plat_load(int id, void *p, int n) { int r = rd(NM[id][0], p, n); return r == n ? r : rd(NM[id][1], p, n); }

/* ================= waktu ================= */
s64 plat_now(int *zona) {
    static u64 t0, tick0; static int z = 420; u64 tk = armGetSystemTick(); if (!t0 || armTicksToNs(tk - tick0) > 1000000000ull) {      /* baca jam konsol sekali sedetik */
        u64 t; if (R_SUCCEEDED(timeGetCurrentTime(TimeType_UserSystemClock, &t)) || R_SUCCEEDED(timeGetCurrentTime(TimeType_LocalSystemClock, &t))) { t0 = t; tick0 = tk; TimeCalendarTime c; TimeCalendarAdditionalInfo i; if (R_SUCCEEDED(timeToCalendarTimeWithMyRule(t, &c, &i))) z = i.offset / 60; } }
    *zona = z; return t0 + armTicksToNs(tk - tick0) / 1000000000ull;
}

/* ================= sensor gerak ================= */
static HidSixAxisSensorHandle hs; static int gyro, sesi; static double yaw; static u64 ytick;
static void yaw_tick(void) {                                /* putaran terhadap gravitasi: percepatan menunjuk ke bawah saat diam */
    static HidSixAxisSensorState st[16]; static u64 akhir; int dulu = gyro; u64 t = armGetSystemTick(); double dt = ytick ? armTicksToNs(t - ytick) / 1e9 : 0, w = 0; ytick = t; int m = 0, n = hidGetSixAxisSensorStates(hs, st, 16);
    gyro = appletGetOperationMode() == AppletOperationMode_Handheld && n > 0 && st[0].attributes & HidSixAxisSensorAttribute_IsConnected; if (gyro && (!dulu || dt > .5)) sesi++; if (!gyro) return;      /* terputus atau tertidur: arah lama tidak berlaku */
    for (int i = 0; i < n; i++) { const HidSixAxisSensorState *s = &st[i]; if (i && s->sampling_number <= akhir) break; const HidVector *a = &s->acceleration, *g = &s->angular_velocity; double k = sqrt(a->x * a->x + a->y * a->y + a->z * a->z); if (k < .3) continue; w += (g->x * a->x + g->y * a->y + g->z * a->z) / k; m++; }
    akhir = st[0].sampling_number; if (!m || dt > .5) return; w /= m; if (fabs(w) > .0015) yaw += w * 360 * dt;      /* putaran per detik -> derajat */
}
int plat_yaw(double *d) { *d = yaw; return gyro ? sesi : 0; }

/* ================= murotal ================= */
#define MINIMP3_ONLY_MP3
#define MINIMP3_NO_SIMD
#define MINIMP3_IMPLEMENTATION
#include "minimp3.h"
#define NB 24
static AudioDriver drv; static AudioDriverWaveBuf wb[NB]; static s16 *pcmbuf, pcm[MINIMP3_MAX_SAMPLES_PER_FRAME]; static int sound, wr, queued, asur = -1, playing, paused, more, hz; static FILE *af; static u32 aoff[290], a0, a1, apos, dsmp, done; static u8 ibuf[8192]; static int inpos, infill; static mp3dec_t dec;
const char *aud_why(void) { return sound ? "Murotal surah ini belum disalin" : "Suara tidak tersedia"; }
int aud_open(int s, int n) {
    if (!sound) return 0; if (af && asur == s) return 1; if (af) fclose(af); af = 0; char b[80]; if (s < 0) strcpy(b, "romfs:/contoh.mur"); else snprintf(b, sizeof b, DIRS "murotal/%03d.mur", s + 1);      /* -1: suara contoh tajwid */ FILE *f = fopen(b, "rb"); if (!f) return 0;
    u32 h[2]; size_t z = n + 2; if (fread(h, 4, 2, f) != 2 || memcmp(h, "MUR1", 4) || h[1] != (u32)n || fread(aoff, 4, z, f) != z || fseek(f, 0, SEEK_END) || ftell(f) != (long)aoff[n + 1]) { fclose(f); return 0; } af = f; asur = s; return 1;
}
static void suara(int rate) { hz = rate; audrvVoiceInit(&drv, 0, 1, PcmFormat_Int16, rate); audrvVoiceSetDestinationMix(&drv, 0, AUDREN_FINAL_MIX_ID); audrvVoiceSetMixFactor(&drv, 0, 1, 0, 0); audrvVoiceSetMixFactor(&drv, 0, 1, 0, 1); audrvVoiceStart(&drv, 0); }
static void reap(void) { while (queued) { AudioDriverWaveBuf *w = &wb[(wr - queued + NB) % NB]; if (w->state != AudioDriverWaveBufState_Done) break; done += w->end_sample_offset; w->state = AudioDriverWaveBufState_Free; queued--; } }
static void aud_pump(int max) {
    if (!sound || !playing) return; reap(); if (paused) return;
    while (max-- && more && queued < NB) {
        if (infill - inpos < 4096 && apos < a1) { memmove(ibuf, ibuf + inpos, infill - inpos); infill -= inpos; inpos = 0; u32 n = sizeof ibuf - infill; if (n > a1 - apos) n = a1 - apos; n = fread(ibuf + infill, 1, n, af); if (!n) apos = a1; infill += n; apos += n; }
        mp3dec_frame_info_t in; int n = mp3dec_decode_frame(&dec, ibuf + inpos, infill - inpos, pcm, &in); if (!in.frame_bytes) { more = 0; break; } inpos += in.frame_bytes; if (!n) continue;
        if (in.hz != hz) { if (queued) { inpos -= in.frame_bytes; break; } suara(in.hz); }      /* laju berubah: tunggu antrean habis */
        AudioDriverWaveBuf *w = &wb[wr]; s16 *o = pcmbuf + wr * 1152; if (in.channels == 2) for (int i = 0; i < n; i++) o[i] = (pcm[2 * i] + pcm[2 * i + 1]) >> 1; else memcpy(o, pcm, n * 2);
        armDCacheFlush(o, 1152 * 2); memset(w, 0, sizeof *w); w->data_raw = pcmbuf; w->size = NB * 1152 * 2; w->start_sample_offset = wr * 1152; w->end_sample_offset = wr * 1152 + n; if (!audrvVoiceAddWaveBuf(&drv, 0, w)) { more = 0; break; } wr = (wr + 1) % NB; queued++; dsmp += n;
    }
    if (!audrvVoiceIsPlaying(&drv, 0)) audrvVoiceStart(&drv, 0);
}
static void kosongkan(void) { audrvVoiceStop(&drv, 0); audrvUpdate(&drv); for (int i = 0; i < NB; i++) wb[i].state = AudioDriverWaveBufState_Free; wr = queued = 0; }
void aud_play(int k) { if (!sound) return; kosongkan(); done = dsmp = 0; a0 = apos = aoff[k]; a1 = aoff[k + 1]; inpos = infill = 0; mp3dec_init(&dec); paused = 0; audrvVoiceSetPaused(&drv, 0, false); playing = 1; more = af && !fseek(af, a0, SEEK_SET); aud_pump(8); }
void aud_pause(int p) { if (!sound) return; paused = p; audrvVoiceSetPaused(&drv, 0, p); }
void aud_stop(void) { if (!sound) return; kosongkan(); playing = more = 0; if (af) fclose(af); af = 0; }
int aud_busy(void) { if (!playing) return 0; reap(); return more || queued; }
int aud_pm(void) { u32 used = apos - a0 - (infill - inpos); if (!used || !dsmp) return 0; u32 tot = (u32)((u64)dsmp * (a1 - a0) / used); return tot ? (int)((u64)done * 1000 / tot) : 0; }
static void aud_init(void) {
    static const AudioRendererConfig cf = {.output_rate = AudioRendererOutputRate_48kHz, .num_voices = 4, .num_effects = 0, .num_sinks = 1, .num_mix_objs = 1, .num_mix_buffers = 2}; static const u8 ch[] = {0, 1}; size_t z = (NB * 1152 * 2 + 0xfff) & ~0xfffu;
    if (R_FAILED(audrenInitialize(&cf))) return; if (R_FAILED(audrvCreate(&drv, &cf, 2)) || !(pcmbuf = memalign(0x1000, z))) { audrenExit(); return; }
    memset(pcmbuf, 0, z); armDCacheFlush(pcmbuf, z); int mp = audrvMemPoolAdd(&drv, pcmbuf, z); audrvMemPoolAttach(&drv, mp); audrvDeviceSinkAdd(&drv, AUDREN_DEFAULT_DEVICE_NAME, 2, ch); audrvUpdate(&drv); if (R_FAILED(audrenStartAudioRenderer())) { audrvClose(&drv); audrenExit(); return; } suara(22050); sound = 1;
}

/* ================= layar ================= */
static Framebuffer fbuf; static int fb_on;
static void layar(int sc) { if (fb_on) framebufferClose(&fbuf); fb_on = R_SUCCEEDED(framebufferCreate(&fbuf, nwindowGetDefault(), 640 * sc, 360 * sc, PIXEL_FORMAT_RGBA_8888, 2)); if (fb_on) framebufferMakeLinear(&fbuf); }
static void tampil(void) { if (!fb_on) return; u32 st; u8 *d = framebufferBegin(&fbuf, &st); for (int y = 0; y < FBH; y++) memcpy(d + y * st, fb + y * FBW, FBW * 4); framebufferEnd(&fbuf); }
static void fatal(const char *a, PadState *pad) { if (fb_on) framebufferClose(&fbuf); fb_on = 0; consoleInit(NULL); printf("\n  Tilawah\n\n  %s\n\n  Tekan + untuk keluar.\n", a); while (appletMainLoop()) { padUpdate(pad); if (padGetButtonsDown(pad) & HidNpadButton_Plus) break; consoleUpdate(NULL); } consoleExit(NULL); }
int main(void) {
    PadState pad; padConfigureInput(1, HidNpadStyleSet_NpadStandard); padInitializeDefault(&pad); hidInitializeTouchScreen(); mkdir("sdmc:/switch", 0777); mkdir("sdmc:/switch/Tilawah", 0777); mkdir("sdmc:/switch/Tilawah/murotal", 0777);
    SC = appletGetOperationMode() == AppletOperationMode_Console ? 3 : 2; fb = memalign(64, 1920 * 1080 * 4); if (!fb) { fatal("Memori tidak cukup.", &pad); return 1; } for (int i = 0; i < 1920 * 1080; i++) fb[i] = HEX(0x0A443C); layar(SC); tampil();
    const char *e = "Data tidak terbaca."; if (R_SUCCEEDED(romfsInit())) { FILE *f = fopen("romfs:/quran.dat", "rb"); if (f) { fseek(f, 0, SEEK_END); u32 n = ftell(f); rewind(f); u8 *d = memalign(64, n); if (d && fread(d, 1, n, f) == n) e = app_init(d, n); else e = "Memori tidak cukup."; fclose(f); } } if (e) { fatal(e, &pad); romfsExit(); return 1; }
    aud_init(); hidGetSixAxisSensorHandles(&hs, 1, HidNpadIdType_Handheld, HidNpadStyleTag_NpadHandheld); hidStartSixAxisSensor(hs);
    static const u64 K[13] = {HidNpadButton_AnyUp, HidNpadButton_AnyDown, HidNpadButton_AnyLeft, HidNpadButton_AnyRight, HidNpadButton_A, HidNpadButton_B, HidNpadButton_X, HidNpadButton_Y, HidNpadButton_L | HidNpadButton_ZL, HidNpadButton_R | HidNpadButton_ZR, HidNpadButton_Plus, HidNpadButton_Minus, HidNpadButton_StickL | HidNpadButton_StickR}; int tx = 0, ty = 0, fok = 1;
    Event vs; ViDisplay disp; int vok = R_SUCCEEDED(viInitialize(ViServiceType_Default)) && R_SUCCEEDED(viOpenDefaultDisplay(&disp)) && R_SUCCEEDED(viGetDisplayVsyncEvent(&disp, &vs)); app_update(0); app_draw(); tampil();
    while (appletMainLoop() && !app_keluar) {
        if (vok) eventWait(&vs, 50000000); else svcSleepThread(16000000); int sc = appletGetOperationMode() == AppletOperationMode_Console ? 3 : 2, ganti = sc != SC; if (ganti) { app_scale(sc); layar(sc); }
        int fc = appletGetFocusState() == AppletFocusState_InFocus; if (fok && !fc) app_flush(); fok = fc;
        padUpdate(&pad); u64 h = padGetButtons(&pad); u32 k = 0; for (int i = 0; i < 13; i++) if (h & K[i]) k |= 1u << i;
        HidTouchScreenState ts = {0}; int on = hidGetTouchScreenStates(&ts, 1) && ts.count > 0; if (on) tx = ts.touches[0].x / 2, ty = ts.touches[0].y / 2; app_touch(on, tx, ty);
        yaw_tick(); if (app_update(k) || ganti) { app_draw(); tampil(); } aud_pump(3); if (sound) audrvUpdate(&drv);
    }
    app_flush(); hidStopSixAxisSensor(hs); if (sound) { audrvClose(&drv); audrenExit(); } if (vok) { eventClose(&vs); viCloseDisplay(&disp); viExit(); } if (fb_on) framebufferClose(&fbuf); romfsExit(); return 0;
}
