# Generador de biblioteca de sonidos

Scripts que convierten grabaciones de campo (WAV) en una biblioteca para drones y samples.
Las grabaciones y la biblioteca resultante NO se suben al repo.

- `analyze.py`: analiza cada grabación (nivel, brillo, estabilidad, transitorios).
- `build.py`: genera
  - `Drones/`: 60 s estirados (paulstretch ×8–15) y en bucle sin saltos.
  - `Texturas/`: 10 s en bucle, uno por grabación.
  - `Golpes/{Graves,Medios,Agudos,Metalicos}`: transitorios cortos y mono, para Perkusio.
  - `indice.csv` y `LEEME.txt`.

Requisitos: `pip install numpy scipy soundfile`.

## Voces
- `vad.py`: busca voz en las grabaciones (detector webrtcvad + modulación silábica).
- `voces.py`: genera voces con textos originales (sin personas reales) usando espeak-ng + MBROLA
  (`apt install espeak-ng mbrola mbrola-es3 mbrola-es4`) en estilos sermón, megafonía, onda corta,
  susurros, emisora de números y coros estirados para drones.
