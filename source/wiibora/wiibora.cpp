/****************************************************************************
 * Wiibora built into USB Loader GX: see wiibora.h.
 ***************************************************************************/
#include <stdio.h>
#include <string.h>
#include <unistd.h>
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

int Wiibora_FindPC(char *ip, char *name, int timeout_ms)
{
	struct sockaddr_in to, from;
	u8 q[8], r[64];
	s32 s, one = 1, n;
	socklen_t fromlen;
	u32 mine = 0, mask = 0;
	int waited, sent = 0;
	char myip[16] = {0}, netmask[16] = {0}, gw[16] = {0};

	s = net_socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
	if (s < 0)
		return 0;
	net_setsockopt(s, SOL_SOCKET, SO_BROADCAST, &one, sizeof(one));
	net_ioctl(s, FIONBIO, &one);

	/* the subnet's broadcast address too: not every network passes
	   255.255.255.255 on */
	if (if_config(myip, netmask, gw, true, 1) >= 0)
	{
		mine = inet_addr(myip);
		mask = inet_addr(netmask);
	}

	put32(q, M_WBQ1);
	put32(q + 4, 1);
	for (waited = 0; waited < timeout_ms; waited += 50)
	{
		if (waited % 500 == 0 && sent < 3)
		{
			memset(&to, 0, sizeof(to));
			to.sin_family = AF_INET;
			to.sin_len = sizeof(to);
			to.sin_port = htons(WIIBORA_PORT);
			to.sin_addr.s_addr = INADDR_BROADCAST;
			net_sendto(s, q, sizeof(q), 0, (struct sockaddr *)&to, sizeof(to));
			if (mine && mask && mask != 0xFFFFFFFF)
			{
				to.sin_addr.s_addr = (mine & mask) | ~mask;
				net_sendto(s, q, sizeof(q), 0, (struct sockaddr *)&to, sizeof(to));
			}
			sent++;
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
		usleep(50 * 1000);
	}
	net_close(s);
	gprintf("Wiibora: no answer from xerabora\n");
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
