/****************************************************************************
 * [RA] New file.
 *
 * RetroAchievements' hash of a Wii disc: see dischash.h.
 *
 * rcheevos reads each partition's 32 MB from the partition's data offset
 * counted from the start of the disc, not of the partition, which on a real
 * disc is the update partition. That is kept: it is the hash.
 ***************************************************************************/
#include <malloc.h>
#include <string.h>

#include "dischash.h"
#include "utils/MD5.h"

#define CLUSTER   0x8000u
#define HASHED    0x7C00u                 /* of each cluster, after its 0x400 of hashes */
#define CLUSTERS  1024u
#define AT_ONCE   8u                      /* clusters in one read */
#define MAX_PARTS 32

struct part { uint32_t off4, data_off4, clusters, tmd_off4, tmd_size; };

static uint32_t be(const uint8_t *p)
{
	return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | p[3];
}

/* The partitions that count; *update: where the update partition's data is, 0
   without one. buf: 0x8000 bytes. How many, or below 0. */
static int find_parts(disc_read_t rd, void *disc, uint8_t *buf, struct part *parts, uint32_t *update)
{
	uint8_t table[32];
	int n = 0, all = 0;
	uint32_t up = 0;
	uint32_t i, j;

	if (rd(disc, 0, buf, 0x80) < 0 || be(buf + 0x18) != 0x5D1C9EA3 || buf[0x61] != 0)
		return -1;                        /* not a Wii disc, or a decrypted one */
	if (rd(disc, 0x40000 >> 2, table, sizeof(table)) < 0)
		return -1;
	for (j = 0; j < 4; j++)
	{
		uint32_t count = be(table + j * 8), at = be(table + j * 8 + 4);

		if (count > MAX_PARTS)
			return -1;
		if (count && rd(disc, at, buf, count * 8) < 0)
			return -1;
		for (i = 0; i < count; i++, all++)
		{
			if (be(buf + i * 8 + 4) == 1)
			{
				up = be(buf + i * 8);
				continue;
			}
			if (n >= MAX_PARTS)
				return -1;
			parts[n++].off4 = be(buf + i * 8);
		}
	}
	for (i = 0; i < (uint32_t)n; i++)
	{
		int got = rd(disc, parts[i].off4 + (0x2A0 >> 2), buf, 0x20);

		if (got < 0)
			return -1;
		if (got > 0)
			up = 0;                       /* a partition is not in the image: not a whole one */
		parts[i].tmd_size = be(buf + 0x04) > HASHED ? HASHED : be(buf + 0x04);
		parts[i].tmd_off4 = parts[i].off4 + be(buf + 0x08);
		parts[i].data_off4 = be(buf + 0x18);
		parts[i].clusters = be(buf + 0x1C) >> 13;      /* its size is in words */
		if (parts[i].clusters > CLUSTERS)
			parts[i].clusters = CLUSTERS;
	}
	*update = 0;
	if (up && rd(disc, up + (0x2A0 >> 2), buf, 0x20) == 0)
		*update = up + be(buf + 0x18);
	return all ? n : -1;
}

/* What both take in first: header and region, or each partition's TMD. */
static int take(auth_md5Ctx *md5, disc_read_t rd, void *disc, uint32_t off4, uint8_t *buf, uint32_t len)
{
	if (rd(disc, off4, buf, len) < 0)
		return 0;
	auth_md5SumCtx(md5, buf, len);
	return 1;
}

int DiscHash_Mark(disc_read_t rd, void *disc, uint8_t mark[16])
{
	struct part parts[MAX_PARTS];
	uint8_t *buf = (uint8_t *)memalign(32, CLUSTER);
	auth_md5Ctx md5;
	uint32_t update, at;
	int i, n, ok;

	if (!buf)
		return 0;
	n = find_parts(rd, disc, buf, parts, &update);
	auth_md5InitCtx(&md5);
	ok = n >= 0 && take(&md5, rd, disc, 0, buf, 0x80) && take(&md5, rd, disc, 0x40000 >> 2, buf, CLUSTER) &&
		take(&md5, rd, disc, 0x4E000 >> 2, buf, 4);
	for (i = 0; ok && i < n; i++)
		ok = take(&md5, rd, disc, parts[i].tmd_off4, buf, parts[i].tmd_size) &&
			take(&md5, rd, disc, parts[i].data_off4, buf, CLUSTER);
	/* and a little of every 2 MB (a WBFS block) of what is hashed: the same
	   disc with and without its update partition are two images */
	for (at = 0x70000 >> 2; ok && at < (0x2020000 >> 2); at += 0x200000 >> 2)
	{
		uint8_t left_out;
		int got = rd(disc, at, buf, 0x200);

		ok = got >= 0;
		left_out = got > 0;
		auth_md5SumCtx(&md5, buf, 0x200);
		auth_md5SumCtx(&md5, &left_out, 1);
	}
	auth_md5CloseCtx(&md5, mark);
	free(buf);
	return ok;
}

int DiscHash_Full(disc_read_t rd, void *disc, uint8_t hash[16], int *whole, disc_progress_t progress)
{
	struct part parts[MAX_PARTS];
	uint8_t *buf = (uint8_t *)memalign(32, CLUSTER * AT_ONCE);
	uint32_t total = 0, done = 0, update, c, k;
	auth_md5Ctx md5;
	int i, n, ok;

	if (!buf)
		return 0;
	n = find_parts(rd, disc, buf, parts, &update);
	/* A scrubbed ISO has the update partition's place, and nothing in it. */
	*whole = n >= 0 && update && rd(disc, update, buf, CLUSTER) == 0;
	if (*whole)
	{
		for (k = 0; k < CLUSTER && buf[k] == 0; k++)
			;
		*whole = k < CLUSTER;
	}
	for (i = 0; i < n; i++)
		total += parts[i].clusters;
	auth_md5InitCtx(&md5);
	ok = n >= 0 && take(&md5, rd, disc, 0, buf, 0x80) && take(&md5, rd, disc, 0x4E000 >> 2, buf, 4);
	for (i = 0; ok && i < n; i++)
	{
		ok = take(&md5, rd, disc, parts[i].tmd_off4, buf, parts[i].tmd_size);
		for (c = 0; ok && c < parts[i].clusters; c += k)
		{
			uint32_t j;
			int r;

			k = parts[i].clusters - c < AT_ONCE ? parts[i].clusters - c : AT_ONCE;
			r = rd(disc, parts[i].data_off4 + c * (CLUSTER >> 2), buf, k * CLUSTER);
			if (r < 0)
			{
				ok = 0;
				break;
			}
			if (r > 0)
				*whole = 0;
			for (j = 0; j < k; j++)
				auth_md5SumCtx(&md5, buf + j * CLUSTER + (CLUSTER - HASHED), HASHED);
			done += k;
			if (progress && progress(done, total))
				ok = 0;
		}
	}
	auth_md5CloseCtx(&md5, hash);
	free(buf);
	return ok;
}
