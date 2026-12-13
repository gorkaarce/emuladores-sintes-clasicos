# Voces para la biblioteca: textos originales (secta y régimen inventados) + voces de tus grabaciones
import soundfile as sf, numpy as np, os, subprocess, json, csv, tempfile
from scipy.signal import butter, sosfilt, sosfiltfilt, resample_poly, fftconvolve
SR = 48000; rng = np.random.default_rng(11)
OUT = '/home/claude/lib/Biblioteca/Voces'
for d in ['Sermones', 'Megafonia', 'Onda corta', 'Susurros', 'Numeros', 'Coros (drones)', 'De tus grabaciones']: os.makedirs(f'{OUT}/{d}', exist_ok=True)
index = []

SERMON = [
    "Hermanos. Escuchad la cinta. Todo lo que fue, volverá.",
    "No temáis al silencio. El silencio también es nuestro.",
    "Entregad vuestro nombre. Aquí ya no lo necesitáis.",
    "La luz se apaga a las tres. Estad preparados.",
    "Repetid conmigo. Nada termina. Todo gira.",
    "El bucle es la puerta. Cruzadla.",
    "Yo estuve en el ruido, y el ruido me habló.",
    "Cerrad los ojos. La frecuencia os llevará.",
]
REGIMEN = [
    "Atención. Atención. Ciudadanos, permanezcan en sus casas.",
    "El orden es la paz. La paz es el orden.",
    "Esta transmisión es obligatoria.",
    "Se ha suspendido el tiempo hasta nuevo aviso.",
    "Recuerden. La frecuencia les escucha.",
    "Fin de la emisión. Fin de la emisión.",
    "Todos los relojes serán entregados mañana.",
    "No hay nada que ver. Sigan caminando.",
]
SUSURRO = ["Todo vuelve.", "No mires atrás.", "Ya estás dentro.", "Escucha.", "Otra vez.", "Nadie se va."]
NUMEROS = ["Siete. Cuatro. Nueve. Uno.", "Cero. Cero. Tres. Ocho. Dos.", "Atención. Cinco. Cinco. Uno. Repito. Cinco. Cinco. Uno.", "Seis. Dos. Nueve. Fin."]
LATIN = ["Dies irae, dies illa.", "Ad infinitum. In aeternum.", "Lux aeterna."]

def tts(text, voice, speed=130, pitch=50, amp=120):
    with tempfile.NamedTemporaryFile(suffix='.wav', delete=False) as f: p = f.name
    subprocess.run(['espeak-ng', '-v', voice, '-s', str(speed), '-p', str(pitch), '-a', str(amp), '-w', p, text], capture_output=True)
    x, sr = sf.read(p, dtype='float32'); os.unlink(p)
    if x.ndim > 1: x = x.mean(1)
    from math import gcd; g = gcd(SR, sr); x = resample_poly(x, SR // g, sr // g).astype(np.float32)
    return trim(x)
def trim(x, th=1e-3):
    i = np.where(np.abs(x) > th)[0]
    return x[max(0, i[0] - 480): i[-1] + 4800] if len(i) else x
def tape(x, semis):  # cambiar velocidad como una cinta (tono y tempo)
    r = 2 ** (semis / 12); n = int(len(x) / r); t = np.arange(n) * r
    return np.interp(t, np.arange(len(x)), x).astype(np.float32)
def bp(x, lo, hi, o=4): return sosfilt(butter(o, [lo, hi], 'band', fs=SR, output='sos'), x).astype(np.float32)
def hp(x, f): return sosfilt(butter(2, f, 'hp', fs=SR, output='sos'), x).astype(np.float32)
def lp(x, f): return sosfilt(butter(2, f, 'lp', fs=SR, output='sos'), x).astype(np.float32)
def reverb(x, t60, mix, pre=.02, damp=4000):
    n = int(t60 * SR); t = np.arange(n) / SR
    ir = rng.standard_normal((n, 2)).astype(np.float32) * np.exp(-6.9 * t / t60)[:, None]
    ir = np.stack([lp(ir[:, 0], damp), lp(ir[:, 1], damp * .9)], 1); ir[:int(pre * SR)] = 0
    ir /= np.sqrt((ir ** 2).sum(0)) + 1e-9
    xs = x if x.ndim == 2 else np.stack([x, x], 1)
    pad = np.vstack([xs, np.zeros((n, 2), np.float32)])
    w = np.stack([fftconvolve(pad[:, c], ir[:, c])[:len(pad)] for c in range(2)], 1)
    return (pad * (1 - mix) + w * mix).astype(np.float32)
def echo(x, ms, fb, mix):
    d = int(ms * SR / 1000); y = np.concatenate([x, np.zeros(d * 6, np.float32)]); out = y.copy()
    for k in range(1, 7): out[d * k:] += y[:len(y) - d * k] * (fb ** k) * mix
    return out
def norm(x, target_db):
    r = np.sqrt(np.mean(x ** 2)) + 1e-12; x = x * (10 ** (target_db / 20) / r)
    pk = np.max(np.abs(x)); x = x * (.89 / pk) if pk > .89 else x
    return x.astype(np.float32)
def st(x): return x if x.ndim == 2 else np.stack([x, x], 1)
def write(sub, name, x, meta):
    p = f'{OUT}/{sub}/{name}.wav'; sf.write(p, x, SR, subtype='PCM_24')
    meta.update(archivo=os.path.relpath(p, os.path.dirname(OUT)), segundos=round(len(x) / SR, 2)); index.append(meta)

# ---- estilos
def sermon(x):    # predicador: grave, lento, iglesia enorme
    y = tape(x, -3); y = hp(y, 70); y = reverb(y, 4.5, .45, .03, 3500); return norm(y, -20)
def megafono(x):  # megafonía de plaza: banda estrecha, saturada, eco de edificios
    y = bp(x, 450, 3200); y = np.tanh(y / (np.max(np.abs(y)) + 1e-9) * 5) * .5
    y = echo(y, 170, .45, .6); y = reverb(y, 2.5, .35, .05, 3000); return norm(y, -19)
def onda_corta(x, seed):  # radio lejana: desvanecimientos, silbido heterodino, ruido
    r = np.random.default_rng(seed); y = bp(x, 300, 2600, 6); n = len(y); t = np.arange(n) / SR
    fade = np.convolve(r.standard_normal(n // 4800 + 2), np.ones(8) / 8, 'same'); fade = np.interp(np.arange(n) / 4800, np.arange(len(fade)), fade)
    am = .55 + .45 * np.tanh(fade * 1.5); y = y * am
    whistle = .012 * np.sin(2 * np.pi * (r.uniform(900, 2400) + 40 * np.sin(2 * np.pi * .13 * t)) * t)
    noise = bp(r.standard_normal(n).astype(np.float32), 200, 4000) * .05
    crack = (r.random(n) < 30 / SR) * r.standard_normal(n) * .3
    y = y / (np.max(np.abs(y)) + 1e-9) * .5 + whistle + noise + crack
    return norm(st(np.tanh(y * 1.5).astype(np.float32)), -21)
def susurro(x):
    y = hp(x, 300); y = reverb(y, 3.0, .5, .01, 6000)
    d = int(.011 * SR); y[:, 1] = np.concatenate([np.zeros(d, np.float32), y[:-d, 1]])  # se abre en estéreo
    return norm(y, -24)
def numeros(x, seed):
    y = onda_corta(x, seed)[:, 0]; y = echo(y, 90, .2, .3); return norm(st(y), -21)
def paulstretch(x, stretch, win_s, out_s):
    N = 1 << int(np.ceil(np.log2(win_s * SR))); hop = N // 4; L = int((out_s + 5) * SR) + N * 2
    w = ((1 - np.linspace(-1, 1, N) ** 2) ** 1.25).astype(np.float32)[:, None]
    out = np.zeros((L + N, x.shape[1]), np.float32); nfr = L // hop
    for k in range(nfr):
        pos = int(k * hop / stretch) % max(1, len(x) - N)
        fr = x[pos:pos + N] * w; S = np.abs(np.fft.rfft(fr, axis=0))
        ph = rng.uniform(0, 2 * np.pi, S.shape); out[k * hop:k * hop + N] += np.fft.irfft(S * np.exp(1j * ph), n=N, axis=0).astype(np.float32) * w
    return out[N:N + int(out_s * SR) + SR * 4]
def loopify(y, L, X):
    a = y[:L].copy(); t = np.linspace(0, 1, X, dtype=np.float32)[:, None]
    a[:X] = a[:X] * np.sqrt(t) + y[L:L + X] * np.sqrt(1 - t); return a
def coro(x):  # varias voces a distintas alturas, estiradas hasta un dron de 40 s
    layers = []
    for semis, pan in [(-12, .5), (-7, .2), (-5, .8), (0, .35), (7, .65)]:
        y = tape(x, semis); layers.append(np.stack([y * np.cos(pan * np.pi / 2), y * np.sin(pan * np.pi / 2)], 1))
    n = max(len(l) for l in layers); m = np.zeros((n, 2), np.float32)
    for l in layers: m[:len(l)] += l
    d = paulstretch(m, 12, .35, 40); d = loopify(d, 40 * SR, 4 * SR)
    return norm(reverb(d, 5, .3, .03, 3000)[:40 * SR], -20)

k = 0
for i, t in enumerate(SERMON):
    v = tts(t, 'mb-es4', 115, 35)
    write('Sermones', f'Sermon_{i+1:02d}', sermon(v), dict(tipo='voz', estilo='sermon', texto=t))
    write('Susurros', f'Sermon_lento_{i+1:02d}', susurro(tape(v, -7)), dict(tipo='voz', estilo='sermon a media velocidad', texto=t))
for i, t in enumerate(REGIMEN):
    v = tts(t, 'mb-es4', 140, 45)
    write('Megafonia', f'Megafonia_{i+1:02d}', megafono(v), dict(tipo='voz', estilo='megafonia', texto=t))
    write('Onda corta', f'Radio_{i+1:02d}', onda_corta(tape(v, -1), i), dict(tipo='voz', estilo='onda corta', texto=t))
for i, t in enumerate(SUSURRO):
    v = tts(t, 'es+whisper', 110, 40)
    write('Susurros', f'Susurro_{i+1:02d}', susurro(v), dict(tipo='voz', estilo='susurro', texto=t))
    v2 = tts(t, 'mb-es3', 105, 50)
    write('Susurros', f'Voz_femenina_{i+1:02d}', susurro(v2), dict(tipo='voz', estilo='voz femenina lejana', texto=t))
for i, t in enumerate(NUMEROS):
    v = tts(t, 'es+Mr_Serious', 120, 40)
    write('Numeros', f'Numeros_{i+1:02d}', numeros(v, 100 + i), dict(tipo='voz', estilo='emisora de numeros', texto=t))
    v = tts(t, 'mb-es3', 120, 55)
    write('Numeros', f'Numeros_mujer_{i+1:02d}', numeros(v, 200 + i), dict(tipo='voz', estilo='emisora de numeros', texto=t))
for i, (t, voz) in enumerate([(SERMON[0], 'mb-es4'), (SERMON[4], 'mb-es4'), (SERMON[6], 'mb-es4'), (REGIMEN[1], 'mb-es4'), (LATIN[0], 'mb-es4'), (LATIN[1], 'mb-es4'), (LATIN[2], 'mb-es3'), (SUSURRO[0], 'mb-es3')]):
    write('Coros (drones)', f'Coro_{i+1:02d}', coro(tts(t, voz, 110, 40)), dict(tipo='dron de voces', estilo='coro estirado 40 s', texto=t))
print('generadas', len(index))
json.dump(index, open('/home/claude/lib/voces_index.json', 'w'), ensure_ascii=False)
