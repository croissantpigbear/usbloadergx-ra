/****************************************************************************
 * [RA] New file.
 *
 * A disc_read_t (dischash.h) for a game as USB Loader GX opens it: a WBFS
 * file or partition, or an ISO.
 ***************************************************************************/
#ifndef WBFSREAD_H_
#define WBFSREAD_H_

static int WbfsRead(void *disc, uint32_t off4, void *buf, uint32_t len)
{
	wbfs_disc_t *d = (wbfs_disc_t *)disc;
	uint8_t *to = (uint8_t *)buf;
	int left_out = 0;

	if (d->p == &wbfs_iso_file)
		return wbfs_iso_file_read(d, off4, to, len) == 0 ? 0 : -1;
	/* A block at a time: wbfs_disc_read() does not put blocks that lie apart
	   together, and gives up at one that was left out. */
	while (len > 0)
	{
		uint32_t shift = d->p->wbfs_sec_sz_s - 2, block = off4 >> shift;
		uint32_t n = (((block + 1) << shift) - off4) << 2;

		if (n > len)
			n = len;
		if (block >= d->p->n_wbfs_sec_per_disc)
			return -1;
		if (d->header->wlba_table[block] == 0)
		{
			memset(to, 0, n);
			left_out = 1;
		}
		else if (wbfs_disc_read(d, off4, n, to) != 0)
			return -1;
		off4 += n >> 2;
		to += n;
		len -= n;
	}
	return left_out;
}

#endif
