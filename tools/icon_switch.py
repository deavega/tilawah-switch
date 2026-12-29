"""Ikon 256x256 JPEG untuk menu homebrew, gaya pastel yang sama dengan versi DS dan 3DS."""
import cairocffi as C, icons
from PIL import Image
hx = lambda h: [int(h[i:i + 2], 16) / 255 for i in (0, 2, 4)]
def book(c):
    c.set_source_rgb(*hx('98CDB9')); icons.star8(c, 16, 16, 15.4); c.set_fill_rule(C.FILL_RULE_WINDING); c.fill()
    def page(sg, dy=0):
        X = lambda x: 16 + sg * x; c.move_to(X(0), 12 + dy); c.curve_to(X(2.5), 9.9 + dy, X(6), 9.5 + dy, X(9), 10.3 + dy); c.line_to(X(9), 21 + dy); c.curve_to(X(6), 20.2 + dy, X(2.5), 20.6 + dy, X(0), 22.7 + dy); c.close_path()
    for col, dy in (('4F9883', 1.3), ('FFFDF6', 0)):
        c.set_source_rgb(*hx(col)); [(page(g, dy), c.fill()) for g in (1, -1)]
    c.set_source_rgb(*hx('8DBDAC')); c.set_line_width(.5); c.move_to(16, 12.2); c.line_to(16, 22.4); c.stroke()
    c.set_source_rgb(*hx('F0B96B')); c.move_to(20, 9.65); c.line_to(22.6, 9.75); c.line_to(22.6, 16.2); c.line_to(21.3, 15); c.line_to(20, 16.2); c.close_path(); c.fill()
s = C.ImageSurface(C.FORMAT_ARGB32, 1024, 1024); c = C.Context(s); c.set_source_rgb(*hx('D8EEE4')); c.paint(); c.translate(112, 112); c.scale(25, 25); book(c); s.write_to_png('/tmp/ik.png')
Image.open('/tmp/ik.png').convert('RGB').resize((256, 256), Image.LANCZOS).save('../meta/icon.jpg', quality=95, subsampling=0, progressive=False); Image.open('/tmp/ik.png').convert('RGB').resize((256, 256), Image.LANCZOS).save('../docs/ikon.png')
