import io, subprocess, zipfile
U='https://github.com/deavega/tilawah/releases/download/v1.2/murotal-30juz.zip'
class R(io.RawIOBase):
    def __init__(s):
        h=subprocess.run(['curl','-sL','-r','0-0','-D','-','-o','/dev/null',U],capture_output=True,text=True).stdout
        s.n=int([l for l in h.split('\n') if l.lower().startswith('content-range')][-1].split('/')[1]); s.p=0; s.c={}
    def seekable(s): return True
    def readable(s): return True
    def tell(s): return s.p
    def seek(s,o,w=0): s.p=o if w==0 else s.p+o if w==1 else s.n+o; return s.p
    def get(s,a,b):
        b=min(b,s.n)
        for _ in range(4):
            d=subprocess.run(['curl','-sL','--max-time','120','-r',f'{a}-{b-1}',U],capture_output=True).stdout
            if len(d)==b-a: return d
        raise IOError((a,b,len(d)))
    def read(s,k=-1):
        if k<0: k=s.n-s.p
        k=min(k,s.n-s.p)
        if k<=0: return b''
        d=s.get(s.p,s.p+k); s.p+=k; return d
    def readinto(s,b): d=s.read(len(b)); b[:len(d)]=d; return len(d)
