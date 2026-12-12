import soundfile as sf, numpy as np, glob, os, json, sys
from scipy.signal import stft
rows=[]
for f in sorted(glob.glob('/mnt/user-data/uploads/MUSIC/*.wav')):
    info=sf.info(f)
    x,sr=sf.read(f, dtype='float32', always_2d=True)
    m=x.mean(axis=1)
    dur=len(m)/sr
    peak=float(np.max(np.abs(x))+1e-12)
    rms=float(np.sqrt(np.mean(m**2))+1e-12)
    # energía en ventanas de 50 ms
    hop=int(sr*.05); n=len(m)//hop
    e=np.sqrt(np.mean(m[:n*hop].reshape(n,hop)**2,axis=1)+1e-12)
    edb=20*np.log10(e)
    # transitorios: saltos de energía > 9 dB sobre la mediana local
    med=np.array([np.median(edb[max(0,i-20):i+1]) for i in range(n)])
    on=np.where((edb-med>9)&(edb>-50))[0]
    ons=[]; last=-99
    for i in on:
        if i-last>4: ons.append(i); last=i
    # brillo espectral medio (sobre 20 s centrales)
    c=len(m)//2; seg=m[max(0,c-sr*10):c+sr*10]
    fr,t,Z=stft(seg,sr,nperseg=2048); P=np.abs(Z)**2; cen=float((fr[:,None]*P).sum()/P.sum())
    low=float(P[fr<200].sum()/P.sum())
    rows.append(dict(f=os.path.basename(f),dur=round(dur,1),sr=sr,ch=info.channels,sub=info.subtype,peak=round(20*np.log10(peak),1),rms=round(20*np.log10(rms),1),
        dyn=round(float(np.percentile(edb,95)-np.percentile(edb,10)),1),ons=len(ons),onrate=round(len(ons)/max(dur,1)*60,1),cen=int(cen),low=round(low,2)))
    print(rows[-1], flush=True)
json.dump(rows,open('/home/claude/lib/analysis.json','w'),indent=1)
