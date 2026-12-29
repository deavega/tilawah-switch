"""Ikon garis, tombol PSP, cakram sudut, dan pola khatam -> T4"""
import cairocffi as C, numpy as np, math
def surf(w, h, fn, lw=1.7, k=1):
    w *= k; h *= k; s = C.ImageSurface(C.FORMAT_A8, w, h); c = C.Context(s); c.scale(k, k); c.set_line_width(lw); c.set_line_cap(C.LINE_CAP_ROUND); c.set_line_join(C.LINE_JOIN_ROUND); fn(c); s.flush()
    return np.frombuffer(s.get_data(), np.uint8).reshape(h, s.get_stride())[:, :w].copy()
def poly(c, pts, close=False, fill=False):
    c.move_to(*pts[0]); [c.line_to(*p) for p in pts[1:]]
    if close: c.close_path()
    c.fill() if fill else c.stroke()
def rr(c, x, y, w, h, r):
    c.new_sub_path(); c.arc(x+w-r, y+r, r, -math.pi/2, 0); c.arc(x+w-r, y+h-r, r, 0, math.pi/2); c.arc(x+r, y+h-r, r, math.pi/2, math.pi); c.arc(x+r, y+r, r, math.pi, 1.5*math.pi); c.close_path()
def star8(c, x, y, r, rot=0):
    for k in range(2):
        for i in range(4):
            a = rot + k*math.pi/4 + i*math.pi/2 + math.pi/4
            (c.move_to if i == 0 else c.line_to)(x + r*math.cos(a), y + r*math.sin(a))
        c.close_path()
def surah(c):
    c.move_to(11, 6); c.curve_to(9, 4, 5.5, 3.6, 3, 4.2); c.line_to(3, 16.8); c.curve_to(5.5, 16.2, 9, 16.6, 11, 18.6); c.curve_to(13, 16.6, 16.5, 16.2, 19, 16.8); c.line_to(19, 4.2); c.curve_to(16.5, 3.6, 13, 4, 11, 6); c.line_to(11, 18.2); c.stroke()
def juz(c):
    for x, y in ((3.5, 3.5), (12.5, 3.5), (3.5, 12.5), (12.5, 12.5)): rr(c, x, y, 6, 6, 1.5); c.stroke()
def search(c): c.arc(9.5, 9.5, 6, 0, 7); c.stroke(); poly(c, [(14, 14), (18.5, 18.5)])
def mark(c, fill=False): c.move_to(6, 3.5); c.line_to(16, 3.5); c.line_to(16, 18.5); c.line_to(11, 14.6); c.line_to(6, 18.5); c.close_path(); (c.fill_preserve(), c.stroke()) if fill else c.stroke()
def taj(c):
    star8(c, 11, 11, 8.6); c.stroke(); c.arc(11, 11, 2.2, 0, 7); c.fill()
def gear(c):
    for y, x in ((6, 14), (11, 7.5), (16, 12.5)):
        poly(c, [(3.5, y), (18.5, y)]); c.arc(x, y, 2.4, 0, 7); c.fill()
def check(c): poly(c, [(3, 7.5), (6, 10.5), (11.5, 4)])
def bx(f):
    def g(c): c.set_line_width(1.6); f(c)
    return g
B = {'BX': lambda c: (poly(c, [(4.4, 4.4), (9.6, 9.6)]), poly(c, [(9.6, 4.4), (4.4, 9.6)])), 'BO': lambda c: (c.arc(7, 7, 3.4, 0, 7), c.stroke()),
     'BS': lambda c: poly(c, [(4.2, 4.2), (9.8, 4.2), (9.8, 9.8), (4.2, 9.8)], True), 'BT': lambda c: poly(c, [(7, 3.4), (10.6, 9.4), (3.4, 9.4)], True)}
def ring(f):
    def g(c): c.set_line_width(1); c.arc(7, 7, 6.4, 0, 7); c.stroke(); c.set_line_width(1.5); f(c)
    return g
tri = lambda *p: (lambda c: poly(c, p, True, True))
IC = [('SURAH', 22, 22, surah), ('JUZ', 22, 22, juz), ('SEARCH', 22, 22, search), ('MARK', 22, 22, mark), ('MARKF', 22, 22, lambda c: mark(c, True)), ('TAJ', 22, 22, taj), ('GEAR', 22, 22, gear), ('CHECK', 14, 14, check)]
IC += [(k, 14, 14, ring(f)) for k, f in B.items()]
IC += [('UD', 14, 14, lambda c: (tri((7, 1.5), (10.5, 5.8), (3.5, 5.8))(c), tri((7, 12.5), (10.5, 8.2), (3.5, 8.2))(c))), ('LR', 14, 14, lambda c: (tri((1.5, 7), (5.8, 3.5), (5.8, 10.5))(c), tri((12.5, 7), (8.2, 3.5), (8.2, 10.5))(c))),
       ('RIGHT', 10, 14, lambda c: poly(c, [(3, 3), (7, 7), (3, 11)])), ('LEFT', 10, 14, lambda c: poly(c, [(7, 3), (3, 7), (7, 11)])), ('STAR', 30, 30, lambda c: (star8(c, 15, 15, 13.6), c.set_line_width(1.1), c.stroke()))]
IC += [('PLAY', 14, 14, tri((4, 2.5), (11.5, 7), (4, 11.5))), ('PAUSE', 14, 14, lambda c: (c.rectangle(3.2, 2.5, 2.8, 9), c.rectangle(8, 2.5, 2.8, 9), c.fill())), ('REP', 14, 14, lambda c: (c.arc(7, 7, 4.6, -.6, 4.4), c.set_line_width(1.6), c.stroke(), poly(c, [(11.6, .8), (12.2, 5.4), (7.8, 4.6)], True, True)))]
def pattern(k=1):
    def g(c):
        c.set_line_width(1.1)
        for x in (0, 64):
            for y in (0, 64): star8(c, x, y, 24); c.stroke(); star8(c, x, y, 13, math.pi/8); c.stroke()
        star8(c, 32, 32, 24); c.stroke(); star8(c, 32, 32, 13, math.pi/8); c.stroke()
        for x, y in ((32, 0), (0, 32), (64, 32), (32, 64)): c.arc(x, y, 3, 0, 7); c.stroke()
    return surf(64, 64, g, k=k)
def salat(c):                                       # kubah dan menara
    c.move_to(3, 18.5); c.line_to(3, 13); c.curve_to(3, 9.6, 6, 8.6, 8, 6); c.curve_to(10, 8.6, 13, 9.6, 13, 13); c.line_to(13, 18.5); c.close_path(); c.stroke()
    poly(c, [(16.2, 18.5), (16.2, 7), (17.6, 4.4), (19, 7), (19, 18.5)], True); poly(c, [(8, 6), (8, 3.6)]); c.move_to(6.6, 18.5); c.line_to(6.6, 15.4); c.arc(8, 15.4, 1.4, math.pi, 2 * math.pi); c.line_to(9.4, 18.5); c.stroke()
def kiblat(c): c.arc(11, 11, 8.2, 0, 7); c.stroke(); poly(c, [(14.8, 7.2), (12.4, 12.4), (7.2, 14.8), (9.6, 9.6)], True, True)
def pin(c): c.move_to(11, 19); c.curve_to(7, 14.4, 5, 11.6, 5, 9); c.arc(11, 9, 6, math.pi, 2 * math.pi); c.curve_to(17, 11.6, 15, 14.4, 11, 19); c.close_path(); c.stroke(); c.arc(11, 9, 2.1, 0, 7); c.fill()
def matahari(c):
    c.arc(11, 11, 4.4, 0, 7); c.fill()
    for i in range(8): a = i * math.pi / 4; poly(c, [(11 + 6.8 * math.cos(a), 11 + 6.8 * math.sin(a)), (11 + 9 * math.cos(a), 11 + 9 * math.sin(a))])
def kabah(c):                                       # kubus dengan pita kiswah
    poly(c, [(11, 2.6), (19, 6), (19, 15.6), (11, 19.4), (3, 15.6), (3, 6)], True, True)
    c.set_operator(C.OPERATOR_DEST_OUT); c.set_line_width(1.5); poly(c, [(3, 9.4), (11, 12.8), (19, 9.4)]); c.set_line_width(.7); poly(c, [(11, 12.8), (11, 19.4)]); poly(c, [(3, 6), (11, 9.2), (19, 6)]); c.set_operator(C.OPERATOR_OVER)
IC = [i for i in IC if not i[0].startswith('DISC')] + [('SALAT', 22, 22, salat), ('KIBLAT', 22, 22, kiblat), ('PIN', 22, 22, pin), ('SUN', 22, 22, matahari), ('KABAH', 22, 22, kabah)]
RS = (1, 2, 3, 4, 5, 6, 8, 10, 12, 14, 20)
def build3(z):
    """z piksel per satuan. Kembali: atlas, pola, kotak ikon (<4H piksel), baris gen.h"""
    A = np.zeros((128 * z, 256 * z), np.uint8); x = y = rh = 0; R = b''; import struct
    def draw(w, h, f):
        s = C.ImageSurface(C.FORMAT_A8, w * z, h * z); c = C.Context(s); c.scale(z, z); c.set_line_width(1.6); c.set_line_cap(C.LINE_CAP_ROUND); c.set_line_join(C.LINE_JOIN_ROUND); f(c); s.flush(); return np.frombuffer(s.get_data(), np.uint8).reshape(h * z, s.get_stride())[:, :w * z].copy()
    J = [(n, w, h, f) for n, w, h, f in IC] + [(f'DISC{r}', 2 * r, 2 * r, (lambda r: lambda c: (c.arc(r, r, r, 0, 7), c.fill()))(r)) for r in RS]
    for n, w, h, f in J:
        if x + w + 2 > 256: x = 0; y += rh + 2; rh = 0
        A[y * z:(y + h) * z, x * z:(x + w) * z] = draw(w, h, f); R += struct.pack('<4H', x * z, y * z, w * z, h * z); x += w + 2; rh = max(rh, h)
    return A, draw(64, 64, patdraw), R, ['enum { ' + ', '.join('IC_' + j[0] for j in J) + ', IC_COUNT };', 'static const unsigned char IC_U[IC_COUNT] = {' + ', '.join(str(j[1]) for j in J) + '};', f'static const unsigned char DISC_R[{len(RS)}] = {{' + ', '.join(map(str, RS)) + f'}};\n#define N_DISC {len(RS)}']
def patdraw(c):
    c.set_line_width(1.1)
    for x in (0, 64):
        for y in (0, 64): star8(c, x, y, 24); c.stroke(); star8(c, x, y, 13, math.pi/8); c.stroke()
    star8(c, 32, 32, 24); c.stroke(); star8(c, 32, 32, 13, math.pi/8); c.stroke()
    for x, y in ((32, 0), (0, 32), (64, 32), (32, 64)): c.arc(x, y, 3, 0, 7); c.stroke()
