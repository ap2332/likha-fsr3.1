# Likha FSR 3.1 · Français

[English](../README.md) · Windows x64 · Vulkan Forward+ · SDR · PowerShell 7

Correctif Vulkan expérimental pour Likha. La mise à l’échelle FSR 3.1 et la génération d’images sont indépendantes, sans recompilation du moteur.

Dans PowerShell à la racine, installez puis choisissez un mode. Dans l’ordre, natif, mise à l’échelle, génération, puis les deux. Échap pour quitter.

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
