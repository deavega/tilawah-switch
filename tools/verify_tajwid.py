import json,collections,sys
sys.path.insert(0,'.');import tajwid as T
import source;V=source.load()['verses']
C={(x['surah'],x['ayah']):collections.Counter(a['rule'] for a in x['annotations']) for x in json.load(open(__import__('os').environ.get('CPFAIR', 'quran-tajweed') + '/output/tajweed.hafs.uthmani-pause-sajdah.json'))}
M={'ghunnah':['ghunnah'],'idgham_bighunnah':['idghaam_ghunnah'],'idgham_bilaghunnah':['idghaam_no_ghunnah'],'ikhfa':['ikhfa'],'iqlab':['iqlab'],
'ikhfa_syafawi':['ikhfa_shafawi'],'idgham_mimi':['idghaam_shafawi'],'qalqalah_sugra+qalqalah_kubra':['qalqalah'],'mad_wajib':['madd_muttasil'],'mad_jaiz':['madd_munfasil'],
'mad_lazim':['madd_6'],'mad_arid+mad_lin':['madd_246'],'idgham_lain':['idghaam_mutajaanisain','idghaam_mutaqaaribain'],'syamsiyah':['lam_shamsiyyah']}
A={(v['s'],v['a']):(collections.Counter(f[0] for f in T.analyse(v['ar'],(v['s'],v['a']))[0]),v['ar']) for v in V}
for a,b in M.items():
    f=lambda k:sum(A[k][0][x] for x in a.split('+')); g=lambda k:sum(C[k][x] for x in b)
    d=[k for k in A if f(k)!=g(k)]
    print(f'{a:32s} kami {sum(map(f,A)):6d}  pembanding {sum(map(g,A)):6d}  ayat beda {len(d):4d}',[(k,f(k)-g(k)) for k in d[:7]])
print({r:sum(A[k][0][r] for k in A) for r in T.RULES[1:]})
iq=[k for k in A if A[k][1].count('\u06e2')!=A[k][0]['iqlab']];print('iqlab vs tanda mim kecil beda',len(iq),iq[:10])
if len(sys.argv)>1:
    def words(k,f): 
        t=A[k][1]; a=t.rfind(' ',0,f[1])+1; b=t.find(' ',f[2]-1); return t[a:b if b>0 else None]
    F={k:T.analyse(A[k][1],k)[0] for k in A}
    for a in ('ghunnah','mad_wajib','mad_jaiz','mad_lazim','ikhfa','idgham_bilaghunnah'):
        b=M[a]; d=[k for k in A if A[k][0][a]!=sum(C[k][x] for x in b)]
        print('\n##',a,len(d)); 
        for k in d[:16]: print(k,A[k][0][a]-sum(C[k][x] for x in b),[words(k,f) for f in F[k] if f[0]==a], dict((x,y) for x,y in C[k].items() if 'madd' in x))
    print([ (k,words(k,f)) for k in F for f in F[k] if f[0] in('mad_lin','saktah','imalah','isymam','tashil','sin_kecil')])
    c=collections.Counter(); ex={}
    for k in F:
        for f in F[k]:
            if f[0]=='idgham_lain':
                t=A[k][1]; w=words(k,f); c[t[f[1]]+'>'+f[3]]+=1; ex.setdefault(t[f[1]]+'>'+f[3],(k,w))
    print(c); print(ex)
    s=collections.Counter(words(k,f) for k in F for f in F[k] if f[0]=='syamsiyah'); print(len(s),[x for x in s.most_common(4000) if not re.match('^[اوفبلكَِ]*[اوفبلكَِ]*ال',x[0])][:30] if (re:=__import__('re')) else 0)
    s=collections.Counter(words(k,f) for k in F for f in F[k] if f[0]=='qamariyah'); print([x for x in s.most_common(4000) if len(x[0])<14 or not 'الْ' in x[0]][:60])
    s=collections.Counter(words(k,f) for k in F for f in F[k] if f[0]=='nun_wiqayah'); print(s)
    print([ (k,A[k][1]) for k in iq[:4]])
    print([(k,words(k,f)) for k in F for f in F[k] if f[0]=='mad_iwad'][:12])
