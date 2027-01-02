<p align="center">
  <img src="docs/assets/worry-blue.webp" width="100%" alt="Worry">
</p>

<p align="center">
  <strong>English</strong> &nbsp; · &nbsp; <a href="README.fr.md">Français</a>
</p>

<p align="center">
  <strong>Stream games from the cloud, your Xbox or your PC to your handheld.</strong><br>
  Free, open-source homebrew for the New Nintendo 3DS family, with builds for PS Vita, PS TV and Android.
</p>

<p align="center">
  <a href="https://github.com/expliquemoi/worry/releases/latest"><img alt="Download the latest release" src="https://img.shields.io/github/v/release/expliquemoi/worry?label=Download&amp;style=for-the-badge&amp;labelColor=0B1C38&amp;color=295A9A"></a>
  <a href="https://github.com/expliquemoi/worry/releases"><img alt="Releases" src="https://img.shields.io/github/downloads/expliquemoi/worry/total?label=Downloads&amp;style=for-the-badge&amp;labelColor=0B1C38&amp;color=295A9A"></a>
</p>

<p align="center">
  <a href="#install">Install</a> &nbsp; · &nbsp;
  <a href="#first-launch">First launch</a> &nbsp; · &nbsp;
  <a href="docs/CONTROLS.md">Controls</a> &nbsp; · &nbsp;
  <a href="docs/FAQ.md">FAQ</a> &nbsp; · &nbsp;
  <a href="docs/BUILDING.md">Building</a>
</p>

## What Worry is

Worry is a cloud-gaming and remote-play client. It runs on a handheld and shows a game that runs somewhere else: on NVIDIA's servers, on your Xbox, or on your own PC. It uses hardware video decoding and frame pacing, and it keeps a small, fast lower screen for controls, stats and a touchpad.

Worry was formerly called Projet Dev. Your save data, logins and settings are migrated automatically from the older folder names on first launch.

![Worry — cloud gaming for your handheld](docs/assets/worry-banner-wide.webp)

## Platforms

| Platform | Status | Notes |
| :--- | :--- | :--- |
| New 3DS / New 3DS XL / New 2DS XL | Stable | Hardware video decoder, two screens, HOME Menu themes. |
| PS Vita / PS TV | Early release | Fills the screen; rear touchpad acts as L2 / R2 / L3 / R3. |
| Android | Prototype | Real HTTPS networking (libcurl + mbedTLS), touch gamepad, frame pacing. Video display and on-device testing still in progress. |
| macOS 10.13 High Sierra and later (Intel) · macOS 11 and later (Apple Silicon) | Preview shell | Native OpenGL window (GLFW) with keyboard and gamepad input. Worry's screens and streaming engine are not wired yet. |
| Windows 10 / 11 | Preview shell | Same desktop core as macOS: native OpenGL window and keyboard/gamepad input. Worry's screens and streaming engine are not wired yet. |

The original 3DS, 3DS XL and 2DS lack the required video decoder and are not supported.

## Three ways to play

| Service | Where your game runs | What you need |
| :--- | :--- | :--- |
| **GeForce NOW** | NVIDIA's servers | An NVIDIA or alliance-partner account and a supported game. The free tier works. |
| **Xbox** | Xbox Cloud Gaming (beta) or your own Xbox | A Microsoft account. Most cloud games need Game Pass; Remote Play from your console works without it. |
| **Steam Link** | Your Windows, Mac or Linux PC | Steam running on your home network with Remote Play enabled. You can also stream non-Steam games and your desktop. |

Each service keeps its own login and library.

## Retro on 3DS

![Retro — Game Boy & Game Boy Color homebrew on 3DS](docs/assets/worry-retro.webp)

The Retro menu on 3DS plays free Game Boy and Game Boy Color homebrew games. It lists games from [Homebrew Hub](https://hh.gbdev.io), downloads the ROM to your SD card and plays it in the built-in Peanut-GB emulator. Press **SELECT** in the game list to search by name. Save files stay next to the ROM. There is no sound yet, and Game Boy Color games show in the four green Game Boy shades.

## Desktop previews (macOS and Windows)

The macOS and Windows builds are the first step of the desktop port, not the full app yet.

- **What works:** a native OpenGL window (GLFW) with Worry's night sky, a crescent moon and 12 pads that light up while a button is held. Keyboard and gamepad input are read with the same button bits as the shared engine (`PLAT_KEY_*`).
- **What is missing:** Worry's menus and screens (GeForce NOW, Xbox, Steam Link, Retro Game Boy), sound and streaming. No Worry screen is shown yet.

Keyboard controls:

| Key | Worry button |
| :--- | :--- |
| X | A |
| Z | B |
| S | X |
| A | Y |
| Q | L |
| E | R |
| Enter | START |
| Tab | SELECT |
| Arrow keys | D-pad |

A standard gamepad (the first one connected) is mapped the same way.

Downloads: [Worry-macOS.zip](https://github.com/expliquemoi/worry/releases/download/macos-catalina/Worry-macOS.zip) (macOS 10.13+ on Intel, macOS 11+ on Apple Silicon; universal binary) · [Worry-Windows.zip](https://github.com/expliquemoi/worry/releases/download/windows-prototype/Worry-Windows.zip) (Windows 10/11).

The macOS app is unsigned: right-click and choose Open the first time. On Windows, choose "More info → Run anyway" if SmartScreen appears.

## Install

**New 3DS · New 3DS XL · New 2DS XL**

With [Luma3DS](https://3ds.hacks.guide/) installed, get `Worry.cia` for FBI, or put `Worry.3dsx` in `sdmc:/3ds/` and open it with the Homebrew Launcher. Latest files are on the [Releases](https://github.com/expliquemoi/worry/releases) page.

Worry stores its files in `sdmc:/3ds/worry`. Use a strong 2.4 GHz Wi-Fi connection for a stable stream.

**PS Vita · PS TV** &nbsp; <sub>EARLY RELEASE</sub>

On a system with HENkaku or Ensō, install `Worry.vpk` from [Releases](https://github.com/expliquemoi/worry/releases) with VitaShell. Worry stores its files in `ux0:data/worry`.

**Android** &nbsp; <sub>PROTOTYPE</sub>

Install `Worry-Android.apk` from the [android-prototype](https://github.com/expliquemoi/worry/releases/tag/android-prototype) release. Worry stores its files in the app's private folder.

## First launch

Follow the first-run tour to choose your language and button layout. Pick a service on the hub and press **A** on 3DS. You only need to set up the service you use.

- **GeForce NOW** — If you use an alliance partner, select it under **Settings → Account → GeForce NOW provider** first. On your phone or computer, visit the address Worry displays and enter the code.
- **Xbox** — Enter the code on Microsoft's sign-in page using your phone or computer. For Remote Play, enable **Settings → Devices & connections → Remote features** on your Xbox, then press **Y** in Worry's Xbox library to find your console.
- **Steam Link** — Start Steam on your PC and enter Worry's pairing code in the window Steam opens. If discovery fails, press **X** and enter the PC's address.

On 3DS, press **A** to open a game and **A** again to play. Press **B** to return to the hub. During a stream, hold **START + SELECT** for screenshots, zoom, gyro, audio and disconnect options.

## Features

**Make small text readable.** Use the 800-pixel top-screen mode, save zoom zones for each game or keep a magnifier on the lower screen. In Steam Link, you can mirror the game on the touch screen and tap where you want to click.

**Set up each game once.** Save button mappings, layout, gyro sensitivity and bitrate per game. Browse your cached covers in All, Favourites or Recent, or use **Continue** to reopen your last game. Worry also includes eleven colour themes.

**Use both screens.** The lower screen adds a touchpad, keyboard and extra controller buttons, including L3 and R3. Use gyro to aim and the built-in microphone for voice chat. See [Controls](docs/CONTROLS.md) for the full layout.

**Keep your place.** GeForce NOW shows a queue estimate and can alert you with a chime and notification light while the lid is closed. Worry checks your connection, suggests a bitrate, picks a fast server and tries to reconnect if Wi-Fi drops.

**Stay up to date.** On 3DS, **Settings → Updates** shows release notes and installs updates in place. Worry checks automatically while you are in the menus and verifies downloads against the release's `SHA256SUMS`. Your login, library and settings carry over.

## Privacy

Sign in on NVIDIA's or Microsoft's own page using your phone or computer. Worry never needs your account password. Diagnostic reports and performance stats are opt-in. See [Privacy](docs/PRIVACY.md) for details on storage, network requests and retention.

**Keep your login files private.** Never share `gfn-session.json`, `xcloud-login.json` or `steam-link.json` from your data folder. They can grant access to your accounts or PC.

## Reporting problems

Open **Settings → System → Send diagnostic report** and include the code in a [bug report](https://github.com/expliquemoi/worry/issues/new) or on Discord. Worry keeps the previous run's log, so you can do this after restarting from a crash or freeze.

On 3DS, attach `worry-diagnostic.txt` and `worry-diagnostic-previous.txt` from `sdmc:/3ds/worry/`. After a crash, include the newest Luma dump from `sdmc:/luma/dumps/arm11/`.

## Building

Build for 3DS with devkitPro and `make`, or for Vita with VitaSDK and `tools/build-vita.sh`. The Android build uses Gradle and the NDK and runs in CI.

[Build guide](docs/BUILDING.md) · [How Worry works](docs/HOW-PROJET-DEV-NATHAN-WORKS.md) · [Technical notes](docs/TECHNICAL.md)

## Roadmap

These are planned or in progress. They are not finished yet.

- Retro consoles: NES, SNES, Game Boy / Color / Advance, DS, N64, GameCube, Wii U, PS1 / 2 / 3, PSP, Master System, Game Gear, Genesis / Mega Drive, Saturn, Dreamcast, Neo Geo, PC Engine and Atari 2600. Game Boy and Game Boy Color are playable today on 3DS: the Retro menu shows each console with a photo, lists free homebrew games from [Homebrew Hub](https://hh.gbdev.io), downloads the ROM to `sdmc:/3ds/worry/retro/` and plays it with the built-in Peanut-GB emulator. The other consoles are still roadmap items: their modules (`source/wiiu.c`, `source/ps2.c`, …) are stubs.
- A sidebar search to find a game quickly across your libraries: not implemented yet.
- Several accounts per category, with separate saves and libraries: foundation added (account creation, naming and selection; GeForce NOW saves and libraries are stored per account). Xbox and Steam Link per-account storage is not wired yet.
- Android: video display is wired to the MediaCodec decoder through an overlay surface; the touch gamepad includes L2 / R2 / L3 / R3; networking uses real HTTPS (libcurl + mbedTLS). On-device verification is still needed.
- Desktop port (macOS and Windows 10/11): started. The desktop core in `desktop/` builds a native OpenGL window with keyboard and gamepad input; Worry's screens, sound and streaming engine are not ported yet.

## Current status (January 2027)

- Current version: 1.6.0 (3DS). The PS Vita and Android builds are older releases.
- 3DS and Vita builds are published on the [Releases](https://github.com/expliquemoi/worry/releases) page.
- Android builds are published as `android-prototype` and are still a prototype: networking is real (libcurl + mbedTLS), the touch gamepad works, and video now decodes to the screen. Expect rough edges.
- Retro (3DS): Game Boy and Game Boy Color homebrew from Homebrew Hub are playable. Press SELECT in the game list to search by name. There is no sound yet, and Game Boy Color games show in the four green Game Boy shades. The other consoles do not stream yet.
- Desktop previews (macOS 10.13+ on Intel, macOS 11+ on Apple Silicon, Windows 10/11): OpenGL window and keyboard/gamepad input work. No Worry screens, streaming or Retro yet.
- Sidebar search is not implemented yet.
- Multi-account: account creation, naming and selection work; GeForce NOW stores saves and libraries per account. Xbox and Steam Link per-account storage is not wired yet.

## Getting help

- [FAQ](docs/FAQ.md) · [Controls](docs/CONTROLS.md) · [Building](docs/BUILDING.md)
- Bug reports: [GitHub Issues](https://github.com/expliquemoi/worry/issues/new)
- Diagnostic reports: **Settings → System → Send diagnostic report** (3DS: attach `worry-diagnostic.txt` and the Luma dump).

## Credits

Worry builds on the open-source OpenNOW family of GeForce NOW clients, especially OpenNOW-Switch and OpenNOW-Vita, and on libpeer, libsrtp, usrsctp, mbedTLS, libcurl, jansson, libopus, stb_image, citro2d and libctru. MVD and zoom work was informed by Moonlight-N3DS, and its moonlight-common-c 3DS socket code showed how to get the largest receive buffer the 3DS allows. Voice chat's echo cancellation and microphone setup follow TriCord, the 3DS Discord client. Steam Link was written from ihslib (with Simone Caronni's pairing key exchange), NSteamLink and SteamDatabase/Protobufs; Xbox Cloud Gaming from UnknownSKL's Greenlight, xbox-xcloud-player and xal-node. Xbox Remote Play was contributed by lucahttp, cross-checked against XStreaming and Better xCloud. Details are in [THIRD_PARTY.md](THIRD_PARTY.md).

Worry's voice is VOICEVOX:春日部つむぎ. The Home Menu jingle and sound effects are original, made with `tools/audio`. Menu music comes from Pixabay under the Pixabay Content License.

GeForce NOW and NVIDIA are trademarks of NVIDIA Corporation. Xbox and Xbox Cloud Gaming are trademarks of Microsoft Corporation. Steam and Steam Link are trademarks of Valve Corporation. Nintendo 3DS is a trademark of Nintendo. Worry is an unofficial fan project and is not affiliated with or endorsed by any of these companies or the OpenNOW project.

## License

Worry is free software under the [GNU General Public License v3.0](LICENSE): you may use, study, share and modify it, and anything you distribute that is based on it must stay under the GPL with its source available. Third-party components keep their own licences; see [THIRD_PARTY.md](THIRD_PARTY.md).

**Additional permission under GNU GPL version 3 section 7:** if you modify this program, or any covered work, by linking or combining it with OpenSSL (or a modified version of that library), containing parts covered by the terms of the OpenSSL or SSLeay licenses, the licensors of this program grant you additional permission to convey the resulting work. Corresponding Source for a non-source form of such a combination shall include the source code for the parts of OpenSSL used as well as that of the covered work. (The PS Vita build links OpenSSL 1.1.1 through libcurl.)
