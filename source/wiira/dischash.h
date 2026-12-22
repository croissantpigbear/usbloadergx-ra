/****************************************************************************
 * [RA] New file.
 *
 * RetroAchievements' hash of a Wii disc, as rcheevos works it out
 * (rc_hash_wii_disc): the disc's header, its region, each partition's title
 * metadata but the update one's, and the first 32 MB that hold data.
 ***************************************************************************/
#ifndef DISCHASH_H_
#define DISCHASH_H_

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Reads len bytes at 4 * off4 of the disc. 0: read; 1: some of it is left
   out of the image (zeros in buf); below 0: it cannot be read. */
typedef int (*disc_read_t)(void *disc, uint32_t off4, void *buf, uint32_t len);

/* Tells how far it is; returns non-zero to stop. */
typedef int (*disc_progress_t)(uint32_t done, uint32_t total);

/* A quick mark of the image, to find its hash again without reading it
   all: header, partition table and title metadata. 1 when it worked. */
int DiscHash_Mark(disc_read_t rd, void *disc, uint8_t mark[16]);

/* The hash. *whole: 0 when the image leaves out part of what is hashed (a
   WBFS without the update partition, a scrubbed disc): RetroAchievements'
   hash is another one then. 1 when it worked. */
int DiscHash_Full(disc_read_t rd, void *disc, uint8_t hash[16], int *whole, disc_progress_t progress);

#ifdef __cplusplus
}
#endif

#endif
