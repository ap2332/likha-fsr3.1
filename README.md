# ![2332's Likha FSR 3.1](docs/assets/2332s-likha-fsr3-1.svg)

[繁體中文](docs/README.zh-TW.md) · [简体中文](docs/README.zh-CN.md) · [Español](docs/README.es.md) · [Deutsch](docs/README.de.md) · [日本語](docs/README.ja.md) · [한국어](docs/README.ko.md) · [Français](docs/README.fr.md) · [Português](docs/README.pt.md) · [Русский](docs/README.ru.md) · [Italiano](docs/README.it.md) · [Bahasa Indonesia](docs/README.id.md)

This experimental Windows x64 Vulkan patch supports [Godot Likha 4.8](https://github.com/shirofuji/godot_RT_WIP/releases/tag/v4.8.likha-2026.07.18). Use AMD FSR 3.1 upscaling and frame generation independently. You do not need to rebuild the engine. The included rotor scene tests fine moving edges against stationary pillars. This is an independent project by [ap2332](https://github.com/ap2332) and Codex with AI-generated code and documentation.

## Run the lab

Use PowerShell 7 and curl.exe on Windows with a Vulkan GPU. Extract the [release](https://github.com/ap2332/likha-fsr3.1/releases/tag/v0.1.1) source archive. Open its root directory. The setup script downloads the pinned Likha editor, AMD binaries, notices and patch DLL. It verifies SHA-256. No system layer registration is required.

Run setup once. Select **one** launch command. The four commands select native rendering, upscaling, frame generation or both. Press Esc to exit. Restart to change modes.

```powershell
.\setup.ps1
```

```powershell
.\run.ps1
.\run.ps1 -SR
.\run.ps1 -FG
.\run.ps1 -SR -FG
```

## Integrate a project

Copy `addons/likha` to your project. Keep this checkout for the launcher. Use a single SDR Forward+ window. Disable content scaling. Use a plain Node as root. Adapt [lab.gd](lab.gd) to create a detached Node3D hierarchy. Use one perspective camera with KEEP_HEIGHT. The adapter owns its compositor and projection. Keep built-in scaling, TAA and MSAA off.

```gdscript
func _ready():
    var scene = preload("res://world.tscn").instantiate()
    var view = preload("res://addons/likha/view.gd").new()
    add_child(view)
    view.attach(scene, scene.get_node("Camera3D"))
```

Run `.\run.ps1 -Project 'D:\Demo' -SR -FG` from this checkout. Use the launcher only with trusted projects. Keep the process environment private to this instance.

**HUD contract.** Reserve floor(window height / 14) pixels at each edge vertically. Draw HUD as siblings over these top and bottom strips. FG copies the current strips unchanged onto generated frames. Anything in the central rectangle, including a crosshair, participates in processing. Before you show a full-screen menu, set `OS.set_environment("LIKHA_UI_NATIVE", "1")`. After you hide it, call `OS.unset_environment("LIKHA_UI_NATIVE")`. Both effects bypass during this interval. The underlying world stays at its previous render size.

## Pipeline and limitations

- SR renders at two-thirds width and height with 18-phase Halton frustum jitter. The layer recovers the SDR color grid from a nearest-filtered presentation texture. A compute pass supplies reverse-Z depth and motion vectors. There is no HDR or reactive mask. Transparent surfaces can show ghost images.
- FG prepares motion and depth. It then interpolates at output resolution. After a history reset, FG presents the first frame alone. A second swapchain image receives the generated frame before the original. This prototype serializes GPU work. It has no dedicated frame pacer. Successful presents can be dropped by the display compositor.
- The HUD reports engine FPS. Run `.\smoke.ps1` to launch four 150-frame checks. On an RTX 3070 Laptop with Likha a5689e7c2, both AMD providers reported 3.1.6. At submission 60, FG and SR+FG each recorded 59 successful pairs. SR alone recorded zero. Input was 853×412 with SR or 1280×618 without it, inside a 1280×720 window. This verifies dispatch and presentation only. Image quality, 60 FPS stability, latency and hardware compatibility require separate measurement. Likha can report SVOGI shader and RID cleanup warnings on exit even in native mode.
- Tests used one active viewport and a fixed window size. The prototype does not support editor preview, XR, multi-window or arbitrary HUD separation. It does not guarantee compatibility with overlays. A missing layer triggers native resolution fallback. If initialization fails, check the terminal. Restart without flags.

## Build the layer

Use x86-64 MinGW-w64 g++ with C++20 (tested with GCC 16.2), the system Vulkan loader, [FidelityFX SDK headers](https://github.com/GPUOpen-LibrariesAndSDKs/FidelityFX-SDK/tree/7539ae8b6568ad29ed78a753404351daf3b5cca7/Kits/FidelityFX) and [Vulkan-Headers](https://github.com/KhronosGroup/Vulkan-Headers/tree/b32b336a4e540ca06c830c48deee337b6f5bca20). Adjust the two include roots.

```powershell
.\setup.ps1 -FromSource
.\addons\likha\build.ps1 D:\FidelityFX-SDK\Kits\FidelityFX D:\Vulkan-Headers\include
.\smoke.ps1
```

Use `-FromSource` to retain local builds on subsequent setup runs.

## Licensing

You can use the original patch code under [MIT-0](LICENSE-mit-0.md) or [0BSD](LICENSE-0bsd.md). Preserve the [third-party notices](addons/likha/HEADER-LICENSES.txt) with binary distributions. Third-party attribution terms may apply. The downloadable patch DLL contains no bundled engine or AMD providers. Likha has its own [license](https://github.com/shirofuji/godot_RT_WIP/blob/master/LICENSE.txt). AMD runtime binaries have [separate terms](https://github.com/GPUOpen-LibrariesAndSDKs/FidelityFX-SDK/blob/7539ae8b6568ad29ed78a753404351daf3b5cca7/Kits/FidelityFX/docs/license.md). The complete runtime depends on binary components.
