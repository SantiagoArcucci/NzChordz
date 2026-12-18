# NzChordz

*[English](README.md) · Español*

Ocho pads de acordes que tocan otro instrumento. A cada pad le asignás un acorde (tónica, tipo, inversión y octava), y al tocar el pad se mandan esas notas por MIDI al instrumento que esté escuchando. VST3 para macOS, hecho en C++ con [JUCE](https://juce.com). Compañero de [NzDrum](https://github.com/SantiagoArcucci/NzDrum).

NzChordz no suena por sí mismo.

## Cómo se usa

- **Elegir un acorde:** abajo de cada pad, los menús eligen la tónica (C a B), el tipo, la inversión y la octava. El pad muestra el nombre (`Fmaj7`, `Gm7`, `Am7/G`) y las notas exactas que manda.
- **Tipos:** maj, m, dim, aug, sus2, sus4, 6, m6, 7, maj7, m7, m7b5, dim7, m(maj7), add9, m(add9), 9, maj9 y m9.
- **Inversiones:** `Root` toca el acorde desde la tónica. `Inv 1` sube una octava la nota más grave, `Inv 2` las dos más graves, y así. El nombre muestra el nuevo bajo como acorde con barra (`C/E`).
- **Octava:** la octava de la tónica antes de invertir, con la nomenclatura de Studio Pro (C3 es el do central, MIDI 60).
- **Tocar:**
  - **Teclado de la compu:** `Q W E R` tocan los pads 1 a 4 y `A S D F` los 5 a 8, igual que en pantalla. Hacé clic en la ventana de NzChordz primero para que reciba las teclas. El acorde suena mientras la tecla está apretada.
  - **Mouse:** clic sostenido sobre el pad.
  - **MIDI:** las notas C1 a G1 (36 a 43) tocan los pads 1 a 8, con la velocity con que toques. Cualquier otra nota pasa sin cambios, así un teclado puede tocar el instrumento directo.
- **Velocity:** el slider de arriba fija la velocity del mouse y del teclado de la compu. Es un parámetro del host.
- **Dos pads a la vez:** si dos acordes sostenidos comparten una nota, se manda una sola vez y se corta recién cuando se suelta el último pad que la usa.
- **Presets:** `Save...` guarda los 8 acordes en un archivo `.nzchordz` (por defecto en `Documentos/NzChordz Presets`) y `Load...` lo carga. Arriba se ve el nombre del último preset guardado o cargado. El menú de presets del propio Studio Pro también funciona.
- **Guardado:** la sesión de Studio Pro guarda los 8 acordes, la velocity, el nombre del preset y el tamaño de la ventana.
- **Tamaño de ventana:** arrastrá la esquina de abajo a la derecha (75 % a 200 %).

## Uso en Fender Studio Pro

Studio Pro no carga efectos MIDI de terceros en el slot de Note FX, así que NzChordz va en su propia pista y la pista del instrumento lo toma como entrada MIDI:

1. Arrastrá **NzChordz** a una pista de instrumento nueva.
2. Creá (o elegí) la pista del instrumento que querés tocar, por ejemplo Mai Tai.
3. En el selector de **entrada** de esa pista (en la cabecera o en el Inspector), elegí **NzChordz** en lugar de tu teclado.
4. Activá el **monitoreo** (el botón del parlante) en esa pista para escucharla, y dejalo prendido. Con la opción "Instrument Input Follows Selection" de Studio Pro, al seleccionar otra pista (la de NzChordz, por ejemplo) se le apaga el monitoreo y deja de sonar. Prendelo a mano o desactivá la opción en Preferencias > Avanzado > Dispositivos.
5. Tocá los pads. Para grabar, armá la pista del **instrumento** y grabá: las notas del acorde quedan ahí, editables en el piano roll.

Para tocar otro instrumento, cambiá la entrada de la otra pista a NzChordz, o poné varias pistas escuchándolo a la vez.

Si tocás los pads desde un teclado MIDI, la pista de NzChordz necesita ese teclado como entrada, con monitoreo activo.

### Sobre el teclado de la compu

Algunos hosts reciben la tecla aunque el plugin la use, y varias de estas letras son atajos de Studio Pro (Q es cuantizar, por ejemplo). Si molesta, tocá los pads por MIDI (C1 a G1): un teclado MIDI o el teclado QWERTY en pantalla de Studio Pro.

## Instalación

Bajá el zip del [último release](https://github.com/SantiagoArcucci/NzChordz/releases/latest) y seguí el `INSTALL.txt` que trae. En resumen:

1. Copiá `NzChordz.vst3` a `~/Library/Audio/Plug-Ins/VST3`.
2. El build no está firmado con un Developer ID de Apple, así que macOS lo bloquea. Sacale la marca de cuarentena en la Terminal:
   ```bash
   xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/NzChordz.vst3
   ```
3. Reiniciá el DAW o volvé a escanear los plugins.

Requiere macOS 11 o superior (Apple Silicon o Intel).

## Compilar (macOS)

Hace falta Xcode con las Command Line Tools y CMake 3.22 o superior (`brew install cmake`). CMake baja JUCE 9.0.5 la primera vez.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --target NzChordz_VST3 --parallel
```

Al terminar, el plugin se copia a `~/Library/Audio/Plug-Ins/VST3/NzChordz.vst3`. Para no copiarlo, configurá con `-DNZCHORDZ_COPY_AFTER_BUILD=OFF`.

## Tests

```bash
cmake --build build --target NzChordzTests --parallel
./build/NzChordzTests_artefacts/Release/NzChordzTests
```

`NzChordzTests --snapshot ui.png 2` renderiza la ventana a un PNG a 2x sin DAW.

## Licencia

GPLv3 (ver `LICENSE`). JUCE se usa bajo AGPLv3, así que el plugin compilado se distribuye bajo los términos de la AGPLv3.
