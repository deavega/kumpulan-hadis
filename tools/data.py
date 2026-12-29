"""Membaca, merapikan, dan memeriksa teks hadis. Keluaran: daftar kitab -> bab -> hadis."""
import json, re, collections, os
from bab import BAB, KITAB
SRC = os.environ.get('HADIS', '../../hd')                     # hadith-api (fawazahmed0): bab, derajat, nomor internasional
UTAMA = os.environ.get('UTAMA', '../../ref/gadingnst_hadith-api/books'); DRM = os.environ.get('DARIMI', '../../ref/hadith-json/db/by_book/the_9_books/darimi.json')
GF = dict(bukhari='bukhari', muslim='muslim', abudawud='abu-daud', tirmidhi='tirmidzi', nasai='nasai', ibnmajah='ibnu-majah', malik='malik', ahmad='ahmad', darimi='darimi')
TERPOTONG = {('bukhari', 2529), ('bukhari', 3826), ('bukhari', 4066), ('muslim', 3372), ('muslim', 4973), ('muslim', 4974), ('ahmad', 18152)}   # terputus di sumber
def arab(t):
    t = re.sub('[\u200e\u200f\u200b\ufffd\ufffc\\\\$_v\u06e5]', '', t).replace('\t', ' ').replace(',', '،').replace('?', '؟').replace('–', '-')
    t = re.sub(r'(?<!\S)ـ+(?!\S)', '-', t); t = t.replace('{', ' ﴿').replace('}', '﴾ ')
    o, q = [], 0
    for c in t:
        if c == '"': o.append(' «' if not q else '» '); q ^= 1
        else: o.append(c)
    t = ''.join(o)
    t = re.sub(r'\d+', lambda m: m.group()[::-1], t)
    t = re.sub(r'\s+', ' ', t).strip()
    t = re.sub(r'([«﴿(\[]) ', r'\1', t); t = re.sub(r' (?=[»﴾)\].،؛؟:!])', '', t); t = re.sub(r'([.،])(?=[\u0621-\u064a])', r'\1 ', t); t = re.sub(r'\.(?:\s*\.)+', '.', t)
    return t
def indo(t):
    t = re.sub('[\u0600-\u06ff]+', '', t).replace('`', "'").replace('\u200f', ''); t = re.sub(r'\s+', ' ', t).strip(); 
    if not t: return ''
    t = re.sub(r'"\s+(?=\S[^"]*")', '" ', t); t = re.sub(r' (?=[,.;:?!)])', '', t); t = re.sub(r'^"\s+', '"', t); t = re.sub(r'([:;,]) ?" (?=\S)', r'\1 "', t)
    t = t[0].upper() + t[1:]
    if t[-1].isalnum() or t[-1] in ")]'": t += '.'
    return t
GN = [('Isnaad', 'Sanad'), ('Sahih', 'Shahih'), ('Very Daif', 'Sangat Dhaif'), ('Daif', 'Dhaif'), ('Shadh', 'Syadz'), ('Mawdu', 'Maudhu’'), ('Muquf', 'Mauquf'), ('Agreed Upon', 'Muttafaq ’Alaih'), ('And', 'dan'), ('Malool', 'Ma’lul'), ('Maqtu', 'Maqthu’'), ('Batil', 'Bathil'), ('Lighairihi', 'li Ghairihi'), ('،', ',')]
def derajat(g):
    s = g['grade'].strip()
    if s in ('', '-'): return None
    for a, b in GN: s = re.sub(rf'\b{a}\b' if a[0].isalpha() else a, b, s)
    s = re.sub(r'\b(Shahih|Hasan|Dhaif|Sangat Dhaif) Sanad\b', r'\1 Sanadnya', s); s = re.sub(r'\bSanad (Shahih|Hasan|Dhaif)', r'Sanadnya \1', s); s = re.sub(r' - ', ', ', s); s = re.sub(r'\s+', ' ', s).replace('Shahih Hadith', 'Haditsnya Shahih')
    l = g['grade'].lower(); neg = any(x in l for x in ('daif', 'munkar', 'shadh', 'mawdu', 'batil', 'malool'))
    c = 2 if neg else 0 if 'sahih' in l else 1 if 'hasan' in l else 3          # 0 shahih, 1 hasan, 2 lemah, 3 lain
    return (c, g['name'].replace('Zubair', 'Zubair').replace('Shuaib Al Arnaut', 'Syu’aib al-Arna’uth').replace('Muhammad Muhyi Al-Din Abdul Hamid', 'M. Muhyiddin Abdul Hamid').replace('Muhammad Fouad Abd al-Baqi', 'M. Fuad Abdul Baqi').replace('Ahmad Muhammad Shakir', 'Ahmad M. Syakir').replace('Bashar Awad Maarouf', 'Basyar Awwad Ma’ruf').replace('Abu Ghuddah', 'Abu Ghuddah').replace('Al-Albani', 'Al-Albani'), s)
def monoton(H):
    """hadis tanpa bab di sumber ikut bab sebelumnya; urutan bab dijaga menaik"""
    runs = []
    for i, h in enumerate(H):
        b = h['reference']['book']
        if not runs or runs[-1][0] != b: runs.append([b, i, 0])
        runs[-1][2] += 1
    lo = 0 if H[0]['reference']['book'] == 0 else 1
    best = [0] * len(runs); prev = [-1] * len(runs)
    for i, r in enumerate(runs):
        if r[0] < lo or (r[0] == 0 and i): best[i] = -1; continue
        best[i] = r[2]
        for j in range(i):
            if best[j] > 0 and runs[j][0] <= r[0] and best[j] + r[2] > best[i]: best[i] = best[j] + r[2]; prev[i] = j
    k = max(range(len(runs)), key=lambda i: best[i]); keep = set()
    while k >= 0: keep.add(k); k = prev[k]
    out = [0] * len(H); cur = None
    for i, r in enumerate(runs):
        if i in keep: cur = r[0]
        for j in range(r[1], r[1] + r[2]): out[j] = cur
    f = next(x for x in out if x is not None); return [f if x is None else x for x in out]
DI = re.compile('[^\u0621-\u064a ]')
def polos(t): return re.sub('[أإآٱ]', 'ا', DI.sub('', t)).replace('ى', 'ي').replace('ة', 'ه')
def sidik(t): w = polos(t).split(); return {' '.join(w[i:i+3]) for i in range(len(w) - 2)}
class Pisah:
    """sumber menempelkan kata di batas sanad dan matan ('qaalaqaala'); sisipkan spasi saja, huruf tidak disentuh"""
    def __init__(s, bersih, teks):
        s.v = {w for t in bersih for w in polos(t).split()}; s.f = collections.Counter(w for t in teks for w in t.split()); s.c = {}; s.n = collections.Counter()
    def kata(s, w):
        if w in s.c: return s.c[w]
        p = polos(w); o = w
        if len(p) >= 5 and p not in s.v:
            best = 0
            for i in range(2, len(w)):
                if not '\u0621' <= w[i] <= '\u064a': continue
                a, b = w[:i], w[i:]; pa, pb = polos(a), polos(b)
                if pb in ('ها', 'هم', 'هما', 'هن', 'كم', 'كما', 'نا', 'ني', 'وا', 'ون', 'ين', 'ات', 'ته', 'تم', 'يه'): continue
                if len(pa) < 2 or (len(pb) < 2 and b != 'و'): continue
                fa, fb = s.f[a], s.f[b] if b != 'و' else 10**6
                if pa in s.v and (pb in s.v or b == 'و') and min(fa, fb) > max(best, 4): best = min(fa, fb); o = a + ' ' + b
        s.c[w] = o; return o
    def __call__(s, t):
        o = []
        for w in t.split():
            x = s.kata(w)
            if x != w: s.n[x] += 1
            o.append(x)
        return ' '.join(o)
def taut(J, A):
    """pasangkan tiap hadis dengan rekaman sumber kedua lewat kemiripan tiga kata Arab berurutan"""
    ix = collections.defaultdict(list); S = []
    for j, t in enumerate(A):
        g = sidik(t); S.append(g)
        for x in sorted(g): ix[x].append(j)
    out = []; pos = 0
    for n, h in enumerate(J):
        g = sidik(h['arab']); c = collections.Counter()
        for x in sorted(g):
            if len(ix.get(x, ())) < 60: c.update(ix[x])
        best = None; ex = n / len(J) * len(A)
        for j, _ in c.most_common(12):
            if len(S[j]) < 4: continue
            k = len(g & S[j]); r = k / min(len(S[j]), len(g)); u = k / len(g | S[j]); sc = r + .5 * u - .15 * min(1, abs(j - ex) / len(A) * 10)
            if r >= .6 and (best is None or sc > best[0]): best = (sc, j)
        out.append(best[1] if best else None)
    return out
def nomor(e, x, n):
    if x is None: return 0, 0
    s = str(x); p = s.split('.'); return int(p[0]), 0 if len(p) < 2 else 10 if s == '3604.1' else int(p[1])
def naik(B, w=None):
    """urutan bab dibuat menaik: ambil rangkaian menaik terpanjang, sisanya ikut bab sebelumnya"""
    import bisect
    t, ti, pr = [], [], [-1] * len(B)
    for i, b in enumerate(B):
        if b is None: continue
        k = bisect.bisect_right(t, b)
        if k == len(t): t.append(b); ti.append(i)
        else: t[k] = b; ti[k] = i
        pr[i] = ti[k - 1] if k else -1
    i = ti[-1]; keep = set()
    while i >= 0: keep.add(i); i = pr[i]
    o = []; cur = None
    for i, b in enumerate(B):
        if i in keep: cur = b
        o.append(cur)
    f = next(x for x in o if x is not None); return [f if x is None else x for x in o]
def load():
    raw = {e: json.load(open(f'{UTAMA}/{GF[e]}.json')) for e, *_ in KITAB}; tua = {}
    for e in raw:
        if e in ('ahmad', 'darimi'): continue
        A = {h['hadithnumber']: h['text'] for h in json.load(open(f'{SRC}/ara-{e}.json'))['hadiths']}; H = json.load(open(f'{SRC}/ind-{e}.json'))['hadiths']; tua[e] = (H, [A.get(h['hadithnumber'], '') for h in H], monoton(H))
    D = json.load(open(DRM))['hadiths']; bersih = [t for x in tua.values() for t in x[1]] + [h['arabic'] for h in D]
    P = Pisah(bersih, [h['arab'] for J in raw.values() for h in J]); R = []; stat = collections.Counter()
    for e, *_ in KITAB:
        J = raw[e]; assert [h['number'] for h in J] == sorted({h['number'] for h in J})
        if e == 'ahmad': T = [None] * len(J); B = [h['number'] // 1000 for h in J]
        elif e == 'darimi': T = taut(J, [h['arabic'] for h in D]); B = naik([None if t is None else D[t]['chapterId'] for t in T])
        else: T = taut(J, tua[e][1]); B = naik([None if t is None else tua[e][2][t] for t in T])
        if e not in ('ahmad', 'darimi'):                      # tautan yang melompat jauh dari tetangganya tidak dipercaya
            U = list(T)
            for i, t in enumerate(U):
                w = sorted(x for x in U[max(0, i - 8):i + 9] if x is not None)
                if t is not None and w and abs(t - w[len(w) // 2]) > 120: T[i] = None; stat['tautan_dibuang'] += 1
        L = []
        for h, t, b in zip(J, T, B):
            a = arab(P(h['arab'])); i = indo(h['id']); assert a and i; fl = 3; g = []; alt = (0, 0)
            if (e, h['number']) in TERPOTONG: fl |= 8
            if len(h['arab'].encode()) >= 16000: fl |= 4; stat['arab_potong'] += 1
            if t is not None and e != 'darimi': o = tua[e][0][t]; ka, kb = set(re.findall('[a-z]{4,}', o['text'].lower())), set(re.findall('[a-z]{4,}', h['id'].lower()))
            if t is not None and e != 'darimi' and (not ka or len(ka & kb) / max(1, min(len(ka), len(kb))) >= .6): g = [y for y in map(derajat, o.get('grades') or []) if y]; alt = nomor(e, o.get('arabicnumber'), 0); stat['taut'] += 1; stat['derajat'] += bool(g)
            L.append(dict(k=e, n=h['number'], bab=b, num=h['number'], sub=0, alt=alt, ar=a, id=i, fl=fl, g=g)); stat['total'] += 1; stat['indo'] += 1
        stat[f'taut_{e}'] = sum(t is not None for t in T); R.append(L)
    stat['spasi'] = sum(P.n.values()); load.P = P; return R, dict(stat)
if __name__ == '__main__':
    R, s = load(); print(s)
    for L in R:
        c = collections.Counter(h['bab'] for h in L); print(L[0]['k'], len(L), 'bab', len(c), 'hilang', set(BAB[L[0]['k']]) - set(c), sorted(c.items())[:70])
    print(len(load.P.n), load.P.n.most_common(40)); import random; random.seed(1); r = [x for x, n in load.P.n.items() if n == 1]; print(len(r), random.sample(r, 60))
    r = random.sample([h for h in R[1]], 5)
    for h in r: print(h['num'], h['alt'], h['bab'], BAB['muslim'][h['bab']], h['id'][-120:])
