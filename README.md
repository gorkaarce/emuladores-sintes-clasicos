# Emuladores

Sintetizadores en versión nativa para Windows: **VST3**, **CLAP** y aplicación suelta (**.exe**).

- **Lirio-8**: sintetizador de drones de 8 voces, con pedales y secuenciador.
- **Acida BL-1**: bajo ácido de una voz con secuenciador de 16 pasos, distorsión y delay.
- **Cristal FM-6**: sintetizador FM de 6 operadores y 32 algoritmos (estilo DX7) con secuenciador de melodías, coro, delay y reverb.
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

Uso personal. Hecho con JUCE.
