"""Mesin tajwid untuk teks Mushaf Standar Indonesia (Kemenag).

MSI menulis sukun, tasydid dan tanda mad secara eksplisit, jadi hampir semua
hukum dapat dibaca langsung dari harakatnya. Hasil diuji silang di verify_tajwid.py.
"""
import unicodedata as U

FATHA, DAMMA, KASRA, SHADDA, SUKUN = '\u064e', '\u064f', '\u0650', '\u0651', '\u0652'
TANWIN = '\u064b\u064c\u064d'
MADJ, MADW = '\u0653', '\u06e4'            # munfasil / muttasil+lazim
VOWELS = FATHA + DAMMA + KASRA + TANWIN + '\u0670\u0656\u0657'
SIGNS = '\u06d5\u06de\u06e9\u06d4'         # bukan huruf bacaan
SAKTAH = '\u06dc'

RULES = ['', 'ghunnah', 'idgham_bighunnah', 'idgham_bilaghunnah', 'ikhfa', 'iqlab', 'izhar',
         'ikhfa_syafawi', 'idgham_mimi', 'izhar_syafawi', 'qalqalah_sugra', 'qalqalah_kubra',
         'mad_wajib', 'mad_jaiz', 'mad_lazim', 'mad_arid', 'mad_lin', 'mad_iwad',
         'idgham_lain', 'syamsiyah', 'qamariyah', 'nun_wiqayah', 'saktah', 'imalah',
         'isymam', 'tashil', 'sin_kecil', 'sajdah']
R = {n: i for i, n in enumerate(RULES)}
# prioritas warna bila satu huruf kena dua hukum (besar menang); 0 = tidak diwarnai
PRIO = {'ghunnah': 5, 'idgham_bighunnah': 8, 'idgham_bilaghunnah': 8, 'ikhfa': 8, 'iqlab': 8,
        'ikhfa_syafawi': 8, 'idgham_mimi': 8, 'qalqalah_sugra': 7, 'qalqalah_kubra': 7,
        'mad_wajib': 9, 'mad_jaiz': 9, 'mad_lazim': 9, 'mad_arid': 4, 'mad_lin': 4, 'mad_iwad': 4,
        'idgham_lain': 8, 'syamsiyah': 6, 'nun_wiqayah': 10, 'saktah': 10, 'imalah': 10,
        'isymam': 10, 'tashil': 10, 'sin_kecil': 10}

class L:
    __slots__ = ('c', 'm', 'i', 'j', 'w', 'sak')
    def __init__(s, c, i, w): s.c, s.m, s.i, s.j, s.w, s.sak = c, '', i, i + 1, w, False
    def __repr__(s): return s.c + s.m

def parse(t):
    out, w = [], 0
    for i, ch in enumerate(t):
        if ch == ' ': w += 1; continue
        if ch in SIGNS: continue
        if ch == '\u0640' and not (i + 1 < len(t) and U.category(t[i+1]) == 'Mn'): continue
        if U.category(ch) == 'Lo' or ch == '\u0640':
            out.append(L(ch, i, w))
        elif out:
            if ch == SAKTAH: out[-1].sak = True
            out[-1].m += ch
            if t[i-1] != ' ' and out[-1].j == i: out[-1].j = i + 1
    return out

def vow(l): return any(x in l.m for x in VOWELS)
def silent_alef(l): return l.c in 'اى' and not vow(l) and SUKUN not in l.m and MADJ not in l.m and MADW not in l.m
def is_hamza(l):
    if l.c in 'ءأإؤئآ' or '\u0654' in l.m or '\u0655' in l.m: return True
    return l.c == 'ا' and any(x in l.m for x in FATHA + DAMMA + KASRA + TANWIN + '\u0656\u0657\u0670')

IDGH, BILA, HALQ = 'ينمو', 'لر', 'هعحغخ'
IKHFA = 'صذثكجشقسدطزفتضظ'
QAL = 'بجدطق'
MUQ = {(s, 1) for s in (2,3,7,10,11,12,13,14,15,19,20,26,27,28,29,30,31,32,36,38,40,41,42,43,44,45,46,50,68)} | {(42, 2)}

def analyse(t, key=None):
    """-> (daftar temuan, warna per karakter). Temuan: (rule, i0, i1, huruf_target, jenis)
    jenis: 0 nun sukun, 1 tanwin, 2 lainnya"""
    ls = parse(t); F = []; n = len(ls)
    for l in ls:
        if l.c == 'آ': l.c, l.m = 'ا', MADJ + l.m
    def add(r, a, b=None, tgt='', kind=2, spans=None):
        b = b or a
        F.append((r, a.i, b.j, tgt, kind, spans or [(a.i, a.j)] + ([(b.i, b.j)] if b is not a else [])))
    muq_end = -1
    if key in MUQ:
        w0 = ls[0].w
        for k, l in enumerate(ls):
            if l.w != w0: break
            muq_end = k
            if MADW in l.m or MADJ in l.m: add('mad_lazim', l, tgt='harfi')
    for k in range(muq_end + 1, n):
        l = ls[k]; nx = ls[k+1] if k + 1 < n else None; pv = ls[k-1] if k else None
        # huruf berikutnya yang terbaca (lewati alif penyangga tanwin / wau jamak)
        q = k + 1
        while q < n and silent_alef(ls[q]) and ls[q].w == l.w: q += 1
        nr = ls[q] if q < n else None
        tan = next((x for x in TANWIN if x in l.m), None)
        nun = l.c == 'ن' and SUKUN in l.m
        if '\u06e8' in l.m and SUKUN in l.m:
            add('ikhfa', l, nx, nx.c, 0, [(l.i, l.j)])      # nunjil mu'minin (21:88)
        elif '\u06e8' in l.m or (tan and nr is not None and '\u06e8' in ''.join(x.m for x in ls[k:q+1])):
            if '\u06e8' in l.m:
                b0 = l if any(x in l.m for x in TANWIN) or pv is None else pv
                z = t.index('\u06e8', l.i)
                add('nun_wiqayah', b0, spans=[(b0.i, z + 1)])
        elif (nun or tan) and nr is not None and not l.sak:
            kind = 0 if nun else 1; same = nr.w == l.w
            # ujung penanda: huruf + alif penyangga
            tail = ls[q-1]; sp = [(l.i, tail.j if tail.w == l.w else l.j)]
            tg = sp + [(nr.i, nr.j)]
            c = nr.c
            if is_hamza(nr) or c in HALQ: add('izhar', l, nr, 'ء' if is_hamza(nr) else c, kind, sp)
            elif c in IDGH and not (nun and same): add('idgham_bighunnah', l, nr, c, kind, tg)
            elif c in IDGH: pass                       # izhar mutlak (dunya, bunyan, ...)
            elif c in BILA: add('idgham_bilaghunnah', l, nr, c, kind, tg)
            elif c == 'ب': add('iqlab', l, nr, c, kind, sp)
            elif c in IKHFA: add('ikhfa', l, nr, c, kind, sp)
        if k and l.c in 'نم' and SHADDA in l.m:
            # tasydid karena idgham dari huruf sebelumnya sudah tercatat di sana
            a = k - 1
            while a >= 0 and silent_alef(ls[a]): a -= 1
            p = ls[a] if a >= 0 else None
            merged = p is not None and p.w != l.w and ((p.c in 'نم' and SUKUN in p.m) or any(x in p.m for x in TANWIN))
            if not merged: add('ghunnah', l, tgt=l.c)
        if l.c == 'م' and SUKUN in l.m and nx is not None and not l.sak:
            if nx.c == 'ب': add('ikhfa_syafawi', l, nx, nx.c, spans=[(l.i, l.j)])
            elif nx.c == 'م': add('idgham_mimi', l, nx, nx.c)
            elif not silent_alef(nx): add('izhar_syafawi', l, nx, nx.c, spans=[(l.i, l.j)])
        if l.c in QAL and SUKUN in l.m and not (nx is not None and SHADDA in nx.m and nx.c != 'ي' and merges(l.c, nx.c)):
            add('qalqalah_sugra', l, tgt=l.c)
        if l.c not in 'نم' and SUKUN in l.m and nx is not None and SHADDA in nx.m and not l.sak and merges(l.c, nx.c):
            add('idgham_lain', l, nx, nx.c)
        if l.c == 'و' and l.m == SUKUN and pv is not None and FATHA in pv.m and nr is not None and nr.c == 'و' and SHADDA in nr.m and nr.w != l.w:
            add('idgham_lain', l, nr, 'و')
        # alif lam
        if l.c == 'ل' and pv is not None and pv.c == 'ا' and nx is not None and nx.w == l.w and MADW not in pv.m:
            start = k - 1 == 0 or ls[k-2].w != pv.w or (ls[k-2].c in 'وفبكت' and (k - 2 == 0 or ls[k-3].w != pv.w or (ls[k-3].c in 'وفأا' and (k-3 == 0 or ls[k-4].w != pv.w))))
            pure = SUKUN not in pv.m and (not vow(pv) or pv.m == FATHA)
            jalalah = nx.c == 'ل' and '\u0670' in nx.m and k + 2 < n and ls[k+2].c == 'ه'
            if start and pure and not jalalah:
                if not l.m and SHADDA in nx.m: add('syamsiyah', l, nx, nx.c, spans=[(l.i, l.j)])
                elif l.m == SUKUN and (not vow(pv) or q0(t, pv)): add('qamariyah', l, nx, 'ء' if is_hamza(nx) else nx.c, spans=[(l.i, l.j)])
        elif l.c == 'ل' and not l.m and nx is not None and nx.w == l.w and nx.c not in 'لا' and SHADDA in nx.m:
            add('syamsiyah', l, nx, nx.c, spans=[(l.i, l.j)])   # lil-/wa lil- + syamsiyah
        # mad bertanda
        if MADW in l.m or (MADJ in l.m):
            f = nx if nx is not None and nx.w == l.w else None
            # sebagian kata menaruh tanda mad pada huruf sebelum alif (syuhada', tha'ifah)
            if f is not None and f.c == 'ا' and not f.m and '\u0670' not in l.m and l.c != 'ا':
                f = ls[k+2] if k + 2 < n and ls[k+2].w == l.w else None
            if MADJ in l.m and MADW not in l.m: add('mad_jaiz', l, tgt='ء')
            elif l.c == 'ء' and '\u0670' in l.m and nx is not None and nx.c == 'ا' and not nx.m: add('mad_lazim', l, tgt='ل')   # mad farq
            elif is_hamza(l) and SUKUN not in l.m and l.c != 'ا' or f is not None and is_hamza(f): add('mad_wajib', l, tgt='ء')
            elif f is not None and (SHADDA in f.m or SUKUN in f.m) : add('mad_lazim', l, tgt=f.c)
            elif f is None or MADJ in l.m: add('mad_jaiz', l, tgt='ء')
            else: add('mad_lazim', l, tgt=f.c)
        for ch, r in (('\u06ea', 'imalah'), ('\u06eb', 'isymam'), ('\u06ec', 'tashil'), ('\u06e3', 'sin_kecil')):
            if ch in l.m: add(r, l)
        if l.sak: add('saktah', l)
    # hukum di akhir ayat (waqaf)
    if muq_end < n - 1 and n > 1:
        e = n - 1
        fathatan = False
        while e > 0 and silent_alef(ls[e]) and '\u064b' in ls[e-1].m: e -= 1; fathatan = True
        z = ls[e]
        if '\u064b' in z.m and z.c != 'ة': add('mad_iwad', z, spans=[(z.i, ls[n-1].j if fathatan else z.j)])
        elif vow(z) and '\u0670' not in z.m or SUKUN in z.m and False:
            if z.c in QAL: add('qalqalah_kubra', z, tgt=z.c)
            p, pp = ls[e-1], ls[e-2] if e > 1 else None
            marked = MADW in p.m or MADJ in p.m
            if not marked and p.w == z.w and not silent_final(z):
                if p.c == 'ا' and not p.m and pp is not None and FATHA in pp.m: add('mad_arid', p, z, z.c)
                elif p.c in 'وي' and p.m == SUKUN and pp is not None:
                    if FATHA in pp.m: add('mad_lin', p, z, z.c)
                    elif (p.c == 'و' and DAMMA in pp.m) or (p.c == 'ي' and KASRA in pp.m): add('mad_arid', p, z, z.c)
                elif any(x in p.m for x in '\u0670\u0656\u0657'): add('mad_arid', p, z, z.c)
    if '\u06e9' in t: F.append(('sajdah', len(t) - 1, len(t), '', 2, []))
    col = [0] * len(t); pr = [0] * len(t)
    for f in F:
        p = PRIO.get(f[0], 0)
        if not p: continue
        for a, b in f[5]:
            for i in range(a, b):
                if p > pr[i]: pr[i] = p; col[i] = R[f[0]]
    F.sort(key=lambda f: (f[1], f[2]))
    return F, col

def silent_final(l): return False
def q0(t, pv): return True
def merges(a, b):
    if a == b: return a not in 'وي'
    return a + b in ('دت', 'تد', 'تط', 'طت', 'ذظ', 'ثذ', 'بم', 'لر', 'قك', 'دط', 'ذز', 'تظ')
