# USB Loader GX RA

**An unofficial fork of [USB Loader GX](https://github.com/wiidev/usbloadergx) that adds
[RetroAchievements](https://retroachievements.org) for Wii games, on a real Wii.**

![The loading screen](docs/loading.png)

| | | |
|---|---|---|
| ![Trophy Night](docs/TrophyNight.jpg) | ![Shelf](docs/Shelf.jpg) | ![Gold Rush](docs/GoldRush.jpg) |
| Trophy Night | Shelf | Gold Rush |

<sub>Drawn from the loader's and the themes' own files. The games in them are made up.</sub>

## What it adds

- Achievements unlock while you play, through
  [xeRAbora with Wii support](https://github.com/croissantpigbear/xerabora) on a computer on the same network.
- Your progress in the game list: "RA 12/76" beside each game that has a set.
- Before a game starts it checks that RetroAchievements knows your version of the disc.
- Three themes, installed by [Retro Shelf](https://github.com/croissantpigbear/retro-shelf).

**A work in progress.** Ten games have been played with it on a real Wii so far:
[the list](https://github.com/croissantpigbear/xerabora/blob/main/docs/WII-GAMES.md).

**Softcore only.** Cheats and game patches are left out while achievements are on. [HARDCORE.md](HARDCORE.md)
says what hardcore would still need. Wii games only: GameCube games start as before, without achievements.

## Setting it up

You need a Wii with the Homebrew Channel, and the d2x cIOS that every USB Loader GX needs
([below](#d2x-cios)). It has not been tried on a Wii U.

1. Put it on the SD card with [Retro Shelf](https://github.com/croissantpigbear/retro-shelf), or copy the
   `apps` folder from [Releases](https://github.com/croissantpigbear/usbloadergx-ra/releases) onto the card.
   It takes the place of USB Loader GX and keeps your settings, covers and themes.
2. Start xeRAbora with Wii support on your computer.
3. On the Wii: Settings, RetroAchievements, Find my PC now.
4. Start a game.

Do not ask the USB Loader GX team for help with this fork. [FORK.md](FORK.md) lists every change and how it
works. The licence is the GPL 3, as USB Loader GX's ([LICENSE](LICENSE)).

---

*What follows is the original README. Its download links are for the ordinary USB Loader GX.*

<p align="center"><a href="https://github.com/wiidev/usbloadergx/" title="USB Loader GX"><img src="data/web/logo.png"></a></p>
<p align="center">
<a href="https://github.com/wiidev/usbloadergx/releases" title="Releases"><img src="https://img.shields.io/github/v/release/wiidev/usbloadergx?logo=github"></a>
<a href="https://github.com/wiidev/usbloadergx/actions" title="Actions"><img src="https://img.shields.io/github/actions/workflow/status/wiidev/usbloadergx/main.yml?branch=enhanced&logo=github"></a>
</p>

## Description
USB Loader GX allows you to play Wii and GameCube games from a USB storage device or an SD card, launch other homebrew apps, create backups, use cheats in games, and a whole lot more.

## Installation
1. Extract the apps folder to the root of your SD card and replace any existing files.
2. Install the [latest d2x cIOS](https://github.com/wiidev/d2x-cios/releases).
3. Optional: Update wiitdb.xml by selecting the update option within the loaders settings menu.
4. Optional: Install the loaders [forwarder channel](https://raw.githubusercontent.com/wiidev/usbloadergx/updates/USBLoaderGX_forwarder%5BUNEO%5D.wad), then go into `Loader Settings` and set `Return To` to `UNEO`.

## d2x cIOS
1. Use the correct cIOS package for your console — e.g., `d2x-v11-beta3` for the Wii and `d2x-v11-beta3-vWii` for the Wii U.
2. When using the d2x cIOS installer, set the cIOS to the version that you downloaded — e.g., `d2x-v11-beta3`.
3. Install the cIOS into each slot with the following settings.

````
Slot 248 base 38
Slot 249 base 56
Slot 250 base 57
Slot 251 base 58
````
