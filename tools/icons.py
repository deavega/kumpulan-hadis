"""Ikon garis, tombol PSP, cakram sudut, pola -> atlas T4 256x128"""
import cairocffi as C, numpy as np, math
RAD = (2, 3, 4, 6, 8, 10, 12)
def surf(w, h, fn, lw=1.6):
    s = C.ImageSurface(C.FORMAT_A8, w, h); c = C.Context(s); c.set_line_width(lw); c.set_line_cap(C.LINE_CAP_ROUND); c.set_line_join(C.LINE_JOIN_ROUND); fn(c); s.flush()
    return np.frombuffer(s.get_data(), np.uint8).reshape(h, s.get_stride())[:, :w].copy()
def poly(c, p, close=False, fill=False):
    c.move_to(*p[0]); [c.line_to(*q) for q in p[1:]]
    if close: c.close_path()
    c.fill() if fill else c.stroke()
def rr(c, x, y, w, h, r):
    c.new_sub_path(); c.arc(x+w-r, y+r, r, -math.pi/2, 0); c.arc(x+w-r, y+h-r, r, 0, math.pi/2); c.arc(x+r, y+h-r, r, math.pi/2, math.pi); c.arc(x+r, y+r, r, math.pi, 1.5*math.pi); c.close_path()
def search(c): c.arc(7.6, 7.6, 4.8, 0, 7); c.stroke(); poly(c, [(11.3, 11.3), (15, 15)])
def mark(fill):
    def f(c):
        c.move_to(4.5, 2.5); c.line_to(13.5, 2.5); c.line_to(13.5, 15.5); c.line_to(9, 12); c.line_to(4.5, 15.5); c.close_path()
        if fill: c.fill_preserve()
        c.stroke()
    return f
def dice(c):
    rr(c, 2.5, 2.5, 13, 13, 3); c.stroke()
    for x, y in ((6, 6), (12, 6), (9, 9), (6, 12), (12, 12)): c.arc(x, y, 1.1, 0, 7); c.fill()
def star8(c, x, y, r, rot=0):
    for k in range(2):
        for i in range(4):
            a = rot + k*math.pi/4 + i*math.pi/2 + math.pi/4
            (c.move_to if i == 0 else c.line_to)(x + r*math.cos(a), y + r*math.sin(a))
        c.close_path()
def surah(c):
    c.move_to(11, 6); c.curve_to(9, 4, 5.5, 3.6, 3, 4.2); c.line_to(3, 16.8); c.curve_to(5.5, 16.2, 9, 16.6, 11, 18.6); c.curve_to(13, 16.6, 16.5, 16.2, 19, 16.8); c.line_to(19, 4.2); c.curve_to(16.5, 3.6, 13, 4, 11, 6); c.line_to(11, 18.2); c.stroke()
def gear(c):
    for y, x in ((6, 14), (11, 7.5), (16, 12.5)):
        poly(c, [(3.5, y), (18.5, y)]); c.arc(x, y, 2.4, 0, 7); c.fill()
def pattern(k=1):
    def g(c):
        c.set_line_width(1.1)
        for x in (0, 64):
            for y in (0, 64): star8(c, x, y, 24); c.stroke(); star8(c, x, y, 13, math.pi/8); c.stroke()
        star8(c, 32, 32, 24); c.stroke(); star8(c, 32, 32, 13, math.pi/8); c.stroke()
        for x, y in ((32, 0), (0, 32), (64, 32), (32, 64)): c.arc(x, y, 3, 0, 7); c.stroke()
    return surf(64, 64, g)
def info(c): c.arc(11, 11, 8, 0, 7); c.stroke(); poly(c, [(11, 10.5), (11, 15)]); c.arc(11, 7.2, 1.1, 0, 7); c.fill()
def geser(f): return lambda c: (c.translate(2, 2), f(c))
tri = lambda *p: (lambda c: poly(c, p, True, True))
def ring(f):
    def g(c): c.set_line_width(1); c.arc(7, 7, 6.3, 0, 7); c.stroke(); c.set_line_width(1.4); f(c)
    return g
IC = [('SEARCH', 18, 18, search), ('MARK', 18, 18, mark(0)), ('MARKF', 18, 18, mark(1)), ('DICE', 18, 18, dice), ('SURAH', 22, 22, surah), ('GEAR', 22, 22, gear), ('INFO', 22, 22, info), ('STAR', 30, 30, lambda c: (star8(c, 15, 15, 13.6), c.set_line_width(1.1), c.stroke())),
  ('BX', 14, 14, ring(lambda c: (poly(c, [(4.6, 4.6), (9.4, 9.4)]), poly(c, [(9.4, 4.6), (4.6, 9.4)])))), ('BO', 14, 14, ring(lambda c: (c.arc(7, 7, 3, 0, 7), c.stroke()))),
  ('BS', 14, 14, ring(lambda c: poly(c, [(4.4, 4.4), (9.6, 4.4), (9.6, 9.6), (4.4, 9.6)], True))), ('BT', 14, 14, ring(lambda c: poly(c, [(7, 3.6), (10.3, 9.1), (3.7, 9.1)], True))),
  ('UD', 14, 14, lambda c: (tri((7, 1.5), (10.5, 5.8), (3.5, 5.8))(c), tri((7, 12.5), (10.5, 8.2), (3.5, 8.2))(c))), ('LR', 14, 14, lambda c: (tri((1.5, 7), (5.8, 3.5), (5.8, 10.5))(c), tri((12.5, 7), (8.2, 3.5), (8.2, 10.5))(c))),
  ('RIGHT', 10, 14, lambda c: poly(c, [(3, 3), (7, 7), (3, 11)])), ('LEFT', 10, 14, lambda c: poly(c, [(7, 3), (3, 7), (7, 11)])),
  ('BKSP', 18, 14, lambda c: (poly(c, [(6, 2), (16, 2), (16, 12), (6, 12), (1.5, 7)], True), poly(c, [(8.5, 4.8), (12.9, 9.2)]), poly(c, [(12.9, 4.8), (8.5, 9.2)])))]
IC += [(f'DISC{r}', 2*r, 2*r, (lambda r: lambda c: (c.arc(r, r, r, 0, 7), c.fill()))(r)) for r in RAD]
def nama(kitab, px=36):
    """nama kitab besar dalam huruf Arab untuk panel beranda: atlas 512x256"""
    import cover; A = np.zeros((256, 512), np.uint8); x = y = 0; R = []
    for t in kitab:
        w = math.ceil(cover.lebar(t, px)) + 10
        if x + w > 512: x = 0; y += 64
        A[y:y+64, x:x+w] = surf(w, 64, lambda c: cover.arabic(c, t, px, w / 2, 42)); R.append((x, y, w)); x += w
    return ((A.astype(int) * 15 + 127) // 255).astype(np.uint8), R
def kecil(t, px=26):
    import cover; w = math.ceil(cover.lebar(t, px)) + 8; return w, 40, lambda c: cover.arabic(c, t, px, w / 2, 27)
def build(kitab):
    global IC
    IC = IC + [(f'K{i}', *kecil(t)) for i, t in enumerate(kitab)]
    A = np.zeros((256, 256), np.uint8); x = y = rh = 0; h = ['enum { ' + ', '.join('IC_' + i[0] for i in IC) + ', IC_COUNT };', 'static const unsigned char IC_RECT[IC_COUNT][4] = {']
    for n, w, hh, f in IC:
        if x + w + 2 > 256: x = 0; y += rh + 2; rh = 0
        A[y:y+hh, x:x+w] = surf(w, hh, f); h.append(f'  {{{x},{y},{w},{hh}}},'); x += w + 2; rh = max(rh, hh)
    h.append('};'); return ((A.astype(int) * 15 + 127) // 255).astype(np.uint8), h
