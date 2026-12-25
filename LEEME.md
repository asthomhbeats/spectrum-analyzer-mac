# Spectrum Analyzer para Mac (VST3 y AU)

Port a JUCE de https://github.com/seven-phases/spectrum-analyzer (MIT, Max Mikhailov).
Para Mac Intel, macOS 10.15 Catalina o superior. JUCE se usa bajo AGPLv3 o su licencia comercial/gratuita.

## Compilar en GitHub (sin instalar nada)
1. Crea un repositorio nuevo (público) en github.com.
2. "Add file > Upload files": arrastra CMakeLists.txt, LICENSE, LEEME.md y la carpeta Source.
3. "Add file > Create new file", nombre `.github/workflows/build.yml`, y pega el contenido de build.yml.
4. Pestaña Actions: espera a que termine. En la página de la ejecución, abajo, descarga "SpectrumAnalyzer-Mac".

## Instalar
1. Descomprime y copia `Spectrum Analyzer.vst3` en `~/Library/Audio/Plug-Ins/VST3/`
   (en Finder: Ir > Ir a la carpeta).
2. En Terminal, para que Catalina no lo bloquee:
   `xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/"Spectrum Analyzer.vst3"`
3. Reescanea los plugins en tu DAW.

El AU va en `~/Library/Audio/Plug-Ins/Components/` (mismo comando con esa ruta).

## Uso
Clic derecho o botón "...": ajustes y colores. R o doble clic: reiniciar. F: congelar.
