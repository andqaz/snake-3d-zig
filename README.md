# Snake 3D: ZIG

[Play a quick browser round](https://andqaz.github.io/snake-3d-zig/) · [Download the desktop game](https://github.com/andqaz/snake-3d-zig/releases/latest) · [License](LICENSE.md)

![Snake 3D: ZIG in Fern Grove](docs/assets/hero0.webp)

Take a short snake across a 15 × 15 board. Every fruit adds a little more tail to steer around. Can you fill all 225 squares? Watch for walls rising from the ground, or switch them off for a classic run.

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
- Ubuntu — use the matching DEB package with `sudo apt install ./ZIG-Ubuntu-amd64.deb` or `sudo apt install ./ZIG-Ubuntu-arm64.deb`.

Steer with the arrow keys, WASD or a controller. The website includes a small 2D browser game with touch and keyboard controls. The full 3D game runs locally in Unreal Engine.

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

Serve the static site with `python -m http.server 8172 --directory docs` and open [localhost](http://localhost:8172/).

## Rights

© 2026 Andrey Komarov. The [ZIG Source Available License](LICENSE.md) permits personal play and study under its terms. Unreal Engine and third-party components remain subject to their respective licenses.
