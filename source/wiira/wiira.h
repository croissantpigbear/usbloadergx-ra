/****************************************************************************
 * [RA] New file.
 *
 * wiira: RetroAchievements for Wii games, through a PC on the network
 * running xeRAbora (https://github.com/croissantpigbear/xerabora).
 *
 * Built into the loader: the stub that brings in the achievement agent
 * goes into the game's code list with the PC's address in it, and the
 * 64 KB the agent lives in (the top of the game's MEM2 arena) is kept
 * from the game. Without this fork both were done with a .gct per game
 * and a gameconfig.txt poke on the SD card.
 *
 * "wiira" is this project's first name and stays in the code (wiira/,
 * Wiira_...). RA_... is what the game list uses (ratitles.h). What the user
 * sees says RetroAchievements and xeRAbora.
 ***************************************************************************/
#ifndef WIIRA_H_
#define WIIRA_H_

#include <gctypes.h>
#include "usbloader/disc.h"

#ifdef __cplusplus
extern "C" {
#endif

#define WIIRA_PORT 46464

/* Whether a game is to run with wiira: on (its own setting, else the
   global one), a Wii disc game, with the PC's address set and no Gecko
   debugger, which takes the code list room. Cheats and gameconfig.txt
   are left out then: the stub fills the code list, and an achievement
   run is not the place for cheats. */
bool Wiira_ForGame(const struct discHdr *header);

/* The mods a game is not to have with wiira, whatever its settings say:
   a program from the SD card in place of the disc's, a .wip patch file, a
   private server (it patches the game, some with code from the network),
   and 50 Hz for a disc made for 60, which is slow motion. With cheats and
   gameconfig.txt that is everything the loader can change in how a game
   plays. What only changes the picture, language or rumble stays. See
   HARDCORE.md. */

/* What a game's settings ask for that is left out, for the user: a line
   each into out ("" when nothing is). Returns how many. */
int Wiira_LeftOut(const struct discHdr *header, char *out, int max);

/* The video mode to use: the one asked for, or PAL60 when that would run
   a 60 Hz disc at 50. */
u8 Wiira_VideoMode(const struct discHdr *header, u8 asked);

/* Before a game starts: works out which disc it is (once: about as long as
   reading 32 MB), tells xerabora, and asks the user when RetroAchievements
   has no set for this version. False when the user cancels. */
bool Wiira_CheckDisc(struct discHdr *header);

/* Whether an address is a dotted IPv4 address (a.b.c.d). */
bool Wiira_ValidIP(const char *ip);

/* The stub as a code-list entry, with the PC's address in it: a C0
   code and its 80 bytes of state. Writes at most max bytes to out and
   returns how many, 0 when it cannot (no address, or no room). */
u32 Wiira_StubCode(const char *ip, u8 *out, u32 max);

/* Keeps the agent's 64 KB from the game: lowers the MEM2 arena's end
   from 0x935E0000 to 0x935D0000 (gameconfig.txt's pokeifequal did the
   same), and in games that have that address in their own code, there
   too. Puts the achievement agent there. Call once the game's main.dol
   is in memory. */
void Wiira_ReserveMemory(const u8 *gameid);

/* Asks the network where xerabora is: the last address, a broadcast,
   then address by address around the last one and on the Wii's own
   network; with everywhere, the usual home networks too, for a Wii
   behind a hotspot that routes. Needs the network up. Fills ip (16
   bytes) and name (the PC's name, 36 bytes) and returns 1 when it
   answered, else 0. */
int Wiira_FindPC(char *ip, char *name, bool everywhere);

/* Why the last Wiira_FindPC found nothing, for the user. */
extern char Wiira_FindReport[160];

/* Called by the network thread once the network is up: when "find it
   at start-up" is on, looks for the PC again and remembers a new
   address (its address may change with DHCP). */
void Wiira_NetworkUp(void);

/* That look is over (or not wanted): the address is as good as it gets. */
bool Wiira_Ready(void);

#ifdef __cplusplus
}
#endif

#endif
