# Emuladores

Sintetizadores en versión nativa para Windows: **VST3**, **CLAP** y aplicación suelta (**.exe**).

- **Lirio-8**: sintetizador de drones de 8 voces, con pedales y secuenciador.
- **Acida BL-1**: bajo ácido de una voz con secuenciador de 16 pasos, distorsión y delay.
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

Uso personal. Hecho con JUCE.
