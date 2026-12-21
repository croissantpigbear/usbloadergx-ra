/****************************************************************************
 * Wiibora built into USB Loader GX: see wiibora.h.
 ***************************************************************************/
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <ogcsys.h>
#include <network.h>

#include "wiibora.h"
#include "wiibora_stub_bin.h"
#include "settings/CSettings.h"
#include "gecko.h"

#define MEM2_HI      ((volatile u32 *)0x80003128)
#define ARENA_END    0x935E0000
#define ARENA_WIIBORA 0x935D0000
#define STUB_STATE   80          /* the stub's variables, after its code */
#define M_WBQ1       0x57425131
#define M_WBR1       0x57425231

bool Wiibora_ValidIP(const char *ip)
{
	unsigned a, b, c, d;
	char tail;

	if (!ip || sscanf(ip, "%u.%u.%u.%u%c", &a, &b, &c, &d, &tail) != 4)
		return false;
	return a > 0 && a < 224 && b < 256 && c < 256 && d > 0 && d < 255;
}

u32 Wiibora_StubCode(const char *ip, u8 *out, u32 max)
{
	unsigned a, b, c, d;
	u32 body = wiibora_stub_bin_size + STUB_STATE, at = 0, i;
	const u8 *src = wiibora_stub_bin;

	if (!Wiibora_ValidIP(ip) || sscanf(ip, "%u.%u.%u.%u", &a, &b, &c, &d) != 4)
		return 0;
	body = (body + 7) & ~7u;
	if (8 + body > max)
		return 0;

	/* C0000000 lines, then the code: the code handler runs it every frame */
	out[0] = 0xC0; out[1] = out[2] = out[3] = 0;
	out[4] = (u8)((body / 8) >> 24); out[5] = (u8)((body / 8) >> 16);
	out[6] = (u8)((body / 8) >> 8); out[7] = (u8)(body / 8);
	memset(out + 8, 0, body);
	memcpy(out + 8, src, wiibora_stub_bin_size);

	/* "WBCF", the PC's address (network order), its port */
	for (i = 0; i + 12 <= wiibora_stub_bin_size; i += 4)
		if (memcmp(src + i, "WBCF", 4) == 0)
			break;
	if (i + 12 > wiibora_stub_bin_size)
		return 0;
	at = 8 + i;
	out[at + 4] = (u8)a; out[at + 5] = (u8)b; out[at + 6] = (u8)c; out[at + 7] = (u8)d;
	out[at + 8] = 0; out[at + 9] = 0;
	out[at + 10] = (u8)(WIIBORA_PORT >> 8); out[at + 11] = (u8)WIIBORA_PORT;
	return 8 + body;
}

void Wiibora_ReserveMemory(void)
{
	if (*MEM2_HI == ARENA_END)
	{
		*MEM2_HI = ARENA_WIIBORA;
		DCFlushRange((void *)MEM2_HI, 4);
		gprintf("Wiibora: MEM2 arena ends at %08X\n", ARENA_WIIBORA);
	}
	else
		gprintf("Wiibora: MEM2 arena ends at %08X, not %08X: left alone\n", *MEM2_HI, ARENA_END);
}

static void put32(u8 *p, u32 v)
{
	p[0] = (u8)(v >> 24); p[1] = (u8)(v >> 16); p[2] = (u8)(v >> 8); p[3] = (u8)v;
}

static u32 get32(const u8 *p)
{
	return ((u32)p[0] << 24) | ((u32)p[1] << 16) | ((u32)p[2] << 8) | p[3];
}

char Wiibora_FindReport[96];

static void send_q(s32 s, u32 addr, const u8 *q, int *ok, int *bad)
{
	struct sockaddr_in to;

	memset(&to, 0, sizeof(to));
	to.sin_family = AF_INET;
	to.sin_len = sizeof(to);
	to.sin_port = htons(WIIBORA_PORT);
	to.sin_addr.s_addr = addr;
	if (net_sendto(s, q, 8, 0, (struct sockaddr *)&to, sizeof(to)) >= 0)
		(*ok)++;
	else
		(*bad)++;
}

int Wiibora_FindPC(char *ip, char *name, int timeout_ms)
{
	struct sockaddr_in from, me;
	u8 q[8], r[64];
	s32 s, one = 1, n;
	socklen_t fromlen;
	u32 mine, net, saved = 0, h;
	int waited, round = 0, ok = 0, bad = 0;

	Wiibora_FindReport[0] = 0;
	mine = net_gethostip();   /* network order, as libogc keeps it */
	if (mine == 0)
	{
		snprintf(Wiibora_FindReport, sizeof(Wiibora_FindReport), "the Wii has no address yet");
		return 0;
	}
	s = net_socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
	if (s < 0)
	{
		snprintf(Wiibora_FindReport, sizeof(Wiibora_FindReport), "no socket (%d)", s);
		return 0;
	}
	memset(&me, 0, sizeof(me));
	me.sin_family = AF_INET;
	me.sin_len = sizeof(me);
	me.sin_port = 0;
	me.sin_addr.s_addr = INADDR_ANY;
	net_bind(s, (struct sockaddr *)&me, sizeof(me));
	net_setsockopt(s, SOL_SOCKET, SO_BROADCAST, &one, sizeof(one));
	net_fcntl(s, F_SETFL, net_fcntl(s, F_GETFL, 0) | 4 /* IOS_O_NONBLOCK */);
	if (Wiibora_ValidIP(Settings.WiiboraPC))
		saved = inet_addr(Settings.WiiboraPC);
	net = mine & htonl(0xFFFFFF00);   /* a home network: x.y.z.0/24 */

	put32(q, M_WBQ1);
	put32(q + 4, 1);
	for (waited = 0; waited < timeout_ms; waited += 20)
	{
		/* Every 600 ms: the last address, the broadcasts, and every
		   address of the /24 one by one, as some Wiis and routers pass
		   no broadcast on. 254 packets of 8 bytes. */
		if (waited % 600 == 0 && round < 3)
		{
			if (saved)
				send_q(s, saved, q, &ok, &bad);
			send_q(s, INADDR_BROADCAST, q, &ok, &bad);
			send_q(s, net | htonl(255), q, &ok, &bad);
			for (h = 1; h < 255; h++)
				if ((net | htonl(h)) != mine)
					send_q(s, net | htonl(h), q, &ok, &bad);
			round++;
		}
		fromlen = sizeof(from);
		n = net_recvfrom(s, r, sizeof(r), 0, (struct sockaddr *)&from, &fromlen);
		if (n >= 48 && get32(r) == M_WBR1)
		{
			strlcpy(ip, inet_ntoa(from.sin_addr), 16);
			r[47] = 0;
			strlcpy(name, (const char *)r + 12, 36);
			net_close(s);
			gprintf("Wiibora: xerabora is at %s (%s)\n", ip, name);
			return 1;
		}
		usleep(20 * 1000);
	}
	net_close(s);
	{
		struct in_addr a;
		a.s_addr = mine;
		snprintf(Wiibora_FindReport, sizeof(Wiibora_FindReport), "Wii at %s; %d asked, %d failed to send", inet_ntoa(a), ok, bad);
	}
	gprintf("Wiibora: no answer from xerabora (%s)\n", Wiibora_FindReport);
	return 0;
}

void Wiibora_NetworkUp(void)
{
	static bool done = false;
	char ip[16], name[36];

	if (done || !Settings.Wiibora || !Settings.WiiboraFind)
		return;
	done = true;
	if (Wiibora_FindPC(ip, name, 1500) && strcmp(ip, Settings.WiiboraPC) != 0)
	{
		strlcpy(Settings.WiiboraPC, ip, sizeof(Settings.WiiboraPC));
		strlcpy(Settings.WiiboraPCName, name, sizeof(Settings.WiiboraPCName));
		Settings.Save();
	}
}
