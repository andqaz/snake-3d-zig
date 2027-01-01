# Snake 3D: ZIG

[Play a quick browser round](https://andqaz.github.io/snake-3d-zig/) · [Download the desktop game](https://github.com/andqaz/snake-3d-zig/releases/latest) · [License](LICENSE.md)

![Snake 3D: ZIG in Fern Grove](docs/assets/hero0.webp)

Take a short snake across a 15 × 15 board. Every fruit adds a little more tail to steer around. Can you fill all 225 squares? Watch for walls rising from the ground, or switch them off for a classic run.

New Game saves your setup. A second fruit appears periodically, and uncollected fruit changes position. Pick up a heart after every ten fruits to shorten your snake by two segments. Enable bombs for an extra challenge.

Explore five habitats, each with its own creature, seven fruits and three music tracks. In the dunes, guide a sandworm through shifting sand. Set a time of day or follow the sun, change the weather and choose your camera. Your records stay on your device. The desktop game and the website support 21 languages.

| Red Canyon | Northern Slate |
| --- | --- |
| ![Red Canyon](docs/assets/board1.webp) | ![Northern Slate](docs/assets/board2.webp) |
| **Singing Dunes** | **Steppe** |
| ![Singing Dunes](docs/assets/board3.webp) | ![Steppe](docs/assets/board4.webp) |

## Play

Choose the archive matching your CPU. Verify it against SHA256SUMS.txt and extract the whole archive.

- Windows x64 or ARM64 with DirectX 12 — run `Snake.exe`.
- Linux x64 or ARM64 with Vulkan — run `./ZIG/Snake.sh`. For ARM64 use Ubuntu 24.04 or a compatible system with glibc 2.38 or later.
- Flatpak — download the x64 or ARM64 bundle from [Releases](https://github.com/andqaz/snake-3d-zig/releases/latest). Run `flatpak install --user ./ZIG-Linux-x86_64.flatpak` (ARM64 uses `ZIG-Linux-aarch64.flatpak`), then `flatpak run io.github.andqaz.Snake3DZig`. Flatpak fetches the Freedesktop 26.08 runtime from Flathub if needed.
- Ubuntu — install from [Ubuntu App Center](https://snapcraft.io/snake-3d-zig) or use the matching DEB package with `sudo apt install ./ZIG-Ubuntu-amd64.deb` or `sudo apt install ./ZIG-Ubuntu-arm64.deb`.

Steer with the arrow keys, WASD or a controller. [Play in your browser](https://andqaz.github.io/snake-3d-zig/play/) with the same Unreal project compiled to WebAssembly. The experimental UE 5.9 WebGPU renderer needs a compatible browser and GPU with BC texture compression. It does not support hardware ray tracing. On touchscreens, swipe to steer and tap to pause. In the browser, click or tap the colored menu button in the upper-right corner to pause and open the menu. Choose Resume to continue the same round.

## Build

The C++ game lives in `Source/Snake`. Assets, project settings and packaging tools are in `Content`, `Config` and `Tools`. Use Unreal Engine 5.9, Visual Studio with the C++ game development tools, Windows SDK, PowerShell 7 and Python 3.11+. Install the target compiler and SDK for each architecture.

From the repository root on Windows, build the editor module with `pwsh -File Tools/build.ps1`. The Windows scripts assume the engine is installed under `$HOME/Epic Games/UE_5.9`. For isolated Shipping builds, run the following once per fresh checkout.

```powershell
$engine = "$HOME/Epic Games/UE_5.9/Engine"
pwsh -File Tools/native/prepare.ps1
pwsh -File Tools/native/build.ps1 -Engine $engine -Target Win64
python Tools/native/package.py Win64
```

For Windows ARM64 run `Tools\native\launcher.cmd` and use the WinARM64 target for both commands. For Linux use Linux or LinuxArm64 and provide the matching multi-architecture SDK with `-LinuxSDK`. On Ubuntu, pass the resulting tar.gz, a 256 px PNG icon and the version to `bash Tools/native/ubuntu.sh`. Then pass the DEB and icon to `sh Tools/snap/pack.sh`.

For Flatpak, run `bash Tools/native/flatpak.sh ZIG-Linux-x86_64.tar.gz docs/assets/zig.png` on Linux with Flatpak 1.16 or newer. Use the aarch64 archive for ARM64.

### WebGPU

The browser build uses the bundled Zig Labels font for Arabic, Urdu, Hindi and Bengali because this Unreal target omits ICU and HarfBuzz. After editing `Content/Interface/languages.tsv`, run `python Tools/web/shape_labels.py "$engine"` with FontTools and uharfbuzz installed before packaging. The font is derived from Noto and distributed under the [SIL Open Font License](Content/Interface/ziglabels-OFL.txt).

Install the Wasm platform for UE 5.9 and activate Emscripten 6.0.10. With `$engine` set as above, use a fresh output directory outside the checkout.

```powershell
$out = Join-Path $HOME ZIG-Web-Build
& "$engine/Build/BatchFiles/RunUAT.bat" BuildCookRun "-project=$PWD/Snake.uproject" -platform=Wasm -clientconfig=Shipping -build -cook -stage -pak -iostore -package -archive "-archivedirectory=$out" -unattended -utf8output
python Tools/web/package.py "$engine" "$out/Wasm" "$out/ZIG-WebGPU.zip"
python "$engine/Platforms/Wasm/Build/Tools/web/serve.py" --root "$out/Wasm" --port 8900
```

Open [localhost](http://127.0.0.1:8900/). Use HTTPS outside localhost. The host must support byte ranges. The engine service worker enables cross-origin isolation on GitHub Pages. The Pages workflow verifies the release archive against `Tools/web/SHA256SUMS` before expanding it under `/play/` beside the site in `docs`.

## Rights

© 2026 Andrey Komarov. The [ZIG Source Available License](LICENSE.md) permits personal play and study under its terms. Unreal Engine and third-party components remain subject to their respective licenses.
