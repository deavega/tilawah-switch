"""Memuat dataset + koreksi SPASI (tanpa mengubah satu huruf/harakat pun)."""
import json, re, unicodedata
import os
SRC = os.environ.get('QURAN_JSON', 'quran.json')   # data/quran.json dari haidarhafiz21/alquran-terjemahan
# (surah, ayat): [(teks sumber, teks rapi)]
SPASI = {
 (2,71):[('لَّاشِيَةَ','لَّا شِيَةَ')], (2,102):[('مَاشَرَوْا','مَا شَرَوْا')], (2,145):[('مَاجَاۤءَكَ','مَا جَاۤءَكَ')],
 (2,163):[('لَآاِلٰهَ','لَآ اِلٰهَ')], (2,177):[('الْبِرَّاَنْ','الْبِرَّ اَنْ')], (2,181):[('بَعْدَمَا','بَعْدَ مَا')],
 (2,205):[('وَ اللّٰهُ','وَاللّٰهُ')], (2,246):[('وَقَدْاُخْرِجْنَا','وَقَدْ اُخْرِجْنَا')], (3,21):[('بِغَيْرِحَقٍّۖ','بِغَيْرِ حَقٍّۖ')],
 (3,67):[('مَاكَانَ','مَا كَانَ')], (3,106):[('اَ كَفَرْتُمْ','اَكَفَرْتُمْ')], (5,58):[('بِاَ نَّهُمْ','بِاَنَّهُمْ')],
 (8,6):[('بَعْدَمَا','بَعْدَ مَا')], (8,47):[('بِمَايَعْمَلُوْنَ','بِمَا يَعْمَلُوْنَ')], (8,63):[('لَوْاَنْفَقْتَ','لَوْ اَنْفَقْتَ')],
 (8,67):[('مَاكَانَ','مَا كَانَ')], (8,68):[('لَوْلَاكِتٰبٌ','لَوْلَا كِتٰبٌ')], (8,69):[('مِمَّاغَنِمْتُمْ','مِمَّا غَنِمْتُمْ')],
 (9,9):[('مَاكَانُوْا','مَا كَانُوْا')], (9,17):[('وَ فِى','وَفِى')], (11,22):[('لَاجَرَمَ','لَا جَرَمَ')],
 (11,32):[('فَاَ كْثَرْتَ','فَاَكْثَرْتَ')], (11,53):[('مَاجِئْتَنَا','مَا جِئْتَنَا')], (13,37):[('بَعْدَمَا','بَعْدَ مَا')],
 (36,43):[('وَلَاهُمْ','وَلَا هُمْ')], (38,19):[('وَالطَّيْرَمَحْشُوْرَةً','وَالطَّيْرَ مَحْشُوْرَةً')], (40,53):[('وَلَقَدْاٰتَيْنَا','وَلَقَدْ اٰتَيْنَا')],
 (42,15):[('لَاحُجَّةَ','لَا حُجَّةَ')], (43,68):[('لَاخَوْفٌ','لَا خَوْفٌ')], (43,84):[('وَّ فِى','وَّفِى')],
 (45,26):[('لَارَيْبَ','لَا رَيْبَ')], (56,51):[('الضَّاۤ لُّوْنَ','الضَّاۤلُّوْنَ')],
}
def clusters(t):
    out = []
    for c in t:
        if out and out[-1] != ' ' and unicodedata.category(c) == 'Mn': out[-1] += c
        else: out.append(c)
    return out
def respace(t, a, b):
    """cari a (abaikan urutan harakat), lalu pindahkan spasinya mengikuti b"""
    key = lambda L: [''.join(sorted(unicodedata.normalize('NFD', x))) for x in L]
    T, A, B = clusters(t), clusters(a), clusters(b); kt, ka = key(T), key(A)
    hit = [i for i in range(len(T)) if kt[i:i + len(A)] == ka]
    assert len(hit) == 1, (a, t, hit)
    src = [x for x in T[hit[0]:hit[0] + len(A)] if x != ' ']; new = []
    for x in B: new.append(' ' if x == ' ' else src.pop(0))
    assert not src
    return ''.join(T[:hit[0]] + new + T[hit[0] + len(A):])
def load():
    d = json.load(open(SRC)); n = 0
    for v in d['verses']:
        t = v['ar']
        for a, b in SPASI.get((v['s'], v['a']), []):
            t = respace(t, a, b); n += 1
        assert t.replace(' ', '') == v['ar'].replace(' ', '')
        v['ar'] = ' '.join(t.split())
        for o in [v] + v['notes']:
            k = 'tr' if o is v else 'text'
            o[k] = ' '.join(unicodedata.normalize('NFC', o[k]).replace('ﬂ', 'fl').replace('‒', '–').split())
        v['lt'] = ' '.join(unicodedata.normalize('NFC', v['lt']).split())
    assert len(d['verses']) == 6236 and n == sum(map(len, SPASI.values()))
    return d
