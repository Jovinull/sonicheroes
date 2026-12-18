/*
 * CRI MPEG system stream delimiter check (MPSDEL) for movieD.
 *
 * Classifies the start code at a position of an MPEG system stream. The
 * MPS_CheckDelim and MPSDEL_CheckDelim names and their order are
 * CORROBORATED by the PS2 build symbols (the GameCube code emits them in
 * reverse order).
 */
#include "types.h"
#include "cri/mps.h"

/* MPEG system stream start codes. */
#define MPSDEL_SC_END      0x1B9 /* program end */
#define MPSDEL_SC_PACK     0x1BA /* pack header */
#define MPSDEL_SC_SYS      0x1BB /* system header */
#define MPSDEL_SC_PRIVATE1 0x1BD /* private stream 1 */
#define MPSDEL_SC_PADDING  0x1BE /* padding stream */
#define MPSDEL_SC_PRIVATE2 0x1BF /* private stream 2 */
#define MPSDEL_SC_ELEM_MIN 0x1C0 /* first audio stream */
#define MPSDEL_SC_ELEM_MAX 0x1EF /* last video stream */

s32 MPS_CheckDelim(u8* data)
{
	return MPSDEL_CheckDelim(data);
}

s32 MPSDEL_CheckDelim(u8* data)
{
	s32 code;

	code = (data[0] << 8) | data[1];
	code <<= 8;
	code |= data[2];
	code <<= 8;
	code |= data[3];
	switch (code) {
		case MPSDEL_SC_PACK:
			return MPS_DLM_PACK;
		case MPSDEL_SC_SYS:
			return MPS_DLM_SYS;
		case MPSDEL_SC_END:
			return MPS_DLM_END;
		case MPSDEL_SC_PRIVATE1:
			return MPS_DLM_PKET;
		case MPSDEL_SC_PRIVATE2:
			return MPS_DLM_PKET;
		case MPSDEL_SC_PADDING:
			return MPS_DLM_PKET;
		default:
			if (code >= MPSDEL_SC_ELEM_MIN && code <= MPSDEL_SC_ELEM_MAX) {
				return MPS_DLM_PKET;
			}
			return 0;
	}
}
