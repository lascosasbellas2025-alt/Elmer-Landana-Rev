# ELMER LANDANA REV (v0.1)
## Compilar en Windows 10/11
Instala Visual Studio 2022 (C++ para escritorio), CMake y Git. En esta carpeta:

    cmake -B build -A x64
    cmake --build build --config Release

Copia la carpeta `build/ElmerRev_artefacts/Release/VST3/ELMER LANDANA REV.vst3`
a `C:\Program Files\Common Files\VST3` y vuelve a escanear plugins en FL Studio o Ableton.

Sin Visual Studio: sube el contenido de esta carpeta (incluida `.github`) a GitHub,
abre Actions > "VST3 Windows" y descarga el artefacto.
