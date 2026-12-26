# ![2332's Likha FSR 3.1](assets/2332s-likha-fsr3-1.svg)

**Русский**

[English](../README.md) · Windows x64 · Vulkan Forward+ · SDR · PowerShell 7

Это экспериментальный патч Vulkan для Likha. Масштабирование FSR 3.1 и генерацию кадров можно включать независимо. Пересборка движка не требуется.

Откройте PowerShell в корне проекта. Выполните установку. Выберите один режим: исходный, масштабирование, генерация кадров или обе функции. Для выхода нажмите Esc.

```powershell
.\setup.ps1
```

```powershell
.\run.ps1
.\run.ps1 -SR
.\run.ps1 -FG
.\run.ps1 -SR -FG
```

Только верхняя и нижняя полосы исключены из интерполяции. 60 FPS не гарантируются.

Использованы материалы, созданные ИИ. Библиотеки AMD загружаются отдельно. Соблюдайте лицензии и требования об указании авторства.

[ap2332](https://github.com/ap2332) + Codex · [MIT-0](../LICENSE-mit-0.md) / [0BSD](../LICENSE-0bsd.md) · [AMD / Vulkan](../addons/likha/HEADER-LICENSES.txt)
