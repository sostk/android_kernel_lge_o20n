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

#ifndef _H1ENCODE_CTRL_H
#define _H1ENCODE_CTRL_H

#include "h1encode_types.h"

void H1EncodeSetEncodeType(struct h1_ctx *ctx,
						   LX_VENC_ENCODE_TYPE_T eEncodeType);
SINT32 H1EncodeSetFramerate(struct h1_ctx *ctx, UINT32 frameRate);
SINT32 H1EncodeGetFramerate(struct h1_ctx *ctx,
							LX_VENC_RECORD_FRAME_RATE_T *peFramerate,
							UINT32 *pFramerate,
							LX_VENC_SOURCE_TYPE_T *peSourceType);
SINT32 H1EncodeSetResolution(struct h1_ctx *ctx, UINT16 width, UINT16 height);
SINT32 H1EncodeGetResolution(struct h1_ctx *ctx, UINT16 *pWidth,
							 UINT16 *pHeight);
SINT32 H1EncodeSetBitrate(struct h1_ctx *ctx, UINT32 bitrate,
						  BOOLEAN bEnableCBR);
UINT32 H1EncodeGetBitrate(struct h1_ctx *ctx);
SINT32 H1EncodeSetGOP(struct h1_ctx *ctx, UINT32 gopLength);
UINT32 H1EncodeGetGOP(struct h1_ctx *ctx);
SINT32 H1EncodeSetQPValue(struct h1_ctx *ctx, UINT32 qp);
UINT32 H1EncodeGetQPValue(struct h1_ctx *ctx);
SINT32 H1EncodeSetSAR(struct h1_ctx *ctx, UINT32 sarWdith, UINT32 sarHeight);
SINT32 H1EncodeGetSAR(struct h1_ctx *ctx, UINT32 *pSarWidth,
					  UINT32 *pSarHeight);
SINT32 H1EncodeSetInputSource(struct h1_ctx *ctx,
							  LX_VENC_INPUT_SRC_T eInputSource);
int H1EncodeSetIDR(struct h1_ctx *ctx);
void H1EncodeSetTime(int id, UINT32 clock);
UINT32 H1EncodeGetTime(int id);

#endif //_H1ENCODE_CTRL_H
