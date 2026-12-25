# Spectrum Analyzer para Mac (VST3 y AU)

Port a JUCE de https://github.com/seven-phases/spectrum-analyzer (MIT, Max Mikhailov).
Para Mac Intel, macOS 10.15 Catalina o superior. JUCE se usa bajo AGPLv3 o su licencia comercial/gratuita.

## Compilar en GitHub (sin instalar nada)
1. Crea un repositorio nuevo (público) en github.com.
2. "Add file > Upload files": arrastra CMakeLists.txt, LICENSE, LEEME.md y la carpeta Source.
3. "Add file > Create new file", nombre `.github/workflows/build.yml`, y pega el contenido de build.yml.
4. Pestaña Actions: espera a que termine. En la página de la ejecución, abajo, descarga "SpectrumAnalyzer-Mac".

## Instalar
1. Haz clic derecho (o Control + clic) sobre `SpectrumAnalyzer-Instalador.pkg`, elige **Abrir** y confirma.
   El instalador no está notarizado por Apple, por eso no basta con doble clic.
2. Instala el VST3 y el AU en `/Library/Audio/Plug-Ins/` (pide tu contraseña).
3. Si antes copiaste el plugin a mano en `~/Library/Audio/Plug-Ins/`, borra esa copia.
4. Reescanea los plugins en tu DAW.

## Uso
Clic derecho o botón "...": ajustes y colores. R o doble clic: reiniciar. F: congelar.
