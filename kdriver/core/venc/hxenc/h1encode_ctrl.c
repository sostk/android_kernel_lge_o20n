/*
SIC LABORATORY, LG ELECTRONICS INC., SEOUL, KOREA
Copyright(c) 2021 by LG Electronics Inc.

This program is free software; you can redistribute it and/or
modify it under the terms of the GNU General Public License
version 2 as published by the Free Software Foundation.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
GNU General Public License for more details.
*/

#include "h1encode_ctrl.h"
#include "hxenc_api.h"

extern H1ENCODE_T *gpH1Encode;

void H1EncodeSetEncodeType(struct h1_ctx *ctx,
						   LX_VENC_ENCODE_TYPE_T eEncodeType)
{
	if (eEncodeType == LX_VENC_ENCODE_TYPE_H264 ||
		eEncodeType == LX_VENC_ENCODE_TYPE_VP8) {
		ctx->outputType = eEncodeType;

		VENC_TRACE("Encode Type: %s\n",
				   eEncodeType == LX_VENC_ENCODE_TYPE_H264 ? "H264" : "VP8");
	} else {
		VENC_ERROR("Wrong encode type.\n");
	}
}

SINT32 H1EncodeSetFramerate(struct h1_ctx *ctx, UINT32 framerate)
{
	UINT32 frameRateCode;
	UINT32 frameRateDenom;
	UINT32 frameRateNum;

	switch (framerate) {
	case 24:
		frameRateCode = LX_VENC_FRAME_RATE_24HZ;
		frameRateDenom = 1000;
		frameRateNum = 24000;
		break;

	case 25:
		frameRateCode = LX_VENC_FRAME_RATE_25HZ;
		frameRateDenom = 1000;
		frameRateNum = 25000;
		break;

	case 30:
		frameRateCode = LX_VENC_FRAME_RATE_30HZ;
		frameRateDenom = 1000;
		frameRateNum = 30000;
		break;

	case 50:
		frameRateCode = LX_VENC_FRAME_RATE_50HZ;
		frameRateDenom = 1000;
		frameRateNum = 50000;
		break;

	case 60:
		frameRateCode = LX_VENC_FRAME_RATE_60HZ;
		frameRateDenom = 1000;
		frameRateNum = 60000;
		break;

	default:
		frameRateCode = LX_VENC_FRAME_RATE_NONE;
		frameRateDenom = 0;
		frameRateNum = 0;
		break;
	}

	ctx->stInput.frameRateCode = frameRateCode;
	ctx->stInput.frameRateDenom = frameRateDenom;
	ctx->stInput.frameRateNum = frameRateNum;

	return RET_OK;
}

SINT32 H1EncodeGetFramerate(struct h1_ctx *ctx,
							LX_VENC_RECORD_FRAME_RATE_T *peFramerate,
							UINT32 *pFramerate,
							LX_VENC_SOURCE_TYPE_T *peSourceType)
{
	LX_VENC_RECORD_FRAME_RATE_T eFramerate = LX_VENC_FRAME_RATE_NONE;
	LX_VENC_SOURCE_TYPE_T eSourceType = LX_VENC_SOURCE_TYPE_FIELD;
	UINT32 nFramerate = 0;

	if (!ctx) {
		return RET_ERROR;
	}

	if (peFramerate == NULL || pFramerate == NULL || peSourceType == NULL) {
		return RET_ERROR;
	}

	if (!ctx->pstEncoder) {
		return RET_ERROR;
	}

	switch (ctx->pstEncoder->frameRateCode) {
	case LX_VENC_FRAME_RATE_24HZ:
		nFramerate = 24;
		break;
	case LX_VENC_FRAME_RATE_25HZ:
		nFramerate = 25;
		break;
	case LX_VENC_FRAME_RATE_29HZ:
		nFramerate = 29;
		break;
	case LX_VENC_FRAME_RATE_30HZ:
		nFramerate = 30;
		break;
	case LX_VENC_FRAME_RATE_50HZ:
		nFramerate = 50;
		break;
	case LX_VENC_FRAME_RATE_59HZ:
		nFramerate = 59;
		break;
	case LX_VENC_FRAME_RATE_60HZ:
		nFramerate = 60;
		break;
	case LX_VENC_FRAME_RATE_15HZ:
		nFramerate = 15;
		break;
	default:
		nFramerate = 0;
		break;
	}

	if (ctx->pstEncoder->eFrameType == LX_VENC_FRAME_TYPE_PROGRESSIVE) {
		eSourceType = LX_VENC_SOURCE_TYPE_FRAME;
	} else {
		eSourceType = LX_VENC_SOURCE_TYPE_FIELD;
	}

	*peFramerate = eFramerate;
	*pFramerate = nFramerate;
	*peSourceType = eSourceType;

	//printk("nFramerate=%d, eSourceType=%d\n", nFramerate, eSourceType);
	return RET_OK;
}

SINT32 H1EncodeSetResolution(struct h1_ctx *ctx, u16 width, u16 height)
{
	if (ctx->pstEncoder != NULL) {
		VENC_WARN("Should be called this function before starting.\n");
		return RET_ERROR;
	}

	if (width == 0 || height == 0) {
		return RET_ERROR;
	}

	if (width > 1920 || height > 1088) {
		// Not suppored resolution size.
		return RET_ERROR;
	}

	ctx->stInput.width = width;
	ctx->stInput.height = height;

	return RET_OK;
}

SINT32 H1EncodeGetResolution(struct h1_ctx *ctx, u16 *pWidth, u16 *pHeight)
{
	if (pWidth == NULL || pHeight == NULL) {
		return RET_ERROR;
	}

	if (ctx->pstEncoder == NULL) {
		return RET_ERROR;
	}

	*pWidth = ctx->pstEncoder->width;
	*pHeight = ctx->pstEncoder->height;

	return RET_OK;
}

SINT32 H1EncodeSetBitrate(struct h1_ctx *ctx, UINT32 targetBitrate,
						  BOOLEAN bEnableCBR)
{
	if (ctx->pstEncoder == NULL) {
		ctx->stInput.targetBitrate = targetBitrate;
		ctx->stInput.bEnableCBR = bEnableCBR;
	} else {
		H1ENCODE_API_T *pstEncoder = ctx->pstEncoder;
		HXENC_RATECTRL_T rcCfg = { 0 };
		HXENC_RET_T ret;

		if (targetBitrate < H1ENCODE_BITRATE_MIN) {
			targetBitrate = H1ENCODE_BITRATE_MIN;
		}

		if (targetBitrate > H1ENCODE_BITRATE_MAX) {
			targetBitrate = H1ENCODE_BITRATE_MAX;
		}

		if (pstEncoder->isEncodeOpened) {
			rcCfg.bEnableTargetBitrate = TRUE;
			rcCfg.bitPerSecond = targetBitrate;
			switch (ctx->pstEncoder->eEncodeType) {
			case LX_VENC_ENCODE_TYPE_H264:
				rcCfg.bEnableCBR = bEnableCBR;
				if ((ret = HXENC_H264SetRateCtrl(pstEncoder->pEncInst,
												 &rcCfg)) != HXENC_OK) {
					VENC_ERROR("HXENC_H264SetRateCtrl -failed(%d)\n", ret);
					return RET_ERROR;
				}
				pstEncoder->bEnableCBR = bEnableCBR;
				break;

			case LX_VENC_ENCODE_TYPE_VP8:
				// ignore cbr
				if ((ret = HXENC_VP8SetRateCtrl(pstEncoder->pEncInst,
												&rcCfg)) != HXENC_OK) {
					VENC_ERROR("HXENC_VP8SetRateCtrl -failed(%d)\n", ret);
					return RET_ERROR;
				}
				break;

			default:
				VENC_ERROR("unknown codec%d\n", ctx->pstEncoder->eEncodeType);
			}
		}
		pstEncoder->bitrate = targetBitrate;
		VENC_NOTI("%s :: bitrate[%d] bEnableCBR[%d]\n", __F__,
				  pstEncoder->bitrate, pstEncoder->bEnableCBR);
	}
	return RET_OK;
}

UINT32 H1EncodeGetBitrate(struct h1_ctx *ctx)
{
	if (ctx->u32EncodedBitrate > 0) {
		return ctx->u32EncodedBitrate;
	} else {
		return 0;
	}
}

SINT32 H1EncodeSetGOP(struct h1_ctx *ctx, UINT32 gopLength)
{
	int ret = RET_ERROR;

	if (gopLength < H1ENCODE_GOPLENGTH_MIN ||
		gopLength > H1ENCODE_GOPLENGTH_MAX) {
		VENC_ERROR("invalid gop length %d\n", gopLength);
		return RET_ERROR;
	}

	if (ctx->pstEncoder == NULL) {
		ctx->stInput.gopLength = gopLength;
		return RET_OK;
	} else {
		ctx->stInput.gopLength = gopLength;
		switch (ctx->pstEncoder->eEncodeType) {
		case LX_VENC_ENCODE_TYPE_H264: {
			HXENC_RATECTRL_T rcCfg = { 0 };

			if (ctx->pstEncoder->isEncodeOpened) {
				rcCfg.bEnableGOPLength = TRUE;
				rcCfg.gopLength = gopLength;

				if ((ret = HXENC_H264SetRateCtrl(ctx->pstEncoder->pEncInst,
												 &rcCfg)) != HXENC_OK) {
					VENC_ERROR("HXENC_H264SetRateCtrl - failed.(%d)\n", ret);
					return RET_ERROR;
				}
			}

			ctx->pstEncoder->gopLength = gopLength;
		} break;

		case LX_VENC_ENCODE_TYPE_VP8:
			ctx->pstEncoder->gopLength = gopLength;
			break;

		default:
			VENC_ERROR("unknown codec%d\n", ctx->pstEncoder->eEncodeType);
		}
	}

	return ret;
}

UINT32 H1EncodeGetGOP(struct h1_ctx *ctx)
{
	UINT32 gopLength = H1ENCODE_GOPLENGTH_DEFAULT;

	if (ctx->pstEncoder != NULL) {
		switch (ctx->pstEncoder->eEncodeType) {
		case LX_VENC_ENCODE_TYPE_H264:
		case LX_VENC_ENCODE_TYPE_VP8:
			gopLength = ctx->pstEncoder->gopLength;
			break;

		default:
			VENC_ERROR("unknown codec%d\n", ctx->pstEncoder->eEncodeType);
		}
	}
	return gopLength;
}

SINT32 H1EncodeSetQPValue(struct h1_ctx *ctx, UINT32 qp)
{
	int ret = RET_ERROR;
	H1ENCODE_API_T *pstEncoder = ctx->pstEncoder;

	if (ctx->pstEncoder == NULL) {
		ctx->stInput.qpValue = qp;
		return RET_OK;
	}

	switch (pstEncoder->eEncodeType) {
	case LX_VENC_ENCODE_TYPE_H264: {
		HXENC_RET_T ret;
		HXENC_RATECTRL_T rcCfg = { 0 };

		if (qp > H1ENCODE_QP_MAX) {
			qp = H1ENCODE_QP_MAX;
		}

		if (pstEncoder->isEncodeOpened) {
			rcCfg.bEnableFixedQP = TRUE;
			rcCfg.qp = qp;

			if ((ret = HXENC_H264SetRateCtrl(pstEncoder->pEncInst, &rcCfg)) !=
				HXENC_OK) {
				VENC_ERROR("HXENC_H264SetRateCtrl - failed.(%d)\n", ret);
				return RET_ERROR;
			}
		}
		pstEncoder->qp = qp;
	}

	break;

	case LX_VENC_ENCODE_TYPE_VP8:
		ctx->pstEncoder->qp = qp;
		break;

	default:
		VENC_ERROR("unknown codec%d\n", ctx->pstEncoder->eEncodeType);
	}

	return ret;
}

UINT32 H1EncodeGetQPValue(struct h1_ctx *ctx)
{
	UINT32 qp = 0;
	H1ENCODE_API_T *pstEncoder = ctx->pstEncoder;

	if (pstEncoder == NULL)
		return RET_ERROR;

	switch (pstEncoder->eEncodeType) {
	case LX_VENC_ENCODE_TYPE_H264: {
		HXENC_RET_T ret;
		HXENC_RATECTRL_T rcCfg = { 0 };

		if (pstEncoder->isEncodeOpened) {
			if ((ret = HXENC_H264GetRateCtrl(pstEncoder->pEncInst, &rcCfg)) !=
				HXENC_OK) {
				VENC_ERROR("HXENC_H264GetRateCtrl - failed.(%d)\n", ret);
				return RET_ERROR;
			}
			qp = rcCfg.qp;
		}
	} break;

	case LX_VENC_ENCODE_TYPE_VP8:
		qp = ctx->pstEncoder->qp;
		break;

	default:
		VENC_ERROR("unknown codec%d\n", ctx->pstEncoder->eEncodeType);
	}

	return qp;
}

SINT32 H1EncodeSetSAR(struct h1_ctx *ctx, UINT32 sarWidth, UINT32 sarHeight)
{
	if (ctx->pstEncoder == NULL) {
		ctx->stInput.sarWidth = sarWidth;
		ctx->stInput.sarHeight = sarHeight;

		return RET_OK;
	} else {
		return RET_NOT_SUPPORTED;
	}
}

SINT32 H1EncodeGetSAR(struct h1_ctx *ctx, UINT32 *pSarWidth, UINT32 *pSarHeight)
{
	if (pSarWidth == NULL || pSarHeight == NULL) {
		return RET_INVALID_PARAMS;
	}

	if (ctx->pstEncoder == NULL) {
		return RET_ERROR;
	} else {
		*pSarWidth = ctx->stInput.sarWidth;
		*pSarHeight = ctx->stInput.sarHeight;

		return RET_OK;
	}
}

SINT32 H1EncodeSetInputSource(struct h1_ctx *ctx,
							  LX_VENC_INPUT_SRC_T eInputSource)
{
	ctx->eInputSource = eInputSource;

	return RET_OK;
}

int H1EncodeSetIDR(struct h1_ctx *ctx)
{
	VENC_DEBUG("set IDR Frame\n");
	ctx->setIDRFrame = TRUE;

	if (ctx->pstEncoder != NULL) {
		VENC_DEBUG("set IDR Frame 2\n");
		ctx->pstEncoder->setIDRFrame = TRUE;
	}

	return RET_OK;
}

void H1EncodeSetTime(int id, UINT32 clock)
{
	VENC_REG_SetTime(id, clock);
}

UINT32 H1EncodeGetTime(int id)
{
	UINT32 time;
	time = VENC_REG_GetTime(id);

	time = time / gpstVencConfig->core[id].hw_clock_mhz; // microsec (㎲)
	//VENC_DEBUG("encoding time: %d\n", time);

	return time; // return microsec
}
