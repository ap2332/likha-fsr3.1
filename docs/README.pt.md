# Likha FSR 3.1 · Português

[English](../README.md) · Windows x64 · Vulkan Forward+ · SDR · PowerShell 7

Patch Vulkan experimental para Likha. O redimensionamento FSR 3.1 e a geração de quadros são independentes e dispensam recompilar o motor.

No PowerShell na raiz, instale e escolha um modo. Em ordem, nativo, redimensionamento, geração ou ambos. Esc para sair.

```powershell
.\setup.ps1
```

```powershell
.\run.ps1
.\run.ps1 -SR
.\run.ps1 -FG
.\run.ps1 -SR -FG
```

Apenas as faixas superior e inferior ficam fora da interpolação. Não há garantia de 60 FPS.

Inclui conteúdo gerado por IA. Os binários AMD são baixados separadamente. Respeite as licenças e atribuições de terceiros.

[ap2332](https://github.com/ap2332) + Codex · [MIT-0](../LICENSE-mit-0.md) / [0BSD](../LICENSE-0bsd.md) · [AMD / Vulkan](../addons/likha/HEADER-LICENSES.txt)
