# Uskaer Bass

Sintetizador de bajo monofónico (VST3) para Ableton Live en Windows, pensado para **Progressive House** y **Deep House**.

![Interfaz](docs/ui.png)

## Qué trae

- 2 osciladores (sierra, cuadrada, triángulo, seno) + sub oscilador en seno una octava abajo
- Detune y semitonos en el oscilador 2 (para bajos Reese y octavas)
- Filtro ladder de 24 dB con drive, envolvente, key tracking y mod wheel
- Envolventes ADSR de filtro y de amplitud
- Monofónico con glide y modo legato
- Saturación de salida
- 8 presets: Init, Deep Sub, Prog Rolling, Prog Pluck, Deep Reese, Organ Bass 90s, Acid Deep, Warm Moog

## Instalar en Windows

1. Bajá `UskaerBass-VST3-Windows.zip` desde la sección **Releases** (o desde **Actions** → la última compilación → *Artifacts*).
2. Descomprimilo y copiá la carpeta `Uskaer Bass.vst3` a `C:\Program Files\Common Files\VST3\`.
3. En Ableton: *Opciones → Preferencias → Plug-Ins* → activá **Use VST3 Plug-in System Folders** y tocá **Rescan**.
4. Lo vas a encontrar en *Plug-Ins → Uskaer → Uskaer Bass*.

## Compilar

Cada push a `main` compila el plugin para Windows con GitHub Actions. Para publicar una versión, crear un tag `v1.0.0`.

Compilación local:

```
cmake -B build
cmake --build build --config Release --target UskaerBass_VST3
```

Hecho con [JUCE](https://juce.com) (licencia AGPLv3 / comercial).
