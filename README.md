# Emuladores

Sintetizadores en versión nativa para Windows: **VST3**, **CLAP** y aplicación suelta (**.exe**).

- **Lirio-8**: sintetizador de drones de 8 voces, con pedales y secuenciador.
- **Acida BL-1**: bajo ácido de una voz con secuenciador de 16 pasos, distorsión y delay.
- **Cristal FM-6**: sintetizador FM de 6 operadores y 32 algoritmos (estilo DX7) con secuenciador de melodías, coro, delay y reverb.
- **Cinta TL-4**: máquina de 4 bucles de cinta con pedalera: eco de cinta (modelos Space Echo RE-201, Echoplex EP-3, Echorec y Revox/Frippertronics), coro, reverb de muelle, nube granular con congelación y reverb.
- **Trueno TD-4**: caja de ritmos y drones de 4 voces híbridas inspirada en el Pērkons HD-01 (3 algoritmos × 3 modos por voz, VCF LP/BP/HP y overdrive por voz, BBD, compresor óptico, LFO), con secuenciador euclídeo y un quinto canal de muestras que se trocean al vuelo.
- **Perkusio-16**: caja de ritmos de 16 pistas con 13 motores de síntesis, locks por paso, generador por estilos y kits clásicos (estilo 808, 909, 707, 606 y CR-78).

### Pinchar en directo (Trueno y Perkusio)
- **Mutes por voz como parámetros** (Trueno: Mute voz 1-4 y Mute muestra; Perkusio: Mute pista 1-16). Se pueden asignar a los botones del controlador o automatizar en Bitwig, y siguen sincronizados con los botones de la pantalla. Un mute no corta el golpe que ya suena: actúa desde el siguiente paso.
- **Program Change cambia de patrón al empezar el compás**, sin tocar el sonido, el tempo ni los mutes:
  - Trueno: el número va al kit de MIS KITS con ese número en la lista (1 · …, 2 · …). Si tu controlador cuenta desde 0, el valor 0 es el kit 1.
  - Perkusio: igual, con sus MIS KITS. Si prefieres los patrones de fábrica, pon el parámetro Program Change en "Patrón de presets".
  - Parámetro **Program Change**: "Patrón de mis kits" (por defecto), "Patrón de presets" (solo Perkusio) o "Preset completo" (el comportamiento anterior).
- **MIS KITS en el Perkusio**: GUARDAR, GUARDAR COMO y RENOMBRAR, como en el Trueno. Se guardan las 16 pistas (máquina, sonido y nombre), el patrón, los locks, los mutes, el tempo y los efectos en Documentos\Emuladores\Perkusio\Kits. Con "Mantener kit" encendido, al cargar uno de tus kits se carga solo el patrón y el sonido sigue.
- Con el reloj en **Host**, arrancan y paran con Bitwig.

## Descargar
Pestaña **Actions** → última ejecución en verde → al final, **Emuladores-Windows** (zip).

## Instalar
- **VST3**: copia cada carpeta `.vst3` a `C:\Program Files\Common Files\VST3\`
- **CLAP**: copia cada `.clap` a `C:\Program Files\Common Files\CLAP\`
- **Suelto**: abre el `.exe` directamente (Options → elige el driver y las salidas).

En Bitwig: Ajustes → Ubicaciones → Plug-ins → volver a escanear.

## Acida BL-1: teclado del ordenador
A W S E D F T G Y H U J K escriben notas en el paso seleccionado · Z/X octava · C acento · V slide · B ligada · N silencio · ← → paso · espacio RUN/STOP.
Con **Reloj → Host** sigue el play y el tempo de Bitwig. **Notas MIDI → Tocar** toca en directo (velocidad ≥ 100 = acento, legato = slide); **Transponer** transpone el patrón desde C3.

## Perkusio-16
Teclado: 1234 QWER ASDF ZXCV tocan las 16 pistas (Mayús = acento) · ↑↓ pista · espacio PLAY. Clic derecho en un paso (o botón Lock) para editar sus parameter locks.
KIT cambia solo los sonidos; con **Mantener kit** los presets cambian el ritmo sin tocar el kit. Notas MIDI desde C1 (36) tocan las pistas; con REC y PLAY se graban cuantizadas.
## Cristal FM-6
Teclado: A W S E D F T G Y H U J K O L P Ñ tocan notas · Z/X octava · espacio RUN. Edita los operadores arrastrando los números (rueda para ajuste fino, doble clic restaura).
Afinación al drone: escribe los Hz y pulsa Afinar, o activa **Seguir Lirio-8** y pulsa **AFINAR CRISTAL** en el Lirio-8 (envía CC102/103 por el canal 16; en Bitwig, enruta la salida MIDI del Lirio-8 a la pista de la Cristal).

## Cinta TL-4
Es un **efecto**: ponlo en una pista de audio (o detrás del Lirio-8) y suena tanto lo que entra como sus 4 cintas.
- Cada canal: arrastra un sonido a su forma de onda (o CARGAR / AZAR desde `Escritorio\Emuladores\Biblioteca`). Arrastra con el ratón sobre la onda para elegir el trozo del bucle; doble clic lo restaura.
- **Velocidad** es varispeed (cambia tono y tempo como una cinta), **REV** la invierte, **Efectos** reparte el canal entre la pedalera y la salida limpia.
- **Desintegrar** gasta la cinta en cada vuelta (pierde agudos y tiene cortes, estilo Basinski); RESTAURAR la deja nueva.
- **PLAY** (o espacio) arranca y frena el motor: al parar, la cinta se ralentiza hasta pararse.
- **Notas MIDI**: Transponer cambia la velocidad de las 4 cintas desde C3; Tocar además las arranca al pulsar una nota.
- **MOD** (en cada canal) cambia las perillas a: LFO que mueve el **inicio** y el **final** del bucle (profundidad +/−: si van en sentido contrario el bucle respira, si van igual se desplaza; formas seno, triángulo, rampa, cuadrada, azar y deriva) y los controles de **GRANO**.
- **GRANO** convierte el canal en granular: lanza granos dentro de la zona del bucle. **Avance** es la velocidad a la que recorre el sonido (0 = congelado, negativo = hacia atrás), **Velocidad** cambia el tono de los granos, y Grano, Densidad y Dispersión su tamaño, cantidad y desorden.
- Eco: el modelo fija los cabezales y el rango de tiempo; con Intensidad alta autooscila.

## Trueno TD-4
Instrumento (pista de instrumento). Cada voz: conmutadores **ALGO**, **MODE** y **VCF**, y 8 mandos: TUNE, DECAY, PARAM 1-2 (cambian según el algoritmo, la pantallita los nombra), CUTOFF, DRIVE, FX SEND y LEVEL. **DECAY al máximo = drone**: la voz suena sin parar aunque el secuenciador esté parado.
- Voz 1 (bombo): Fold, Wavetable, Simple · Voz 2: Fold, Wavetable, Complex (FM) · Voz 3: Resonant, Slap, Karplus · Voz 4: Noise, Acoustic Hats, Noise/Tone.
- **Secuenciador**: clic = paso, Mayús+clic = acento, arrastra para pintar. Elige una función y haz clic en pasos: **RATCHET** (x2-x5), **PROB** (90/50/25/10 %), **ODDS 1** (1 de cada 2, 3, 4, 8 vueltas), **ODDS 2** (2/3, 3/4, 4/5, 7/8). **LOCK** o clic derecho en un paso: los mandos de esa voz guardan valores solo en ese paso (doble clic en el mando quita el lock).
- **PATRÓN AZAR** (en los ajustes de pista) genera un patrón nuevo solo para la pista elegida, con el estilo del selector GENERAR (techno, dub techno, roto/IDM, euclídeo, ambiente, troceado). **SONIDO AZAR** cambia solo el sonido de esa voz y **LOCKS AZAR** pone valores distintos de 1-3 mandos en parte de sus pasos (DESHACER lo quita).
- Presets de **techno** (Almacén, Hipnosis, Martillo, Acero, Bucle 126) y **dub techno** (Niebla, Profundidad, Cinta mojada, Puerto).
- Por pista: longitud (1-64), velocidad (/4 … x4), dirección (adelante, atrás, ping-pong, azar), shuffle y **EUCLÍDEO** (pulsos y rotación). GROOVE A/B/C/RND varía la dinámica.
- **Canal 5 (MUESTRA)**: arrastra un sonido, CARGAR o AZAR (de tu Biblioteca). Trocea con 4/8/16/32 o **AUTO** (por golpes); doble clic en la onda añade un corte, arrastra los cortes, clic derecho los quita, clic escucha un trozo. ALGO: trozo fijo (PARAM 2 o lock por paso: con LOCK puesto, clic en un trozo lo asigna al paso), trozo = paso, o al azar. MODE: adelante, atrás, bucle. **12 BIT** = muestreador clásico.
- **GRABAR**: muestrea 1, 2 o 4 compases de la **salida** (remuestreo) o de la **entrada** y los trocea en pasos al momento. Si está en PLAY empieza en el siguiente compás. Se guardan en `Documentos\Emuladores\Trueno\Grabaciones`.
- **Mis kits**: GUARDAR actualiza el kit cargado (o pide nombre si es nuevo), GUARDAR COMO hace una copia con otro nombre y RENOMBRAR le cambia el nombre. Se guarda el kit entero (sonidos de las 5 voces, patrón, locks, tempo y la muestra del canal 5 con sus cortes) en `Documentos\Emuladores\Trueno\Kits`. La muestra se copia a `Kits\Muestras`, así que el kit no se rompe aunque muevas o borres el original. Tus kits salen en la lista de presets, bajo MIS KITS. Con **MANTENER PATRÓN** encendido, al cambiar de preset o kit solo cambian los sonidos y el patrón sigue sonando.
- MIDI: notas 36-40 tocan las voces, 48 en adelante los trozos del canal 5. TAP o teclas 1-5 tocan; con REC y PLAY se graba en el patrón.

Uso personal. Hecho con JUCE.
