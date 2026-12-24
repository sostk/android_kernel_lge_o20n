/*
SIC LABORATORY, LG ELECTRONICS INC., SEOUL, KOREA
Copyright(c) 2013 by LG Electronics Inc.

This program is free software; you can redistribute it and/or
modify it under the terms of the GNU General Public License
version 2 as published by the Free Software Foundation.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
GNU General Public License for more details.
*/

/*-----------------------------------------------------------------------------
	Control Constants
-----------------------------------------------------------------------------*/

/*-----------------------------------------------------------------------------
	File Inclusions
-----------------------------------------------------------------------------*/
#include <linux/kthread.h>
#include <asm/io.h> // for ioremap()/iounmap()
//#include <linux/wait.h>       // for interruptible_sleep_on_timeout()
#include <linux/slab.h>
#include <linux/delay.h> // for msleep()

#include "../venc_drv.h"

#include "h1encode.h"

#include "h1encode_wrapper.h"

/*-----------------------------------------------------------------------------
	Constant Definitions
-----------------------------------------------------------------------------*/
#define VENC_ALIGNMENT_SIZE 4

/*-----------------------------------------------------------------------------
	Macro Definitions
-----------------------------------------------------------------------------*/

/*-----------------------------------------------------------------------------
	Type Definitions
-----------------------------------------------------------------------------*/

/*-----------------------------------------------------------------------------
	External Function Prototype Declarations
-----------------------------------------------------------------------------*/

/*-----------------------------------------------------------------------------
	External Variables
-----------------------------------------------------------------------------*/

/*-----------------------------------------------------------------------------
	global Functions
-----------------------------------------------------------------------------*/

/*-----------------------------------------------------------------------------
	Static Function Prototypes Declarations
-----------------------------------------------------------------------------*/

/*-----------------------------------------------------------------------------
	Static Variables
-----------------------------------------------------------------------------*/

static const u8 H264NAL_AUD[][8] = {
	{ 0x00, 0x00, 0x00, 0x01, 0x09, 0x10, 0x00, 0x00 }, // IDR-Frame
	{ 0x00, 0x00, 0x00, 0x01, 0x09, 0x20, 0x00, 0x00 }, // B-Frame
	{ 0x00, 0x00, 0x00, 0x01, 0x09, 0x30, 0x00, 0x00 }, // P-Frame
};

#ifdef H1ENCODE_DEBUG_MEM_LEAK
atomic_t api_count = ATOMIC_INIT(0);
#endif

/*========================================================================================
	Implementation Group
========================================================================================*/

void H264EncTrace(const char *msg)
{
	VENC_TRACE("%s\n", msg);
}

int H1ENC_H264Open(H1ENCODE_API_T *pstEncoder)
{
	HXENC_RET_T ret;
	HXENC_CONFIG_T config = { 0 };
	HXENC_RATECTRL_T rcCfg = { 0 };
	HXENC_CODINGCTRL_T codingCfg = { 0 };
	HXENC_PREPROCESSING_CFG_T preCfg = { 0 };

	unsigned int inputWidth, inputHeight;
	unsigned int minBufferLength = H1ENCODE_OUTBUF_MIN;

	if (pstEncoder == NULL) {
		return RET_ERROR;
	}

	if (pstEncoder->isEncodeOpened) {
		return RET_ERROR;
	}

	// H.264 framerate calcultation
	// fixed_frame_rate_flag is 1, framerate = time_scale / (2 * num_units_in_tick)
	// progressive type should be doubled the frameRateNum.
	// but, fixed_frame_rate_flag to 0 on google h1 encoder
	if (pstEncoder->eFrameType == LX_VENC_FRAME_TYPE_PROGRESSIVE) {
		pstEncoder->frameRateNum = pstEncoder->frameRateNum * 2;
	}

	config.frameRateDenom = pstEncoder->frameRateDenom;
	config.frameRateNum = pstEncoder->frameRateNum;
	config.width = pstEncoder->width;
	config.height = pstEncoder->height;
	config.eFrameType = pstEncoder->eFrameType;

	if ((ret = HXENC_H264Init(&config,
							  (HXENC_H264INST_T *)&pstEncoder->pEncInst)) !=
		HXENC_OK) {
		VENC_ERROR("HXENC_H264Init - failed.(%d)\n", ret);

		return RET_ERROR;
	}

	rcCfg.bEnableTargetBitrate = TRUE;
	rcCfg.bEnableGOPLength = TRUE;
	rcCfg.gopLength = pstEncoder->gopLength;
	if (pstEncoder->bitrate >= H1ENCODE_BITRATE_MIN &&
		pstEncoder->bitrate <= H1ENCODE_BITRATE_MAX) {
		rcCfg.bitPerSecond = pstEncoder->bitrate;

		// Target Bitrates in DVR Settings,
		// DTV Low (720p) : 2,748,000 bits
		// ATV High (480i): 2,562,000 bits
		// ATV Low (480i) : 1,933,000 bits

		minBufferLength = MAX(pstEncoder->bitrate / 8 * 2, H1ENCODE_OUTBUF_MIN);
		minBufferLength = MIN(pstEncoder->memOSB.u32Size, minBufferLength);
	}

	pstEncoder->minBufferLength = minBufferLength;
	VENC_INFO("bitPerSecond = %d, minBufferLength = %d\n", rcCfg.bitPerSecond,
			  minBufferLength);

	if (pstEncoder->bEnableCBR) {
		rcCfg.bEnableCBR = TRUE;
		rcCfg.qpMin = 25;

		if (rcCfg.bitPerSecond > 0)
			rcCfg.hrdCpbSize = rcCfg.bitPerSecond >> 2;
	}

	if ((ret = HXENC_H264SetRateCtrl(pstEncoder->pEncInst, &rcCfg)) !=
		HXENC_OK) {
		VENC_ERROR("HXENC_H264SetRateCtrl - failed.(%d)\n", ret);

		H1ENC_H264Close(pstEncoder);

		return RET_ERROR;
	}

	// fieldOrder(0:bottom-first, 1:top-first)
	codingCfg.fieldOrder = pstEncoder->topFieldFirst ? 1 : 0;

	if ((ret = HXENC_H264SetCodingCtrl(pstEncoder->pEncInst, &codingCfg)) !=
		HXENC_OK) {
		VENC_ERROR("HXENC_H264SetCodingCtrl - failed.(%d)\n", ret);
		H1ENC_H264Close(pstEncoder);

		return RET_ERROR;
	}

	inputWidth = pstEncoder->stride;
	inputHeight = pstEncoder->height;

	if (pstEncoder->eFrameType != LX_VENC_FRAME_TYPE_PROGRESSIVE) {
		if (inputWidth == 4096) {
			inputWidth = 2048;
		} else {
			inputHeight = inputHeight / 2;
		}
	}

	preCfg.inputWidth = inputWidth;
	preCfg.inputHeight = inputHeight;
	preCfg.inputType = HXENC_YUV420_SEMIPLANAR;

	if ((ret = HXENC_H264SetPreProcessing(pstEncoder->pEncInst, &preCfg)) !=
		HXENC_OK) {
		VENC_ERROR("HXENC_H264SetPreProcessing - failed.(%d)\n", ret);
		H1ENC_H264Close(pstEncoder);

		return RET_ERROR;
	}

	// Reset some variables
	pstEncoder->isEncodeOpened = TRUE;
	pstEncoder->bIsFirstFrame = TRUE;

	return RET_OK;
}

int H1ENC_H264Close(H1ENCODE_API_T *pstEncoder)
{
	HXENC_RET_T ret;

	//TRACE_ENTER();

	if (!pstEncoder->isEncodeOpened) {
		return RET_ERROR;
	}

	if ((ret = HXENC_H264Release((HXENC_H264INST_T)pstEncoder->pEncInst)) !=
		HXENC_OK) {
		VENC_ERROR("HXENC_H264Release - failed.(%d)\n", ret);

		return RET_ERROR;
	}

	pstEncoder->isEncodeOpened = FALSE;

	//TRACE_EXIT();

	return RET_OK;
}

static void _H264SetNextInput(H1ENCODE_MEM_T *pstMem, HXENC_INPUT_T *pstIn,
							  UINT32 minLength)
{
	u32 nextOutBufferSize = pstMem->u32Size - pstMem->u32WriteOffset;

	if (nextOutBufferSize < minLength) {
		pstMem->u32WriteOffset = 0;
	}

	// 출력 버퍼 설정
	pstIn->pOutBuf = (u32 *)(pstMem->u32Virt + pstMem->u32WriteOffset);
	pstIn->busOutBuf = pstMem->u32Phys + pstMem->u32WriteOffset;
	pstIn->outBufSize = pstMem->u32Size - pstMem->u32WriteOffset;

	return;
}

static u32 _H264SetWriteOffset(H1ENCODE_MEM_T *pstMem, u32 streamSize,
							   BOOLEAN bNeedAlign)
{
	u32 paddingSize = 0;

	// add to Write offset by streamSize
	pstMem->u32WriteOffset += streamSize;

	if (bNeedAlign) {
		paddingSize = MROUND64(pstMem->u32WriteOffset) - pstMem->u32WriteOffset;

		if (paddingSize > 0) {
			void *start = pstMem->u32Virt + pstMem->u32WriteOffset;

			// clear padding data.
			memset(start, 0x0, paddingSize);
			pstMem->u32WriteOffset += paddingSize;

			VENC_TRACE("[ESBuffer][ALIGN] streamSize:%d, paddingSize:%d\n",
					   streamSize, paddingSize);
		}
	}

	return paddingSize;
}

int H1ENC_H264Encode(H1ENCODE_API_T *pstEncoder,
					 H1ENCODE_ENC_PARAMS_T *pstEncParams)
{
	HXENC_RET_T ret = HXENC_ERROR;
	HXENC_INPUT_T encIn = { 0 };
	HXENC_H264_OUTPUT_T encOut = { 0 };

	u32 encodingTime = 0;
	struct list_head *pStreamList;
	u64 monitorTime[2] = {};

	if (pstEncoder == NULL || pstEncoder->pEncInst == NULL ||
		pstEncoder->isEncodeOpened == FALSE) {
		return RET_ERROR;
	}

	ret = HXENC_FRAME_READY;

	if (pstEncoder->bIsFirstFrame)
		encIn.timeIncrement = 0;
	else if (pstEncoder->eFrameType == LX_VENC_FRAME_TYPE_PROGRESSIVE)
		encIn.timeIncrement = pstEncoder->frameRateDenom * 2;
	else
		encIn.timeIncrement = pstEncoder->frameRateDenom;

	if (pstEncoder->bIsFirstFrame) {
		_H264SetNextInput(&pstEncoder->memOSB, &encIn,
						  pstEncoder->minBufferLength);
		ret = HXENC_H264StrmStart(pstEncoder->pEncInst, &encIn, &encOut);
		if (ret == HXENC_OK) {
			memcpy(pstEncoder->h264NALHeader, encIn.pOutBuf, encOut.streamSize);
			pstEncoder->h264NALHeaderLength = encOut.streamSize;

			if ((pstEncoder->h264NALHeaderLength % VENC_ALIGNMENT_SIZE) > 0) {
				int padding =
						VENC_ALIGNMENT_SIZE -
						(pstEncoder->h264NALHeaderLength % VENC_ALIGNMENT_SIZE);

				memset(pstEncoder->h264NALHeader +
							   pstEncoder->h264NALHeaderLength,
					   0x0, padding);
				pstEncoder->h264NALHeaderLength += padding;
			}
		} else {
			VENC_ERROR("HXENC_H264StrmStart : %d\n", ret);
		}

		pstEncoder->tb = 0;
	}

	if (pstEncoder->setIDRFrame == TRUE) {
		pstEncoder->intraPeriodCnt = 0;
		pstEncoder->setIDRFrame = FALSE;
	}

	if (pstEncoder->intraPeriodCnt == 0) {
		encIn.codingType = HXENC_INTRA_FRAME;
	} else if (pstEncoder->eFrameType != LX_VENC_FRAME_TYPE_PROGRESSIVE &&
			   pstEncoder->intraPeriodCnt == 1) {
		encIn.codingType = HXENC_NONIDR_INTRA_FRAME;
	} else {
		encIn.codingType = HXENC_PREDICTED_FRAME;
	}

	// Setup encoder input
	{
		encIn.busLuma =
				pstEncParams->u32YBase; //Physical address of Y plain (Y)
		encIn.busChromaU =
				pstEncParams->u32CBase; //Physical address of C plain (UV)
		encIn.busChromaV = 0; //Not used in 4:2:0 format
	}

	_H264SetNextInput(&pstEncoder->memOSB, &encIn, pstEncoder->minBufferLength);

	H1EncodeSetTime(pstEncoder->id, 0);

	if (GET_VENC_CFG_CTRL_INDEX(VENC_CFG_CTRL_MONITOR)) {
		monitorTime[0] = H1ENC_NowMS();
	}

	ret = HXENC_H264StrmEncode(pstEncoder->pEncInst, &encIn, &encOut);

	encodingTime = H1EncodeGetTime(pstEncoder->id);

	if (GET_VENC_CFG_CTRL_INDEX(VENC_CFG_CTRL_MONITOR)) {
		UINT32 hw_ms = encodingTime / 1000;
		UINT32 hw_us = encodingTime % 1000;

		monitorTime[1] = H1ENC_NowMS();

		VENC_DEBUG(
				"Encoding Time: [HW Clock: %d.%03d(ms)], [SW Timer: %lld(ms)]",
				hw_ms, hw_us, monitorTime[1] - monitorTime[0]);
	}

	switch (ret) {
	case HXENC_FRAME_READY: {
		H1ENCODE_AU_TYPE_T au_type;

		if (encOut.streamSize == 0) {
			VENC_WARN("Output stream size is 0.\n");
			break;
		}

		if (encIn.codingType == HXENC_INTRA_FRAME)
			au_type = H1ENCODE_AU_TYPE_I;
		else
			au_type = H1ENCODE_AU_TYPE_P;

		pStreamList = H1ENC_StreamListNew();
		pstEncParams->pStreamList = pStreamList;

		// Adding AUD
		if (encIn.codingType == HXENC_INTRA_FRAME) {
			H1ENC_StreamInfoPush(pStreamList, (void *)H264NAL_AUD[0], 8);
		} else {
			H1ENC_StreamInfoPush(pStreamList, (void *)H264NAL_AUD[2], 8);
		}

		// Adding SPS/PPS
		if (pstEncoder->intraPeriodCnt == 0) {
			H1ENC_StreamInfoPush(pStreamList, (void *)pstEncoder->h264NALHeader,
								 pstEncoder->h264NALHeaderLength);
		}

		// Add ES Stream

		encOut.streamSize += _H264SetWriteOffset(&pstEncoder->memOSB,
												 encOut.streamSize, TRUE);
		H1ENC_StreamInfoPush(pStreamList, encIn.pOutBuf, encOut.streamSize);

		pstEncParams->au_type = au_type;
		pstEncParams->u32EncodingTime = encodingTime;
		pstEncParams->pMemESB = &pstEncoder->memESB;
		pstEncParams->pMemAUI = &pstEncoder->memAUI;
		pstEncParams->u32FrameIndex = pstEncoder->codedFrameCnt;

		H1ENC_CMN_WorkQEnqueue(pstEncoder, pstEncParams);
	} break;
	default: {
		VENC_ERROR("HXENC_H264StrmEncode:NOT_OK(%d)\n", ret);
	} break;
	}

	if (encOut.codingType != HXENC_NOTCODED_FRAME) {
		if (pstEncoder->eFrameType != LX_VENC_FRAME_TYPE_PROGRESSIVE) {
			pstEncoder->tb++;
			pstEncoder->tb = pstEncoder->tb % 2;
		}

		pstEncoder->intraPeriodCnt++;

		pstEncoder->codedFrameCnt++;
	}

	if (pstEncoder->intraPeriodCnt > (pstEncoder->gopLength - 1)) {
		pstEncoder->intraPeriodCnt = 0;
	}

	if (pstEncoder->bIsFirstFrame) {
		pstEncoder->bIsFirstFrame = FALSE;
	}

	if (ret == HXENC_FRAME_READY || ret == HXENC_OK) {
		return RET_OK;
	} else {
		return RET_ERROR;
	}
}

static u64 monitorTime[4] = {};

int H1ENC_H264EncodeAsync(H1ENCODE_API_T *pstEncoder,
						  H1ENCODE_ENC_PARAMS_T *pstEncParams)
{
	HXENC_RET_T ret = HXENC_ERROR;
	HXENC_INPUT_T encIn = {};
	//HXENC_H264_OUTPUT_T encOut = {0};

	//u32 encodingTime = 0;
	//struct list_head *pStreamList;

	if (pstEncoder == NULL || pstEncoder->pEncInst == NULL ||
		pstEncoder->isEncodeOpened == FALSE) {
		return RET_ERROR;
	}

	ret = HXENC_FRAME_READY;

	if (pstEncoder->bIsFirstFrame)
		encIn.timeIncrement = 0;
	else if (pstEncoder->eFrameType == LX_VENC_FRAME_TYPE_PROGRESSIVE)
		encIn.timeIncrement = pstEncoder->frameRateDenom * 2;
	else
		encIn.timeIncrement = pstEncoder->frameRateDenom;

	if (pstEncoder->bIsFirstFrame) {
		HXENC_H264_OUTPUT_T encOut = {};

		_H264SetNextInput(&pstEncoder->memOSB, &encIn,
						  pstEncoder->minBufferLength);
		ret = HXENC_H264StrmStart(pstEncoder->pEncInst, &encIn, &encOut);
		if (ret == HXENC_OK) {
			memcpy(pstEncoder->h264NALHeader, encIn.pOutBuf, encOut.streamSize);
			pstEncoder->h264NALHeaderLength = encOut.streamSize;

			if ((pstEncoder->h264NALHeaderLength % VENC_ALIGNMENT_SIZE) > 0) {
				int padding =
						VENC_ALIGNMENT_SIZE -
						(pstEncoder->h264NALHeaderLength % VENC_ALIGNMENT_SIZE);

				memset(pstEncoder->h264NALHeader +
							   pstEncoder->h264NALHeaderLength,
					   0x0, padding);
				pstEncoder->h264NALHeaderLength += padding;
			}
		} else {
			VENC_ERROR("HXENC_H264StrmStart : %d\n", ret);
		}

		pstEncoder->tb = 0;
	}

	if (pstEncoder->setIDRFrame == TRUE) {
		pstEncoder->intraPeriodCnt = 0;
		pstEncoder->setIDRFrame = FALSE;
	}

	if (pstEncoder->intraPeriodCnt == 0) {
		encIn.codingType = HXENC_INTRA_FRAME;
	} else if (pstEncoder->eFrameType != LX_VENC_FRAME_TYPE_PROGRESSIVE &&
			   pstEncoder->intraPeriodCnt == 1) {
		encIn.codingType = HXENC_NONIDR_INTRA_FRAME;
	} else {
		encIn.codingType = HXENC_PREDICTED_FRAME;
	}

	// Setup encoder input
	{
		encIn.busLuma =
				pstEncParams->u32YBase; //Physical address of Y plain (Y)
		encIn.busChromaU =
				pstEncParams->u32CBase; //Physical address of C plain (UV)
		encIn.busChromaV = 0; //Not used in 4:2:0 format
		encIn.timestamp = pstEncParams->u32Timestamp;
	}

	_H264SetNextInput(&pstEncoder->memOSB, &encIn, pstEncoder->minBufferLength);

	H1EncodeSetTime(pstEncoder->id, 0);

	if (GET_VENC_CFG_CTRL_INDEX(VENC_CFG_CTRL_MONITOR)) {
		monitorTime[pstEncoder->id * 2] = H1ENC_NowMS();
	}

	ret = HXENC_H264StrmEncodeAsync(pstEncoder->pEncInst, &encIn);

	//VENC_ERROR("HXENC_H264StrmEncodeAsync = %d\n", ret);

	return ret;
}

int H1ENC_H264EncodeDone(H1ENCODE_API_T *pstEncoder,
						 H1ENCODE_ENC_PARAMS_T *pstEncParams)
{
	HXENC_RET_T ret = HXENC_ERROR;
	HXENC_INPUT_T encIn = {};
	HXENC_H264_OUTPUT_T encOut = {};

	u32 encodingTime = 0;

	if (pstEncoder == NULL || pstEncoder->pEncInst == NULL ||
		pstEncoder->isEncodeOpened == FALSE) {
		return RET_ERROR;
	}

	encodingTime = H1EncodeGetTime(pstEncoder->id);

	if (GET_VENC_CFG_CTRL_INDEX(VENC_CFG_CTRL_DEBUG_WORST)) {
		mdelay(5 + encodingTime % 7);
		encodingTime = H1EncodeGetTime(pstEncoder->id);
	} else if (GET_VENC_CFG_CTRL_INDEX(VENC_CFG_CTRL_MONITOR)) {
		UINT32 hw_ms = encodingTime / 1000;
		UINT32 hw_us = encodingTime % 1000;

		monitorTime[pstEncoder->id * 2 + 1] = H1ENC_NowMS();

		VENC_DEBUG(
				"[%d] Encoding Time: [HW Clock: %d.%03d(ms)], [SW Timer: %lld(ms)]",
				pstEncoder->id, hw_ms, hw_us,
				monitorTime[pstEncoder->id * 2 + 1] -
						monitorTime[pstEncoder->id * 2]);
	}

	// Get result of encode
	ret = HXENC_H264StrmEncodeDone(pstEncoder->pEncInst, &encIn, &encOut);

	if (GET_VENC_CFG_CTRL_INDEX(VENC_CFG_CTRL_DEBUG_WORST)) {
		if ((pstEncoder->codedFrameCnt + 1) % 30 == 0) {
			VENC_DEBUG("[%d] Make delay for testing.\n", pstEncoder->id);
			mdelay(13);
		}

		if (GET_VENC_CFG_CTRL_INDEX(VENC_CFG_CTRL_MONITOR)) {
			UINT32 hw_ms = encodingTime / 1000;
			UINT32 hw_us = encodingTime % 1000;

			monitorTime[pstEncoder->id * 2 + 1] = H1ENC_NowMS();

			VENC_DEBUG(
					"[%d] Encoding Time: [HW Clock: %d.%03d(ms)], [SW Timer: %lld(ms)]",
					pstEncoder->id, hw_ms, hw_us,
					monitorTime[pstEncoder->id * 2 + 1] -
							monitorTime[pstEncoder->id * 2]);
		}
	}

	switch (ret) {
	case HXENC_FRAME_READY: {
		H1ENCODE_AU_TYPE_T au_type;
		struct list_head *pStreamList;

		if (encOut.streamSize == 0) {
			VENC_WARN("Output stream size is 0.\n");
			break;
		}

		if (encOut.codingType == HXENC_INTRA_FRAME)
			au_type = H1ENCODE_AU_TYPE_I;
		else
			au_type = H1ENCODE_AU_TYPE_P;

		pStreamList = H1ENC_StreamListNew();
		pstEncParams->pStreamList = pStreamList;

		// Adding AUD
		if (encOut.codingType == HXENC_INTRA_FRAME) {
			H1ENC_StreamInfoPush(pStreamList, (void *)H264NAL_AUD[0], 8);
		} else {
			H1ENC_StreamInfoPush(pStreamList, (void *)H264NAL_AUD[2], 8);
		}

		// Adding SPS/PPS
		if (pstEncoder->intraPeriodCnt == 0) {
			H1ENC_StreamInfoPush(pStreamList, (void *)pstEncoder->h264NALHeader,
								 pstEncoder->h264NALHeaderLength);
		}

		// Add ES Stream

		encOut.streamSize += _H264SetWriteOffset(&pstEncoder->memOSB,
												 encOut.streamSize, TRUE);
		H1ENC_StreamInfoPush(pStreamList, encIn.pOutBuf, encOut.streamSize);

		//printk("%s: after _H264SetWriteOffset()\n", __F__);
		pstEncParams->id = pstEncoder->id;
		pstEncParams->u32Timestamp = encIn.timestamp;
		pstEncParams->au_type = au_type;
		pstEncParams->u32EncodingTime = encodingTime;
		pstEncParams->pMemESB = &pstEncoder->memESB;
		pstEncParams->pMemAUI = &pstEncoder->memAUI;
		pstEncParams->u32FrameIndex = pstEncoder->codedFrameCnt;
		if (pstEncoder->eFrameType != LX_VENC_FRAME_TYPE_PROGRESSIVE) {
			pstEncParams->frameType = pstEncoder->tb ?
											  LX_VENC_FRAME_TYPE_BOTTOM :
											  LX_VENC_FRAME_TYPE_TOP;
		} else {
			pstEncParams->frameType = LX_VENC_FRAME_TYPE_PROGRESSIVE;
		}

		H1ENC_CMN_WorkQEnqueue(pstEncoder, pstEncParams);
	} break;
	default: {
		VENC_ERROR("HXENC_H264StrmEncode:NOT_OK(%d)\n", ret);

		if (ret == HXENC_HW_TIMEOUT) {
			VENC_ERROR("encodingTime = %d.%dms\n", encodingTime / 1000,
					   encodingTime % 1000);
		}
	} break;
	}

	if (encOut.codingType != HXENC_NOTCODED_FRAME) {
		if (pstEncoder->eFrameType != LX_VENC_FRAME_TYPE_PROGRESSIVE) {
			pstEncoder->tb++;
			pstEncoder->tb = pstEncoder->tb % 2;
		}
		pstEncoder->intraPeriodCnt++;
		pstEncoder->codedFrameCnt++;
	}

	if (pstEncoder->intraPeriodCnt > (pstEncoder->gopLength - 1)) {
		pstEncoder->intraPeriodCnt = 0;
	}

	if (pstEncoder->bIsFirstFrame) {
		pstEncoder->bIsFirstFrame = FALSE;
	}

	if (ret == HXENC_FRAME_READY || ret == HXENC_OK) {
		return RET_OK;
	} else {
		return RET_ERROR;
	}
}
