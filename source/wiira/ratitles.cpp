/****************************************************************************
 * [RA] New file.
 *
 * RetroAchievements in the game list: see ratitles.h.
 *
 * "WBG1" to xerabora: version, batch, count, then per game its ID (8) and
 * two names for it (60 each). "WBP1" back: version, batch, state (0: it is
 * asking RetroAchievements, wait; 1: here; 2: xerabora has no Web API key;
 * 3: RetroAchievements did not answer), count, then per game with a set:
 * ID (8), number, unlocked, achievements, title (60).
 ***************************************************************************/
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <map>
#include <vector>
#include <ogcsys.h>
#include <ogc/lwp_watchdog.h>
#include <network.h>

#include "ratitles.h"
#include "wiira.h"
#include "settings/CSettings.h"
#include "settings/GameTitles.h"
#include "usbloader/GameList.h"
#include "network/networkops.h"
#include "gecko.h"

#define M_WBG1    0x57424731
#define M_WBP1    0x57425031
#define ADDR_LEN  8              /* IOS's sockaddr: see wiira.cpp */
#define NONBLOCK  4              /* IOS's SO_MSG_NONBLOCK */
#define ASK       128
#define ANSWER    80
#define PER_BATCH 10

struct RAGame { u32 got, total; std::string title; };
struct RAAsk { char id[8]; char name[2][60]; };

static std::map<std::string, RAGame> Games;      // main thread only
static std::map<std::string, RAGame> Incoming;   // the thread's, until it is done
static std::vector<RAAsk> Asking;
static char PC[16];
static lwp_t Thread = LWP_THREAD_NULL;
static volatile bool Stop = false, Done = false, Good = false;
static bool Loaded = false, Asked = false;

static bool IsWii(const struct discHdr *h)
{
	return h && (h->type == TYPE_GAME_WII_IMG || h->type == TYPE_GAME_WII_DISC);
}

static const RAGame *Find(const struct discHdr *header)
{
	if (!IsWii(header) || !Settings.RetroAchievements || Settings.RATitles == RATITLES_OFF)
		return NULL;
	std::map<std::string, RAGame>::const_iterator g = Games.find(std::string((const char *)header->id, 6));
	return g == Games.end() || g->second.total == 0 ? NULL : &g->second;
}

std::string RA_Name(const struct discHdr *header)
{
	const RAGame *g = Find(header);

	//! a title the user typed in stays
	if (g && Settings.RATitles == RATITLES_ALL && !g->title.empty() &&
		GameTitles.GetTitleType((const char *)header->id) != TITLETYPE_MANUAL_OVERRIDE)
		return g->title;
	return GameTitles.GetTitle(header);
}

std::string RA_Count(const struct discHdr *header)
{
	const RAGame *g = Find(header);
	char count[40];

	if (!g)
		return "";
	snprintf(count, sizeof(count), "RA %u/%u", (unsigned)g->got, (unsigned)g->total);
	return count;
}

std::string RA_Title(const struct discHdr *header, u32 longest)
{
	std::string name = RA_Name(header), count = RA_Count(header);

	if (count.empty())
		return name;
	count = "  (" + count + ")";
	if (longest > count.size() + 8 && name.size() + count.size() > longest)
	{
		u32 keep = longest - count.size() - 3;
		while (keep > 0 && ((u8)name[keep] & 0xC0) == 0x80)   // not in the middle of a letter (UTF-8)
			keep--;
		while (keep > 0 && name[keep - 1] == ' ')
			keep--;
		name = name.substr(0, keep) + "...";
	}
	return name + count;
}

static std::string FilePath()
{
	return std::string(Settings.ConfigPath) + "retroachievements.txt";
}

static void Load()
{
	char line[256], id[8];
	unsigned got, total;
	int at;
	FILE *f = fopen(FilePath().c_str(), "r");

	if (!f)
		return;
	while (fgets(line, sizeof(line), f))
	{
		line[strcspn(line, "\r\n")] = 0;
		at = 0;
		if (sscanf(line, "%6s %u %u %n", id, &got, &total, &at) == 3 && at > 0)
		{
			RAGame g = { got, total, line + at };
			Games[id] = g;
		}
	}
	fclose(f);
}

static void Save()
{
	FILE *f = fopen(FilePath().c_str(), "w");

	if (!f)
		return;
	for (std::map<std::string, RAGame>::const_iterator g = Games.begin(); g != Games.end(); ++g)
		fprintf(f, "%s %u %u %s\n", g->first.c_str(), (unsigned)g->second.got, (unsigned)g->second.total, g->second.title.c_str());
	fclose(f);
}

static u32 get32(const u8 *p) { return ((u32)p[0] << 24) | ((u32)p[1] << 16) | ((u32)p[2] << 8) | p[3]; }
static void put32(u8 *p, u32 v) { p[0] = v >> 24; p[1] = v >> 16; p[2] = v >> 8; p[3] = v; }

//! One batch: 1 when answered, 0 when not
static int AskBatch(s32 s, u32 batch, const RAAsk *games, u32 count)
{
	static u8 out[16 + PER_BATCH * ASK], in[1472];
	struct sockaddr_in to;
	int waited = 0, sent = 0, limit = 1500;

	memset(out, 0, sizeof(out));
	put32(out, M_WBG1);
	put32(out + 4, 1);
	put32(out + 8, batch);
	put32(out + 12, count);
	for (u32 i = 0; i < count; i++)
	{
		memcpy(out + 16 + i * ASK, games[i].id, 8);
		memcpy(out + 16 + i * ASK + 8, games[i].name, 120);
	}
	while (!Stop && waited < limit)
	{
		if (waited >= sent * 500)
		{
			memset(&to, 0, sizeof(to));
			to.sin_len = ADDR_LEN;
			to.sin_family = AF_INET;
			to.sin_port = htons(WIIRA_PORT);
			to.sin_addr.s_addr = inet_addr(PC);
			net_sendto(s, out, 16 + count * ASK, 0, (struct sockaddr *)&to, ADDR_LEN);
			sent++;
		}
		s32 n = net_recvfrom(s, in, sizeof(in), NONBLOCK, NULL, NULL);
		if (n >= 20 && get32(in) == M_WBP1 && get32(in + 8) == batch)
		{
			u32 state = get32(in + 12), have = get32(in + 16);

			if (state == 0)
			{
				limit = 20000;       // it is asking RetroAchievements
				sent = 1000;         // and will answer: no need to repeat
				continue;
			}
			if (state != 1)
			{
				gprintf("wiira: no titles: %s\n", state == 2 ? "xerabora has no Web API key" : "RetroAchievements did not answer");
				return 0;
			}
			for (u32 i = 0; i < have && 20 + (i + 1) * ANSWER <= (u32)n; i++)
			{
				u8 *a = in + 20 + i * ANSWER;
				a[ANSWER - 1] = 0;
				RAGame g = { get32(a + 12), get32(a + 16), (const char *)a + 20 };
				Incoming[std::string((const char *)a, 6)] = g;
			}
			return 1;
		}
		if (n > 0)
			continue;
		usleep(20 * 1000);
		waited += 20;
	}
	return 0;
}

static void *Ask(void *arg)
{
	s32 s = net_socket(AF_INET, SOCK_DGRAM, IPPROTO_IP);
	bool good = s >= 0;

	if (s >= 0)
	{
		struct sockaddr_in me;
		memset(&me, 0, sizeof(me));
		me.sin_family = AF_INET;
		net_bind(s, (struct sockaddr *)&me, sizeof(me));
		net_fcntl(s, F_SETFL, net_fcntl(s, F_GETFL, 0) | NONBLOCK);
		for (u32 at = 0, batch = (u32)gettime() << 8; at < Asking.size() && good; at += PER_BATCH, batch++)
		{
			u32 n = Asking.size() - at < PER_BATCH ? Asking.size() - at : PER_BATCH;
			good = AskBatch(s, batch, &Asking[at], n) == 1;
		}
		net_close(s);
	}
	Good = good && !Stop;
	Done = true;
	return NULL;
}

bool RA_Poll()
{
	if (!Settings.RetroAchievements || Settings.RATitles == RATITLES_OFF)
		return false;
	if (!Loaded)
	{
		Loaded = true;
		Load();
		return !Games.empty();
	}
	if (Thread != LWP_THREAD_NULL)
	{
		if (!Done)
			return false;
		LWP_JoinThread(Thread, NULL);
		Thread = LWP_THREAD_NULL;
		gprintf("wiira: %u of %u games have achievements%s\n", (unsigned)Incoming.size(), (unsigned)Asking.size(), Good ? "" : " (not all asked)");
		if (!Good)
			return false;
		bool changed = Incoming.size() != Games.size();
		for (std::map<std::string, RAGame>::const_iterator g = Incoming.begin(); g != Incoming.end() && !changed; ++g)
		{
			std::map<std::string, RAGame>::const_iterator o = Games.find(g->first);
			changed = o == Games.end() || o->second.got != g->second.got || o->second.total != g->second.total || o->second.title != g->second.title;
		}
		Games.swap(Incoming);
		Incoming.clear();
		if (changed)
			Save();
		return changed;
	}
	if (Asked || !IsNetworkInit() || !Wiira_Ready() || !Wiira_ValidIP(Settings.RAServerIP))
		return false;

	std::vector<struct discHdr> &all = gameList.GetFullGameList();
	Asking.clear();
	for (u32 i = 0; i < all.size(); i++)
	{
		if (!IsWii(&all[i]))
			continue;
		RAAsk a;
		memset(&a, 0, sizeof(a));
		memcpy(a.id, all[i].id, 6);
		snprintf(a.name[0], sizeof(a.name[0]), "%s", GameTitles.GetTitle((const char *)all[i].id, true));
		snprintf(a.name[1], sizeof(a.name[1]), "%s", all[i].title);
		Asking.push_back(a);
	}
	if (Asking.empty())
		return false;                // the list is not read yet, or has no Wii games
	Asked = true;
	strlcpy(PC, Settings.RAServerIP, sizeof(PC));
	Incoming.clear();
	Stop = Done = Good = false;
	if (LWP_CreateThread(&Thread, Ask, NULL, NULL, 32 * 1024, 30) < 0)
		Thread = LWP_THREAD_NULL;
	return false;
}

void RA_Refresh()
{
	Asked = false;
}

void RA_Stop()
{
	if (Thread == LWP_THREAD_NULL)
		return;
	Stop = true;
	LWP_JoinThread(Thread, NULL);
	Thread = LWP_THREAD_NULL;
}
