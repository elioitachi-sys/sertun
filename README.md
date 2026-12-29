# sertun

Synth VST3 wavetable para Windows y macOS, pensado para usarse en FL Studio.
Está inspirado en la idea general de un wavetable moderno, pero es un proyecto original: no copia código, interfaz ni marca de Serum 2.

## Qué incluye

- 2 osciladores wavetable con 5 bancos (Morph, Stack, Hollow, Vowel, Metal) y 8 frames por banco, con interpolación entre frames.
- Unísono de hasta 7 voces con detune y paneo.
- Filtro state-variable con LP, BP, HP y Notch, modulable por envolvente y LFO.
- Envolvente de amplitud y envolvente de filtro (ADSR).
- LFO con 4 formas de onda, dirigido a la posición de wavetable y al cutoff.
- Teclado virtual en la versión Standalone para probar sin DAW.
- Estado guardado con el proyecto de FL Studio.

Fuera de alcance en esta versión: matriz de modulación, efectos, importación de wavetables propias y presets.

## Requisitos

- CMake 3.22 o superior.
- Windows: Visual Studio 2022 con la carga de trabajo "Desarrollo para escritorio con C++".
- macOS: Xcode 14 o superior.
- Git (CMake descarga JUCE 8 automáticamente).

## Compilar en local

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
```

El VST3 queda en `build/Sertun_artefacts/Release/VST3/sertun.vst3`.

## Instalar en FL Studio

- Windows: copia `sertun.vst3` en `C:\Program Files\Common Files\VST3\`.
- macOS: copia `sertun.vst3` en `~/Library/Audio/Plug-Ins/VST3/`.

Luego abre FL Studio, ve a **Options > Manage plugins**, pulsa **Find plugins** y busca sertun. Lo encontrarás en el navegador de generadores como instrumento.

## Subir el proyecto a tu GitHub

```bash
cd sertun
git init
git add .
git commit -m "sertun: primera versión"
git branch -M main
git remote add origin https://github.com/TU_USUARIO/sertun.git
git push -u origin main
```

Crea antes el repositorio vacío `sertun` en github.com. Al hacer push a `main`, GitHub Actions compila automáticamente en Windows y macOS. Los artefactos aparecen en la pestaña **Actions** de cada ejecución, en la sección *Artifacts*.

## Estructura

```
Source/
  SynthParams.h       parámetros planos por bloque
  WavetableBank.h     generación de wavetables
  SynthVoice.h        voz: osciladores, unísono, filtro, envolventes, LFO
  PluginProcessor.*   APVTS, MIDI, estado y factory VST3
  PluginEditor.*      layout de la ventana
  UI.h                paleta, look and feel, knobs, selectores, visor
```

## Notas

- El proyecto está escrito con JUCE 8.0.4.
- Los osciladores usan 64 armónicos por frame. En notas muy agudas puede haber algo de aliasing; un siguiente paso es añadir tablas band-limited por octava.
- El nombre del plugin, sus códigos de fabricante y producto (`Sert` / `Srtn`) se pueden cambiar en `CMakeLists.txt` antes del primer release, porque FL Studio los usa para identificar el plugin.
