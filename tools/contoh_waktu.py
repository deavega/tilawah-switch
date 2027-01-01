import sys,json,re,unicodedata; sys.path[:0]=['/home/claude/tj','.']
import ge, source
D=source.load(); V=D['verses']; src=open('build.py').read()
import guide as GD
ism=re.search(r'^(def ismark.*|ismark *=.*)$',src,re.M); print(ism and ism.group(0)[:200])
G,E,A,S=ge.guide('../data/quran.dat')
J={(x['surah'],x['ayah']):x['segments'] for x in json.load(open('/home/claude/tj/Husary_64kbps.json'))}
isl=lambda c: unicodedata.category(c)=='Lo'
U=unicodedata
def ismark(c): return U.category(c) == 'Mn' or c in '\u06d5\u06d4\u06e9\u06dd'
import re as _r
line=[l for l in src.split('\n') if l.startswith('def ismark')][0]; exec(line)
def words(t):
    out=[]
    for m in re.finditer(r'\S+', t):
        if out and ismark(t[m.start()]): out[-1]=(out[-1][0], m.end())
        else: out.append((m.start(), m.end()))
    return [t[x:y] for x,y in out]

def lw(tok): return sum(any(U.category(c)=='Lo' and c not in '\u06d5\u06de' for c in p) for p in tok.split())
def rentang(a,w0,w1):
    v=V[a]; w=words(v['ar']); c=[0]
    for t in w: c.append(c[-1]+lw(t))
    return c[w0],c[w1+1],c[-1],w
bad=0
for i,v in enumerate(V):
    n=rentang(i,0,0)[2]; m=max([x[1] for x in J.get((v['s'],v['a']),[])],default=0); bad+=n!=m
print('ayat beda jumlah kata',bad)
g_of={}
for gi,g in enumerate(G):
    for k in range(g[6],g[6]+g[7]): g_of[k]=gi
OUTP=[]
for k,(a,w0,w1) in enumerate(E):
    v=V[a]; u0,u1,n,w=rentang(a,w0,w1); seg=J[(v['s'],v['a'])]; m=max(x[1] for x in seg); sg=[x for x in seg if x[0]<u1 and x[1]>u0]
    ok=sg and sg[0][0]==u0 and sg[-1][1]==u1
    nx=[x[2] for x in seg if x[0]>=u1]; pv=[x[3] for x in seg if x[1]<=u0]
    OUTP.append([k,g_of[k],v['s'],v['a'],u0,u1,n,sg[0][2],sg[-1][3],max(pv,default=0),min(nx,default=-1)])
    print(k,GD.I[g_of[k]][1][:18],v['s'],v['a'],' '.join(w[w0:w1+1]),sg[0][2],sg[-1][3],'' if n==m else f'BEDA {n},{m}','' if ok else 'KURANG')
json.dump(OUTP,open('/home/claude/tj/klip.json','w'))
