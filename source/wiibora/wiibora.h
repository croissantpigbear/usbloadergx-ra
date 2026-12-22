/****************************************************************************
 * Wiibora: RetroAchievements for Wii games, through a PC on the network
 * running xerabora (https://github.com/croissantpigbear/wiibora).
 *
 * Built into the loader: the stub that brings in the achievement agent
 * goes into the game's code list with the PC's address in it, and the
 * 64 KB the agent lives in (the top of the game's MEM2 arena) is kept
 * from the game. Without this fork both were done with a .gct per game
 * and a gameconfig.txt poke on the SD card.
 ***************************************************************************/
#ifndef WIIBORA_H_
#define WIIBORA_H_

#include <gctypes.h>
#include "usbloader/disc.h"

#ifdef __cplusplus
extern "C" {
#endif

#define WIIBORA_PORT 46464

/* Whether a game is to run with Wiibora: on (its own setting, else the
   global one), a Wii disc game, with the PC's address set and no Gecko
   debugger, which takes the code list room. Cheats and gameconfig.txt
   are left out then: the stub fills the code list, and an achievement
   run is not the place for cheats. */
bool Wiibora_ForGame(const struct discHdr *header);

/* Whether an address is a dotted IPv4 address (a.b.c.d). */
bool Wiibora_ValidIP(const char *ip);

/* The stub as a code-list entry, with the PC's address in it: a C0
   code and its 80 bytes of state. Writes at most max bytes to out and
   returns how many, 0 when it cannot (no address, or no room). */
u32 Wiibora_StubCode(const char *ip, u8 *out, u32 max);

/* Keeps the agent's 64 KB from the game: lowers the MEM2 arena's end
   from 0x935E0000 to 0x935D0000 (gameconfig.txt's pokeifequal did the
   same), and in games that have that address in their own code, there
   too. Call once the game's main.dol is in memory. */
void Wiibora_ReserveMemory(const u8 *gameid);

/* Asks the network where xerabora is: the last address, a broadcast,
   then address by address around the last one and on the Wii's own
   network; with everywhere, the usual home networks too, for a Wii
   behind a hotspot that routes. Needs the network up. Fills ip (16
   bytes) and name (the PC's name, 36 bytes) and returns 1 when it
   answered, else 0. */
int Wiibora_FindPC(char *ip, char *name, bool everywhere);

/* Why the last Wiibora_FindPC found nothing, for the user. */
extern char Wiibora_FindReport[160];

/* Called by the network thread once the network is up: when "find it
   at start-up" is on, looks for the PC again and remembers a new
   address (its address may change with DHCP). */
void Wiibora_NetworkUp(void);

/* That look is over (or not wanted): the address is as good as it gets. */
bool Wiibora_Ready(void);

#ifdef __cplusplus
}
#endif

#endif
