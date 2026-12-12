import soundfile as sf, numpy as np, glob, os, json, csv
from scipy.signal import butter, sosfiltfilt, sosfilt, resample_poly, stft
rng=np.random.default_rng(7)
SR=48000
SRC='/mnt/user-data/uploads/MUSIC'
OUT='/home/claude/lib/Biblioteca'
for d in ['Drones','Texturas','Golpes/Graves','Golpes/Medios','Golpes/Agudos','Golpes/Metalicos']: os.makedirs(f'{OUT}/{d}',exist_ok=True)
files=[f for f in sorted(glob.glob(SRC+'/*.wav')) if os.path.getsize(f)>1_500_000]
index=[]

def load(f):
    x,sr=sf.read(f,dtype='float32',always_2d=True)
    x=x-x.mean(0)                                   # quitar continua
    x=sosfiltfilt(butter(4,35,'hp',fs=sr,output='sos'),x,axis=0).astype(np.float32)  # quitar retumbe de viento
    if sr!=SR: x=resample_poly(x,160,147,axis=0).astype(np.float32)
    return x
def db(v): return 20*np.log10(np.maximum(v,1e-9))
def env(m,hop):
    n=len(m)//hop; return np.sqrt(np.mean(m[:n*hop].reshape(n,hop)**2,1)+1e-12)
def feats(m):
    seg=m[:SR*20] if len(m)>SR*20 else m
    fr,t,Z=stft(seg,SR,nperseg=4096); P=(np.abs(Z)**2).mean(1)+1e-20
    cen=float((fr*P).sum()/P.sum()); flat=float(np.exp(np.mean(np.log(P[5:])))/np.mean(P[5:]))
    # tonalidad: cuánto destacan los picos sobre la mediana local
    lp=np.log(P); med=np.convolve(lp,np.ones(31)/31,'same'); ton=float(np.percentile(lp-med,99.5))
    return cen,flat,ton
def tag(cen,ton):
    t='grave' if cen<350 else 'medio' if cen<1500 else 'brillante' if cen<4000 else 'aereo'
    if ton>4.5: t+='_tonal'
    return t
def norm(x,target_db):
    r=np.sqrt(np.mean(x**2))+1e-12; x=x*(10**(target_db/20)/r)
    pk=np.max(np.abs(x)); 
    if pk>.89: x=x*(.89/pk)
    return x.astype(np.float32)
def loopify(y,L,X):
    a=y[:L].copy(); t=np.linspace(0,1,X,dtype=np.float32)[:,None]
    a[:X]=a[:X]*np.sqrt(t)+y[L:L+X]*np.sqrt(1-t); return a
def paulstretch(x,stretch,win_s,out_s):
    N=1<<int(np.ceil(np.log2(win_s*SR))); hop=N//4; L=int((out_s+5)*SR)+N*2
    w=(1-np.linspace(-1,1,N)**2)**1.25; w=w.astype(np.float32)[:,None]
    out=np.zeros((L+N,x.shape[1]),np.float32); nfr=L//hop
    for k in range(nfr):
        pos=int(k*hop/stretch)%max(1,len(x)-N)
        fr=x[pos:pos+N]*w; S=np.abs(np.fft.rfft(fr,axis=0))
        ph=rng.uniform(0,2*np.pi,S.shape); y=np.fft.irfft(S*np.exp(1j*ph),n=N,axis=0).astype(np.float32)*w
        out[k*hop:k*hop+N]+=y
    return out[N:N+int(out_s*SR)+SR*4]
def write(path,x,meta):
    sf.write(path,x,SR,subtype='PCM_24'); meta['archivo']=os.path.relpath(path,OUT); meta['segundos']=round(len(x)/SR,2); index.append(meta)

cands=[]
for f in files:
    x=load(f); m=x.mean(1); base=os.path.basename(f)[:-4]; num=base.split('_')[1]
    if base.endswith('CERCANIAS'): num='0084_cercanias'
    if base.endswith('MERCANCIAS'): num='0085_mercancias'
    e=env(m,int(SR*.1)); edb=db(e)
    if np.percentile(edb,90)<-62: continue
    cen,flat,ton=feats(m); t=tag(cen,ton)
    # ---- tramo más estable para dron (8 s)
    w=80; best=None
    for i in range(0,len(e)-w,10):
        s=edb[i:i+w]; lvl=np.mean(s); var=np.std(s)
        if lvl<-55 or np.max(np.abs(x[i*4800:(i+w)*4800]))>.98: continue
        sc=var-0.03*(lvl+60)
        if best is None or sc<best[0]: best=(sc,i)
    if best: cands.append(dict(f=f,num=num,x=x[best[1]*4800:(best[1]+w)*4800],stab=best[0],cen=cen,ton=ton,tag=t))
    # ---- texturas: hasta 2 tramos de 10 s con actividad
    w=100; scores=[]
    for i in range(0,len(e)-w,20):
        s=edb[i:i+w]
        if np.mean(s)<-52: continue
        scores.append((np.std(s)+.5*np.mean(np.abs(np.diff(s))),i))
    scores.sort(reverse=True); used=[]
    for sc,i in scores:
        if len(used)==2: break
        if any(abs(i-u)<w for u in used): continue
        used.append(i); seg=x[i*4800:(i+w)*4800+SR*2]
        y=loopify(seg,len(seg)-SR*2,SR*2); y=norm(y,-20)
        y[:int(SR*.005)]*=np.linspace(0,1,int(SR*.005))[:,None]
        write(f'{OUT}/Texturas/Textura_{num}_{t}_{len(used)}.wav',y,dict(tipo='textura',origen=os.path.basename(f),inicio_s=round(i*.1,1),brillo_hz=int(cen),etiqueta=t))
    # ---- golpes: transitorios (flujo espectral)
    hop=480; fr,tt,Z=stft(m,SR,nperseg=1024,noverlap=1024-hop); M=np.abs(Z)
    flux=np.maximum(0,np.diff(np.log(M+1e-6),axis=1)).sum(0); flux=(flux-np.median(flux))/(np.std(flux)+1e-9)
    e10=env(m,hop); k=0; last=-999
    for i in np.argsort(-flux):
        if flux[i]<6 or k>=6: break
        if any(abs(i-l)<40 for l in [last]) : continue
        s0=max(0,(i+1)*hop-int(SR*.004)); pre=np.sqrt(np.mean(m[max(0,s0-SR//5):s0]**2)+1e-12); pk=np.max(np.abs(m[s0:s0+int(SR*.05)]))
        if pk<.02 or db(pk/pre)<18 or pk>.99: continue
        # final: cuando la energía cae 40 dB bajo el pico o vuelve al fondo
        seg=m[s0:s0+int(SR*1.5)]; ee=env(seg,240); top=ee.max(); stop=len(ee)
        for j in range(np.argmax(ee),len(ee)):
            if ee[j]<max(top*.01,pre*1.6): stop=j; break
        if stop==len(ee) or np.argmax(ee)*240>SR*.04 or ee[-1]>top*.1: continue
        n=max(int(SR*.06),stop*240); g=seg[:n].copy()
        g[:int(SR*.002)]*=np.linspace(0,1,int(SR*.002)); fo=min(len(g)//3,int(SR*.03)); g[-fo:]*=np.linspace(1,0,fo)
        fr2,_,Z2=stft(g,SR,nperseg=1024); P=(np.abs(Z2)**2).mean(1)+1e-20; c2=float((fr2*P).sum()/P.sum())
        lp=np.log(P); med=np.convolve(lp,np.ones(31)/31,'same'); ton2=float(np.percentile(lp-med,99.5))
        cls='Metalicos' if (ton2>4.5 and n>SR*.2) else 'Graves' if c2<400 else 'Medios' if c2<2500 else 'Agudos'
        k+=1; last=i
        g=g/np.max(np.abs(g))*.89
        write(f'{OUT}/Golpes/{cls}/Golpe_{num}_{k:02d}.wav',g.astype(np.float32),dict(tipo='golpe',clase=cls,origen=os.path.basename(f),inicio_s=round(s0/SR,2),brillo_hz=int(c2)))
    print(base,t,len(used),'texturas',k,'golpes',flush=True)

# ---- drones: los 30 tramos más estables, variados en brillo
cands.sort(key=lambda c:c['stab']); chosen=[]; bins={}
for c in cands:
    b=c['tag'].split('_')[0]
    if bins.get(b,0)>=9: continue
    bins[b]=bins.get(b,0)+1; chosen.append(c)
    if len(chosen)>=30: break
for j,c in enumerate(chosen):
    st=8+rng.integers(0,8); win=.6 if 'tonal' in c['tag'] else 1.2
    y=paulstretch(c['x'],st,win,60); y=loopify(y,SR*60,SR*4); y=norm(y,-18)
    write(f"{OUT}/Drones/Dron_{c['num']}_{c['tag']}.wav",y,dict(tipo='dron',origen=os.path.basename(c['f']),estiramiento=int(st),brillo_hz=int(c['cen']),etiqueta=c['tag']))
    print('dron',c['num'],c['tag'],flush=True)
with open(f'{OUT}/indice.csv','w',newline='') as fh:
    keys=['archivo','tipo','clase','etiqueta','segundos','brillo_hz','origen','inicio_s','estiramiento']
    wr=csv.DictWriter(fh,fieldnames=keys,extrasaction='ignore'); wr.writeheader(); [wr.writerow(r) for r in index]
print('total',len(index))
