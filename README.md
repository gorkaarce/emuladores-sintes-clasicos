# LIRA-8

Sintetizador de drones de 8 voces (inspirado en el SOMA Lyra-8), en versión nativa: **VST3**, **CLAP** y aplicación suelta (**.exe**).

## Descargar
Pestaña **Actions** → última ejecución en verde → al final, **LIRA-8-Windows** (zip).

## Instalar
- **VST3**: copia la carpeta `LIRA-8.vst3` a `C:\Program Files\Common Files\VST3\`
- **CLAP**: copia `LIRA-8.clap` a `C:\Program Files\Common Files\CLAP\`
- **Suelto**: abre `LIRA-8.exe` directamente (Opciones → elige el driver ASIO o Windows Audio y las salidas).

En Bitwig: Ajustes → Ubicaciones → Plug-ins → volver a escanear.

## Controles
- 8 voces con afinación, pads, Sharp/Mod por pareja y fuente de modulación (LFO, realimentación, pareja).
- Hyper LFO, retardo modulado con distorsión, filtros LPF/HPF.
- Pedales: coro, phaser, eco de cinta, congelador y reverb.
- Secuenciador 8×16 (patrón o melodía con escalas), reloj interno o del host.
- MIDI: modo Disparo (nota → voz) o Afinar (nota → afinación), sustain y pitch bend.
- Entrada de audio: mete el micro por los pedales o por el retardo.

Uso personal. Hecho con JUCE (licencia AGPL / personal).
