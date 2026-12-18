/*
 * CRI Sofdec PTS queues (SFPTS) for movieD.
 *
 * Each transfer buffer of a Sofdec handle can carry a ring queue of
 * presentation time stamps, each tagged with the stream region it belongs to.
 * The writer appends an entry; the reader looks up the entry whose region
 * holds a given buffer address, taking the ring buffer's wrap-around into
 * account, and drops the entries before it. The SFD_*, SFPTS_* and sfpts_*
 * names and the callee names are CORROBORATED by the PS2 build symbols and
 * relocations. The handle and buffer layouts are partial views; field names
 * are inferred from use.
 *
 * Status: 6 of 8 functions match. Open (source form UNKNOWN):
 * - sfpts_ReadPtsQueSub: the inlined sfpts_SearchPtsQue gets a different
 *   register assignment.
 * - SFPTS_ReadPtsQue: retail addresses the queue and the inlined search off
 *   one sfd->buf[bufno] base and loads the entry array once; here the base
 *   is formed twice.
 */
#include "types.h"

/* Buffer that carries the video PTS queue (see SFD_SetVideoPts). */
#define SFPTS_BUFNO_VIDEO 1

/* SFLIB_SetErr codes. */
#define SFPTS_ERR_SETVIDEOPTS 0xFF000165 /* invalid handle */
#define SFPTS_ERR_QUEFULL     0xFF000421

/* PTS queue entry. */
typedef struct SfptsEnt {
	s32 pts; /* 0x0 (negative: none) */
	u32 adr; /* 0x4 (start of the stream region in the buffer) */
	u32 len; /* 0x8 */
} SfptsEnt;

/* Ring queue of PTS entries. */
typedef struct SfptsQue {
	SfptsEnt* ent; /* 0x00 */
	s32 size;      /* 0x04 (entries) */
	s32 num;       /* 0x08 (entries queued) */
	s32 wp;        /* 0x0C */
	s32 rp;        /* 0x10 */
} SfptsQue;

/* Transfer buffer (partial), 0x74 bytes. */
typedef struct SfptsBuf {
	u32 bufadr;  /* 0x00 (ring buffer start) */
	s32 bufsize; /* 0x04 */
	u8 unk8[0x18];
	SfptsQue que; /* 0x20 */
	u8 unk34[0x40];
} SfptsBuf;

/* Sofdec handle (partial). */
typedef struct SfdObj {
	u8 unk0[0x1158];
	SfptsBuf buf[8]; /* 0x1158 */
} SfdObj;

s32 SFLIB_CheckHn(SfdObj* sfd);
s32 SFLIB_SetErr(SfdObj* sfd, s32 code);
void* memset(void* dst, s32 val, u32 n);

void SFPTS_InitPtsQue(SfptsQue* que);
s32 SFD_SetVideoPts(SfdObj* sfd, s32 adr, s32 size);
void sfpts_SetupPtsQue(SfptsQue* que, s32 adr, s32 size);
s32 SFPTS_WritePtsQue(SfdObj* sfd, s32 bufno, SfptsEnt* ent);
s32 sfpts_WritePtsQueSub(SfptsQue* que, SfptsEnt* ent);
s32 SFPTS_ReadPtsQue(SfdObj* sfd, s32 bufno, u32 adr, SfptsEnt* ent);
void sfpts_ReadPtsQueSub(SfptsQue* que, u32 adr, SfptsEnt* ent, u32 bufadr, s32 bufsize);
s32 sfpts_SearchPtsQue(SfptsQue* que, u32 adr, u32 bufadr, s32 bufsize);

void SFPTS_InitPtsQue(SfptsQue* que)
{
	que->ent  = NULL;
	que->size = 0;
	que->num  = 0;
	que->wp   = 0;
	que->rp   = 0;
}

s32 SFD_SetVideoPts(SfdObj* sfd, s32 adr, s32 size)
{
	if (adr == 0 || size <= 0) {
		return 0;
	}
	if (SFLIB_CheckHn(sfd) != 0) {
		return SFLIB_SetErr(NULL, SFPTS_ERR_SETVIDEOPTS);
	}
	sfpts_SetupPtsQue(&sfd->buf[SFPTS_BUFNO_VIDEO].que, adr, size);
	return 0;
}

void sfpts_SetupPtsQue(SfptsQue* que, s32 adr, s32 size)
{
	adr = (adr + 3) & ~3;
	memset((void*)adr, 0, size - 4);
	que->ent  = (SfptsEnt*)adr;
	que->size = (size - 4) / (s32)sizeof(SfptsEnt);
	que->num  = 0;
	que->wp   = 0;
	que->rp   = 0;
}

s32 SFPTS_WritePtsQue(SfdObj* sfd, s32 bufno, SfptsEnt* ent)
{
	if (ent->pts < 0) {
		return 0;
	}
	if (sfd->buf[bufno].que.ent == NULL) {
		return 0;
	}
	if (sfpts_WritePtsQueSub(&sfd->buf[bufno].que, ent) == -1) {
		return SFLIB_SetErr(sfd, SFPTS_ERR_QUEFULL);
	}
	return 0;
}

s32 sfpts_WritePtsQueSub(SfptsQue* que, SfptsEnt* ent)
{
	s32 wp;
	s32 next;

	if (que->num == que->size) {
		return -1;
	}
	next           = que->wp;
	que->ent[next] = *ent;
	next++;
	wp = (next < que->size) ? next : next - que->size;
	que->num++;
	que->wp = wp;
	return 0;
}

s32 SFPTS_ReadPtsQue(SfdObj* sfd, s32 bufno, u32 adr, SfptsEnt* ent)
{
	u32 bufadr;
	s32 bufsize;

	ent->pts = -1;
	bufadr   = sfd->buf[bufno].bufadr;
	bufsize  = sfd->buf[bufno].bufsize;
	if (sfd->buf[bufno].que.ent == NULL) {
		return 0;
	}
	if (adr >= bufadr + bufsize) {
		adr -= bufsize;
	}
	sfpts_ReadPtsQueSub(&sfd->buf[bufno].que, adr, ent, bufadr, bufsize);
	return 0;
}

void sfpts_ReadPtsQueSub(SfptsQue* que, u32 adr, SfptsEnt* ent, u32 bufadr, s32 bufsize)
{
	s32 n;
	s32 rp;
	s32 next;

	if (que->num == 0) {
		return;
	}
	n = sfpts_SearchPtsQue(que, adr, bufadr, bufsize);
	if (n == -1) {
		return;
	}
	next = que->rp + n;
	rp   = (next < que->size) ? next : next - que->size;
	que->num -= n;
	que->rp = rp;
	*ent    = que->ent[rp];
}

s32 sfpts_SearchPtsQue(SfptsQue* que, u32 adr, u32 bufadr, s32 bufsize)
{
	s32 rp;
	s32 i;
	s32 size;
	u32 bufend;
	SfptsEnt* ent;
	s32 next;
	u32 end;
	u32 top;

	bufend = bufadr + bufsize;
	size   = que->size;
	rp     = que->rp;
	for (i = 0; i < que->num; i++) {
		ent = &que->ent[rp];
		top = ent->adr;
		end = top + ent->len;
		if (end <= bufend) {
			if (top <= adr && adr < end) {
				return i;
			}
		} else {
			if ((top <= adr && adr < bufend) || (bufadr <= adr && adr < end - bufsize)) {
				return i;
			}
		}
		next = rp;
		next++;
		rp = (next < size) ? next : next - size;
	}
	return -1;
}
