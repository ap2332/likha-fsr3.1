# Likha FSR 3.1 · Español

[English](../README.md) · Windows x64 · Vulkan Forward+ · SDR · PowerShell 7

Parche Vulkan experimental para Likha. El reescalado FSR 3.1 y la generación de fotogramas funcionan por separado sin recompilar el motor.

En PowerShell, instala desde la raíz y elige un modo. En orden aparecen nativo, reescalado, generación y ambos. Esc para salir.

```powershell
.\setup.ps1
```

```powershell
.\run.ps1
.\run.ps1 -SR
.\run.ps1 -FG
.\run.ps1 -SR -FG
```

Solo las franjas superior e inferior quedan fuera de la interpolación. No se garantizan 60 FPS.

Incluye contenido generado por IA. Los binarios AMD se descargan aparte. Respeta las licencias y atribuciones de terceros.

[ap2332](https://github.com/ap2332) + Codex · [MIT-0](../LICENSE-mit-0.md) / [0BSD](../LICENSE-0bsd.md) · [AMD / Vulkan](../addons/likha/HEADER-LICENSES.txt)
