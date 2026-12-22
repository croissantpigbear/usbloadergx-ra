# What this fork changes

An unofficial fork of [USB Loader GX](https://github.com/wiidev/usbloadergx),
from r1283 (`e25c4f3`). It adds one thing: **RetroAchievements for Wii games**,
through [xeRAbora with Wii support](https://github.com/croissantpigbear/xerabora)
on a computer on the same network. Everything else is the work of the USB
Loader GX team, and the licence (GPL) is unchanged.

## Finding the changes

Every place where a file of USB Loader GX's was changed has a comment with
`[RA]` in it, on the line or just above. New files say so at the top.

    git grep -n '\[RA\]'                               every change
    git diff e25c4f3 -- source/usbloader/GameBooter.cpp one file against the original

"wiira" in names is this project's first name.

## How it works

1. The loader finds the computer running xeRAbora (`source/wiira/wiira.cpp`).
2. Before a game starts it works out RetroAchievements' hash of the disc and
   asks xeRAbora about it (`disccheck.cpp`, `dischash.c`). For a version
   without achievements the user is asked whether to go on.
3. Cheats and patches are left out ([HARDCORE.md](HARDCORE.md)).
4. The *stub*, a small piece of code, goes in the game's code list. 64 KB at the
   top of MEM2 are kept from the game, and the *agent* is put there.
5. The game runs. Once a frame the stub runs the agent, which reads the game's
   memory and sends it to xeRAbora, where the achievements are worked out.

The stub and the agent are not built here. Their source is `wii/` in the
xeRAbora fork, and `wii/for-loader.sh` there puts them in `data/binary/`. The
packets are described in its `protocol/WII.md`.

## Files of USB Loader GX's that changed

| file | what changed |
|---|---|
| `source/usbloader/GameBooter.cpp` | starts a game with the stub and the agent, and without cheats and patches |
| `source/patches/patchcode.c`, `.h` | `ocarina_add_code()`: the stub into the code list |
| `source/patches/wip.cpp`, `.h` | `has_wip_code()`: to tell the user a patch file is left out |
| `source/prompts/GameWindow.cpp` | says what is left out, checks the disc, shows the count |
| `source/memory/mem2.cpp`, `.h` | `malloc()` keeps off the memory a game's apploader is loaded to. **Not only for achievements**: the loader could crash a game on starting |
| `source/video.cpp`, `.h` | the graphics FIFO keeps off it too; `ShowBlankScreen()` so that a crash can be read |
| `source/network/networkops.cpp` | looks for the computer once the network is up |
| `source/settings/CSettings.*`, `CGameSettings.*` | the settings, global and per game |
| `source/settings/menus/GlobalSettings.cpp`, `GameLoadSM.cpp` | where they are in the menus |
| `source/GUI/gui_gamelist.*`, `gui_gamecarousel.*`, `gui_gamegrid.cpp`, `GuiBannerGrid.cpp`, `source/menu/GameBrowseMenu.cpp` | RetroAchievements' title and "RA 12/76" in the four game lists |
| `source/GUI/gui_checkbox.cpp`, `gui_filebrowser.cpp`, `gui_searchbar.cpp` | three texts that were always black can be coloured by a theme |
| `source/StartUpProcess.cpp`, `.h` | the loading screen |
| `source/settings/menus/UpdateSM.cpp` | "Update USB Loader GX" says where this build comes from. It used to fetch the ordinary one over it |
| `source/prompts/PromptWindows.cpp` | the credits' title says that this is an unofficial build |
| `Makefile`, `makexml.sh`, `.gitignore`, `README.md`, `HBC/icon.png` | the new folder, this build's name, version and icon |

## New files

| file | what it is |
|---|---|
| `source/wiira/wiira.cpp`, `.h` | whether a game runs with achievements, the stub, the agent's memory, finding the computer |
| `source/wiira/disccheck.cpp` | which disc it is, and asking about it |
| `source/wiira/dischash.c`, `.h`, `wbfsread.h` | RetroAchievements' hash of a Wii disc |
| `source/wiira/ratitles.cpp`, `.h` | titles and counts for the game lists |
| `source/settings/menus/RetroAchievementsSM.*` | the RetroAchievements page in Settings |
| `data/binary/wiira_stub.bin`, `wiira_agent.bin` | the stub and the agent, built in the xeRAbora fork |
| `data/images/startup_bg.png`, `startup_art.png` | the loading screen |
| `theme-maker/` | makes those, the icon, our three themes and the README's pictures |
| `version-ra.txt` | this build's version |
| `HARDCORE.md` | hardcore mode: what is enforced and what is missing |
| `LICENSE` | the GPL's text |
| `docs/` | the README's pictures |

## Building

As USB Loader GX itself (devkitPPC). Nothing else is needed.
