# ![2332's Likha FSR 3.1](assets/2332s-likha-fsr3-1.svg)

**Français**

[English](../README.md) · Windows x64 · Vulkan Forward+ · SDR · PowerShell 7

Ce correctif Vulkan expérimental pour Likha permet d’activer séparément la mise à l’échelle FSR 3.1 et la génération d’images. Il ne nécessite pas de recompiler le moteur.

Ouvrez PowerShell à la racine du projet. Exécutez l’installation. Choisissez un seul mode : natif, mise à l’échelle, génération d’images ou les deux. Appuyez sur Échap pour quitter.

```powershell
.\setup.ps1
```

```powershell
.\run.ps1
.\run.ps1 -SR
.\run.ps1 -FG
.\run.ps1 -SR -FG
```

Seules les bandes haute et basse échappent à l’interpolation. Aucune garantie de 60 FPS.

Contenu généré en partie par IA. Binaires AMD téléchargés séparément. Respectez les licences et mentions de tiers.

[ap2332](https://github.com/ap2332) + Codex · [MIT-0](../LICENSE-mit-0.md) / [0BSD](../LICENSE-0bsd.md) · [AMD / Vulkan](../addons/likha/HEADER-LICENSES.txt)
