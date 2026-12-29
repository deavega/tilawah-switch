#!/usr/bin/env python3
"""Unduh murotal Al-Husary per ayat dari everyayah.com, lalu gabungkan per surah untuk Tilawah (Nintendo 3DS).

  python3 unduh_murotal.py              Juz 30 (surah 78-114) + Al-Fatihah
  python3 unduh_murotal.py 36 67 18     surah tertentu
  python3 unduh_murotal.py semua        30 juz

Hasilnya folder "murotal" di samping skrip ini. Salin ke PSP/GAME/Tilawah/.
Bila terputus, jalankan lagi: ayat yang sudah terunduh tidak diulang.
"""
import os, struct, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
SUMBER = os.environ.get('SUMBER', 'https://everyayah.com/data/Husary_64kbps')
N = [7,286,200,176,120,165,206,75,129,109,123,111,43,52,99,128,111,110,98,135,112,78,118,64,77,227,93,88,69,60,34,30,73,54,45,83,182,88,75,85,54,53,89,59,37,35,38,29,18,45,60,49,62,55,78,96,29,22,24,13,14,11,11,18,12,12,30,52,52,44,28,28,20,56,40,31,50,40,46,42,29,19,36,25,22,17,19,26,30,20,15,21,11,8,8,19,5,8,8,11,11,8,3,9,5,4,7,3,6,3,5,4,5,6]
SINI = os.path.dirname(os.path.abspath(__file__)); SIMPAN = os.path.join(SINI, 'unduhan_murotal'); HASIL = os.path.join(SINI, 'murotal')

def audio(b):
    """buang tag ID3 supaya tinggal bingkai MP3; b'' bila bukan MP3"""
    while b[:3] == b'ID3' and len(b) > 10:
        z = (b[6] & 127) << 21 | (b[7] & 127) << 14 | (b[8] & 127) << 7 | (b[9] & 127); b = b[10 + z + (10 if b[5] & 16 else 0):]
    if b[-128:-125] == b'TAG': b = b[:-128]
    i = b[:4096].find(b'\xff'); 
    while i >= 0 and not (i + 1 < len(b) and b[i + 1] & 0xe6 == 0xe2): i = b[:4096].find(b'\xff', i + 1)
    return b[i:] if i >= 0 else b''
def ambil(sa):
    nama = '%03d%03d.mp3' % sa; p = os.path.join(SIMPAN, nama)
    if os.path.exists(p): return None
    t = p + '.sebagian'
    r = subprocess.run(['curl', '-fsSL', '--retry', '4', '--retry-delay', '2', '--connect-timeout', '20', '-o', t, SUMBER + '/' + nama], capture_output=True, text=True)
    if r.returncode: return nama + ': ' + (r.stderr.strip() or 'gagal')
    if not audio(open(t, 'rb').read()): return nama + ': bukan berkas MP3'
    os.replace(t, p); return None

def main():
    a = sys.argv[1:]
    if a and a[0].lower() in ('semua', 'all'): daftar = list(range(1, 115))
    elif a:
        if not all(x.isdigit() and 1 <= int(x) <= 114 for x in a): sys.exit(__doc__)
        daftar = sorted(set(map(int, a)))
    else: daftar = [1] + list(range(78, 115))
    os.makedirs(SIMPAN, exist_ok=True); os.makedirs(HASIL, exist_ok=True)
    e = ambil((1, 1))
    if e: sys.exit('Tidak bisa mengunduh dari %s\n%s' % (SUMBER, e))
    gagal = []; total = 0
    for i, s in enumerate(daftar, 1):
        with ThreadPoolExecutor(6) as ex: err = [e for e in ex.map(ambil, [(s, k) for k in range(1, N[s - 1] + 1)]) if e]
        if err: gagal.append(s); print('[%d/%d] surah %d GAGAL: %s' % (i, len(daftar), s, err[0]), flush=True); continue
        baca = lambda s, k: audio(open(os.path.join(SIMPAN, '%03d%03d.mp3' % (s, k)), 'rb').read())
        # potongan 0 = basmalah pembuka (kosong untuk Al-Fatihah dan At-Taubah)
        bag = [b'' if s in (1, 9) else baca(1, 1)] + [baca(s, k) for k in range(1, N[s - 1] + 1)]
        off = [8 + 4 * (len(bag) + 1)]
        for b in bag: off.append(off[-1] + len(b))
        t = os.path.join(HASIL, '%03d.mur' % s)
        with open(t + '.tmp', 'wb') as f: f.write(b'MUR1' + struct.pack('<I', N[s - 1]) + struct.pack('<%dI' % len(off), *off) + b''.join(bag))
        os.replace(t + '.tmp', t); total += off[-1]
        print('[%d/%d] surah %d selesai (%.1f MB)' % (i, len(daftar), s, off[-1] / 1e6), flush=True)
    print('\nTotal %.0f MB di: %s' % (total / 1e6, HASIL))
    if gagal: print('Belum lengkap: surah', *gagal, '- jalankan lagi perintah yang sama.')
    else: print('Salin folder "murotal" ke /3ds/Tilawah/ di kartu SD. Folder unduhan_murotal boleh dihapus.')
if __name__ == '__main__': main()
