"""Membuat contoh.mur: suara kata contoh untuk pelajaran tajwid. Waktu kata: cpfair/quran-align (CC BY 4.0)."""
import io,json,struct,subprocess,sys,zipfile,os
import numpy as np
import jarak
L=json.load(open('klip.json')); J={(x['surah'],x['ayah']):x['segments'] for x in json.load(open('Husary_64kbps.json'))}
SR=22050
os.makedirs('ayat',exist_ok=True); r=z=None; head={}
def ayat(s,a):
    p=f'ayat/{s:03d}{a:03d}.mp3'
    if not os.path.exists(p) and os.path.exists(f'mur/{s:03d}.mur'):
        b=open(f'mur/{s:03d}.mur','rb').read(); n=struct.unpack_from('<I',b,4)[0]; f=struct.unpack_from(f'<{n+2}I',b,8); open(p,'wb').write(b[f[a]:f[a+1]])
    if not os.path.exists(p):
        global r,z; import time; time.sleep(4)
        if r is None: r=jarak.R(); z=zipfile.ZipFile(io.BufferedReader(r,1<<16))
        if s not in head:
            i=z.getinfo(f'murotal/{s:03d}.mur'); h=r.get(i.header_offset,i.header_offset+30); o=i.header_offset+30+sum(struct.unpack('<HH',h[26:30]))
            b=r.get(o,o+8+291*4); n=struct.unpack_from('<I',b,4)[0]; assert b[:4]==b'MUR1'; head[s]=(o,struct.unpack_from(f'<{n+2}I',b,8))
        o,f=head[s]; open(p,'wb').write(r.get(o+f[a],o+f[a+1]))
    return p
def pcm(p): return np.frombuffer(subprocess.run(['ffmpeg','-v','error','-i',p,'-ac','1','-ar',str(SR),'-f','s16le','-'],capture_output=True).stdout,np.int16).astype(np.float32)
selisih=[]; out=[]; info=[]
for k,g,s,a,u0,u1,n,t0,t1,_,_ in L:
    x=pcm(ayat(s,a)); dur=len(x)*1000/SR; seg=J[(s,a)]; selisih.append(dur-seg[-1][3])
    if g>=28 and g<=33: lo,hi=max(0,u0-1),min(n,u1+2)      # tanda waqaf: dengar berhenti atau lanjutnya
    elif t1-t0<800: lo,hi=(u0,min(n,u1+1)) if u1<n else (max(0,u0-1),u1)
    else: lo,hi=u0,u1
    while hi-1>u1-1 and any(e[3]-e[2]>9000 for e in seg if u1<=e[0]<hi): hi-=1      # qari mengulang bacaan di kata itu
    if k==48: lo=u1-1                                      # ada waqaf di antara dua kata; cukup kata yang dicontohkan
    if k==136: hi=u0+1
    q=[e for e in seg if e[0]<hi and e[1]>lo]; A,B=q[0][2],q[-1][3]
    if hi==n: B=max(B,np.where(np.abs(x)>.35*np.sqrt((x**2).mean()))[0][-1]*1000/SR)
    pv=max([e[3] for e in seg if e[1]<=lo],default=0); nx=min([e[2] for e in seg if e[0]>=hi],default=dur)
    A2=max(A-70,min(pv,A) if pv<A else A-40,0); B2=min(B+(250 if hi==n else 90),max(nx,B)+40,dur)
    y=x[int(A2*SR/1000):int(B2*SR/1000)].copy(); fi,fo=int(.012*SR),int(.05*SR); y[:fi]*=np.linspace(0,1,fi); y[-fo:]*=np.linspace(1,0,fo)
    bisu=g in (27,34) or (28<=g<=33 and u1>=n) or k in (122,123)      # tanda tanpa bunyi, tanda di akhir ayat, saktah yang tidak terdengar
    out.append(None if bisu else y); info.append((k,g,s,a,lo,hi,round(len(y)/SR,2)))
print('sisa akhir ayat (ms): min %.0f median %.0f max %.0f'%(min(selisih),np.median(selisih),max(selisih)))
blob=[]
for y in out:
    if y is None: blob.append(b''); continue
    p=subprocess.run(['ffmpeg','-v','error','-f','s16le','-ar',str(SR),'-ac','1','-i','-','-c:a','libmp3lame','-b:a','48k','-reservoir','0','-write_xing','0','-id3v2_version','0','-f','mp3','-'],input=np.clip(y,-32768,32767).astype(np.int16).tobytes(),capture_output=True); assert p.returncode==0,p.stderr; assert p.stdout[0]==0xff; blob.append(p.stdout)
N=len(blob); off=[8+4*(N+2)]; off.append(off[0])          # potongan 0 kosong (tempat basmalah)
for q in blob: off.append(off[-1]+len(q))
open('contoh.mur','wb').write(b'MUR1'+struct.pack('<I',N)+struct.pack(f'<{N+2}I',*off)+b''.join(blob)); print(N,'potong',off[-1],'byte',round(sum(i[6] for i in info)),'detik'); json.dump(info,open('info.json','w'))
ada=[int(bool(q)) for q in blob]; by=[sum(ada[i+j]<<j for j in range(8) if i+j<N) for i in range(0,N,8)]
open('contoh.h','w').write('/* dibuat oleh tools/contoh_suara.py: contoh tajwid yang punya suara */\n#pragma once\n#define N_CONTOH %d\nstatic const unsigned char CTH[%d] = {%s};\n#define ADA_CTH(i) (CTH[(i) >> 3] >> ((i) & 7) & 1)\n'%(N,len(by),','.join(map(str,by)))); print('bersuara',sum(ada))
