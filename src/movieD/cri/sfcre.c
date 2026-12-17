/*
 * CRI Sofdec stream analysis for handle creation (SFCRE) for movieD.
 *
 * SFCRE inspects the start of a stream before a handle is created and finds
 * its kind (MPEG system stream, MPEG video elementary stream, ADX or MPEG
 * audio), the pack size, byte rate, picture size and rate, and the audio
 * channel count and sampling rate. The SFD_AnalyCreInf, SFCRE_* and sfcre_*
 * function names, the sfcre_* table names and the sfcre_aauhdr object name
 * are CORROBORATED by the PS2 build symbols and relocations; the PS2 build
 * calls several helpers that this build inlines. The layouts are partial
 * views; field names are inferred from use. The retail code addresses each
 * table through its own symbol, which this build reproduces with
 * `#pragma pool_data off`.
 *
 * Status: 15 of 19 functions match. sfcre_AnalyMpv, sfcre_AnalyAudio and
 * sfcre_AnalyMps differ in register assignment and scheduling only;
 * sfcre_AnalyPackSiz lacks one register move of the second search length.
 */
#include "types.h"

#pragma pool_data off

/* Size of the stream copies analysed. */
#define SFCRE_HDR_MAX 0x800

/* MPS_CheckDelim results. */
#define SFCRE_MPS_DELIM_PACK 0x10000
#define SFCRE_MPS_DELIM_PKET 0x40000

/* MPV_SearchDelim kind of the sequence header. */
#define SFCRE_MPV_DELIM_SEQ 0x40

/* Number of system-stream packs searched for the Sofdec header. */
#define SFCRE_SFH_SEARCH 3

/* Largest picture accepted, in 16x16 macroblocks (720x576). */
#define SFCRE_MAX_MB 0x654

typedef void* MpsHn;

/* Stream information, 0x40 bytes. */
typedef struct SfdCreInf {
	s8 hdrok;        /* 0x00 (stream kind found) */
	s8 playable;     /* 0x01 */
	u8 pad2[2];      /* 0x02 */
	const void* mps; /* 0x04 (system-stream transfer entry) */
	const void* mpv; /* 0x08 (video transfer entry) */
	const void* adx; /* 0x0C (ADX transfer entry) */
	s32 packsiz;     /* 0x10 */
	s32 width;       /* 0x14 */
	s32 height;      /* 0x18 */
	s32 byterate;    /* 0x1C */
	s32 picrate;     /* 0x20 (pictures per 1000 seconds) */
	s32 vbvsiz;      /* 0x24 */
	s8 nch;          /* 0x28 */
	u8 pad29[3];     /* 0x29 */
	s32 sfreq;       /* 0x2C */
	u8 unk30[0x10];  /* 0x30 */
} SfdCreInf;

/* MPEG audio frame header fields, 0xB bytes. */
typedef struct SfcreAauHdr {
	u8 layer;     /* 0x0 */
	u8 protect;   /* 0x1 */
	u8 bitrate;   /* 0x2 (bit-rate index) */
	u8 sfreq;     /* 0x3 (sampling-rate index) */
	u8 padding;   /* 0x4 */
	u8 priv;      /* 0x5 */
	u8 mode;      /* 0x6 */
	u8 modeext;   /* 0x7 */
	u8 copyright; /* 0x8 */
	u8 original;  /* 0x9 */
	u8 emphasis;  /* 0xA */
} SfcreAauHdr;

/* MPEG system pack header (partial). */
typedef struct SfcreMpsPackHd {
	s32 unk0;    /* 0x0 */
	s32 unk4;    /* 0x4 */
	s32 muxrate; /* 0x8 */
	s32 unkC;    /* 0xC */
} SfcreMpsPackHd;

/* Sofdec file header record (partial, see sfhds.c), 0x894 bytes. */
typedef struct SfcreFhd {
	s32 valid;    /* 0x000 */
	s32 unk4[2];  /* 0x004 */
	s32 byterate; /* 0x00C */
	u8 unk10[0x90 - 0x10];
	s32 len;               /* 0x090 */
	u8 hdr[SFCRE_HDR_MAX]; /* 0x094 */
} SfcreFhd;

extern const u8 SFD_tr_ad_adxt[];
extern const u8 SFD_tr_sd_mps[];
extern const u8 SFD_tr_vd_mpv[];

void* memset(void* dst, int val, u32 n);
void* memcpy(void* dst, const void* src, u32 n);
void MEM_Copy(void* dst, const void* src, s32 n);
void SFLIB_LockCs(void* cs);
void SFLIB_UnlockCs(void* cs);
s32 SFHDS_IsSfdHeader(u8* hdr, s32 len);
void SFHDS_ProcessHdr(SfcreFhd* fhd);
s32 MPS_CheckDelim(u8* data);
MpsHn MPS_Create(void);
void MPS_Destroy(MpsHn mps);
void MPS_DecHd(MpsHn mps, u8* data, s32 len, s32* hdlen, s32* flag);
void MPS_GetPackHd(MpsHn mps, SfcreMpsPackHd* packhd);
u8* MPV_SearchDelim(u8* data, s32 len, s32 kind);
s32 SFADXT_IsHeader(u8* data, s32 len, s32* hdrsiz);

void SFD_AnalyCreInf(u8* buf, s32 len, SfdCreInf* inf);
void sfcre_AnalyCreInf(u8* buf, s32 len, SfdCreInf* inf);
void sfcre_SetDflCreInf(SfdCreInf* inf);
s32 sfcre_AnalyMps(u8* buf, s32 len, SfdCreInf* inf);
s32 sfcre_AnalyPackSiz(u8* buf, s32 len, s32* muxrate);
void sfcre_AnalyMuxRate(u8* buf, s32 len, s32* muxrate);
void sfcre_AnalySfh(u8* buf, s32 len, SfdCreInf* inf);
void sfcre_ProcessHdr(u8* buf, s32 len, SfcreFhd* fhd);
void sfcre_AnalyAudio(u8* buf, s32 len, SfdCreInf* inf);
u8* sfcre_SearchMpsDelim(u8* buf, s32 len, s32 delim);
u8* sfcre_GetPketData(u8* pket, s32 len);
s32 sfcre_AnalyAdx(u8* buf, s32 len, SfdCreInf* inf);
s32 sfcre_AnalyAdxAlign4(u8* buf, s32 len, SfdCreInf* inf);
s32 SFCRE_AnalyMpaBitrate(u8* buf, s32 len);
s32 SFCRE_AnalyAauSiz(u8* buf, s32 len);
s32 sfcre_AnalyMpa(u8* buf, s32 len, SfdCreInf* inf);
u8* sfcre_SerachMpaAau(SfcreAauHdr* hdr, u8* buf, s32 len);
void sfcre_ReadAauHdr(SfcreAauHdr* hdr, u8* data);
s32 sfcre_AnalyMpv(u8* buf, s32 len, SfdCreInf* inf);

/* Pictures per 1000 seconds by MPEG video frame-rate code. */
static const s32 sfcre_mpv_picrate[9]
    = { 0, 23976, 24000, 25000, 29970, 30000, 50000, 59940, 60000 };

/* Channel count by MPEG audio mode. */
static const s32 sfcre_aau_ch[4] = { 2, 2, 2, 1 };

/* Sampling rate by MPEG audio sampling-rate index. */
static const s32 sfcre_aau_freq[4] = { 44100, 48000, 32000, 0 };

/* Bit rate in kbit/s by layer and bit-rate index (-1: invalid). */
/* clang-format off */
static const s32 sfcre_aau_bitrate[4][16] = {
	{ -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 },
	{ -1, 32, 40, 48, 56, 64, 80, 96, 112, 128, 160, 192, 224, 256, 320, -1 },
	{ -1, 32, 48, 56, 64, 80, 96, 112, 128, 160, 192, 224, 256, 320, 384, -1 },
	{ -1, 32, 64, 96, 128, 160, 192, 224, 256, 288, 320, 352, 384, 416, 448, -1 }
};
/* clang-format on */

/* Samples per frame by layer. */
static const s32 sfcre_aau_const_siz[4] = { -1, 1152, 1152, 384 };

SfcreAauHdr sfcre_aauhdr;

/* Header record and stream copy used by the analysis; names UNKNOWN (static
 * in the PS2 build). */
static SfcreFhd sfcre_fhd;
static u8 sfcre_adxbuf[SFCRE_HDR_MAX];

s32 sfcre_AnalyMpv(u8* buf, s32 len, SfdCreInf* inf)
{
	u8* seq;
	s32 d;
	u8 rate;
	u8 b4;
	u8 b5;
	u8 b6;
	u8 b7;
	u8 b8;
	u8 b9;
	u8 b10;
	u8 b11;

	while (len > 0) {
		seq = MPV_SearchDelim(buf, len, SFCRE_MPV_DELIM_SEQ);
		if (seq == NULL) {
			return 0;
		}
		d = seq - buf;
		buf += d + 1;
		len -= d + 1;
		b4  = seq[4];
		b5  = seq[5];
		b6  = seq[6];
		b7  = seq[7];
		b8  = seq[8];
		b9  = seq[9];
		b10 = seq[10];
		b11 = seq[11];
		if (((b7 >> 4) & 0xF) == 0) {
			continue;
		}
		rate = b7 & 0xF;
		if (rate < 1 || rate > 8 || ((b10 >> 5) & 1) == 0) {
			continue;
		}
		inf->width  = (b4 << 4) | ((b5 >> 4) & 0xF);
		inf->height = ((b5 & 0xF) << 8) | b6;
		if (inf->byterate == 0) {
			inf->byterate = ((b8 << 10) | (b9 << 2) | ((b10 >> 6) & 3)) * 50;
		}
		inf->picrate = sfcre_mpv_picrate[rate];
		inf->vbvsiz  = (((b10 & 0x1F) << 5) | ((b11 >> 3) & 0x1F)) << 11;
		inf->mpv     = SFD_tr_vd_mpv;
		break;
	}
	return 1;
}

void sfcre_ReadAauHdr(SfcreAauHdr* hdr, u8* data)
{
	u8 b1;
	u8 b2;
	u8 b3;

	b1             = data[1];
	b2             = data[2];
	b3             = data[3];
	hdr->layer     = (b1 >> 1) & 3;
	hdr->protect   = b1 & 1;
	hdr->bitrate   = (b2 >> 4) & 0xF;
	hdr->sfreq     = (b2 >> 2) & 3;
	hdr->padding   = (b2 >> 1) & 1;
	hdr->priv      = b2 & 1;
	hdr->mode      = (b3 >> 6) & 3;
	hdr->modeext   = (b3 >> 4) & 3;
	hdr->copyright = (b3 >> 3) & 1;
	hdr->original  = (b3 >> 2) & 1;
	hdr->emphasis  = b3 & 3;
}

u8* sfcre_SerachMpaAau(SfcreAauHdr* hdr, u8* buf, s32 len)
{
	for (; len >= 4; len--, buf++) {
		if (buf[0] != 0xFF || (buf[1] & 0xF8) != 0xF8) {
			continue;
		}
		sfcre_ReadAauHdr(hdr, buf);
		if (hdr->layer != 0 && hdr->bitrate != 0xF && hdr->sfreq != 3) {
			return buf;
		}
	}
	return NULL;
}

s32 sfcre_AnalyMpa(u8* buf, s32 len, SfdCreInf* inf)
{
	SfcreAauHdr hdr;

	if (sfcre_SerachMpaAau(&hdr, buf, len) != NULL) {
		if (hdr.layer == 2 && hdr.bitrate != 0 && hdr.sfreq == 0) {
			inf->nch   = sfcre_aau_ch[hdr.mode];
			inf->sfreq = sfcre_aau_freq[hdr.sfreq];
		}
		sfcre_aauhdr = hdr;
		return 1;
	}
	return 0;
}

s32 SFCRE_AnalyAauSiz(u8* buf, s32 len)
{
	SfcreAauHdr hdr;
	s32 bitrate;

	if (sfcre_SerachMpaAau(&hdr, buf, len) == NULL) {
		return -1;
	}
	bitrate = sfcre_aau_bitrate[hdr.layer][hdr.bitrate];
	if (bitrate == -1) {
		return -1;
	}
	return bitrate * (sfcre_aau_const_siz[hdr.layer] * 1000) / (sfcre_aau_freq[hdr.sfreq] * 8);
}

s32 SFCRE_AnalyMpaBitrate(u8* buf, s32 len)
{
	SfcreAauHdr hdr;
	s32 bitrate;

	if (sfcre_SerachMpaAau(&hdr, buf, len) == NULL) {
		return -1;
	}
	bitrate = sfcre_aau_bitrate[hdr.layer][hdr.bitrate];
	if (bitrate == -1) {
		return -1;
	}
	return bitrate * 1000;
}

s32 sfcre_AnalyAdxAlign4(u8* buf, s32 len, SfdCreInf* inf)
{
	s32 hdrsiz;
	s32 n;
	u8* p;

	n = (len < SFCRE_HDR_MAX) ? len : SFCRE_HDR_MAX;
	memcpy(sfcre_adxbuf, buf, n);
	for (p = sfcre_adxbuf; n > 0; p += 4, n -= 4) {
		if (SFADXT_IsHeader(p, n, &hdrsiz) != 0) {
			inf->adx   = SFD_tr_ad_adxt;
			inf->nch   = p[7];
			inf->sfreq = (p[8] << 24) | (p[9] << 16) | (p[10] << 8) | p[11];
			return 1;
		}
	}
	return 0;
}

s32 sfcre_AnalyAdx(u8* buf, s32 len, SfdCreInf* inf)
{
	if (sfcre_AnalyAdxAlign4(buf, len, inf) != 0) {
		return 1;
	}
	if (sfcre_AnalyAdxAlign4(buf + 2, len - 2, inf) != 0) {
		return 1;
	}
	if (sfcre_AnalyAdxAlign4(buf + 1, len - 1, inf) != 0) {
		return 1;
	}
	if (sfcre_AnalyAdxAlign4(buf + 3, len - 3, inf) != 0) {
		return 1;
	}
	return 0;
}

u8* sfcre_GetPketData(u8* pket, s32 len)
{
	MpsHn mps;
	s32 hdlen;
	s32 flag;
	s32 n;

	mps = MPS_Create();
	if (mps == NULL) {
		n = 6;
		if (len <= 6) {
			n = len;
		}
		return pket + n;
	}
	MPS_DecHd(mps, pket, len, &hdlen, &flag);
	MPS_Destroy(mps);
	return pket + hdlen;
}

u8* sfcre_SearchMpsDelim(u8* buf, s32 len, s32 delim)
{
	for (; len >= 4; buf++, len--) {
		if (delim == MPS_CheckDelim(buf)) {
			return buf;
		}
	}
	return NULL;
}

void sfcre_AnalyAudio(u8* buf, s32 len, SfdCreInf* inf)
{
	u8* end;
	s32 packsiz;
	u8* pket;
	u8* data;
	s32 n;
	s32 d;

	end     = buf + len;
	packsiz = inf->packsiz;
	while (len > 0) {
		pket = sfcre_SearchMpsDelim(buf, len, SFCRE_MPS_DELIM_PKET);
		if (pket == NULL) {
			return;
		}
		if (pket[3] >= 0xC0 && pket[3] <= 0xDF) {
			data = sfcre_GetPketData(pket, end - pket);
			n    = packsiz;
			if (end - data < packsiz) {
				n = end - data;
			}
			if (sfcre_AnalyAdx(data, n, inf) != 0) {
				return;
			}
			if (sfcre_AnalyMpa(data, n, inf) != 0) {
				return;
			}
		}
		d = pket - buf;
		buf += d + 1;
		len -= d + 1;
	}
}

void sfcre_ProcessHdr(u8* buf, s32 len, SfcreFhd* fhd)
{
	s32 n;

	n = SFCRE_HDR_MAX;
	if (len < SFCRE_HDR_MAX) {
		n = len;
	}
	MEM_Copy(fhd->hdr, buf, n);
	fhd->len = n;
	SFHDS_ProcessHdr(fhd);
}

void sfcre_AnalySfh(u8* buf, s32 len, SfdCreInf* inf)
{
	s32 packsiz;
	s32 i;
	SfcreFhd* fhd;

	i       = 0;
	packsiz = inf->packsiz;
	for (;;) {
		if (SFHDS_IsSfdHeader(buf, len) != 0) {
			break;
		}
		buf += packsiz;
		len -= packsiz;
		if (i >= SFCRE_SFH_SEARCH || len <= 0) {
			return;
		}
		i++;
	}
	fhd = &sfcre_fhd;
	sfcre_ProcessHdr(buf, len, fhd);
	if (fhd->valid != 0 && fhd->byterate > 0) {
		inf->byterate = fhd->byterate;
	}
}

void sfcre_AnalyMuxRate(u8* buf, s32 len, s32* muxrate)
{
	MpsHn mps;
	s32 hdlen;
	s32 flag;
	SfcreMpsPackHd packhd;

	mps = MPS_Create();
	if (mps == NULL) {
		return;
	}
	MPS_DecHd(mps, buf, len, &hdlen, &flag);
	if (flag & SFCRE_MPS_DELIM_PACK) {
		MPS_GetPackHd(mps, &packhd);
		MPS_Destroy(mps);
		*muxrate = packhd.muxrate;
	}
}

s32 sfcre_AnalyPackSiz(u8* buf, s32 len, s32* muxrate)
{
	u8* pack1;
	u8* pack2;
	u8* pack3;
	s32 rest;
	s32 size;

	*muxrate = 0;
	pack1    = sfcre_SearchMpsDelim(buf, len, SFCRE_MPS_DELIM_PACK);
	if (pack1 == NULL) {
		return 0;
	}
	rest  = len - (pack1 - buf);
	pack2 = sfcre_SearchMpsDelim(pack1 + 1, len - (pack1 - buf) - 1, SFCRE_MPS_DELIM_PACK);
	if (pack2 == NULL) {
		return 0;
	}
	pack3 = sfcre_SearchMpsDelim(pack2 + 1, len - (pack2 - buf) - 1, SFCRE_MPS_DELIM_PACK);
	if (pack3 == NULL) {
		return 0;
	}
	size = pack2 - pack1;
	if (size != pack3 - pack2) {
		return -1;
	}
	if ((pack1 - buf) % size != 0) {
		return -1;
	}
	sfcre_AnalyMuxRate(pack1, rest, muxrate);
	return size;
}

s32 sfcre_AnalyMps(u8* buf, s32 len, SfdCreInf* inf)
{
	s32 muxrate;
	s32 packsiz;

	packsiz = sfcre_AnalyPackSiz(buf, len, &muxrate);
	if (packsiz == 0) {
		return 0;
	}
	inf->packsiz = packsiz;
	if (packsiz == -1) {
		return 1;
	}
	if (muxrate != -1 && muxrate > 0) {
		inf->byterate = muxrate * 50;
	}
	inf->mps = SFD_tr_sd_mps;
	sfcre_AnalySfh(buf, len, inf);
	sfcre_AnalyAudio(buf, len, inf);
	sfcre_AnalyMpv(buf, len, inf);
	return 1;
}

void sfcre_SetDflCreInf(SfdCreInf* inf)
{
	memset(inf, 0, sizeof(SfdCreInf));
	inf->hdrok    = 0;
	inf->playable = 0;
	inf->mps      = NULL;
	inf->mpv      = NULL;
	inf->adx      = NULL;
	inf->packsiz  = 0;
	inf->width    = 0;
	inf->height   = 0;
	inf->byterate = 0;
	inf->picrate  = 0;
	inf->vbvsiz   = 0;
	inf->nch      = 0;
	inf->sfreq    = 0;
}

void sfcre_AnalyCreInf(u8* buf, s32 len, SfdCreInf* inf)
{
	sfcre_SetDflCreInf(inf);
	if (sfcre_AnalyMps(buf, len, inf) != 0) {
		return;
	}
	if (sfcre_AnalyMpv(buf, len, inf) != 0) {
		return;
	}
	if (sfcre_AnalyAdx(buf, len, inf) != 0) {
		return;
	}
	if (sfcre_AnalyMpa(buf, len, inf) != 0) {
		return;
	}
}

void SFD_AnalyCreInf(u8* buf, s32 len, SfdCreInf* inf)
{
	s32 cs;

	SFLIB_LockCs(&cs);
	sfcre_AnalyCreInf(buf, len, inf);
	if (inf->mpv != NULL || inf->adx != NULL || inf->packsiz == -1) {
		inf->hdrok = 1;
	}
	if (inf->mpv == SFD_tr_vd_mpv
	    && ((inf->width + 15) / 16) * ((inf->height + 15) / 16) > SFCRE_MAX_MB) {
		inf->mpv = NULL;
	}
	if (inf->mpv != NULL || inf->adx != NULL) {
		inf->playable = 1;
	}
	SFLIB_UnlockCs(&cs);
}
