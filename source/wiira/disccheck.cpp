/****************************************************************************
 * [RA] New file.
 *
 * Which disc is this? The loader works out RetroAchievements' hash of the
 * game it is about to start and asks xerabora about it, so that xerabora
 * tracks the disc that runs, not the one it once saw under the same ID, and
 * so that the user hears before the game starts when it is a version that
 * RetroAchievements has no set for.
 *
 * "WBK1" to xerabora: version, the game's ID (8), the disc's revision, whether
 * the image holds all that is hashed, the hash (16), the disc's own title (64)
 * and the list's (64). "WBV1" back: version, ID (8), state, RetroAchievements'
 * number of the game, and a text (200): the versions it has a set for.
 * The states are the DISC_... below.
 ***************************************************************************/
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <map>
#include <string>
#include <ogcsys.h>
#include <network.h>

#include "wiira.h"
#include "dischash.h"
#include "usbloader/wbfs.h"
#include "libs/libwbfs/libwbfs.h"
#include "wbfsread.h"
#include "settings/CSettings.h"
#include "settings/GameTitles.h"
#include "prompts/PromptWindows.h"
#include "prompts/ProgressWindow.h"
#include "network/networkops.h"
#include "language/gettext.h"
#include "utils/MD5.h"
#include "gecko.h"

#define M_WBK1    0x57424B31
#define M_WBV1    0x57425631
#define ADDR_LEN  8              /* IOS's sockaddr: see wiira.cpp */
#define NONBLOCK  4              /* IOS's SO_MSG_NONBLOCK */

/* What xerabora says of a disc (WBV1). The user is asked about two of them. */
enum
{
	DISC_NO_ANSWER = -1,         // xerabora did not answer: nothing from it says this
	DISC_WAIT,                   // it is asking RetroAchievements: wait
	DISC_KNOWN,                  // the disc is one RetroAchievements knows
	DISC_TRIMMED,                // the same disc with parts left out
	DISC_OTHER_VERSION,          // there is a set, for other versions: the user is asked
	DISC_NO_SET,                 // no set for this game
	DISC_NOT_ASKED,              // RetroAchievements could not be asked
	DISC_UNKNOWN_COPY,           // the right version, not a copy it knows: the user is asked
};

/* A hash worked out before, and whether the image held all that is hashed. */
struct Known { u8 hash[16]; int whole; };
static std::map<std::string, Known> Hashes;     // by the image's mark
static bool Loaded = false;

static u32 get32(const u8 *p) { return ((u32)p[0] << 24) | ((u32)p[1] << 16) | ((u32)p[2] << 8) | p[3]; }
static void put32(u8 *p, u32 v) { p[0] = v >> 24; p[1] = v >> 16; p[2] = v >> 8; p[3] = v; }

static std::string FilePath()
{
	return std::string(Settings.ConfigPath) + "retroachievements-discs.txt";
}

static void Load()
{
	char line[128], mark[40], hash[40];
	int whole;
	FILE *f = fopen(FilePath().c_str(), "r");

	Loaded = true;
	if (!f)
		return;
	while (fgets(line, sizeof(line), f))
		if (sscanf(line, "%32s %32s %d", mark, hash, &whole) == 3 && strlen(mark) == 32 && strlen(hash) == 32)
		{
			Known k;
			StringToMD5(hash, k.hash);
			k.whole = whole;
			Hashes[mark] = k;
		}
	fclose(f);
}

static int Progress(u32 done, u32 total)
{
	ShowProgress(done, total);
	return 0;
}

/* The hash of a game on the drive, read once and remembered. */
static bool HashOf(struct discHdr *header, Known &k)
{
	u8 mark[16];
	char name[40];
	wbfs_disc_t *disc = WBFS_OpenDisc(header->id);
	bool ok;

	if (!disc)
		return false;
	if (!Loaded)
		Load();
	ok = DiscHash_Mark(WbfsRead, disc, mark) != 0;
	if (ok)
	{
		MD5ToString(mark, name);
		std::map<std::string, Known>::const_iterator h = Hashes.find(name);
		if (h != Hashes.end())
			k = h->second;
		else
		{
			StartProgress(tr( "Checking the disc for RetroAchievements" ), tr( "Only the first time for each game" ), NULL, false, false);
			ok = DiscHash_Full(WbfsRead, disc, k.hash, &k.whole, Progress) != 0;
			ProgressStop();
			if (ok)
			{
				char hash[40];
				FILE *f = fopen(FilePath().c_str(), "a");

				Hashes[name] = k;
				MD5ToString(k.hash, hash);
				if (f)
				{
					fprintf(f, "%s %s %d %.6s\n", name, hash, k.whole, (const char *)header->id);
					fclose(f);
				}
			}
		}
	}
	WBFS_CloseDisc(disc);
	return ok;
}

/* Asks xerabora. Returns a DISC_... state. */
static int AskPC(const struct discHdr *header, const Known &k, char *text, int max)
{
	static u8 out[180], in[512];
	struct sockaddr_in me, to;
	int waited = 0, sent = 0, limit = 1500, state = DISC_NO_ANSWER;
	bool said = false;
	s32 s = net_socket(AF_INET, SOCK_DGRAM, IPPROTO_IP);

	if (s < 0)
		return DISC_NO_ANSWER;
	memset(&me, 0, sizeof(me));
	me.sin_family = AF_INET;
	net_bind(s, (struct sockaddr *)&me, sizeof(me));
	net_fcntl(s, F_SETFL, net_fcntl(s, F_GETFL, 0) | NONBLOCK);

	memset(out, 0, sizeof(out));
	put32(out, M_WBK1);
	put32(out + 4, 1);
	memcpy(out + 8, header->id, 6);
	put32(out + 16, header->disc_ver);
	put32(out + 20, k.whole);
	memcpy(out + 24, k.hash, 16);
	snprintf((char *)out + 40, 64, "%.63s", header->title);
	snprintf((char *)out + 104, 64, "%s", GameTitles.GetTitle((const char *)header->id, true));
	while (waited < limit)
	{
		if (waited >= sent * 500)
		{
			memset(&to, 0, sizeof(to));
			to.sin_len = ADDR_LEN;
			to.sin_family = AF_INET;
			to.sin_port = htons(WIIRA_PORT);
			to.sin_addr.s_addr = inet_addr(Settings.RAServerIP);
			net_sendto(s, out, 168, 0, (struct sockaddr *)&to, ADDR_LEN);
			sent++;
		}
		s32 n = net_recvfrom(s, in, sizeof(in) - 1, NONBLOCK, NULL, NULL);
		if (n >= 28 && get32(in) == M_WBV1 && memcmp(in + 8, header->id, 6) == 0)
		{
			if (get32(in + 16) == DISC_WAIT)
			{
				limit = 15000;       // it is asking RetroAchievements, and will answer
				sent = 1000;
				if (!said)
					StartProgress(tr( "Asking RetroAchievements about this disc" ), tr( "Please wait..." ), NULL, false, false);
				said = true;
				continue;
			}
			state = get32(in + 16);
			in[n] = 0;
			snprintf(text, max, "%s", (const char *)in + 24);
			break;
		}
		if (n > 0)
			continue;
		usleep(20 * 1000);
		waited += 20;
	}
	if (said)
		ProgressStop();
	net_close(s);
	return state;
}

bool Wiira_CheckDisc(struct discHdr *header)
{
	char versions[200], msg[480];
	Known k;
	int state;

	/* Only images: for a disc in the drive xerabora goes by its ID. */
	if (!Wiira_ForGame(header) || header->type != TYPE_GAME_WII_IMG || !IsNetworkInit())
		return true;
	if (!HashOf(header, k))
	{
		gprintf("wiira: this disc could not be hashed\n");
		return true;
	}
	versions[0] = 0;
	state = AskPC(header, k, versions, sizeof(versions));
	gprintf("wiira: the disc is %s, xerabora says %d\n", k.whole ? "whole" : "not whole", state);
	if (state != DISC_OTHER_VERSION && state != DISC_UNKNOWN_COPY)
		return true;
	snprintf(msg, sizeof(msg), "%s\n\n%s %s", state == DISC_OTHER_VERSION ?
		tr( "RetroAchievements has a set for this game, but not for this version of the disc. Nothing will unlock." ) :
		tr( "RetroAchievements does not know this copy of the game: it may be modified, or not a good copy. Nothing will unlock." ),
		tr( "It supports:" ), versions);
	return WindowPrompt(tr( "RetroAchievements" ), msg, tr( "Start anyway" ), tr( "Cancel" )) == 1;
}
