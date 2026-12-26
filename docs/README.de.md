# ![2332's Likha FSR 3.1](assets/2332s-likha-fsr3-1.svg)

**Deutsch**

[English](../README.md) · Windows x64 · Vulkan Forward+ · SDR · PowerShell 7

Experimenteller Vulkan-Patch für Likha. FSR 3.1 Upscaling und Frame Generation lassen sich unabhängig aktivieren. Der Engine-Neubau entfällt.

Öffne PowerShell im Projektstammordner. Führe die Einrichtung aus. Wähle genau einen Startmodus: nativ, Upscaling, Frame Generation oder beides. Drücke Esc zum Beenden.

```powershell
.\setup.ps1
```

```powershell
.\run.ps1
.\run.ps1 -SR
.\run.ps1 -FG
.\run.ps1 -SR -FG
```

Nur der obere und untere HUD-Streifen bleiben unverändert. Keine Garantie für 60 FPS.

Enthält KI-generierte Inhalte. AMD-Binärdateien werden separat geladen. Lizenzen und Namensnennung Dritter beachten.

[ap2332](https://github.com/ap2332) + Codex · [MIT-0](../LICENSE-mit-0.md) / [0BSD](../LICENSE-0bsd.md) · [AMD / Vulkan](../addons/likha/HEADER-LICENSES.txt)
