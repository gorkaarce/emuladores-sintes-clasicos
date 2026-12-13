import soundfile as sf, numpy as np, webrtcvad, glob, os, json
from scipy.signal import resample_poly, butter, sosfilt
vad = webrtcvad.Vad(3)
res = {}
sos = butter(4, [250, 3400], btype='band', fs=16000, output='sos')
for f in sorted(glob.glob('/mnt/user-data/uploads/MUSIC/*.wav')):
    x, sr = sf.read(f, dtype='float32'); m = x.mean(1) if x.ndim > 1 else x
    y = resample_poly(m, 160, 441)  # 16 kHz
    y = y / (np.max(np.abs(y)) + 1e-9) * .9
    pcm = (np.clip(y, -1, 1) * 32767).astype(np.int16)
    fr = 480  # 30 ms
    n = len(pcm) // fr
    v = np.array([vad.is_speech(pcm[i*fr:(i+1)*fr].tobytes(), 16000) for i in range(n)])
    # modulación silábica 3-7 Hz en la banda de voz para descartar ruido constante
    yb = sosfilt(sos, y); env = np.sqrt(np.convolve(yb**2, np.ones(160)/160, 'same'))[::160]  # 100 Hz
    segs = []; i = 0
    while i < n:
        if v[i]:
            j = i
            while j < n and (v[j] or (j+10 < n and v[j:j+10].any())): j += 1
            if j - i >= 30:  # >= 0.9 s
                e = env[int(i*3):int(j*3)]
                if len(e) > 64:
                    E = np.abs(np.fft.rfft(e - e.mean())); fq = np.fft.rfftfreq(len(e), .01)
                    syl = E[(fq > 2.5) & (fq < 8)].sum() / (E[(fq > .3) & (fq < 20)].sum() + 1e-9)
                    segs.append((round(i*.03, 2), round(j*.03, 2), round(float(syl), 2)))
            i = j
        else: i += 1
    tot = sum(b-a for a,b,s in segs if s > .4)
    res[os.path.basename(f)] = {'dur': round(len(m)/sr, 1), 'frac': round(float(v.mean()), 2), 'voice_s': round(tot, 1), 'segs': [s for s in segs if s[2] > .4]}
json.dump(res, open('vad.json', 'w'))
for k, r in sorted(res.items(), key=lambda kv: -kv[1]['voice_s'])[:25]: print(k, r['dur'], r['frac'], r['voice_s'], len(r['segs']))
