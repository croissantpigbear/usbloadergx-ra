# USB Loader GX RA and RetroAchievements' hardcore rules

**Hardcore is not available here. Every unlock is softcore ("casual").** This
file says what the loader does already so that a game runs unmodified, and what
is still missing before anyone could ask RetroAchievements to approve it. The
rules are at
<https://docs.retroachievements.org/general/hardcore-compliance-requirements>
(read on 22 December 2026).

## What is enforced now

With RetroAchievements on for a game, whatever its settings say:

| Can change how a game plays | With RetroAchievements on |
|---|---|
| Ocarina cheats (`.gct`) | not loaded |
| `gameconfig.txt` (memory pokes) | not loaded |
| `.wip` patch files | not loaded |
| A program (`.dol`) from the SD card in place of the disc's | not used; another program on the disc itself can be |
| Private servers (Wiimmfi and others: they patch the game, some with code from the network) | off |
| The Gecko debugger | the other way round: with it on, the game has no achievements |
| 50 Hz for a disc made for 60 Hz (slow motion) | 60 Hz is used |

The user is told before the game starts when one of the last kinds was set
(`Wiira_LeftOut`). It is always so, not a mode: nothing can be switched while
a game runs. A Wii has no save states, rewind, fast forward or frame advance.

Left alone, as they do not change how a game plays: video mode, width,
deflicker, aspect ratio and the 480p fix; language and country; rumble and the
Wii Remote's speaker; IOS choice and reload block; Return To; saves on
emulated NAND; the loader's own fixes that let certain games start.

The loader itself puts in the code handler, the stub, the end of MEM2 lowered
by 64 KB, and the achievement agent. The agent reads the game's memory; it has
no command to write to it (but see 2 below).

## What is missing

1. **Which disc runs.** Mostly done. Before a game on the drive starts, the
   loader works out RetroAchievements' hash of it and tells xeRAbora, which goes
   by that and not by the game's ID; a changed copy is not taken for the real one.
   The hash is remembered in `retroachievements-discs.txt`, by a quick look at the
   image: in hardcore it has to be worked out every time. An image with parts
   left out (a WBFS without the update partition) is taken for the disc of its
   region and revision: hardcore has to refuse it. A disc in the drive is not
   hashed. And the message is plain UDP: see 3.
2. **Which agent runs.** Half done. The loader puts its own copy of the agent in
   memory and the stub runs that one, from the loader's entry, when xeRAbora has
   the same version. With another version the PC's is still loaded, checked by a
   sum only: in hardcore the stub must refuse that. And the agent calls the
   game's function at the address the PC names; it must find that itself.
3. **Proof.** Nothing tells xeRAbora that this loader, with these rules, started
   the game. The PS2 has this (a keyed proof from official builds, whose key is
   hacan359's); the Wii needs its own, and an open-source build cannot hold a
   secret, so it needs his agreement on how.
4. **From the start of the game.** xeRAbora can be started, or restarted, in the
   middle of a game. Going to hardcore then is not allowed: it could count
   only when xeRAbora was there from the game's start.
5. **Unlocks while the PC is away.** Hardcore clients keep them and send them
   later. Here the PC does the evaluating, so what happens while it is away is
   missed.
6. **xeRAbora's tools.** `--watch-ach` and `--wii-watch` show the game's memory:
   they must be off in hardcore.
7. **The mode on screen** when a game starts: xeRAbora's page shows it, the TV
   does not.
8. **Approval.** By message to RAdmin on the site. The program, and any new fork
   of one, must have been publicly available for six months, and needs a
   User-Agent of its own. The rules say nothing about real consoles: that has
   to be asked. Until then hardcore stays hidden.
