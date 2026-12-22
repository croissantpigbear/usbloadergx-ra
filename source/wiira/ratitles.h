/****************************************************************************
 * [RA] New file.
 *
 * RetroAchievements in the game list: each Wii game's title there and how
 * many achievements the player has, from xerabora on the PC. Kept in
 * retroachievements.txt beside the loader, so the list has them before
 * (and without) the PC answering.
 ***************************************************************************/
#ifndef RATITLES_H_
#define RATITLES_H_

#include <string>
#include "usbloader/disc.h"

enum { RATITLES_OFF, RATITLES_PROGRESS, RATITLES_ALL, RATITLES_MAX };

//! The title to show for a game: its own (GameTitles), or RetroAchievements'.
//! For showing only.
std::string RA_Name(const struct discHdr *header);

//! "RA 12/150", or "" when the game has no set
std::string RA_Count(const struct discHdr *header);

//! Both in one, "Title  (RA 12/150)". With longest (bytes) a title too long
//! for it is cut, not the count.
std::string RA_Title(const struct discHdr *header, u32 longest = 0);

//! From the game list's loop, on the main thread. Asks the PC once the
//! network is up, in a thread of its own. True when what is shown changed.
bool RA_Poll();

//! Ask again at the next RA_Poll()
void RA_Refresh();

//! Ends the thread; before the network goes down
void RA_Stop();

#endif
