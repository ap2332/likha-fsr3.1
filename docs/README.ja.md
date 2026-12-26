# ![2332's Likha FSR 3.1](assets/2332s-likha-fsr3-1.svg)

**日本語**

[English](../README.md) · Windows x64 · Vulkan Forward+ · SDR · PowerShell 7

Likha 用の実験的な Vulkan パッチです。FSR 3.1 の超解像とフレーム生成を個別に有効にできます。エンジンの再ビルドは不要です。

プロジェクトのルートで PowerShell を開いてください。セットアップを実行してください。起動方法を一つ選んでください。順にネイティブ、超解像、フレーム生成、両方です。終了するには Esc を押してください。

```powershell
.\setup.ps1
```

```powershell
.\run.ps1
.\run.ps1 -SR
.\run.ps1 -FG
.\run.ps1 -SR -FG
```

補間の対象外は上下の HUD 帯だけです。60 FPS は保証しません。

AI 生成コンテンツを含みます。AMD バイナリは別途取得します。第三者のライセンスと表示義務をご確認ください。

[ap2332](https://github.com/ap2332) + Codex · [MIT-0](../LICENSE-mit-0.md) / [0BSD](../LICENSE-0bsd.md) · [AMD / Vulkan](../addons/likha/HEADER-LICENSES.txt)
