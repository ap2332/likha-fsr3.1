# ![2332's Likha FSR 3.1](assets/2332s-likha-fsr3-1.svg)

**Português**

[English](../README.md) · Windows x64 · Vulkan Forward+ · SDR · PowerShell 7

Este é um patch Vulkan experimental para Likha. O upscaling FSR 3.1 e a geração de quadros podem ser ativados separadamente. Não é necessário recompilar o motor.

Abra o PowerShell na raiz do projeto. Execute a instalação. Escolha apenas um modo: nativo, upscaling, geração de quadros ou ambos. Pressione Esc para sair.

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
