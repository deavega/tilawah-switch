"""Bandingkan hitungan aplikasi dengan contoh jadwal Kemenag 2026. python3 uji_salat.py"""
import os, struct, subprocess, sys
D = os.path.dirname(os.path.abspath(__file__)); subprocess.run(['cc', '-O2', '-I', D + '/../src', D + '/cek.c', D + '/../src/salat.c', '-lm', '-o', '/tmp/cek_salat'], check=True)
d = open(D + '/../romfs/quran.dat', 'rb').read(); S = {}
for i in range(struct.unpack_from('<I', d, 4)[0]): t, o, n, k = struct.unpack_from('<4sIII', d, 16 + 16 * i); S.setdefault(t.decode(), (o, n))
st = S['STRS'][0]; o, n = S['KOTA']; K = {}
for i in range(n // 28): a, _, _, la, lo, e, z, _, _, _ = struct.unpack_from('<IIIiihBBHH', d, o + 28 * i); K[d[st + a:d.index(0, st + a)].decode()] = (la / 1e5, lo / 1e5, z, e)
R = [l.strip().split('|') for l in open(D + '/resmi.txt')]; nm = lambda s: s.replace('Administrasi ', '').replace('Kabupaten ', 'Kab. ')
q = '\n'.join(f"{l.split()[0]} {' '.join(map(str, K[nm(k)]))}" for k, l in R); out = subprocess.run(['/tmp/cek_salat'], input=q, capture_output=True, text=True).stdout.split('\n'); T = {}
for (k, l), r in zip(R, out):
    for a, b in zip(map(int, r.split()), l.split()[1:]): s = abs(a - int(b[:2]) * 60 - int(b[3:])); T[s] = T.get(s, 0) + 1
print('selisih (menit): jumlah', dict(sorted(T.items()))); sys.exit(max(T) > 1)
