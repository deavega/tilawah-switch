"""Bangun quran.dat versi Nintendo Switch: semua teks, glif Arab siap pakai, dan tajwid; glif untuk 720p (2x) dan 1080p (3x).
Perangkat tidak perlu melakukan shaping; cukup menempel sprite."""
import struct, sys, re, collections, unicodedata as U
import uharfbuzz as hb, freetype, numpy as np
import source, tajwid as T, guide
D = source.load(); V = D['verses']; S = D['surahs']
AF = 'lpmq2.ttf'; INTER = '/usr/share/fonts/opentype/inter/Inter-%s.otf'
DS = True; K = 2
LV = 255                     # tingkat abu-abu
OUT = sys.argv[1] if len(sys.argv) > 1 else '../romfs/quran.dat'
SIGNC = 63                                     # indeks warna untuk tanda waqaf/hiasan
WAQF = set('\u06d4\u06d5\u06d6\u06d7\u06d8\u06d9\u06da\u06db\u06de\u06e9\u08d6')
sec = {}; SKALA = {}

# ---------- string 1 byte/karakter ----------
CS = {chr(i): i for i in range(32, 127)}
for i, ch in enumerate('āīūĀḥṣṭẓṡżḍḤṢṬẒṠŻḌʻ‘’“”…–—•·´êÊ×é∴©Ī'): CS[ch] = 128 + i
CS['\n'] = 10; CS['\x01'] = 1; CS['\x02'] = 2; CS['#'] = 35
def enc(s):
    s = U.normalize('NFC', s).replace('ﬂ', 'fl').replace('‒', '–')
    try: return bytes(CS[c] for c in s)
    except KeyError as e: raise SystemExit(f'karakter tak dikenal {e} di {s[:60]!r}')
def base(c):
    d = U.normalize('NFD', c)[0]; return d if d.isascii() else None
fold = [32] * 256
for ch, i in CS.items():
    if i < 32: fold[i] = 0
    elif ch in "'‘’ʻ´": fold[i] = 0
    else:
        b = base(ch); fold[i] = ord(b.lower()) if b and b.isalnum() else 32
fold[0] = 0
def foldb(b):
    o = bytearray(); skip = False
    for c in b:
        if c == 1: skip = True
        elif c == 2: skip = False
        elif not skip and fold[c]:
            f = fold[c]
            if f == 32 and (not o or o[-1] == 32): continue
            o.append(f)
    return bytes(o)
blob = bytearray(b'\0'); seen = {}
def st(b):
    if isinstance(b, str): b = enc(b)
    if b not in seen: seen[b] = len(blob); blob.extend(b + b'\0')
    return seen[b]

# ---------- token & temuan tajwid ----------
def ismark(c): return U.category(c) == 'Mn' or c in '\u06d5\u06d4\u06e9'
def tokens(t):
    """-> [(awal, akhir)] ; token yang diawali tanda digabung ke token sebelumnya"""
    out = []
    for m in re.finditer(r'\S+', t):
        if out and ismark(t[m.start()]): out[-1] = (out[-1][0], m.end())
        else: out.append((m.start(), m.end()))
    return out
uniq, ulist, toks, finds, ayat, raw, rawn = {}, [], [], [], [], [], []
if DS:
    st_ = st; COLD = False
    def st(b): return 0 if COLD else st_(b)
def run(txt, col=None):
    k = (txt, bytes(col or [0] * len(txt)))
    if k not in uniq: uniq[k] = len(ulist); ulist.append(k)
    return uniq[k]
LET = 'ابتثجحخدذرزسشصضطظعغفقكلمنهويءة'
def let(c): return LET.index(c) + 1 if c and c in LET else 0
themes = D['themes']; th_at = {(t['s'], t['from']): i for i, t in enumerate(themes)}
juz_at = {}; notes = []; exs = collections.defaultdict(list)
for i, v in enumerate(V):
    t = v['ar']; F, col = T.analyse(t, (v['s'], v['a']))
    col = [SIGNC if c in WAQF else k for c, k in zip(t, col)]
    tk = tokens(t); own = {}
    for n, (a, b) in enumerate(tk):
        for x in range(a, b): own[x] = n
    t0 = len(toks); toks += [run(t[a:b], col[a:b]) for a, b in tk]
    f0 = len(finds)
    for r, a, b, tg, kind, sp in F:
        w0, w1 = own[a], own.get(b - 1, own[a]); trig = t[a]
        tn = 99 if tg == 'harfi' else let({'أ':'ء','إ':'ء','ى':'ي','آ':'ء','ؤ':'ء','ئ':'ء'}.get(tg, tg))
        finds.append((T.R[r], w0, w1, kind, let(trig), tn)); exs[r].append((i, w0, w1, tg, b - a))
    juz_at.setdefault(v['juz'], i)
    tr = v['tr']
    n0 = len(notes); COLD = True
    for n in v['notes']:
        m = f"{n['n']})"; assert tr.count(m) >= 1, (v['s'], v['a'], m, tr)
        p = [x.start() for x in re.finditer(r'(?<!\d)' + re.escape(m), tr)]; assert p, (v['s'], v['a'], m)
        tr = tr[:p[-1]] + f"\x01{n['n']}\x02" + tr[p[-1] + len(m):]
        notes.append((n['n'], st(n['text']))); rawn.append(enc(n['text']))
    trb, ltb = enc(tr), enc(v['lt'])
    ayat.append((t0, f0, st(trb), st(ltb), st(foldb(trb)), st(foldb(ltb)), n0, v['a'], v['page'], th_at.get((v['s'], v['a']), -1) + 1, v['s'], v['juz'])); raw.append((trb, ltb)); COLD = False
ayat.append((len(toks), len(finds), 0, 0, 0, 0, len(notes), 0, 0, 0, 0, 0))
assert len(set(ayat[i + 1][0] - ayat[i][0] for i in range(6236))) and max(ayat[i+1][0]-ayat[i][0] for i in range(6236)) < 256

ALIAS = {1:'fatiha',2:'albakoroh',3:'al imron',5:'al maidah',9:'at taubah baroah',17:'al isro bani israil',36:'yaasiin yasin ya sin',38:'shad sad',40:'ghafir al mukmin',41:'fussilat',42:'asy syuro',47:'muhammad',50:'qof',55:'ar rohman rahman',56:'al waqiah',62:'jumat',63:'munafikun',67:'al mulk tabarak',68:'al qolam nun',73:'muzammil',74:'mudatsir',76:'ad dahr al insan',78:'naba amma',94:'al insyirah asy syarh alam nasyrah',97:'qadar qodar',98:'bayyinah',99:'zalzalah',103:'ashr',105:'gajah',107:'maun',108:'kautsar kausar',111:'lahab al masad',112:'kulhu qulhu',113:'falaq',114:'nas'}
suras = b''; k = 0
for s in S:
    nm = s['name'].replace('ʻ', '‘').replace("'", '’')
    key = foldb(enc(s['name'])) + b' ' + foldb(enc(s['translit'])) + b' ' + ALIAS.get(s['n'], '').encode() + b' ' + foldb(enc(s['meaning']))
    suras += struct.pack('<HHIIIHBB', k, s['verses'], st(nm), st(s['meaning']), st(key), run(s['arabic'].strip()), 0 if s['place'][:3] == 'Mak' else 1, 0); k += s['verses']
sec['SURA'] = suras
if DS:
    cold = bytearray(); trf = b''; ltf = b''; A = b''
    def loose(b):                               # sama dengan loose() di aplikasi
        o = []; p = ''; t = b.decode() + '\0'; i = 0
        while t[i] != '\0':
            c, d = t[i], t[i + 1]
            if c == ' ': p = ''; i += 1; continue
            c = {'q': 'k', 'v': 'f', 'z': 's'}.get(c, c)
            if c == 'd' and d == 'z': c = 's'; i += 1
            elif c in 'st' and d in 'hys': c = 't' if c == 't' and d == 'h' else 's'; i += 1
            elif c in 'kdg' and d == 'h': i += 1
            c = {'o': 'u', 'e': 'i'}.get(c, c)
            if c != p: o.append(c)
            p = c; i += 1
        return ''.join(o).encode()
    for a, (x, y) in zip(ayat, raw):
        A += struct.pack('<IIIHHHHHBB', a[0], a[1], len(cold), len(x) + len(y) + 2, a[6], a[7], a[8], a[9], a[10], a[11])
        cold += x + b'\0' + y + b'\0'; trf += foldb(x) + b'\0'; ltf += loose(foldb(y)) + b'\0'
    a = ayat[-1]; sec['AYAT'] = A + struct.pack('<IIIHHHHHBB', a[0], a[1], 0, 0, a[6], 0, 0, 0, 0, 0)
    nt = b''
    for (n, _), x in zip(notes, rawn): nt += struct.pack('<IHH', len(cold), len(x) + 1, n); cold += x + b'\0'
    sec['COLD'] = bytes(cold); sec['STRF'] = trf; sec['SLTF'] = ltf; print('ayat terpanjang', max(len(x) + len(y) + 2 for x, y in raw), 'catatan', max(map(len, rawn)))
else: sec['AYAT'] = b''.join(struct.pack('<IIIIIIHHHHBBH', *a, 0) for a in ayat)
sec['FIND'] = b''.join(struct.pack('6B', *f) for f in finds)
sec['NOTE'] = nt if DS else b''.join(struct.pack('<II', *n) for n in notes)
sec['THEM'] = b''.join(struct.pack('<IHH', st(t['name']), t['from'], t['to']) for t in themes)
sec['JUZ_'] = struct.pack('<30H', *[juz_at[j] for j in range(1, 31)])
letters = [run(c if c != 'ه' else 'ه') for c in LET]
sec['LETT'] = struct.pack(f'<{len(letters)}H', *letters)
sec['NUMB'] = struct.pack('<287H', *[run('N' + ''.join(chr(0x660 + int(d)) for d in str(n))) for n in range(287)])

# ---------- panduan ----------
def examples(r):
    if r is None: return []
    L = [e for e in exs[r] if e[2] - e[1] <= 1]; L.sort(key=lambda e: (0 if e[0] < 7 else 1 if V[e[0]]['s'] >= 87 else 2 if V[e[0]]['s'] in (2, 36, 55, 67) else 3, e[2] == e[1] and 0, e[0]))
    out, got = [], set(); 
    for e in L:
        if e[3] in got or any(e[0] == o[0] for o in out): continue
        got.add(e[3]); out.append(e)
        if len(out) == 6: break
    for e in L:
        if len(out) >= min(6, len(L)): break
        if e not in out and all(e[0] != o[0] for o in out): out.append(e)
    return out
def ex_waqf(ch):
    o = []
    for i, v in enumerate(V):
        for n, (a, b) in enumerate(tokens(v['ar'])):
            if ch in v['ar'][a:b] and b - a < 16 and len(o) < 4 and (not o or o[-1][0] != i): o.append((i, n, n))
    return o
WQ = dict(zip([x[1] for x in guide.I if x[0] == 6], '\u06d8\u06d7\u06da\u06d6\u06d9\u06db\u08d6'))
gd, ge, gtok = b'', [], []
for g, title, r, ar, short, body in guide.I:
    e = ex_waqf(WQ[title]) if g == 6 else examples(r)
    if title.startswith('Mad ṭabi'): e = [(5, 0, 0), (6, 1, 1)]
    arr = WQ[title] if False else ar
    rid = 0xffff if not arr or arr == '∴' else run(arr) if not DS else 0
    if DS and rid != 0xffff: q = [run(x) for x in arr.split()]; assert len(q) < 16; rid = len(gtok) << 4 | len(q); gtok += q      # huruf dipecah agar bisa dibungkus
    gd += struct.pack('<BBHIIIHH', g, T.R[r] if r else 0, rid, st(title), st(short), st(body), len(ge), len(e))
    ge += [x[:3] for x in e]
sec['GUID'] = gd; sec['GEXA'] = b''.join(struct.pack('<HBB', *e) for e in ge)
if DS: sec['GTOK'] = struct.pack(f'<{len(gtok)}H', *gtok)
sec['GRUP'] = struct.pack(f'<{len(guide.G)}I', *[st(x) for x in guide.G])
sec['TOKS'] = struct.pack(f'<{len(toks)}H', *toks)
sec['FOLD'] = bytes(fold)
assert len(ulist) < 65535; print('token', len(toks), 'unik', len(ulist), 'temuan', len(finds))

# ---------- kabupaten/kota ----------
import kota
KT, PR, kota.GEO = kota.baca(); pk = sorted(PR); KT = sorted(((kota.rapi(n), k, la, lo, e, z) for k, n, la, lo, e, z in KT), key=lambda x: (x[0].split(' ', 1)[1], x[0]))
kb = b''
for n, k, la, lo, e, z in KT:
    pr = kota.PROV.get(PR[k[:2]], PR[k[:2]]); kb += struct.pack('<IIIiihBBHH', st(n), st(pr), st(foldb(enc(n.replace('Kab.', 'kabupaten') + ' ' + pr))), round(la * 1e5), round(lo * 1e5), max(0, round(e)), z, 0, int(k.replace('.', '')), 0)
sec['KOTA'] = kb; print('kota', len(KT))

# ---------- atlas ----------
def pack(imgs, W, H):
    """imgs: {kunci: array 0..15}; -> pos, halaman (rak urut tinggi)"""
    pos, pages = {}, [np.zeros((H, W), np.uint8)]; x = y = 1; rh = 0
    for k in sorted(imgs, key=lambda k: (-imgs[k].shape[0], -imgs[k].shape[1])):
        a = imgs[k]; h, w = a.shape
        if x + w + 1 > W: x = 1; y += rh + 1; rh = 0
        if y + h + 1 > H: pages.append(np.zeros((H, W), np.uint8)); x = y = 1; rh = 0
        pages[-1][y:y + h, x:x + w] = a; pos[k] = (len(pages) - 1, x, y); x += w + 1; rh = max(rh, h)
    return pos, pages
def tex(p):                                     # T4 + swizzle 16x8 byte
    if K > 1: return p.tobytes()
    if DS: return p.astype(np.uint8).tobytes()
    b = (p[:, 0::2] | (p[:, 1::2] << 4)).astype(np.uint8); h, w = b.shape
    return b.reshape(h // 8, 8, w // 16, 16).swapaxes(1, 2).tobytes()
def bm(slot, gamma):
    b = slot.bitmap
    if not b.width: return None
    a = np.array(b.buffer, np.float32).reshape(b.rows, b.pitch)[:, :b.width] / 255
    return np.rint(a ** ((1 + gamma) / 2) * LV).astype(np.uint8)

ATLAS = '''
face = hb.Face(hb.Blob.from_file_path(AF))
PH = 2                                          # fase subpiksel
for idx, px in enumerate((22 * K, 26 * K, 34 * K)):
    font = hb.Font(face); font.scale = (px * 64, px * 64); hb.ot_font_set_funcs(font)
    ft = freetype.Face(AF); ft.set_pixel_sizes(0, px)
    im, meta, runs = {}, {}, []
    def add(gid, ph, emb, size):
        k = (gid, ph, size)
        if k not in meta:
            ft.set_pixel_sizes(0, size); ft.load_glyph(gid, freetype.FT_LOAD_NO_BITMAP | freetype.FT_LOAD_NO_HINTING); o = ft.glyph.outline
            freetype.FT_Outline_Embolden(freetype.byref(o._FT_Outline), int(px * 64 * emb)); freetype.FT_Outline_Translate(freetype.byref(o._FT_Outline), ph * (64 // PH), 0)
            ft.glyph.render(freetype.FT_RENDER_MODE_NORMAL)
            a = bm(ft.glyph, .82); meta[k] = (ft.glyph.bitmap_left, ft.glyph.bitmap_top)
            if a is not None: im[k] = a
        return k
    for txt, col in ulist:
        if txt[0] == 'N':                       # nomor ayat: angka di tengah hiasan
            import icons
            q = round(px * 1.12); orn = ('star', 0, px)
            if orn not in im:
                def star(c):
                    c.set_line_width(px / 21); icons.star8(c, q / 2, q / 2, q / 2 - 1.2); c.stroke()
                im[orn] = np.rint(icons.surf(q, q, star).astype(np.float64) * LV / 255).astype(np.uint8); meta[orn] = (0, round(px * .82))
            h, w = im[orn].shape; l, t = meta[orn]; W = w + 4
            dg = [add(ft.get_char_index(c), 0, .02, round(px * (1.0 if len(txt) < 3 else .84 if len(txt) < 4 else .62))) for c in txt[1:]]
            tot = sum(im[k].shape[1] for k in dg) + (len(dg) - 1); x = 2 + (w - tot) // 2; out = [(orn, 2 - l, 0, 0)]
            mh = max(im[k].shape[0] for k in dg)
            for k in dg:
                dh, dw = im[k].shape; top = t - (h - dh) // 2; out.append((k, x - meta[k][0], top - meta[k][1], 0)); x += dw + 1
            runs.append((W, out)); continue
        b = hb.Buffer(); b.add_str(txt); b.direction = 'rtl'; b.script = 'Arab'; b.language = 'ar'
        b.cluster_level = hb.BufferClusterLevel.CHARACTERS; b.flags = hb.BufferFlags.DO_NOT_INSERT_DOTTED_CIRCLE
        hb.shape(font, b); x = 0; out = []
        for gi, gp in zip(b.glyph_infos, b.glyph_positions):
            assert gi.codepoint, ('glif hilang', txt)
            X = x + gp.x_offset; ip, ph = divmod(X + 32 // PH, 64); ph //= 64 // PH
            k = add(gi.codepoint, ph, .012, px)
            if k in im: out.append((k, ip, (gp.y_offset + 32) // 64, col[gi.cluster]))
            x += gp.x_advance
        runs.append(((x + 32) // 64, out))
    pos, pages = pack(im, 512 * K, 12000); ids = {k: n for n, k in enumerate(pos)}
    sec[f'AGL{idx}'] = b''.join(struct.pack('<HHBBbbBB' if K == 1 else '<HHHHhhBBxx', pos[k][1], pos[k][2], im[k].shape[1], im[k].shape[0], meta[k][0], meta[k][1], pos[k][0], 0) for k in pos)
    if DS:
        used = max(pos[k][2] + im[k].shape[0] for k in pos) + 1; pages = [pages[0][:used]]; assert len(pos) < 65535
        W_, O_, G_, off = [], [], [], 0
        for w, o in runs:
            W_.append(w); O_.append(off); off += len(o)
            for k, X, Y, c in o:
                G_.append(struct.pack('<HhhBx', ids[k], X, Y, 31 if c == SIGNC else c))
        O_.append(off); sec[f'ARW{idx}'] = struct.pack(f'<{len(W_)}H', *W_); sec[f'ARO{idx}'] = struct.pack(f'<{len(O_)}I', *O_); sec[f'ARG{idx}'] = b''.join(G_); sec[f'ATX{idx}'] = tex(pages[0])
        top = max(meta[k][1] + y for _, o in runs for k, _, y, _ in o); bot = min(meta[k][1] + y - im[k].shape[0] for _, o in runs for k, _, y, _ in o)
        print(f'DS {px}px: glif {len(pos)} tinggi {used} atas {top} bawah {bot} lebar kata maks {max(W_[i] for i in toks)}, >240: {[ulist[i][0] for i in sorted(set(toks)) if W_[i] > 240]}'); continue
    off = 0; ro = b''; ge_ = []
    for w, o in runs:
        ro += struct.pack('<IHH', off, w, len(o)); off += len(o)
        for k, X, Y, c in o: ge_.append(struct.pack('<HhbB' if K == 1 else '<HhhBx', ids[k], X, Y, c))
    ro += struct.pack('<IHH', off, 0, 0)
    sec[f'ARU{idx}'] = ro; sec[f'ARG{idx}'] = b''.join(ge_); sec[f'ATX{idx}'] = b''.join(tex(p) for p in pages)
    top = max(meta[k][1] + y for _, o in runs for k, _, y, _ in o); bot = min(meta[k][1] + y - im[k].shape[0] for _, o in runs for k, _, y, _ in o)
    print(f'Arab {px}px: glif {len(pos)} hal {len(pages)} atas {top} bawah {bot}  data {(len(ro)+len(sec[f"ARG{idx}"]))//1024}K')

FONTS = [('Medium', 10), ('Medium', 11.5), ('Medium', 13), ('Medium', 15.5), ('SemiBold', 11.5), ('SemiBold', 13), ('SemiBold', 17), ('Bold', 26), ('SemiBold', 44)]      # satuan tata letak
im, meta = {}, {}
for f, (w, px) in enumerate(FONTS):
    ft = freetype.Face(INTER % w); ft.set_pixel_sizes(0, round(px * K))
    for ch, code in CS.items():
        if code < 32: continue
        gi = ft.get_char_index(ch if ch != 'ʻ' else '‘'); 
        if not gi:
            if ch == '∴': gi = ft.get_char_index('.')
            else: raise SystemExit('Inter tanpa ' + ch)
        ft.load_glyph(gi, freetype.FT_LOAD_TARGET_LIGHT | freetype.FT_LOAD_FORCE_AUTOHINT)
        adv = (ft.glyph.advance.x + 32) // 64; ft.glyph.render(freetype.FT_RENDER_MODE_NORMAL)
        a = bm(ft.glyph, .85); meta[f, code] = (ft.glyph.bitmap_left, ft.glyph.bitmap_top, adv)
        if a is not None: im[f, code] = a
pos, pages = pack(im, 512 * K, 6000); b = b''
if DS: pages = [pages[0][:max(pos[k][2] + im[k].shape[0] for k in pos) + 1]]
for f in range(len(FONTS)):
    for c in range(256):
        k = (f, c)
        if k not in meta: b += bytes(12 if K == 1 else 16); continue
        l, t, adv = meta[k]; p = pos.get(k, (0, 0, 0)); h, w = im[k].shape if k in im else (0, 0)
        b += struct.pack('<HHBBbbBBH', p[1], p[2], w, h, l, t, adv, p[0], 0) if K == 1 else struct.pack('<HHHHhhHBx', p[1], p[2], w, h, l, t, adv, p[0])
sec['LGL_'] = b; sec['LTX_'] = b''.join(tex(p) for p in pages); print('Latin hal', len(pages))
'''
import icons, kota
for K in (2, 3):
    umum = set(sec); g = dict(globals()); exec(ATLAS, g)
    ia, pa, rc, ih = icons.build3(K); sec['ICON'] = ia.tobytes(); sec['PATT'] = pa.tobytes(); sec['ICRC'] = rc
    m = kota.peta(kota.GEO, 368 * K); sec['PETA'] = m.tobytes()
    for n in set(sec) - umum: SKALA[n, K] = sec.pop(n)
sec['STRS'] = bytes(blob)
# ---------- tulis ----------
isi = [(n, 0, d) for n, d in sec.items()] + [(n, k, d) for (n, k), d in sorted(SKALA.items(), key=lambda x: x[0][::-1])]
off = 16 + 16 * len(isi); hdr = struct.pack('<4sIII', b'QRS1', len(isi), 0, 0); body = []
for n, k, d in isi:
    pad = -off % 16; body.append(bytes(pad)); off += pad; hdr += struct.pack('<4sIII', n.encode(), off, len(d), k); body.append(d); off += len(d)
open(OUT, 'wb').write(hdr + b''.join(body))
for n, k, d in isi: print(n, k or '', len(d) // 1024, 'K', end=' | ')
print('\nTOTAL', off / 1e6, 'MB')
h = ['/* dibuat oleh tools/build.py */', '#pragma once', 'enum {'] + [f'  R_{n.upper()} = {i},' for i, n in enumerate(T.RULES) if n] + [f'  R_COUNT = {len(T.RULES)}, SIGN_COLOR = {SIGNC},', f'  N_GUIDE = {len(guide.I)}, N_GROUP = {len(guide.G)}, N_THEME = {len(themes)}, N_KOTA = {len(KT)}', '};']
h += ih
h += [f'#define CH_{n} "\\{CS[c]:03o}"' for n, c in dict(DOT='·', DASH='–', EMDASH='—', BULLET='•', APOS='’', LQ='“', RQ='”', ELL='…', AIN='‘', AA='ā', II='ī', TIMES='×', DD='ḍ', TT='ṭ', SS='ṣ', TS='ṡ', ZH='ż', ZZ='ẓ', HH='ḥ', COPY='©').items()]
open('../src/gen.h', 'w').write('\n'.join(h) + '\n')
