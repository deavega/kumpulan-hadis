"""Bangun hadis.dat dan src/gen.h. Shaping Arab dikerjakan di sini (HarfBuzz); perangkat cukup menempel gugus glif."""
import struct, re, zlib, collections, sys, unicodedata as U
import uharfbuzz as hb, freetype, numpy as np
import data, icons
from bab import BAB, KITAB
R, stat = data.load(); print(stat); ALL = [h for L in R for h in L]; sec = {}; gen = []
INTER = '/usr/share/fonts/opentype/inter/Inter-%s.otf'
# ---------- huruf Latin: 1 byte ----------
CS = {chr(i): i for i in range(32, 127)}
for i, c in enumerate('‘’“”…–—•·éâ×©'): CS[c] = 128 + i
def enc(s): return bytes(CS[c] for c in s)
def lipat(w):
    """ejaan disatukan agar 'wudhu', 'wudlu', 'wudu' sama; HARUS sama dengan lipat() di app.c"""
    w = re.sub("[^a-z0-9]", '', w.lower())
    for a, b in (('dl', 'd'), ('dh', 'd'), ('dz', 'z'), ('zh', 'z'), ('sh', 's'), ('th', 't'), ('ts', 's')): w = w.replace(a, b)
    w = re.sub(r'(.)\1+', r'\1', w) if not w.isdigit() else w
    return 'salat' + w[5:] if w.startswith('solat') else w
# ---------- gugus glif Arab ----------
AF = 'arab.ttf'; face = hb.Face(hb.Blob.from_file_path(AF)); font = hb.Font(face); UP = face.upem
clus, clist, wc = {}, [None], {}                 # 0 = spasi
gdef = freetype.Face(AF)
def shape(w, F=font):
    b = hb.Buffer(); b.add_str(w); b.direction = 'rtl'; b.script = 'Arab'; b.language = 'ar'; hb.shape(F, b); G = []; 
    for i, p in zip(b.glyph_infos, b.glyph_positions):
        if not i.codepoint: raise SystemExit(('glif hilang', w, [hex(ord(c)) for c in w]))
        if not G or G[-1][0] != i.cluster: G.append((i.cluster, [], [0]))
        g = G[-1]; g[1].append((i.codepoint, g[2][0] + p.x_offset, p.y_offset)); g[2][0] += p.x_advance
    o = []
    for _, gl, adv in reversed(G):
        k = (adv[0], tuple(gl))
        if k not in clus: clus[k] = len(clist); clist.append(k)
        o.append(clus[k])
    return o
def codes(t):
    o = []
    for w in t.split(' '):
        if w not in wc: wc[w] = shape(w)
        if o: o.append(0)
        o += wc[w]
    return o
# ---------- rekaman & blok ----------
BLOK = 32 * 1024; cur = bytearray(); chunks = []; hidx = b''; tok = collections.defaultdict(list); surf_ = collections.defaultdict(collections.Counter)
def tutup():
    global cur
    if cur: chunks.append(bytes(cur)); cur = bytearray()
OK_WORDS = re.compile(r'bunuh|perang|budak|cambuk|rajam|haid|jima|mani|zina|kencing|tawanan|menyetubuhi|murtad|kafir|yahudi|neraka|dajjal|pedang|laknat|setubuh|musyrik|kemaluan|talak|cerai|darah|potong', re.I)
for i, h in enumerate(ALL):
    a = codes(h['ar']) if h['ar'] else []
    s = h['id']; s = re.sub(r'\[\s*([^\[\]]*?)\s*\]', lambda m: '\x01' + m[1] + '\x02', s).replace('[', '').replace(']', '')
    t = bytes(ord(c) if c in '\x01\x02' else CS[c] for c in s)
    if h['k'] in ('bukhari', 'muslim') and h['fl'] == 3 and 250 < len(t) < 900 and re.search(r'bersabda:? "', s) and not OK_WORDS.search(s): h['fl'] |= 16
    g = b''.join(bytes([c]) + enc(n) + b'\0' + enc(x) + b'\0' for c, n, x in h['g'])
    rec = struct.pack('<HHBB', len(a), len(t), len(h['g']), 0) + struct.pack(f'<{len(a)}H', *a) + t + b'\0' + g
    rec += bytes(-len(rec) % 4)
    if cur and len(cur) + len(rec) > BLOK: tutup()
    hidx += struct.pack('<HHHHBBH', len(chunks), len(cur) // 4, h['num'], h['alt'][0], h['alt'][1], h['fl'], 0); cur += rec
    seen = set()
    for w in re.findall(r"[a-z0-9éâ'’‘]+", s.lower()):
        f = lipat(w)
        if len(f) < 2 or len(f) > 20: continue
        surf_[f][w.strip("'’‘")] += 1
        if f not in seen: seen.add(f); tok[f].append(i)
tutup(); print('hadis', len(ALL), 'blok', len(chunks), 'terbesar', max(map(len, chunks)), 'gugus', len(clist), 'kata unik', len(wc), 'acak', sum(bool(h['fl'] & 16) for h in ALL))
assert len(clist) < 65536 and max(map(len, chunks)) < 65536
sec['HIDX'] = hidx; cz = [zlib.compress(c, 9)[2:-4] for c in chunks]; off = [0]
for c in cz: off.append(off[-1] + len(c))
sec['CIDX'] = struct.pack(f'<{len(off)}I', *off); sec['CHNK'] = b''.join(cz)
# ---------- indeks kata ----------
W = sorted(w for w in tok); post = bytearray(); po = []; vb = bytearray()
for w in W:
    po.append(len(post)); p = -1
    for i in tok[w]:
        d = i - p - 1; p = i
        while d > 127: post.append(d & 127 | 128); d >>= 7
        post.append(d)
    disp = surf_[w].most_common(1)[0][0]; e = w.encode(); vb += e + b'\0' + (enc(disp) if disp != w else b'') + b'\0'
po.append(len(post)); vo = []; q = 0
sec['VOCB'] = bytes(vb); sec['VOFF'] = struct.pack(f'<{len(po)}I', *po); sec['VCNT'] = struct.pack(f'<{len(W)}H', *[len(tok[w]) for w in W]); sec['POST'] = bytes(post); print('kosakata', len(W), 'teks', len(vb) // 1024, 'K  posting', len(post) // 1024, 'K')
# ---------- atlas ----------
def pack(imgs, W, H):
    pos, pages = {}, [np.zeros((H, W), np.uint8)]; x = y = 1; rh = 0
    for k in sorted(imgs, key=lambda k: (-imgs[k].shape[0], -imgs[k].shape[1])):
        a = imgs[k]; h, w = a.shape
        if x + w + 1 > W: x = 1; y += rh + 1; rh = 0
        if y + h + 1 > H: pages.append(np.zeros((H, W), np.uint8)); x = y = 1; rh = 0
        pages[-1][y:y+h, x:x+w] = a; pos[k] = (len(pages) - 1, x, y); x += w + 1; rh = max(rh, h)
    return pos, pages
def tex(p):
    b = (p[:, 0::2] | (p[:, 1::2] << 4)).astype(np.uint8); h, w = b.shape
    return b.reshape(h // 8, 8, w // 16, 16).swapaxes(1, 2).tobytes()
def bm(slot, gamma):
    b = slot.bitmap
    if not b.width: return None
    return np.rint((np.array(b.buffer, np.float32).reshape(b.rows, b.pitch)[:, :b.width] / 255) ** gamma * 15).astype(np.uint8)
glyphs = sorted({g for c in clist[1:] for g, _, _ in c[1]}); gi = {g: n for n, g in enumerate(glyphs)}
ttf = freetype.Face(AF); HRK = re.compile(r'(uni)?0(64[B-F]|65[0-2]|670)'); mk = {g for g in glyphs if HRK.match(ttf.get_glyph_name(g).decode())}
cg = b''; ci = b''; n = 0
for c in clist:
    adv, gl = c if c else (font.get_glyph_h_advance(font.get_nominal_glyph(32)), ())
    ci += struct.pack('<Hh', n, adv); n += len(gl)
    for g, x, y in gl: cg += struct.pack('<Hhh', gi[g] | (0x8000 if g in mk else 0), x, y)
ci += struct.pack('<Hh', n, 0); assert n < 65536; sec['CLUI'] = ci; sec['CLUG'] = cg
print('glif', len(glyphs), 'harakat', len(mk), [ttf.get_glyph_name(g).decode() for g in glyphs][-60:])
APX = (23, 27, 32)
for z, px in enumerate(APX):
    ttf.set_pixel_sizes(0, px); im, meta = {}, {}
    for g in glyphs:
        for ph in range(4):
            ttf.load_glyph(g, freetype.FT_LOAD_NO_BITMAP | freetype.FT_LOAD_NO_HINTING); o = ttf.glyph.outline; freetype.FT_Outline_Translate(freetype.byref(o._FT_Outline), ph * 16, 0)
            ttf.glyph.render(freetype.FT_RENDER_MODE_NORMAL); a = bm(ttf.glyph, .8); meta[g, ph] = (ttf.glyph.bitmap_left, ttf.glyph.bitmap_top)
            if a is not None: im[g, ph] = a
    pos, pages = pack(im, 512, 256); b = b''
    for g in glyphs:
        for ph in range(4):
            k = (g, ph); p = pos.get(k, (0, 0, 0)); hh, w = im[k].shape if k in im else (0, 0); b += struct.pack('<HBBBbbB', p[1], p[2], w, hh, *meta[k], p[0])
    sec[f'AGL{z}'] = b; sec[f'ATX{z}'] = b''.join(tex(p) for p in pages)
    ys = [(meta[g, 0][1] + y * px / UP, meta[g, 0][1] + y * px / UP - (im[g, 0].shape[0] if (g, 0) in im else 0)) for c in clist[1:] for g, _, y in c[1]]
    T = np.array([y[0] for y in ys]); B = np.array([y[1] for y in ys]); print(f'Arab {px}px hal {len(pages)} atas {T.max():.0f}/{np.quantile(T,.99):.0f} bawah {B.min():.0f}/{np.quantile(B,.01):.0f}')
FONTS = [('Medium', 11), ('Medium', 13), ('Medium', 14), ('Medium', 16), ('Medium', 19), ('SemiBold', 13), ('SemiBold', 18), ('Bold', 28)]
im, meta = {}, {}
for f, (w, px) in enumerate(FONTS):
    ft = freetype.Face(INTER % w); ft.set_pixel_sizes(0, px)
    for ch, code in CS.items():
        g = ft.get_char_index(ch); assert g, ch
        ft.load_glyph(g, freetype.FT_LOAD_TARGET_LIGHT | freetype.FT_LOAD_FORCE_AUTOHINT); adv = (ft.glyph.advance.x + 32) // 64; ft.glyph.render(freetype.FT_RENDER_MODE_NORMAL)
        a = bm(ft.glyph, .85); meta[f, code] = (ft.glyph.bitmap_left, ft.glyph.bitmap_top, adv)
        if a is not None: im[f, code] = a
pos, pages = pack(im, 512, 256); assert len(pages) == 1, len(pages); b = b''
for f in range(len(FONTS)):
    for c in range(32, 144):
        k = (f, c)
        if k not in meta: b += bytes(8); continue
        l, t, adv = meta[k]; p = pos.get(k, (0, 0, 0)); hh, w = im[k].shape if k in im else (0, 0); b += struct.pack('<HBBBbbB', p[1], p[2], w, hh, l, t, adv)
sec['LGL_'] = b; sec['LTX_'] = tex(pages[0]); ia, ih = icons.build([k[2] for k in KITAB]); sec['ICON'] = tex(ia); sec['PATT'] = tex(((icons.pattern().astype(int) * 15 + 127) // 255).astype(np.uint8)); na_, nr = icons.nama([k[2] for k in KITAB]); sec['NAMA'] = tex(na_); ih.append('static const short NAMA_R[N_KITAB][3] = {' + ', '.join('{%d, %d, %d}' % r for r in nr) + '};')
# ---------- pemindah penanda dari versi 1.1 dan 1.2 (38.102 hadis) ----------
import json
pos = {(h['k'], h['num']): i for i, h in enumerate(ALL)}; lama = [pos[e, h['number']] for e, *_ in KITAB for h in json.load(open(f'{data.UTAMA}/{data.GF[e]}.json'))]; assert len(lama) == 38102 and len(ALL) < 65536
sec['LAMA'] = struct.pack(f'<{len(lama)}H', *lama)
# ---------- tulis ----------
names = list(sec); off = -(-(16 + 16 * len(names)) // 64) * 64; hdr = struct.pack('<4sIII', b'RWT4', len(names), len(ALL), zlib.crc32(repr([(h['k'], h['num']) for h in ALL]).encode())); body = bytearray(bytes(off - 16 - 16 * len(names)))
for n in names:
    pad = -off % 64; body += bytes(pad); off += pad; hdr += struct.pack('<4sIII', n.encode(), off, len(sec[n]), 0); body += sec[n]; off += len(sec[n])
open('../hadis.dat', 'wb').write(hdr + body); print({n: f'{len(sec[n])/1024:.0f}K' for n in names}, 'TOTAL %.1f MB' % (off / 1e6))
# ---------- gen.h ----------
def cs(s): return '"' + ''.join(c if 32 <= ord(c) < 127 and c not in '"\\' else '\\%03o' % CS[c] for c in s) + '"'
g = ['/* dibuat oleh tools/build.py */', '#pragma once', f'#define N_HADIS {len(ALL)}', f'#define N_BLOK {len(chunks)}', f'#define N_KATA {len(W)}', f'#define BLOK_MAX {max(map(len, chunks))}', f'#define ZBLOK_MAX {max(map(len, cz))}', f'#define UPEM {UP}', f'#define N_IND {stat["indo"]}', f'#define N_KITAB {len(KITAB)}']
g.append('typedef struct { const char *nama; int awal, bab; } Bab;'); g.append('static const Bab BAB[] = {'); nb = 0; ks = []; base = 0
for (e, nm, ar, im_, wf, c1, c2), L in zip(KITAB, R):
    b0 = nb; last = None
    for j, h in enumerate(L):
        if h['bab'] != last: last = h['bab']; g.append(f'  {{{cs(BAB[e][last].replace(chr(39), "’"))}, {base + j}, {last}}},'); nb += 1
    ks.append((nm, im_, wf, base, len(L), b0, nb - b0, c1, c2)); base += len(L)
g.append(f'  {{"", {base}, 0}} }};'); g.append('typedef struct { const char *nama, *imam, *wafat; int awal, n, bab, nbab; unsigned dark, light; } Kitab;'); g.append('static const Kitab KITAB[N_KITAB] = {')
for k in ks: g.append(f'  {{{cs(k[0])}, {cs(k[1])}, {cs(k[2])}, {k[3]}, {k[4]}, {k[5]}, {k[6]}, 0x{k[7]:06X}, 0x{k[8]:06X}}},')
g.append('};'); g += ih; g += [f'#define CH_{n} "\\{CS[c]:03o}"' for n, c in dict(DOT='·', DASH='–', EMDASH='—', BULLET='•', APOS='’', LQ='“', RQ='”', ELL='…', COPY='©').items()]
g.append('static const signed char APX[3] = {%d, %d, %d};' % APX); open('../src/gen.h', 'w').write('\n'.join(g) + '\n')
