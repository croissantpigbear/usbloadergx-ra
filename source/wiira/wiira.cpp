/****************************************************************************
 * [RA] New file.
 *
 * wiira built into USB Loader GX: see wiira.h. In this order:
 *
 *   whether a game runs with achievements, and what is left out then
 *   the stub, as a code list entry
 *   the memory for the achievement agent, and the agent in it
 *   finding the PC on the network
 ***************************************************************************/
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <ogcsys.h>
#include <network.h>

#include "wiira.h"
#include "wiira_stub_bin.h"
#include "wiira_agent_bin.h"
#include "settings/CSettings.h"
#include "settings/CGameSettings.h"
#include "settings/SettingsEnums.h"
#include "language/gettext.h"
#include "video.h"
#include "patches/wip.h"
#include "gecko.h"

#define MEM2_HI      ((volatile u32 *)0x80003128)
#define ARENA_END    0x935E0000
#define ARENA_WIIRA  0x935D0000
#define AGENT_HEAD   (ARENA_WIIRA + 0x0FC0)   /* R_OWN in xerabora's wii/wiira.h */
#define AGENT_AT     (ARENA_WIIRA + 0x1000)   /* R_AGENT: it is linked for this address */
#define AGENT_MAX    0x2000
#define MSG_DONTWAIT_IOS 4       /* IOS's SO_MSG_NONBLOCK */
#define STUB_STATE   80          /* the stub's variables, after its code */
#define M_WBQ1       0x57425131  /* "is xerabora there?": the magic and a version, 1 */
#define M_WBR1       0x57425231  /* "here": the PC's name at 12 (36 bytes), its address at 48 */

/* ---- Whether a game runs with achievements, and what is left out then ---- */

bool Wiira_ForGame(const struct discHdr *header)
{
	GameCFG *cfg = GameSettings.GetGameCFG(header->id);
	short on = cfg->retroachievements == INHERIT ? Settings.RetroAchievements : cfg->retroachievements;
	short debugger = cfg->WiirdDebugger == INHERIT ? Settings.WiirdDebugger : cfg->WiirdDebugger;

	return on && !debugger && header->tid == 0 && Wiira_ValidIP(Settings.RAServerIP) &&
		(header->type == TYPE_GAME_WII_IMG || header->type == TYPE_GAME_WII_DISC);
}

u8 Wiira_VideoMode(const struct discHdr *header, u8 asked)
{
	/* the regions Disc_SelectVMode() takes for NTSC: made for 60 Hz only */
	if (!header->id[3] || !strchr("EJKNQT", header->id[3]))
		return asked;
	if (asked == VIDEO_MODE_PAL50)
		return VIDEO_MODE_PAL60;
	/* "system default" is 50 Hz on a PAL Wii without 60 Hz or 480p on */
	if (asked == VIDEO_MODE_SYSDEFAULT && CONF_GetVideo() == CONF_VIDEO_PAL && CONF_GetEuRGB60() <= 0 &&
		!(CONF_GetProgressiveScan() > 0 && VIDEO_HaveComponentCable()))
		return VIDEO_MODE_PAL60;
	return asked;
}

int Wiira_LeftOut(const struct discHdr *header, char *out, int max)
{
	GameCFG *cfg = GameSettings.GetGameCFG(header->id);
	u8 server = cfg->PrivateServer == INHERIT ? Settings.PrivateServer : cfg->PrivateServer;
	u8 video = cfg->video == INHERIT ? Settings.videomode : cfg->video;
	const char *what[4];
	int n = 0, at = 0;

	out[0] = 0;
	if (!Wiira_ForGame(header))
		return 0;
	if (cfg->loadalternatedol == ALT_DOL_FROM_SD_USB)
		what[n++] = tr( "the program (.dol) from the SD card" );
	if (has_wip_code(header->id))
		what[n++] = tr( "the .wip patch file" );
	if (server != PRIVSERV_OFF)
		what[n++] = tr( "the private server" );
	if (Wiira_VideoMode(header, video) != video)
		what[n++] = tr( "50 Hz (60 Hz is used: this disc is made for it)" );
	for (int i = 0; i < n && at < max; i++)
		at += snprintf(out + at, max - at, "%s%s", i ? "\n" : "", what[i]);
	return n;
}

bool Wiira_ValidIP(const char *ip)
{
	unsigned a, b, c, d;
	char tail;

	if (!ip || sscanf(ip, "%u.%u.%u.%u%c", &a, &b, &c, &d, &tail) != 4)
		return false;
	return a > 0 && a < 224 && b < 256 && c < 256 && d > 0 && d < 255;
}

/* ---- The stub, as a code list entry ---- */

u32 Wiira_StubCode(const char *ip, u8 *out, u32 max)
{
	unsigned a, b, c, d;
	u32 body = wiira_stub_bin_size + STUB_STATE, at = 0, i;
	const u8 *src = wiira_stub_bin;

	if (!Wiira_ValidIP(ip) || sscanf(ip, "%u.%u.%u.%u", &a, &b, &c, &d) != 4)
		return 0;
	body = (body + 7) & ~7u;
	if (8 + body > max)
		return 0;

	/* C0000000 lines, then the code: the code handler runs it every frame */
	out[0] = 0xC0; out[1] = out[2] = out[3] = 0;
	out[4] = (u8)((body / 8) >> 24); out[5] = (u8)((body / 8) >> 16);
	out[6] = (u8)((body / 8) >> 8); out[7] = (u8)(body / 8);
	memset(out + 8, 0, body);
	memcpy(out + 8, src, wiira_stub_bin_size);

	/* "WBCF", the PC's address (network order), its port */
	for (i = 0; i + 12 <= wiira_stub_bin_size; i += 4)
		if (memcmp(src + i, "WBCF", 4) == 0)
			break;
	if (i + 12 > wiira_stub_bin_size)
		return 0;
	at = 8 + i;
	out[at + 4] = (u8)a; out[at + 5] = (u8)b; out[at + 6] = (u8)c; out[at + 7] = (u8)d;
	out[at + 8] = 0; out[at + 9] = 0;
	out[at + 10] = (u8)(WIIRA_PORT >> 8); out[at + 11] = (u8)WIIRA_PORT;
	return 8 + body;
}

/* ---- The memory for the achievement agent, and the agent in it ---- */

/* Games that take no notice of the MEM2 arena's end and have their own,
   0x935E0000, in their code. They would use the agent's 64 KB as theirs. */
static const struct { char id[4]; char region; u32 func, len; } FixedEnd[] =
{
	/* Xenoblade Chronicles, mtl::MemManager::initialize: makes its MEM2
	   pool from the arena's start up to MEM2_REGION_END (names and
	   addresses from the github.com/xbret/xenoblade decompilation) */
	{ "SX4", 'E', 0x804366B0, 0x2C8 },
	{ "SX4", 'P', 0x804366B0, 0x2C8 },
	{ "SX4", 'J', 0x80433D18, 0x2C8 },
};

/* lis rX,0x935E to lis rX,0x935D in len bytes at code. How many. */
static int LowerFixedEnd(u32 *code, u32 len)
{
	int n = 0;

	for (u32 i = 0; i < len / 4; i++)
		if ((code[i] & 0xFC1FFFFF) == (0x3C000000 | (ARENA_END >> 16)))
		{
			code[i] = (code[i] & 0xFFFF0000) | (ARENA_WIIRA >> 16);
			n++;
		}
	return n;
}

/* Puts the loader's own copy of the achievement agent in the memory kept
   for it, with the head the stub looks for. The stub runs this one when
   the PC has the same, and takes the PC's only when it has another version
   or this did not last until the game ran. */
static void PlaceAgent(void)
{
	const u32 size = wiira_agent_bin_size - 4;   /* the entry's offset, then the agent */
	u32 *head = (u32 *)AGENT_HEAD, *code = (u32 *)AGENT_AT;
	u32 sum = 0;

	if (size > AGENT_MAX || (size & 3))
		return;
	memcpy(code, wiira_agent_bin + 4, size);
	for (u32 i = 0; i < size / 4; i++)
		sum += code[i];
	head[0] = 0x57424131;                        /* "WBA1", as from the PC */
	head[1] = size;
	head[2] = 0;
	head[3] = size;
	head[4] = sum;
	memcpy(&head[5], wiira_agent_bin, 4);
	DCFlushRange((void *)AGENT_HEAD, AGENT_AT + size - AGENT_HEAD);
	ICInvalidateRange(code, size);
	gprintf("wiira: the agent is in place, %u bytes\n", size);
}

void Wiira_ReserveMemory(const u8 *gameid)
{
	/* already lowered: a gameconfig.txt from an old SD card setup did it.
	   The game's own end still has to be changed then: leaving that out
	   is what froze Xenoblade. */
	if (*MEM2_HI != ARENA_END && *MEM2_HI != ARENA_WIIRA)
	{
		gprintf("wiira: MEM2 arena ends at %08X, not %08X: left alone\n", *MEM2_HI, ARENA_END);
		return;
	}
	for (u32 i = 0; i < sizeof(FixedEnd) / sizeof(FixedEnd[0]); i++)
	{
		if (memcmp(gameid, FixedEnd[i].id, 3) != 0 || gameid[3] != (u8)FixedEnd[i].region)
			continue;
		int n = LowerFixedEnd((u32 *)FixedEnd[i].func, FixedEnd[i].len);
		DCFlushRange((void *)FixedEnd[i].func, FixedEnd[i].len);
		ICInvalidateRange((void *)FixedEnd[i].func, FixedEnd[i].len);
		gprintf("wiira: %.4s has its own end of MEM2: %d instructions changed\n", (const char *)gameid, n);
		if (n == 0)
		{
			/* the stub finds no memory kept for it and does nothing: the game runs */
			*MEM2_HI = ARENA_END;
			DCFlushRange((void *)MEM2_HI, 4);
			return;
		}
	}
	*MEM2_HI = ARENA_WIIRA;
	DCFlushRange((void *)MEM2_HI, 4);
	gprintf("wiira: MEM2 arena ends at %08X\n", ARENA_WIIRA);
	PlaceAgent();
}

/* ---- Finding the PC on the network ---- */

static void put32(u8 *p, u32 v)
{
	p[0] = (u8)(v >> 24); p[1] = (u8)(v >> 16); p[2] = (u8)(v >> 8); p[3] = (u8)v;
}

static u32 get32(const u8 *p)
{
	return ((u32)p[0] << 24) | ((u32)p[1] << 16) | ((u32)p[2] << 8) | p[3];
}

char Wiira_FindReport[160];

/* IOS takes an 8-byte address (length, family, port, address) and turns
   away the 16 of a sockaddr_in. libogc puts that right for bind and
   connect but not for sendto and recvfrom. */
#define IOS_ADDR_LEN 8

struct find
{
	s32 sock;
	int ok, bad, err;            /* asks sent, not sent, and IOS's last error */
	int heard, rx_err;           /* packets that came in, and the last error reading */
	bool no_from;                /* read without asking who sent it */
	char *ip, *name;
};

static void ask(struct find *f, u32 addr)
{
	struct sockaddr_in to;
	u8 q[8];
	int tries;
	s32 r = -1;

	put32(q, M_WBQ1);
	put32(q + 4, 1);
	for (tries = 0; tries < 3; tries++)
	{
		memset(&to, 0, sizeof(to));
		to.sin_len = IOS_ADDR_LEN;
		to.sin_family = AF_INET;
		to.sin_port = htons(WIIRA_PORT);
		to.sin_addr.s_addr = addr;
		r = net_sendto(f->sock, q, sizeof(q), 0, (struct sockaddr *)&to, IOS_ADDR_LEN);
		if (r >= 0)
		{
			f->ok++;
			return;
		}
		usleep(2000);            /* its buffers may be full: a moment */
	}
	f->bad++;
	f->err = r;
}

/* Reads what has come in for wait_ms at least; 1 when xerabora answered. */
static int answered(struct find *f, int wait_ms)
{
	struct sockaddr_in from;
	socklen_t len;
	u8 r[64];
	s32 n;

	for (;;)
	{
		memset(&from, 0, sizeof(from));
		len = IOS_ADDR_LEN;
		if (f->no_from)
			n = net_recvfrom(f->sock, r, sizeof(r), MSG_DONTWAIT_IOS, NULL, NULL);
		else
			n = net_recvfrom(f->sock, r, sizeof(r), MSG_DONTWAIT_IOS, (struct sockaddr *)&from, &len);
		if (n < 0 && n != -EAGAIN)
		{
			/* the achievement agent never asks who a packet is from, and
			   its way is known to work: xerabora also says its address */
			f->rx_err = n;
			f->no_from = !f->no_from;
		}
		if (n > 0)
			f->heard++;
		if (n >= 48 && get32(r) == M_WBR1)
		{
			struct in_addr a = from.sin_addr;

			if ((f->no_from || a.s_addr == 0) && n >= 52)
				memcpy(&a.s_addr, r + 48, 4);
			if (a.s_addr != 0)
			{
				strlcpy(f->ip, inet_ntoa(a), 16);
				r[47] = 0;
				strlcpy(f->name, (const char *)r + 12, 36);
				return 1;
			}
		}
		if (n > 0)
			continue;
		if (wait_ms <= 0)
			return 0;
		usleep(10 * 1000);
		wait_ms -= 10;
	}
}

/* Asks every address of a /24 (host order, x.y.z.0). */
static int ask_net(struct find *f, u32 net, u32 mine)
{
	u32 h;

	for (h = 1; h < 255; h++)
	{
		if ((net | h) != mine)
			ask(f, htonl(net | h));
		usleep(1500);            /* a small hotspot drops a burst */
		if ((h & 7) == 0 && answered(f, 0))
			return 1;
	}
	return answered(f, 400);
}

#define NET(a, b, c) (((u32)(a) << 24) | ((u32)(b) << 16) | ((u32)(c) << 8))

int Wiira_FindPC(char *ip, char *name, bool everywhere)
{
	/* The PC need not be on the Wii's own network: behind a hotspot that
	   routes (a Pico, a phone, a travel router) the Wii has an address
	   the PC never sees, broadcasts stay on the hotspot, and the PC is on
	   the home network past it. These are the usual home networks. */
	static const u32 homes[] = {
		NET(192, 168, 1), NET(192, 168, 0), NET(192, 168, 2), NET(10, 0, 0),
		NET(192, 168, 86), NET(192, 168, 68), NET(192, 168, 50), NET(192, 168, 178),
		NET(192, 168, 100), NET(192, 168, 8), NET(10, 0, 1), NET(192, 168, 88),
	};
	u32 nets[2 + sizeof(homes) / sizeof(homes[0])];
	struct find f;
	struct sockaddr_in me;
	struct in_addr a;
	s32 one = 1;
	u32 mine, saved = 0;
	unsigned count = 0, i, k;
	int found = 0;

	Wiira_FindReport[0] = 0;
	mine = ntohl(net_gethostip());
	if (mine == 0)
	{
		snprintf(Wiira_FindReport, sizeof(Wiira_FindReport), "the Wii has no address yet");
		return 0;
	}
	memset(&f, 0, sizeof(f));
	f.ip = ip;
	f.name = name;
	f.sock = net_socket(AF_INET, SOCK_DGRAM, IPPROTO_IP);
	if (f.sock < 0)
	{
		snprintf(Wiira_FindReport, sizeof(Wiira_FindReport), "no socket (%d)", (int)f.sock);
		return 0;
	}
	memset(&me, 0, sizeof(me));
	me.sin_family = AF_INET;
	me.sin_addr.s_addr = INADDR_ANY;
	net_bind(f.sock, (struct sockaddr *)&me, sizeof(me));
	net_setsockopt(f.sock, SOL_SOCKET, SO_BROADCAST, &one, sizeof(one));
	net_fcntl(f.sock, F_SETFL, net_fcntl(f.sock, F_GETFL, 0) | MSG_DONTWAIT_IOS);   /* IOS's O_NONBLOCK is 4 too */

	/* where it was last time, twice */
	if (Wiira_ValidIP(Settings.RAServerIP))
	{
		saved = ntohl(inet_addr(Settings.RAServerIP));
		for (i = 0; i < 2 && !found; i++)
		{
			ask(&f, htonl(saved));
			found = answered(&f, 300);
		}
	}
	/* the Wii's own network, by broadcast */
	if (!found)
	{
		ask(&f, INADDR_BROADCAST);
		ask(&f, htonl((mine & 0xFFFFFF00) | 255));
		found = answered(&f, 300);
	}
	/* then address by address: around the last one, the usual home
	   networks, and the Wii's own. Its own last when it is not a usual
	   one: every address there that nobody has leaves IOS waiting for it
	   with the packet kept. The likeliest are asked twice. */
	if (saved)
		nets[count++] = saved & 0xFFFFFF00;
	for (i = 0; everywhere && i < sizeof(homes) / sizeof(homes[0]); i++)
		nets[count++] = homes[i];
	nets[count++] = mine & 0xFFFFFF00;
	for (i = 0; i < count && !found; i++)
	{
		for (k = 0; k < i && nets[k] != nets[i]; k++)
			;
		if (k == i)
			found = ask_net(&f, nets[i], mine);
	}
	for (i = 0; i < 2 && everywhere && !found; i++)
		found = ask_net(&f, homes[i], mine);
	net_close(f.sock);
	if (found)
	{
		gprintf("wiira: xerabora is at %s (%s)\n", ip, name);
		return 1;
	}
	a.s_addr = htonl(mine);
	snprintf(Wiira_FindReport, sizeof(Wiira_FindReport), "Wii at %s, saved PC %s; %d asked, %d not sent (%d), %d heard, read error %d",
		inet_ntoa(a), saved ? Settings.RAServerIP : "none", f.ok, f.bad, f.err, f.heard, f.rx_err);
	gprintf("wiira: no answer from xerabora (%s)\n", Wiira_FindReport);
	return 0;
}

static volatile bool Ready = false;

bool Wiira_Ready(void)
{
	return Ready || !Settings.RAFindServer;
}

void Wiira_NetworkUp(void)
{
	static bool done = false;
	char ip[16], name[36];

	if (done || !Settings.RetroAchievements || !Settings.RAFindServer)
		return;
	done = true;
	if (Wiira_FindPC(ip, name, false) && strcmp(ip, Settings.RAServerIP) != 0)
	{
		strlcpy(Settings.RAServerIP, ip, sizeof(Settings.RAServerIP));
		strlcpy(Settings.RAServerName, name, sizeof(Settings.RAServerName));
		Settings.Save();
	}
	Ready = true;
}
