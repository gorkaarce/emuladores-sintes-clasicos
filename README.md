# Emuladores

Sintetizadores en versión nativa para Windows: **VST3**, **CLAP** y aplicación suelta (**.exe**).

- **Lirio-8**: sintetizador de drones de 8 voces, con pedales y secuenciador.
- **Acida BL-1**: bajo ácido de una voz con secuenciador de 16 pasos, distorsión y delay.
- **Cristal FM-6**: sintetizador FM de 6 operadores y 32 algoritmos (estilo DX7) con secuenciador de melodías, coro, delay y reverb.
- **Cinta TL-4**: máquina de 4 bucles de cinta con pedalera: eco de cinta (modelos Space Echo RE-201, Echoplex EP-3, Echorec y Revox/Frippertronics), coro, reverb de muelle, nube granular con congelación y reverb.
- **Perkusio-16**: caja de ritmos de 16 pistas con 13 motores de síntesis, locks por paso, generador por estilos y kits clásicos (estilo 808, 909, 707, 606 y CR-78).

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

Uso personal. Hecho con JUCE.
