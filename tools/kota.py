"""514 kabupaten/kota (cahyadsn/wilayah, MIT) -> bagian KOTA + peta garis pantai."""
import re, os, struct, json, math
SQL = os.environ.get('WILAYAH_SQL', 'wilayah_level_1_2.sql')
S = r"'((?:[^'\\]|\\.|'')*)'"
def baca():
    K, P, G = [], {}, []
    for l in open(SQL, encoding='utf8'):
        m = re.match(r"\s*\('(\d\d(?:\.\d\d)?)'," + S + r",(?:" + S + r"|NULL),\s*([-\d.]+),\s*([-\d.]+),\s*([-\d.]+),\s*(\d+),", l)
        if not m: continue
        k, n, i, la, lo, e, z = m.groups(); n = n.replace("''", "'").replace("\\'", "'")
        if len(k) == 2:
            P[k] = n; p = re.search(r"'(\[\[.*?\]\])'", l); G.append(json.loads(p.group(1))) if p else print('tanpa batas', n)
        else: K.append((k, n, float(la), float(lo), float(e), int(z)))
    return K, P, G
def rapi(n): return n.replace('Kota Administrasi ', 'Kota ').replace('Kabupaten Administrasi ', 'Kab. ').replace('Kabupaten ', 'Kab. ').replace('Kep. ', 'Kepulauan ')
PROV = {'Daerah Khusus Ibukota Jakarta': 'DKI Jakarta', 'Daerah Istimewa Yogyakarta': 'DI Yogyakarta', 'Kepulauan Bangka Belitung': 'Bangka Belitung'}
LO0, LO1, LA1, LA0 = 94.6, 141.4, 6.6, -11.4      # bingkai peta
def peta(G, w):                                     # w piksel; topeng daratan A8
    import cairocffi as C, numpy as np
    h = round(w * (LA1 - LA0) / (LO1 - LO0)); s = C.ImageSurface(C.FORMAT_A8, w, h); c = C.Context(s); c.set_fill_rule(C.FILL_RULE_EVEN_ODD); q = w / (LO1 - LO0)
    def cincin(r):
        if r and isinstance(r[0][0], list): [cincin(x) for x in r]; return
        for i, (la, lo) in enumerate(r): (c.line_to if i else c.move_to)((lo - LO0) * q, (LA1 - la) * q)
        c.close_path(); c.fill()
    for g in G: cincin(g)
    s.flush(); return np.frombuffer(s.get_data(), np.uint8).reshape(h, s.get_stride())[:, :w].copy()
