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
#include <linux/slab.h>
#include <linux/delay.h> // for msleep()
#include <linux/io.h>

#include "h1encode.h"
#include "h1encode_wrapper.h"
#include "hx280enc.h"

#include "memalloc.h"

#include "venc_h13b0_regprep.h"
#include "venc_kapi.h"
#include "venc_ipc_reg.h"
/*-----------------------------------------------------------------------------
	Constant Definitions
-----------------------------------------------------------------------------*/

/*-----------------------------------------------------------------------------
	Macro Definitions
-----------------------------------------------------------------------------*/

#define H1ENCODE_LOCK(id) spin_lock(&gpH1Encode[id].lock)
#define H1ENCODE_UNLOCK(id) spin_unlock(&gpH1Encode[id].lock)
#define H1ENCODE_LOCK_IRQ(id) spin_lock_irqsave(&gpH1Encode[id].lock, flags)
#define H1ENCODE_UNLOCK_IRQ(id)                                                \
	spin_unlock_irqrestore(&gpH1Encode[id].lock, flags)

/*-----------------------------------------------------------------------------
	Type Definitions
-----------------------------------------------------------------------------*/

/*-----------------------------------------------------------------------------
	External Function Prototype Declarations
-----------------------------------------------------------------------------*/

/*-----------------------------------------------------------------------------
	External Variables
-----------------------------------------------------------------------------*/
H1ENCODE_T *gpH1Encode;

/*-----------------------------------------------------------------------------
	global Functions
-----------------------------------------------------------------------------*/
#ifdef H1ENCODE_DEBUG_MEM_LEAK
atomic_t encparams_count = ATOMIC_INIT(0);
#endif

static struct h1_device *h1_dev;

/*-----------------------------------------------------------------------------
	Static Function Prototypes Declarations
-----------------------------------------------------------------------------*/
static int H1EncodeMemoryInit(struct h1_ctx *ctx);
static int H1EncodeMemoryCleanup(struct h1_ctx *ctx);
static void H1EncodeReset(struct h1_ctx *ctx);

static void H1EncodeReadIPC(int id, H1ENCODE_IPC_STATUS_T *pstPrepStatus);
static int H1EncodeStop(struct h1_ctx *ctx);

static void _InterruptEnableVsync(int id, BOOLEAN enable);

static void H1EncodeVsyncHandler(struct h1_ctx *ctx);
static void H1EncodeDoVsync(struct h1_ctx *ctx);

static int H1EncodeEncode(struct h1_ctx *ctx, H1ENCODE_IPC_STATUS_T *pstPrep,
						  UINT32 gstc);
static void encode_work_func(struct work_struct *work);
static void encode_done_work_func(struct work_struct *work);


/*-----------------------------------------------------------------------------
	Static Variables
-----------------------------------------------------------------------------*/
static OS_EVENT_T gstEventH1;

static const u32 H1ENCODE_VUI_FRAMERATE[][3] = {
	// num_units_in_tick, time_scale, framerate code
	{ 0, 0, LX_VENC_FRAME_RATE_NONE }, // NONE
	{ 1001, 24000,
	  LX_VENC_FRAME_RATE_23HZ }, // 23.98 Hz                             H1ENCODE_FRAMERATECODE_MIN
	{ 1000, 24000, LX_VENC_FRAME_RATE_24HZ }, // 24 Hz
	{ 1000, 25000, LX_VENC_FRAME_RATE_25HZ }, // 25 Hz
	{ 1001, 30000, LX_VENC_FRAME_RATE_29HZ }, // 29.97 Hz
	{ 1000, 30000, LX_VENC_FRAME_RATE_30HZ }, // 30 Hz
	{ 1000, 50000, LX_VENC_FRAME_RATE_50HZ }, // 50 Hz
	{ 1001, 60000, LX_VENC_FRAME_RATE_59HZ }, // 59.94 Hz
	{ 1000, 60000, LX_VENC_FRAME_RATE_60HZ }, // 60 Hz
	{ 1000, 15000,
	  LX_VENC_FRAME_RATE_15HZ }, // 30 Hz (Only for LGE) H1ENCODE_FRAMERATECODE_MAX
};

/*=============================================================================
	Implementation Group
=============================================================================*/

////////////////////////////////////////////////////////////////////////////////
//
//      Common functions
//
////////////////////////////////////////////////////////////////////////////////

extern void ClockGateOn(int id);
extern void ClockGateOff(int id);

unsigned long long H1ENC_NowMS(void)
{
	unsigned long long msec;

#if LINUX_VERSION_CODE >= KERNEL_VERSION(5, 4, 0)
	msec = ktime_get_real_ns() / NSEC_PER_MSEC;
#else
	struct timeval now;
	do_gettimeofday(&now);

	msec = ((unsigned long long)now.tv_sec * 1000 + now.tv_usec / 1000);
#endif

	return msec;
}

long long H1ENC_NowUS(void)
{
	long long usec;

#if LINUX_VERSION_CODE >= KERNEL_VERSION(5, 4, 0)
	usec = ktime_get_real_ns() / NSEC_PER_USEC;
#else
	struct timeval now;
	do_gettimeofday(&now);

	usec = ((long long)now.tv_sec * 1000000 + now.tv_usec);
#endif

	return usec;
}

#ifdef H1ENCODE_USE_LOGFILE
static OS_FILE_T _logFile;

int _LOG_Write(const char *format, ...)
{
	int len;
	char buf[128];
	va_list args;

	va_start(args, format);
	len = snprintf(buf, sizeof(buf), format, args);
	va_end(args);

	if (RET_OK != OS_OpenFile(&_logFile, LOGFILE_NAME,
							  O_CREAT | O_APPEND | O_LARGEFILE, 0666)) {
		return RET_ERROR;
	}

	len = OS_WriteFile(&_logFile, (char *)buf, len);

	OS_CloseFile(&_logFile);

	return len;
}

int _LOG_WriteTime(struct timeval *pstTime)
{
	int len = 0;
	struct timeval curTime;

	if (pstTime != NULL) {
		curTime = *pstTime;
	} else {
		do_gettimeofday(&curTime);
	}

	char buf[128];

	len = snprintf(buf, sizeof(buf), "%lu.%06lu,", curTime.tv_sec,
				   curTime.tv_usec);

	if (RET_OK != OS_OpenFile(&_logFile, LOGFILE_NAME,
							  O_CREAT | O_APPEND | O_LARGEFILE, 0666)) {
		return RET_ERROR;
	}

	len = OS_WriteFile(&_logFile, (char *)buf, len);

	OS_CloseFile(&_logFile);

	return len;
}

#else
#define H1ENCODE_LOG(format, args...)
#endif

////////////////////////////////////////////////////////////////////////////////
//
//      Memory Allocator
//
////////////////////////////////////////////////////////////////////////////////

H1ENCODE_ENC_PARAMS_T *H1ENC_CMN_EncParamAlloc(void)
{
	H1ENCODE_ENC_PARAMS_T *pstEncParams = NULL;
	int retry = 5;

	while (pstEncParams == NULL && retry > 0) {
		pstEncParams = kmalloc(sizeof(H1ENCODE_ENC_PARAMS_T), GFP_ATOMIC);
		retry--;
	}

#ifdef H1ENCODE_DEBUG_MEM_LEAK
	atomic_inc(&encparams_count);
#endif

	return pstEncParams;
}

void H1ENC_CMN_EncParamFree(H1ENCODE_ENC_PARAMS_T *pstEncParams)
{
	if (pstEncParams != NULL) {
		kfree(pstEncParams);
#ifdef H1ENCODE_DEBUG_MEM_LEAK
		atomic_dec(&encparams_count);
#endif
	}
}

////////////////////////////////////////////////////////////////////////////////
//
//      WorkQueue
//
////////////////////////////////////////////////////////////////////////////////

static struct workqueue_struct *venc_workqueue;

void H1ENC_CMN_WorkQEncodeBH(struct work_struct *work)
{
	H1ENCODE_ENC_PARAMS_T *pstEncParams = (H1ENCODE_ENC_PARAMS_T *)work;
	u32 u32ESBCurrentStart = 0;
	u32 u32ESBStreamSize = 0;
	u32 streamBase;
	u32 streamSize;

	H1ENCODE_MEM_T *pMemESB = NULL;
	H1ENCODE_MEM_T *pMemAUI = NULL;

	struct list_head *pStreamList;

	//TRACE_ENTER();

	if (pstEncParams == NULL) {
		return;
	}

	pMemESB = pstEncParams->pMemESB;
	pMemAUI = pstEncParams->pMemAUI;
	pStreamList = pstEncParams->pStreamList;

	if (pMemESB == NULL || pMemAUI == NULL || pStreamList == NULL) {
		VENC_ERROR("parameter is null\n");
		return;
	}

	u32ESBCurrentStart = pMemESB->u32WriteOffset;

	streamBase = pMemESB->u32Phys + pMemESB->u32WriteOffset;
	streamSize = H1ENC_StreamListCopy2Mem(pStreamList, pMemESB);

	if (pMemESB->u32WriteOffset < u32ESBCurrentStart) {
		// wrap-around
		u32ESBStreamSize = pMemESB->u32WriteOffset +
						   (pMemESB->u32Size - u32ESBCurrentStart);
	} else {
		u32ESBStreamSize = pMemESB->u32WriteOffset - u32ESBCurrentStart;
	}

	// Create aui data & Notify encode done
	//if ( au_type == H1ENCODE_AU_TYPE_I || au_type == H1ENCODE_AU_TYPE_P )
	{
		H1ENCODE_AUI_T stAUI;
		struct h1_ctx *ctx = NULL;
		bool found = false;

		list_for_each_entry (ctx, &h1_dev->ctx_list, list) {
			VENC_DEBUG("ctx %d\n", ctx->id);
			if (ctx->id == pstEncParams->id) {
				VENC_DEBUG("%p, found\n", ctx);
				found = true;
				break;
			}
		}

		if (!found)
			goto error;

		stAUI.au_type = pstEncParams->au_type;
		stAUI.unit_size = streamSize;
		stAUI.unit_start = streamBase;
#ifdef H1ENCODE_DEBUG_SAVE_DURATION
		stAUI.index = (pstEncParams->u32FrameIndex & 0xFFFF); // 16bit
		stAUI.duration = pstEncParams->u32EncodingTime;
#else
		stAUI.index = pstEncParams->u32FrameIndex;
#endif
		stAUI.timestamp = pstEncParams->u32Timestamp;

#if 0
        VENC_DEBUG ("AUI={.type=%d .size=%08x .base=%08x .index=%4d .timestamp=%08x .dur=%4d}\n",
                    pstEncParams->au_type, streamSize, streamBase, pstEncParams->u32FrameIndex,
                    pstEncParams->u32Timestamp, pstEncParams->u32EncodingTime);
#endif

#ifdef H1ENCODE_DEBUG_AUI_SEQ
		SEQ_LOCK();

		if (pstEncParams->u32FrameIndex != gNextAUISeq) {
			VENC_WARN("H1ENCODE_DEBUG_AUI_SEQ: AUI Sequence is changed.\n");
		}

		gNextAUISeq = pstEncParams->u32FrameIndex + 1;

		SEQ_UNLOCK();
#endif

		H1EncodeAUIWrite(pMemAUI, stAUI);

		// Should be update status before encode done notification
		ctx->u32EncodedFrames++;
		ctx->u32EncodedTime = pstEncParams->u32EncodingTime;
		// Encode done notification
		{
			UINT32 ui32ESWptr, ui32ESRptr;
			UINT32 ui32AUIWptr, ui32AUIRptr;

			ui32ESWptr = pMemESB->u32Phys + pMemESB->u32WriteOffset;
			ui32ESRptr = pMemESB->u32Phys + pMemESB->u32ReadOffset;
			ui32AUIWptr = pMemAUI->u32Phys + pMemAUI->u32WriteOffset;
			ui32AUIRptr = pMemAUI->u32Phys + pMemAUI->u32ReadOffset;

			// Flash ES buffer when buffer overflow
			if ((ctx->output_status.ui32ESRptr <= ui32ESWptr) &&
				(ui32ESWptr <= ctx->output_status.ui32ESWptr)) {
				ctx->output_status.ui32ESRptr = ui32ESRptr;
			}
			ctx->output_status.ui32ESWptr = ui32ESWptr;

			// Flash AUI buffer when buffer overflow
			if ((ctx->output_status.ui32AUIRptr <= ui32AUIWptr) &&
				(ui32AUIWptr <= ctx->output_status.ui32AUIWptr)) {
				ctx->output_status.ui32AUIRptr = ui32AUIRptr;
			}
			ctx->output_status.ui32AUIWptr = ui32AUIWptr;

			// 기존 venc와 호환을 위해서 GetOutput ioctl용 이벤트 kick
			//OS_SendEvent( &gstEvent, VENC_EVENT_ES_WPTR );
			ctx->eventEncodeDoneWakeup++;
			wake_up_interruptible(&ctx->wqEncodeDone);
		}
	}
error:
	// Free all related resource
	H1ENC_StreamListFree(pStreamList);

	// work is pointer of H1ENCODE_ENC_PARAMS_T type.
	// it has been allocated by H1EncodeEncode function.
	// it should be freed by current function.
	H1ENC_CMN_EncParamFree(pstEncParams);

	//TRACE_EXIT();

	return;
}

int H1ENC_CMN_WorkQEnqueue(H1ENCODE_API_T *pstEncoder,
						   H1ENCODE_ENC_PARAMS_T *pstEncParams)
{
	int ret = RET_OK;

	//TRACE_ENTER();

	if (venc_workqueue == NULL) {
		VENC_ERROR("workqueue is not created.\n");

		H1ENC_CMN_EncParamFree(pstEncParams);

		ret = RET_ERROR;
	} else {
		if (pstEncParams != NULL) {
			INIT_WORK((struct work_struct *)pstEncParams,
					  (void *)&H1ENC_CMN_WorkQEncodeBH);
			ret = queue_work(venc_workqueue,
							 (struct work_struct *)pstEncParams);
		}
	}

	//TRACE_EXIT();

	return ret;
}

static void H1EncodeHX280ISR(unsigned long id)
{
	// reference from hx286enc_isr() at hx280enc.c:413
	UINT32 irq_status;
	struct h1_ctx *ctx = NULL;

	// TODO1: find ctx from job list
	ctx = list_first_entry(&h1_dev->ctx_list, struct h1_ctx, list);
	VENC_DEBUG("%p, pstEncoder %p\n", ctx, ctx->pstEncoder);

	// 1. save irq status & clear irq status
	irq_status = HXENC_ReadIRQ(id);

	VENC_DEBUG("irq_status %d\n", irq_status);
	if (irq_status & 0x01) {
		// 2. Clear IRQ and sllice ready interrupt bit
		HXENC_WriteIRQ(id, irq_status & (~0x101));

		// Handle slice ready interrupts. The reference implementation
		// doesn't signal slice ready interrupts to EWL.
		// The EWL will poll the slices ready register value.
		if ((irq_status & 0x1FE) == 0x100) {
			// Slice ready IRQ handled
			return;
		}

		// 2. kick event
		HXENC_WakeupIRQ(id);

		queue_work(system_highpri_wq, &h1_dev->encode_done_work);

#ifdef H1ENCODE_USE_LOGFILE
		do_gettimeofday(&_irqTime);
#endif
	}
}

#define PQE_INTR_MASK (1 << 1)
static void save_pqe_picture_info(struct h1_ctx *ctx,
								  H1ENCODE_IPC_STATUS_T *prep,
								  VENC_PQE_IPC_REG_T *pic_info)
{
	prep->frameType = pic_info->pic_info.frm_struct;
	prep->frameRateCode = pic_info->seqinfo.frm_rate;
	prep->inWidth = pic_info->de_dsize.hsize;
	prep->inHeight = pic_info->de_dsize.vsize;
	prep->yBase = pic_info->y_addr.addr;
	prep->cBase = pic_info->c_addr.addr;
	prep->yStride = pic_info->y_stride.stride;
	prep->cStride = pic_info->c_stride.stride;
	prep->pqe_id = pic_info->de_status.de_dec_id;
	// Always set top-field first flag
	prep->topFieldFirst = TRUE;

	if (ctx->ui32TotalVsync) {
		VENC_DEBUG("[%d] %d %d %d %d %d %X %X\n", prep->pqe_id, prep->frameType,
				   prep->frameRateCode, prep->inWidth, prep->inHeight,
				   prep->yStride, prep->yBase, prep->cBase);
	} else {
		VENC_NOTI("[%d] %d %d %d %d %d %X %X\n", prep->pqe_id, prep->frameType,
				  prep->frameRateCode, prep->inWidth, prep->inHeight,
				  prep->yStride, prep->yBase, prep->cBase);
	}
}

static irqreturn_t H1EncodeHandler(int irq, void *dev_id)
{
	UINT32 status;
	int ret = IRQ_NONE;

	status = VENC_REG_InterruptRead(0);

	if (status) {
		struct h1_ctx *ctx;
		bool found = false;
		unsigned char pqe_id;

		VENC_REG_InterruptClear(0);

		if (status & PQE_INTR_MASK) // de_intr_st
		{
			H1ENCODE_IPC_STATUS_T prep_status = {};
			VENC_PQE_IPC_REG_T *picture_info = NULL;

			picture_info = (VENC_PQE_IPC_REG_T *)venc_get_pqe_ipc();
			pqe_id = picture_info->de_status.de_dec_id;

			// search h1 context with correspond pqe id
			list_for_each_entry (ctx, &h1_dev->ctx_list, list) {
				if (ctx->id == pqe_id) {
					found = true;
					VENC_DEBUG("%p, found (%d)\n", ctx, ctx->id);
					break;
				}
			}

			if (!found)
				return IRQ_NONE;

			// update timestamp
			if (ctx->eInputSource == LX_VENC_INPUT_SRC_DTV)
				ctx->u32CurrentPTS = VENC_REG_GetSTC(0, LX_VENC_TIMESTAMP_PTS) &
									 0x7FFFFFFF; // use 31bits(2013.06.25)
			else
				ctx->u32CurrentPTS = VENC_REG_GetSTC(0, LX_VENC_TIMESTAMP_GSTC);

			save_pqe_picture_info(ctx, &prep_status, picture_info);
			ctx->stPrepStatus = prep_status;
			OS_SendEvent(&gstEventH1, H1ENCODE_EVENT_THUMBNAIL);

			H1EncodeVsyncHandler(ctx);

			ret = IRQ_HANDLED;
		}

		if (status & 0x4) // intr_h1enc
		{
			H1EncodeHX280ISR(0);

			ret = IRQ_HANDLED;
		}
	}

	return ret;
}

int H1EncodeInitializeIRQ(int core)
{
	int ret = 0;

	/* initialize interrupt */
	ret = request_irq(gpstVencConfig->core[core].irq_num, H1EncodeHandler,
					  IRQF_SHARED, "h1", (void *)h1_dev);

	return ret;
}

int H1EncodeFinalizeIRQ(int core)
{
	int ret = 0;

	free_irq(gpstVencConfig->core[core].irq_num, (void *)gpstVencConfig);

	return ret;
}

void H1EncodeInitialize(void)
{
	h1_dev = kzalloc(sizeof(*h1_dev), GFP_KERNEL);
	if (!h1_dev) {
		VENC_ERROR("alloc fail\n");
		return;
	}

	mutex_init(&h1_dev->mutex_lock);
	spin_lock_init(&h1_dev->spinlock);

	INIT_LIST_HEAD(&h1_dev->ctx_list);
	INIT_LIST_HEAD(&h1_dev->job_list);

	OS_InitEvent(&gstEventH1);

	INIT_WORK(&h1_dev->encode_work, encode_work_func);
	INIT_WORK(&h1_dev->encode_done_work, encode_done_work_func);

	venc_workqueue = create_singlethread_workqueue("venc_workqueue");
	if (venc_workqueue == NULL)
		VENC_ERROR("workqueue allocation failed\n");

	H1EncodeInitializeIRQ(0);

	VENC_NOTI("h1 initialized\n");
}

void H1EncodeFinalize(void)
{
	int i = 0;

	for (i = 0; i < gpstVencConfig->num_device; i++) {
		//free_irq( gpstVencConfig->core[i].irq_num, (void *)gpstVencConfig);
		H1EncodeFinalizeIRQ(i);
	}

	if (venc_workqueue == NULL)
		VENC_ERROR("workqueue is NULL\n");
	else {
		destroy_workqueue(venc_workqueue);
		venc_workqueue = NULL;
	}
}

static void init_h1_device(void)
{
	ClockGateOn(0);
	hx280enc_open(0);

	VENC_REG_Init(0, gpstVencConfig->core[0]);

	VENC_REG_InterruptClear(0);
	VENC_REG_InterruptEnable(0, TRUE);
	_InterruptEnableVsync(0, TRUE);
}

struct h1_ctx *H1EncodeOpen(void)
{
	struct h1_ctx *ctx = kzalloc(sizeof(*ctx), GFP_KERNEL);
	if (!ctx) {
		VENC_ERROR("alloc fail\n");
		return NULL;
	}

	mutex_init(&ctx->mutex_lock);
	spin_lock_init(&ctx->spinlock);
	init_waitqueue_head(&ctx->wqEncodeDone);

	mutex_lock(&h1_dev->mutex_lock);
	list_add_tail(&ctx->list, &h1_dev->ctx_list);
	ctx->id = h1_dev->ctx_count; // TODO: id will be received from user?
	h1_dev->ctx_count++;
	if (h1_dev->ctx_count == 1) {
		init_h1_device();
	}
	mutex_unlock(&h1_dev->mutex_lock);

	return ctx;
}

static void release_h1_device(void)
{
	_InterruptEnableVsync(0, FALSE);

	VENC_REG_InterruptEnable(0, FALSE);
	VENC_REG_InterruptClear(0);
	VENC_REG_Cleanup(0);

	hx280enc_close(0);
	ClockGateOff(0);
}

int H1EncodeClose(struct h1_ctx *ctx)
{
	if (ctx->eStatus == H1ENCODE_STATUS_TYPE_START) {
		H1EncodeStop(ctx);
		ctx->eStatus = H1ENCODE_STATUS_TYPE_STOP;
	}

	mutex_lock(&h1_dev->mutex_lock);
	VENC_DEBUG("%p, w %p, o %p\n", ctx, h1_dev->work,
			   h1_dev->work ? h1_dev->work->owner : NULL);
	if (h1_dev->work && h1_dev->work->owner) {
		if (h1_dev->work->owner == ctx) {
			VENC_DEBUG("%p, free w %p\n", ctx, h1_dev->work);
			kfree(h1_dev->work);
			h1_dev->work = NULL;
		}
	}
	list_del(&ctx->list);
	h1_dev->ctx_count--;
	if (h1_dev->ctx_count == 0) {
		release_h1_device();
	}
	mutex_unlock(&h1_dev->mutex_lock);

	mutex_destroy(&ctx->mutex_lock);

	kfree(ctx);

	return RET_OK;
}

static int H1EncodeMemoryInit(struct h1_ctx *ctx)
{
	LX_VENC_MEM_USAGE_T const *mem_usage = NULL;

	mem_usage = gpstVencConfig->core[0].mem_usage;

	ctx->memOSB.u32Size = mem_usage->cpb.size;
	if (ctx->stInput.width && ctx->stInput.height) {
		unsigned int pic_size = 0;
		pic_size = (ctx->stInput.width >> 4) * (ctx->stInput.height >> 4);
		if (pic_size > 3600) { // exceed 1280x720
			ctx->memESB.u32Size = mem_usage->esb.size;
		} else if (pic_size > 880) { // exceed 640x360
			ctx->memESB.u32Size = mem_usage->esb.size >> 1;
		} else {
			ctx->memESB.u32Size = mem_usage->esb.size >> 2;
		}
	} else {
		ctx->memESB.u32Size = mem_usage->esb.size >> 1;
	}

	// Set CPB address & vmap_phys
	MemallocGetBuffer(0, ctx->memOSB.u32Size, &ctx->memOSB.u32Phys,
					  mem_usage->cpb.name);
	ctx->memOSB.u32Virt = vmap_phys(ctx->memOSB.u32Phys, ctx->memOSB.u32Size);

	if (ctx->memOSB.u32Virt == NULL) {
		VENC_ERROR("Error vmap_phys: Output frame buffer.\n");
		goto RETURN_ERROR;
	}

	// Set ES Buffer address & vmap_phys
	MemallocGetBuffer(0, ctx->memESB.u32Size, &ctx->memESB.u32Phys,
					  mem_usage->esb.name);
	ctx->memESB.u32Virt = vmap_phys(ctx->memESB.u32Phys, ctx->memESB.u32Size);

	// Clear ES Buffer
	memset(ctx->memESB.u32Virt, 0x0, ctx->memESB.u32Size);

	if (ctx->memESB.u32Virt == NULL) {
		VENC_ERROR("Error vmap_phys: ES buffer.\n");
		goto RETURN_ERROR;
	}

	// Set AUI Buffer address & vmap_phys
	MemallocGetBuffer(0, mem_usage->auib.size, &ctx->memAUI.u32Phys,
					  mem_usage->auib.name);
	ctx->memAUI.u32Size = mem_usage->auib.size;
	ctx->memAUI.u32Virt = vmap_phys(ctx->memAUI.u32Phys, ctx->memAUI.u32Size);

	// Clear AUI Buffer
	memset(ctx->memAUI.u32Virt, 0x0, ctx->memAUI.u32Size);

	if (ctx->memAUI.u32Virt == NULL) {
		VENC_ERROR("Error vmap_phys: AUI buffer.\n");
		goto RETURN_ERROR;
	}

	// Set Input frame image buffer for thumbnail
	if (mem_usage->thumb.size > 0) {
		MemallocGetBuffer(0, mem_usage->thumb.size, &ctx->memTFB.u32Phys,
						  mem_usage->thumb.name);
		ctx->memTFB.u32Size = mem_usage->thumb.size;
		ctx->memTFB.u32Virt =
				vmap_phys(ctx->memTFB.u32Phys, ctx->memTFB.u32Size);

		if (ctx->memTFB.u32Virt == NULL) {
			VENC_ERROR("Error vmap_phys: Input frame buffer.\n");
			goto RETURN_ERROR;
		}
	}

	return RET_OK;

RETURN_ERROR:
	H1EncodeMemoryCleanup(ctx);
	return RET_ERROR;
}

static int H1EncodeMemoryCleanup(struct h1_ctx *ctx)
{
	if (ctx->memESB.u32Virt != NULL) {
		vunmap_phys(ctx->memESB.u32Virt);
		MemallocFreeBuffer(0, ctx->memESB.u32Phys);
		ctx->memESB.u32Virt = NULL;
	}

	if (ctx->memAUI.u32Virt != NULL) {
		vunmap_phys(ctx->memAUI.u32Virt);
		MemallocFreeBuffer(0, ctx->memAUI.u32Phys);
		ctx->memAUI.u32Virt = NULL;
	}

	if (ctx->memOSB.u32Virt != NULL) {
		vunmap_phys(ctx->memOSB.u32Virt);
		MemallocFreeBuffer(0, ctx->memOSB.u32Phys);
		ctx->memOSB.u32Virt = NULL;
	}

	if (ctx->memTFB.u32Virt != NULL) {
		vunmap_phys(ctx->memTFB.u32Virt);
		MemallocFreeBuffer(0, ctx->memTFB.u32Phys);
		ctx->memTFB.u32Virt = NULL;
	}

	return RET_OK;
}

int H1EncodeGetBufferInfo(struct h1_ctx *ctx, LX_VENC_BUFFER_T *pstParams)
{
	LX_MEMCFG_T *pMemCfg = NULL;

	if (pstParams == NULL) {
		return RET_INVALID_PARAMS;
	}

	pMemCfg = (LX_MEMCFG_T *)gpstVencMemConfig;

	pstParams->ui32ESBufPhysBase = ctx->memESB.u32Phys;
	pstParams->ui32ESBufSize = ctx->memESB.u32Size;
	pstParams->ui32ESBufOffset = ctx->memESB.u32Phys - pMemCfg->base;

	pstParams->ui32AUIBufPhysBase = ctx->memAUI.u32Phys;
	pstParams->ui32AUIBufSize = ctx->memAUI.u32Size;
	pstParams->ui32AUIBufOffset = ctx->memAUI.u32Phys - pMemCfg->base;

	return RET_OK;
}

// Reset internal variables
static void H1EncodeReset(struct h1_ctx *ctx)
{
	ctx->memESB.u32ReadOffset = 0;
	ctx->memESB.u32WriteOffset = 0;

	ctx->memAUI.u32ReadOffset = 0;
	ctx->memAUI.u32WriteOffset = 0;
	ctx->u32AUIIndex = 0;

	ctx->u32AUIStreamSize = 0;

	ctx->u32EncodedFrames = 0;

	memset(ctx->arEncodeTimes, 0x0, sizeof(ctx->arEncodeTimes));
	ctx->u32EncodedTime = 0;
	ctx->timeIndex = 0;

	memset(ctx->arStreamSizes, 0x0, sizeof(ctx->arStreamSizes));
	ctx->u32EncodedBitrate = 0;
	ctx->sizeIndex = 0;

	ctx->ui32CountFrameSkip = 0;
	ctx->ui32CountFrameError = 0;
	ctx->ui32CountFrameDelay = 0;

	ctx->prevFrameType = LX_VENC_FRAME_TYPE_BOTTOM;

	if (ctx->pstEncoder != NULL) {
		ctx->pstEncoder->bIsFirstFrame = TRUE;
	}
}

int H1EncodeGetOutputBuffer(struct h1_ctx *ctx,
							LX_VENC_RECORD_OUTPUT_T *pstEncOutput)
{
	int ret = RET_OK;
	int timeout = 100;
	// Wait 100ms
	ctx->eventEncodeDoneWakeup = 0;
	ret = wait_event_interruptible_timeout(ctx->wqEncodeDone,
										   ctx->eventEncodeDoneWakeup > 0,
										   msecs_to_jiffies(timeout));

	ret = (ret == 0) ? RET_ERROR : RET_OK;

	pstEncOutput->ui32OffsetStart =
			ctx->output_status.ui32ESRptr - ctx->memESB.u32Phys;
	pstEncOutput->ui32OffsetEnd =
			ctx->output_status.ui32ESWptr - ctx->memESB.u32Phys;
	ctx->output_status.ui32ESRptr = ctx->output_status.ui32ESWptr;

	pstEncOutput->ui32AUIOffsetStart =
			ctx->output_status.ui32AUIRptr - ctx->memAUI.u32Phys;
	pstEncOutput->ui32AUIOffsetEnd =
			ctx->output_status.ui32AUIWptr - ctx->memAUI.u32Phys;
	ctx->output_status.ui32AUIRptr = ctx->output_status.ui32AUIWptr;

	return RET_OK;
}

int H1EncodeReadStatus(char *buffer)
{
	int i = 0;
	int len = 0;
	const static char *COMMAND_STATUS[4] = { "STOP", "STOP_PREPARE", "START",
											 "START_PREPARE" };

	if (buffer == NULL) {
		return 0;
	}

	for (i = 0; i < gpstVencConfig->num_device; i++) {
		int id = i;
		H1ENCODE_API_T *pstEncoder = NULL;

		H1ENCODE_LOCK(id);

		pstEncoder = gpH1Encode[id].pstEncoder;

		len += sprintf(buffer + len, "#### VENC Core#%d Status ####\n", i);

		if (gpH1Encode[id].eStatus < 4) {
			len += sprintf(buffer + len, "Command [%s]\n",
						   COMMAND_STATUS[gpH1Encode[id].eStatus]);
		}

		if (gpH1Encode[id].eStatus == H1ENCODE_STATUS_TYPE_START &&
			pstEncoder != NULL) {
			len += sprintf(buffer + len, "Input Source Type: %s\n",
						   (gpH1Encode[id].eInputSource ==
							LX_VENC_INPUT_SRC_DTV) ?
								   "DTV" :
								   "OTHERS");
			len += sprintf(buffer + len, "Output Format Type: %s\n",
						   (gpH1Encode[id].outputType ==
							LX_VENC_ENCODE_TYPE_H264) ?
								   "H.264" :
								   "VP8");
			len += sprintf(buffer + len, "Target Bitrate: %d bits/sec\n",
						   gpH1Encode[id].stInput.targetBitrate ?
								   gpH1Encode[id].stInput.targetBitrate :
								   pstEncoder->bitrate);
			len += sprintf(buffer + len,
						   "Resolution: %d x %d, Framerate: %d/%d\n",
						   pstEncoder->width, pstEncoder->height,
						   pstEncoder->frameRateDenom,
						   pstEncoder->frameRateNum);
			len += sprintf(buffer + len, "GOP Length: %d\n",
						   pstEncoder->gopLength);
		}
		len += sprintf(buffer + len, "\n");

		len += sprintf(buffer + len, "Buffer Status:\n");
		if (pstEncoder != NULL) {
			len += sprintf(buffer + len,
						   "     ES Buffer: 0x%08X ~ 0x%08X [0x%08X]\n",
						   gpH1Encode[id].memESB.u32Phys,
						   gpH1Encode[id].memESB.u32Phys +
								   gpH1Encode[id].memESB.u32Size,
						   pstEncoder->memESB.u32WriteOffset);
			len += sprintf(buffer + len,
						   "    AUI Buffer: 0x%08X ~ 0x%08X [0x%08X]\n",
						   gpH1Encode[id].memAUI.u32Phys,
						   gpH1Encode[id].memAUI.u32Phys +
								   gpH1Encode[id].memAUI.u32Size,
						   pstEncoder->memAUI.u32WriteOffset);
		} else {
			len += sprintf(buffer + len, "     ES Buffer: 0x%08X ~ 0x%08X\n",
						   gpH1Encode[id].memESB.u32Phys,
						   gpH1Encode[id].memESB.u32Phys +
								   gpH1Encode[id].memESB.u32Size);
			len += sprintf(buffer + len, "    AUI Buffer: 0x%08X ~ 0x%08X\n",
						   gpH1Encode[id].memAUI.u32Phys,
						   gpH1Encode[id].memAUI.u32Phys +
								   gpH1Encode[id].memAUI.u32Size);
		}

		len += sprintf(
				buffer + len,
				"Vsync Status: Total[%d], Skip[%d], Error[%d], Delay[%d]\n",
				gpH1Encode[id].ui32TotalVsync,
				gpH1Encode[id].ui32CountFrameSkip,
				gpH1Encode[id].ui32CountFrameError,
				gpH1Encode[id].ui32CountFrameDelay);
		len += sprintf(buffer + len, "\n");

		H1ENCODE_UNLOCK(id);
	}

	len += sprintf(buffer + len, "   Thread mode: Non-thread mode\n");
	//len += MemallocReadStatus( buffer + len );

#ifdef H1ENCODE_DEBUG_MEM_LEAK
	extern atomic_t aui_count;
	extern atomic_t api_count;

	len += sprintf(buffer + len, "DEBUG Check MEM Leak:\n");
	len += sprintf(buffer + len, "    ENC PARAM COUNT: %d\n",
				   encparams_count.counter);
	len += sprintf(buffer + len, "          API COUNT: %d\n",
				   api_count.counter);
	len += sprintf(buffer + len, "          AUI COUNT: %d\n",
				   aui_count.counter);
	len += sprintf(buffer + len, "\n");
#endif

	len += HXENC_ReadVersion(buffer + len);

	return len;
}

int H1EncodeCheckIPCRegister(int id)
{
	H1ENCODE_IPC_STATUS_T stPrepStatus;

	H1EncodeReadIPC(id, &stPrepStatus);

	return RET_OK;
}

static void H1EncodeReadIPC(int id, H1ENCODE_IPC_STATUS_T *pstPrepStatus)
{
	BOOLEAN _enableFlipTB = FALSE;

	// 사이즈, 포맷 정보를 PREP 레지스터에서 읽어옴.         (DE/VDEC에서 기록하는 내용)
	UINT32 yBase, cBase;
	int inHeight, inWidth;
	int yStride, cStride;
	int frm_rate;
	H1ENCODE_FRAME_TYPE_T frameType;
	BOOLEAN topFieldFirst = FALSE;
	UINT8 pqe_id;

	LX_VENC_REG_IPC_STATUS_T ipcStatus;

	if (pstPrepStatus == NULL) {
		return;
	}

	VENC_REG_CopyExternalRegs(id);
	VENC_REG_ReadIPCStatus(id, &ipcStatus);

	yBase = ipcStatus.yBase;
	cBase = ipcStatus.cBase;
	inHeight = ipcStatus.inHeight;
	inWidth = ipcStatus.inWidth;
	yStride = ipcStatus.yStride;
	cStride = ipcStatus.cStride;
	frameType = ipcStatus.frameType;
	frm_rate = ipcStatus.frameRateCode;
	pqe_id = ipcStatus.de_dec_id;
	// Always set top-field first flag.
	topFieldFirst = TRUE;

#ifdef H1ENCODE_DEBUG_SWAP_TB
	_enableFlipTB = TRUE;
#else
	_enableFlipTB = GET_VENC_CFG_CTRL_INDEX(VENC_CFG_CTRL_FLIP_TB);
#endif

	if (_enableFlipTB) {
		if (frameType == LX_VENC_FRAME_TYPE_TOP) {
			frameType = LX_VENC_FRAME_TYPE_BOTTOM;
		} else if (frameType == LX_VENC_FRAME_TYPE_BOTTOM) {
			frameType = LX_VENC_FRAME_TYPE_TOP;
		}
	}

	pstPrepStatus->yBase = yBase;
	pstPrepStatus->cBase = cBase;

	pstPrepStatus->inWidth = inWidth;
	pstPrepStatus->inHeight = inHeight;
	pstPrepStatus->yStride = yStride;
	pstPrepStatus->cStride = cStride;
	pstPrepStatus->frameType = frameType;
	pstPrepStatus->frameRateCode = frm_rate;
	pstPrepStatus->topFieldFirst = topFieldFirst;
	pstPrepStatus->pqe_id = pqe_id;

	return;
}

#define CALC_SIZE_YUV420(width, height)                                        \
	(((width) * (height)) + ((width) * (height) / 2))

static int _FrameCopy420(void *pY, void *pC, void *pTarget, u16 width,
						 u16 height)
{
	int ySize = width * height;
	int cSize = width * height / 2;

	//ySize = MROUND( ySize, 32 );
	//cSize = MROUND( cSize, 32 );

	if (pY == NULL || pC == NULL || pTarget == NULL) {
		return RET_ERROR;
	}

	// Copy Y Plane
	memcpy((void *)pTarget, (void *)pY, ySize);

	// Copy C Plane
	memcpy((void *)pTarget + ySize, (void *)pC, cSize);

	return RET_OK;
}

//
// copy frame with converting scan type from Interlaced to progressive
//
static int _FrameCopyAndConvertScanI2P420(void *pY, void *pC, void *pTarget,
										  u16 width, u16 height)
{
	//int totalLine = height + (height >> 1);
	UINT32 sourceOffset, targetOffset;
	UINT32 ySize = 0;
	int i;
	u16 height_y = height / 2;
	u16 height_c = height / 4;

	if (pY == NULL || pC == NULL || pTarget == NULL) {
		return RET_ERROR;
	}

	ySize = width * height;

	// Convert Y Plane
	for (i = 0; i < height_y; i++) {
		sourceOffset = width * i;
		targetOffset = width * 2 * i;

		// odd
		memcpy(pTarget + targetOffset, pY + sourceOffset, width);

		// even
		memcpy(pTarget + targetOffset + width, pY + sourceOffset, width);
	}

	// Convert C Plane
	for (i = 0; i < height_c; i++) {
		sourceOffset = width * i;
		targetOffset = width * 2 * (i + height_y);

		// odd
		memcpy(pTarget + targetOffset, pC + sourceOffset, width);

		// even
		memcpy(pTarget + targetOffset + width, pC + sourceOffset, width);
	}

	return RET_OK;
}

int H1EncodeGetFrameImage(int id, LX_VENC_RECORD_FRAME_IMAGE_T *pstFrameImage)
{
	int ret = RET_ERROR;
	UINT32 recvEvent;

	if (pstFrameImage == NULL) {
		return ret;
	}

	ret = OS_RecvEvent(&gstEventH1, H1ENCODE_EVENT_THUMBNAIL, &recvEvent,
					   OS_EVENT_RECEIVE_ANY, 100);

	if (ret != RET_OK) {
		VENC_WARN("Event timeout!!!\n");
		ret = RET_ERROR;
	} else {
		UINT32 yBase = gpH1Encode[id].stPrepStatus.yBase;
		UINT32 cBase = gpH1Encode[id].stPrepStatus.cBase;
		u16 width = gpH1Encode[id].stPrepStatus.inWidth;
		u16 height = gpH1Encode[id].stPrepStatus.inHeight;
		u16 stride = gpH1Encode[id].stPrepStatus.yStride;
		UINT32 size = height * stride;

		LX_VENC_RECORD_FRAME_TYPE_T frameType =
				gpH1Encode[id].stPrepStatus.frameType;

		void *pY = NULL;
		void *pC = NULL;

		pY = vmap_phys(yBase, size);
		pC = vmap_phys(cBase, size);

		if (pY == NULL || pC == NULL) {
			goto Release;
		} else {
			UINT32 cbOffset, crOffset;

			if (frameType == LX_VENC_RECORD_FRAME_TYPE_PROGRESSIVE) {
				_FrameCopy420(pY, pC, gpH1Encode[id].memTFB.u32Virt, stride,
							  height);
			} else {
				_FrameCopyAndConvertScanI2P420(
						pY, pC, gpH1Encode[id].memTFB.u32Virt, stride, height);
			}

			cbOffset = (stride * height);
			crOffset = cbOffset + (stride * height / 4);

			pstFrameImage->type = LX_VENC_RECORD_FRAME_IMAGE_TYPE_420_PACKED;
			pstFrameImage->ui32Size = CALC_SIZE_YUV420(stride, height);
			pstFrameImage->ui32Height = height;
			pstFrameImage->ui32Width = width;
			pstFrameImage->ui32Stride = stride;
			pstFrameImage->ui32YPhyAdd = gpH1Encode[id].memTFB.u32Phys;
			pstFrameImage->ui32UPhyAdd =
					gpH1Encode[id].memTFB.u32Phys + cbOffset;
			pstFrameImage->ui32VPhyAdd =
					gpH1Encode[id].memTFB.u32Phys + crOffset;

			ret = RET_OK;
		}

	Release:
		if (pY != (void *)-1) {
			vunmap_phys(pY);
		}

		if (pC != (void *)-1) {
			vunmap_phys(pC);
		}
	}

	return ret;
}

static int _MakeFramerateInformation(struct h1_ctx *ctx,
									 H1ENCODE_API_T *pstEncoder,
									 LX_VENC_RECORD_FRAME_RATE_T eFramerate)
{
	if (pstEncoder == NULL) {
		return RET_ERROR;
	}

	if (eFramerate < H1ENCODE_FRAMERATECODE_MIN ||
		eFramerate > H1ENCODE_FRAMERATECODE_MAX) {
		return RET_ERROR;
	}

	// 20130207: Fix for frame rate problem.
	if (ctx->stInput.frameRateDenom == 0 || ctx->stInput.frameRateNum == 0) {
		VENC_INFO("The framerate set to a value from PREP register.\n");

		switch (pstEncoder->eEncodeType) {
		case LX_VENC_ENCODE_TYPE_H264:
		case LX_VENC_ENCODE_TYPE_VP8:
			pstEncoder->frameRateCode = eFramerate;
			pstEncoder->frameRateDenom =
					H1ENCODE_VUI_FRAMERATE[eFramerate][0]; // num_units_in_tick
			pstEncoder->frameRateNum =
					H1ENCODE_VUI_FRAMERATE[eFramerate][1]; // time_scale

			break;

		default:
			VENC_ERROR("unknown codec%d\n", pstEncoder->eEncodeType);
		}
	} else {
		VENC_INFO("The framerate set to a value from KADP. [%d,%d,%d]\n",
				  ctx->stInput.frameRateCode, ctx->stInput.frameRateDenom,
				  ctx->stInput.frameRateNum);

		pstEncoder->frameRateCode = ctx->stInput.frameRateCode;
		pstEncoder->frameRateDenom = ctx->stInput.frameRateDenom;
		pstEncoder->frameRateNum = ctx->stInput.frameRateNum;
	}

	if (pstEncoder->frameRateDenom == 0 || pstEncoder->frameRateNum == 0) {
		int ev_ret = RET_ERROR;
		UINT32 recvEvent;

		ctx->stFramerate.count = 0;
		memset(ctx->stFramerate.gstc, 0x0, sizeof(ctx->stFramerate.gstc));

		ctx->enableFramerateDetect = TRUE;

		// Auto-detected Framerate.
		_InterruptEnableVsync(0, TRUE);

		// Wait until measure framerate
		ev_ret = OS_RecvEvent(&gstEventH1, H1ENCODE_EVENT_FRAMERATE, &recvEvent,
							  OS_EVENT_RECEIVE_ANY, 500);
		if (ev_ret != RET_OK)
			VENC_WARN("event timeout!");

		ctx->enableFramerateDetect = FALSE;

		_InterruptEnableVsync(0, FALSE);

		if (ctx->stInput.frameRateCode > 0 && ctx->stInput.frameRateDenom > 0 &&
			ctx->stInput.frameRateNum > 0) {
			VENC_INFO("The framerate set to Auto-Dectection. [%d,%d,%d]\n",
					  ctx->stInput.frameRateCode, ctx->stInput.frameRateDenom,
					  ctx->stInput.frameRateNum);

			pstEncoder->frameRateCode = ctx->stInput.frameRateCode;
			pstEncoder->frameRateDenom = ctx->stInput.frameRateDenom;
			pstEncoder->frameRateNum = ctx->stInput.frameRateNum;
		} else {
			H1ENCODE_IPC_STATUS_T stPrepStatus;

			H1EncodeReadIPC(0, &stPrepStatus);

			// Set Defatult framerate
			if (stPrepStatus.frameType == LX_VENC_FRAME_TYPE_PROGRESSIVE) {
				H1EncodeSetFramerate(ctx, 30);
			} else {
				H1EncodeSetFramerate(ctx, 60);
			}
		}
	}

	return RET_OK;
}

static int H1EncodeStart(struct h1_ctx *ctx, H1ENCODE_IPC_STATUS_T stPrepStatus)
{
	int ret = RET_ERROR;
	H1ENCODE_API_T *pstEncoder;

	TRACE_ENTER();

	if (ctx->pstEncoder != NULL) {
		// Already allocate encoder instance
		return RET_ERROR;
	}

	if (stPrepStatus.inWidth == 0 || stPrepStatus.inHeight == 0) {
		VENC_WARN("Input resolution error.(%dx%d)\n", stPrepStatus.inWidth,
				  stPrepStatus.inHeight);
		return RET_ERROR;
	}

	switch (ctx->outputType) {
	case LX_VENC_ENCODE_TYPE_H264:
	case LX_VENC_ENCODE_TYPE_VP8:
		break;
	default:
		VENC_ERROR("unknown codec%d\n", ctx->outputType);
		return RET_ERROR;
	}

	ctx->pstEncoder =
			(H1ENCODE_API_T *)kzalloc(sizeof(H1ENCODE_API_T), GFP_KERNEL);

	if (ctx->pstEncoder != NULL) {
		memset(ctx->pstEncoder, 0x0, sizeof(H1ENCODE_API_T));

		ctx->pstEncoder->eEncodeType = ctx->outputType;
	}

	VENC_DEBUG("%p, pstEncoder %p\n", ctx, ctx->pstEncoder);

	pstEncoder = ctx->pstEncoder;

	if (pstEncoder == NULL) {
		return RET_ERROR;
	}

	pstEncoder->id = ctx->id;
	pstEncoder->isBusy = FALSE;

	// Set buffer infomation
	pstEncoder->memESB = ctx->memESB;
	pstEncoder->memAUI = ctx->memAUI;
	pstEncoder->memOSB = ctx->memOSB;
	switch (pstEncoder->eEncodeType) {
	case LX_VENC_ENCODE_TYPE_VP8: {
		// VP8 encoding시 내부적으로 output buffer를 2개로 나누어 사용함.
		// 그때, buffer를 연속적으로 관리할 수 없어서 전체 buffer를
		// n개로 나누어 할당하고 그 위치는 index로 관리함.

		u32 align = 0;
		u32 frameSize = 0;
		int i;
		int frameCount = 1;

		pstEncoder->outputFrameCount = frameCount;
		pstEncoder->outputFrameIndex = 0;
		align = MROUND(pstEncoder->memOSB.u32Size, 512);
		if (align != pstEncoder->memOSB.u32Size) {
			align = align - 512;
		}
		frameSize = align / pstEncoder->outputFrameCount;

		for (i = 0; i < pstEncoder->outputFrameCount; i++) {
			H1ENCODE_MEM_T *mem;
			mem = &pstEncoder->memOutputFrame[i];

			mem->u32Phys = pstEncoder->memOSB.u32Phys + (frameSize * i);
			mem->u32Virt = pstEncoder->memOSB.u32Virt + (frameSize * i);
			mem->u32Size = frameSize;

			//VENC_DEBUG("[H1ENCODE_MEM_T] 0x%08x, 0x%08x, 0x%08x\n", mem->u32Phys, mem->u32Virt, mem->u32Size);
		}
	} break;

	case LX_VENC_ENCODE_TYPE_H264:
		break;

	default:
		VENC_ERROR("unknown codec%d\n", pstEncoder->eEncodeType);
	}

	// Init configuration
	pstEncoder->eFrameType = stPrepStatus.frameType;
	pstEncoder->topFieldFirst = stPrepStatus.topFieldFirst;
	pstEncoder->width = stPrepStatus.inWidth;
	pstEncoder->height = stPrepStatus.inHeight;
	pstEncoder->stride = stPrepStatus.yStride;
	if (ctx->stInput.gopLength < 1 || ctx->stInput.gopLength > 300) {
		pstEncoder->gopLength = H1ENCODE_GOPLENGTH_DEFAULT;
	} else {
		pstEncoder->gopLength = ctx->stInput.gopLength;
	}

	_MakeFramerateInformation(ctx, pstEncoder, stPrepStatus.frameRateCode);

	if (ctx->stInput.targetBitrate > 0) {
		pstEncoder->bitrate = ctx->stInput.targetBitrate;
	} else if (pstEncoder->bitrate == 0) {
		if (pstEncoder->width == 1920 && pstEncoder->height == 1080) {
			pstEncoder->bitrate = H1ENCODE_BITRATE_FHD;
		} else {
			pstEncoder->bitrate = H1ENCODE_BITRATE_HD;
		}
	}

	if (pstEncoder->bitrate > 0) {
		pstEncoder->bEnableCBR = ctx->stInput.bEnableCBR;
	}

	/* set venc irq affinity as cpu 1
       some ip use too much interrupts, venc got hw busy. so move to safe zone.   */
	irq_set_affinity(gpstVencConfig->core[0].irq_num, cpumask_of(1));
	VENC_NOTI("[%d] set venc affinity as 1..\n", 0);

	mutex_lock(&ctx->mutex_lock);

	// Open encoder instance ( h.264 or VP8 )
	switch (pstEncoder->eEncodeType) {
	case LX_VENC_ENCODE_TYPE_H264:
		ret = H1ENC_H264Open(pstEncoder);
		break;

	case LX_VENC_ENCODE_TYPE_VP8:
		ret = H1ENC_VP8Open(pstEncoder);
		break;

	default:
		VENC_ERROR("unknown codec %d\n", pstEncoder->eEncodeType);
		ret = RET_ERROR;
	}

	mutex_unlock(&ctx->mutex_lock);

	if (ret != RET_OK && pstEncoder != NULL) {
		kfree(pstEncoder);
		ctx->pstEncoder = NULL;
	}

	return ret;
}

static int H1EncodeStop(struct h1_ctx *ctx)
{
	int ret = RET_ERROR;
	int wait_count = 50;
	struct h1_work *w = NULL, *n = NULL;
	unsigned long flags;

	H1ENCODE_API_T *pstEncoder;

	pstEncoder = ctx->pstEncoder;
	if (ctx->pstEncoder == NULL) {
		ret = 0;
		goto exit;
	}

	while (ctx->pstEncoder->isBusy) {
		if (wait_count == 0) {
			VENC_WARN("wait_count is zero.\n");
			break;
		}

		// Wait until idle state
		msleep_interruptible(10);
		wait_count--;
	}

	spin_lock_irqsave(&h1_dev->spinlock, flags);
	list_for_each_entry_safe (w, n, &h1_dev->job_list, list) {
		if (w->owner == ctx) {
			list_del(&w->list);
			kfree(w);
		}
	}
	spin_unlock_irqrestore(&h1_dev->spinlock, flags);

	mutex_lock(&h1_dev->mutex_lock);

	switch (pstEncoder->eEncodeType) {
	case LX_VENC_ENCODE_TYPE_H264:
		ret = H1ENC_H264Close(pstEncoder);
		break;

	case LX_VENC_ENCODE_TYPE_VP8:
		ret = H1ENC_VP8Close(pstEncoder);
		break;

	default:
		VENC_ERROR("unknown codec %d\n", pstEncoder->eEncodeType);
		ret = RET_ERROR;
	}

	mutex_unlock(&h1_dev->mutex_lock);

exit:
	// Flush workqueue to avoid NULL pointer access after H1EncodeClose().
	flush_workqueue(venc_workqueue);

	mutex_lock(&ctx->mutex_lock);

	if (pstEncoder) {
		kfree(pstEncoder);
		ctx->pstEncoder = NULL;
	}

	ctx->stInput.frameRateCode = 0;
	ctx->stInput.frameRateDenom = 0;
	ctx->stInput.frameRateNum = 0;
	ctx->stInput.width = 0;
	ctx->stInput.height = 0;
	ctx->pstEncoder = NULL;

	H1EncodeMemoryCleanup(ctx);
	mutex_unlock(&ctx->mutex_lock);

	return ret;
}

#ifdef H1ENCODE_DEBUG_INTERLACED_DUMP
static void _DebugSaveField(void)
{
	UINT32 yBase;
	H1ENCODE_FRAME_TYPE_T frameType;
	void *topBase = gpH1Encode[id].memTFB.u32Virt;
	void *bottomBase = gpH1Encode[id].memTFB.u32Virt + 0x220000;

	yBase = gpH1Encode[id].stPrepStatus.yBase;
	frameType = gpH1Encode[id].stPrepStatus.frameType;

	UINT32 yVirt = (UINT32)vmap_phys(yBase, 2048 * 100);

	static int top;
	static int bottom;

	if (top == 0 && frameType == LX_VENC_FRAME_TYPE_TOP) {
		VENC_DEBUG("[T] 0x%08x\n", gpH1Encode[id].memTFB.u32Phys);
		memcpy(topBase, (void *)yVirt, 2048 * 100);

		top = 1;
	} else if (bottom == 0 && frameType == LX_VENC_FRAME_TYPE_BOTTOM) {
		VENC_DEBUG("[B] 0x%08x\n", gpH1Encode[id].memTFB.u32Phys + 0x220000);
		memcpy(bottomBase, (void *)yVirt, 2048 * 100);

		bottom = 1;
	}

	vunmap_phys((void *)yVirt);
}
#endif

static void encode_work_func(struct work_struct *work)
{
	int ret;
	struct h1_ctx *ctx;
	struct h1_work *w;
	UINT32 gstc;
	H1ENCODE_IPC_STATUS_T *stPrepStatus = NULL;
	unsigned long flags;

	VENC_DEBUG("start encode_work\n");

	mutex_lock(&h1_dev->mutex_lock);

	if (h1_dev->work) {
		VENC_DEBUG("%p, encoder busy\n", h1_dev->work->owner);
		mutex_unlock(&h1_dev->mutex_lock);
		return;
	}

	/* get the work from job list and remove immediately */
	spin_lock_irqsave(&h1_dev->spinlock, flags);
	w = list_first_entry_or_null(&h1_dev->job_list, struct h1_work, list);
	if (w)
		list_del(&w->list);
	spin_unlock_irqrestore(&h1_dev->spinlock, flags);
	if (!w) {
		VENC_WARN("no work\n");
		mutex_unlock(&h1_dev->mutex_lock);
		return;
	}

	ctx = w->owner;
	gstc = ctx->u32CurrentPTS;
	stPrepStatus = &ctx->stPrepStatus;

	VENC_INFO("[%d] %d x %d (%d)\n", stPrepStatus->pqe_id,
			  stPrepStatus->inWidth, stPrepStatus->inHeight,
			  stPrepStatus->frameRateCode);

	// start encoder
	if (!ctx->pstEncoder) {
		if (ctx->eStatus == H1ENCODE_STATUS_TYPE_START_PREPARE) {
			if (ctx->stPrepStatus.inHeight && ctx->stPrepStatus.inWidth &&
				ctx->stPrepStatus.frameRateCode) {
				H1EncodeReset(ctx);
				ret = H1EncodeStart(ctx, ctx->stPrepStatus);
				VENC_DEBUG("%p, H1EncodeStart (%d)\n", ctx, ret);
				if (ret == RET_OK) {
					ctx->eStatus = H1ENCODE_STATUS_TYPE_START;
				} else {
					ctx->eStatus = H1ENCODE_STATUS_TYPE_STOP;
				}
			}
		}
		mutex_unlock(&h1_dev->mutex_lock);
		return;
	}

	h1_dev->work = w;

	VENC_DEBUG("%p, H1EncodeEncode\n", ctx);
	ret = H1EncodeEncode(ctx, stPrepStatus, gstc);
	if (ret != RET_OK) {
		h1_dev->work = NULL;
		kfree(w);
		mutex_unlock(&h1_dev->mutex_lock);
		return;
	}

#ifdef H1ENCODE_DEBUG_INTERLACED_DUMP
	if (ctx->stPrepStatus.frameType == LX_VENC_FRAME_TYPE_TOP ||
		ctx->stPrepStatus.frameType == LX_VENC_FRAME_TYPE_BOTTOM) {
		_DebugSaveField();
	}
#endif
	mutex_unlock(&h1_dev->mutex_lock);
}

static void encode_done(struct h1_work *work)
{
	int ret;
	H1ENCODE_API_T *pstEncoder;
	H1ENCODE_ENC_PARAMS_T *pstEncParams;
	struct h1_ctx *ctx = work->owner;

	VENC_DEBUG("%p, pstEncoder %p\n", ctx, ctx->pstEncoder);

	pstEncoder = ctx->pstEncoder;

	if (pstEncoder == NULL) {
		VENC_ERROR("pstEncoder is NULL\n");
		return;
	}

	pstEncParams = H1ENC_CMN_EncParamAlloc();
	if (pstEncParams == NULL) {
		VENC_ERROR("H1EncodeEncodeDone: Can't allocate pstEncParams.\n");
		return;
	}

	switch (pstEncoder->eEncodeType) {
	case LX_VENC_ENCODE_TYPE_H264:
		ret = H1ENC_H264EncodeDone(pstEncoder, pstEncParams);
		break;

	case LX_VENC_ENCODE_TYPE_VP8:
		ret = H1ENC_VP8EncodeDone(pstEncoder, pstEncParams);
		break;

	default:
		VENC_ERROR("unknown codec%d\n", pstEncoder->eEncodeType);
		H1ENC_CMN_EncParamFree(pstEncParams);
	}

	if (ret == RET_OK) {
		ctx->prevFrameType = pstEncParams->frameType;
	}
}

static void encode_done_work_func(struct work_struct *w)
{
	struct h1_work *work;
	unsigned long flags;

	mutex_lock(&h1_dev->mutex_lock);
	work = h1_dev->work;
	if (!work) {
		VENC_WARN("no running work\n");
		mutex_unlock(&h1_dev->mutex_lock);
		return;
	}

	encode_done(work);
	h1_dev->work = NULL;
	mutex_unlock(&h1_dev->mutex_lock);

	kfree(work);

	/* check job list and run encoding work */
	spin_lock_irqsave(&h1_dev->spinlock, flags);
	if (!list_empty(&h1_dev->job_list))
		queue_work(system_highpri_wq, &h1_dev->encode_work);
	spin_unlock_irqrestore(&h1_dev->spinlock, flags);
}

static int H1EncodeEncode(struct h1_ctx *ctx, H1ENCODE_IPC_STATUS_T *pstPrep,
						  UINT32 gstc)
{
	int ret = RET_ERROR;
	H1ENCODE_FRAME_TYPE_T frameType;
	H1ENCODE_API_T *pstEncoder;
	H1ENCODE_ENC_PARAMS_T *pstEncParams;

	if (ctx->pstEncoder == NULL || pstPrep == NULL) {
		return RET_ERROR;
	}

	pstEncoder = ctx->pstEncoder;
	pstEncParams = H1ENC_CMN_EncParamAlloc();

	if (pstEncParams == NULL) {
		VENC_ERROR("H1EncodeEncode: Can't allocate pstEncParams.\n");
		return RET_ERROR;
	}

	pstEncParams->id = ctx->id;
	pstEncParams->u32YBase = pstPrep->yBase;
	pstEncParams->u32CBase = pstPrep->cBase;
	pstEncParams->u32Timestamp = gstc;
	pstEncParams->frameType =
			pstPrep->frameType; // for determining field or frame

	frameType = pstEncParams->frameType;

	if (frameType != LX_VENC_FRAME_TYPE_PROGRESSIVE) {
		// if input frame is interaced, check frame type is top field first.
		if (pstEncoder->bIsFirstFrame &&
			frameType == LX_VENC_FRAME_TYPE_BOTTOM) {
			// Skip first unexpected field.
			//ret = RET_ERROR;
			H1ENC_CMN_EncParamFree(pstEncParams);
			pstEncParams = NULL;
			ret = RET_ERROR;

			goto ENCODE_EXIT;
		}

		if (ctx->prevFrameType == frameType) {
			if (GET_VENC_CFG_CTRL_INDEX(VENC_CFG_CTRL_FIELD_REPEAT)) {
				H1ENCODE_ENC_PARAMS_T *pstEncParamsRepeat = NULL;
				pstEncParamsRepeat = H1ENC_CMN_EncParamAlloc();

				VENC_WARN("[%d] Field repeating.. (%d)\n", 0, frameType);

				if (pstEncParamsRepeat != NULL) {
					*pstEncParamsRepeat = *pstEncParams;

					if (frameType == LX_VENC_FRAME_TYPE_BOTTOM)
						pstEncParamsRepeat->frameType = LX_VENC_FRAME_TYPE_TOP;
					else
						pstEncParamsRepeat->frameType =
								LX_VENC_FRAME_TYPE_BOTTOM;

					switch (pstEncoder->eEncodeType) {
					case LX_VENC_ENCODE_TYPE_H264:
						ret = H1ENC_H264Encode(pstEncoder, pstEncParamsRepeat);
						break;

					case LX_VENC_ENCODE_TYPE_VP8:
						ret = H1ENC_VP8Encode(pstEncoder, pstEncParamsRepeat);
						break;

					default:
						VENC_ERROR("unknown codec %d\n",
								   pstEncoder->eEncodeType);
						ret = RET_ERROR;
					}

					if (ret != RET_OK) {
						H1ENC_CMN_EncParamFree(pstEncParamsRepeat);
						pstEncParamsRepeat = NULL;
					}
				}
			} else {
				VENC_WARN("[%d] Unexpected field type. [%d]\n", 0, frameType);
				// Skip the duplicated type of field.

				H1ENC_CMN_EncParamFree(pstEncParams);
				pstEncParams = NULL;
				return RET_ERROR;
			}
		}
	}

	switch (pstEncoder->eEncodeType) {
	case LX_VENC_ENCODE_TYPE_H264:
		ret = H1ENC_H264EncodeAsync(pstEncoder, pstEncParams);
		break;

	case LX_VENC_ENCODE_TYPE_VP8:
		ret = H1ENC_VP8EncodeAsync(pstEncoder, pstEncParams);
		break;

	default:
		VENC_ERROR("unknown codec%d\n", pstEncoder->eEncodeType);
	}

	H1ENC_CMN_EncParamFree(pstEncParams);
	pstEncParams = NULL;

	if (ret != RET_OK) {
		VENC_WARN("Encode error!!!\n");
	}

ENCODE_EXIT:
	return ret;
}

int H1EncodeCommand(struct h1_ctx *ctx, LX_VENC_RECORD_COMMAND_T cmd)
{
	int ret = 0;

	if (ctx->eStatus == H1ENCODE_STATUS_TYPE_STOP_PREPARE ||
		ctx->eStatus == H1ENCODE_STATUS_TYPE_START_PREPARE) {
		VENC_INFO("Status is STOP/START PREPARE.\n");
		return RET_ERROR;
	}

	if (cmd == LX_VENC_COMMAND_REFRESH) {
		if (ctx->eStatus != H1ENCODE_STATUS_TYPE_START) {
			ctx->eStatus = H1ENCODE_STATUS_TYPE_START_PREPARE;
			H1EncodeMemoryInit(ctx);
		}
		ctx->output_status.ui32ESRptr = ctx->output_status.ui32ESWptr =
				ctx->memESB.u32Phys;
		ctx->output_status.ui32AUIRptr = ctx->output_status.ui32AUIWptr =
				ctx->memAUI.u32Phys;
	} else if (cmd == LX_VENC_COMMAND_PAUSE) {
		ctx->eStatus = H1ENCODE_STATUS_TYPE_STOP_PREPARE;

		ret = H1EncodeStop(ctx);
		ctx->output_status.ui32ESRptr = ctx->output_status.ui32ESWptr;
		ctx->output_status.ui32AUIRptr = ctx->output_status.ui32AUIWptr;

		VENC_NOTI("[%d] Video encoding stop..\n", 0);

		ctx->eStatus = H1ENCODE_STATUS_TYPE_STOP;
	} else {
		VENC_ERROR("[%d] Invalid command. (%d)\n", 0, cmd);
		return RET_ERROR;
	}

	if (ret == RET_OK) {
		ctx->cmd = cmd;
	}

	return ret;
}

void H1EncodeAUIWrite(H1ENCODE_MEM_T *pMemAUI, const H1ENCODE_AUI_T stAUI)
{
	// au_type
	//      0: IDR picture
	//      1: non-IDR I picture
	//      2: P picture
	//      3: B picture
	// unit_size: encoded size
	// unit_start: offset from output buffer base
	// timestamp: time at incoming time

	// +----------------------------------------------------------------+
	// |8bit|24bit      |32bit          |32bit          |32bit          | <= 16byte
	// +----+-----------+---------------+---------------+---------------+
	// |AU  |UINT_SIZE  |UINT_START     |INDEX          |TIMESTAMP      |
	// +----------------------------------------------------------------+
	H1ENCODE_AUI_T *pstAUI;

	pstAUI = (H1ENCODE_AUI_T *)(pMemAUI->u32Virt + pMemAUI->u32WriteOffset);
	*pstAUI = stAUI;

	pMemAUI->u32WriteOffset += sizeof(H1ENCODE_AUI_T); // 128bits = 16bytes

	if (pMemAUI->u32WriteOffset >= pMemAUI->u32Size) {
		pMemAUI->u32WriteOffset = 0;
	}

	return;
}

static void H1EncodeDoVsync(struct h1_ctx *ctx)
{
	struct h1_work *work;

	work = kzalloc(sizeof(*work), GFP_ATOMIC);
	if (!work) {
		VENC_ERROR("alloc fail\n");
		return;
	}
	work->owner = ctx;

	spin_lock(&h1_dev->spinlock);
	list_add_tail(&work->list, &h1_dev->job_list);
	spin_unlock(&h1_dev->spinlock);

	VENC_DEBUG("%p, queue_work\n", ctx);
	queue_work(system_highpri_wq, &h1_dev->encode_work);

	return;
}

static void _InterruptEnableVsync(int id, BOOLEAN enable)
{
	VENC_REG_InterruptClear(id);
	VENC_REG_InterruptEnableVsync(id, enable);
}

#ifdef H1ENCODE_DEBUG_CHECK_VSYNC
static UINT32 jiffies_vsync;
#endif

static void H1EncodeVsyncHandler(struct h1_ctx *ctx)
{
#ifdef H1ENCODE_DEBUG_CHECK_VSYNC
	UINT32 jiffies_cur = jiffies;
#endif

	if (ctx->stPrepStatus.yStride == 0) {
		return;
	}

	H1EncodeDoVsync(ctx);

	ctx->ui32TotalVsync++;

#ifdef H1ENCODE_DEBUG_CHECK_VSYNC
	if (gpH1Encode[id].stInput.frameRateNum > 0 &&
		gpH1Encode[id].stInput.frameRateDenom > 0) {
		UINT32 interval = (jiffies_cur - jiffies_vsync);
		UINT32 expectedInterval = (gpH1Encode[id].stInput.frameRateDenom *
								   1000 / gpH1Encode[id].stInput.frameRateNum);

		if (interval < expectedInterval - 1) {
			VENC_WARN("Too short vsync interval: %d\n", interval);
		} else if (interval > expectedInterval + 1) {
			VENC_WARN("Too long vsync interval: %d\n", interval);
		}
	}

	jiffies_vsync = jiffies_cur;
#endif
}

#define ENC_API_LOCK() spin_lock_irqsave(&handle->lock, flags)
#define ENC_API_UNLOCK() spin_unlock_irqrestore(&handle->lock, flags)

typedef struct {
	int id;
	void *inst;
	spinlock_t lock;

	BOOLEAN isFirst;
	UINT8 headerData[64];
	UINT32 headerLength;

	UINT32 width;
	UINT32 height;
	UINT32 framerate;
	UINT32 gopLength;
	UINT32 bitrate;
	UINT32 fixedQp;

	LX_VENC_IMAGE_TYPE_T imageType;
	LX_VENC_ENCODE_TYPE_T codecType;
	BOOLEAN interlaced;
	BOOLEAN topFieldFirst;

	UINT32 codedFrameCount;
	UINT32 intraPreiodCount;

	BOOLEAN memallocChanged; //  For DEBUG
	BOOLEAN setIDRFrame;
} ENC_CTX_T;

ENC_CTX_T enc_ctx_list[] = { [0] =
									 {
											 .id = -1,
									 },
							 [1] = {
									 .id = -1,
							 } };

int ENC_H264Create(ENC_CTX_T *handle)
{
	HXENC_RET_T ret;
	HXENC_CONFIG_T config = {};
	HXENC_PREPROCESSING_CFG_T preCfg = {};
	HXENC_RATECTRL_T rcCfg = {};
	HXENC_CODINGCTRL_T codingCfg = {};

	VENC_TRACE("START\n");

	if (handle == NULL) {
		return RET_INVALID_PARAMS;
	}

	config.width = handle->width;
	config.height = handle->height;
	config.stride = handle->width;
	config.eFrameType = handle->interlaced ? 1 : HXENC_FRAME_TYPE_PROGRESSIVE;
	config.frameRateDenom = 1;
	config.frameRateNum = handle->framerate * config.frameRateDenom;
	config.coreid = handle->id;

	if ((ret = HXENC_H264Init(&config, (HXENC_H264INST_T *)&handle->inst)) !=
		HXENC_OK) {
		VENC_ERROR("HXENC_H264Init - failed.(%d)\n", ret);
		goto func_error;
	}

	preCfg.inputWidth = handle->width;
	if (handle->interlaced)
		preCfg.inputHeight = handle->height / 2;
	else
		preCfg.inputHeight = handle->height;
	preCfg.inputType = handle->imageType;
	preCfg.videoStabilization = 0;

	if ((ret = HXENC_H264SetPreProcessing(handle->inst, &preCfg)) != HXENC_OK) {
		VENC_ERROR("HXENC_H264SetPreProcessing - failed.(%d)\n", ret);
		goto func_error;
	}

	if (handle->gopLength > 0) {
		rcCfg.bEnableGOPLength = TRUE;
		rcCfg.gopLength = handle->gopLength;
	}

	if (handle->fixedQp > 0) {
		rcCfg.bEnableFixedQP = TRUE;
		rcCfg.qp = handle->fixedQp;
	} else if (handle->bitrate > 0) {
		rcCfg.bEnableTargetBitrate = TRUE;
		rcCfg.bitPerSecond = handle->bitrate * 1000;
		rcCfg.bEnableCBR = FALSE;
	}

	if ((ret = HXENC_H264SetRateCtrl(handle->inst, &rcCfg)) != HXENC_OK) {
		VENC_ERROR("HXENC_H264SetRateCtrl - failed.(%d)\n", ret);
		goto func_error;
	}

	if (handle->interlaced) {
		codingCfg.fieldOrder = handle->topFieldFirst ? 1 : 0;

		if ((ret = HXENC_H264SetCodingCtrl(handle->inst, &codingCfg)) !=
			HXENC_OK) {
			VENC_ERROR("HXENC_H264SetCodingCtrl - failed.(%d)\n", ret);
			goto func_error;
		}
	}

	VENC_TRACE("END\n");
	return RET_OK;

func_error:
	if (handle != NULL && handle->inst != NULL) {
		HXENC_H264Release(handle->inst);
		handle->inst = NULL;
	}

	return RET_ERROR;
}

int ENC_H264Encode(ENC_CTX_T *handle, LX_VENC_ENC_ENCODE_T *pstEncode)
{
	HXENC_RET_T ret = HXENC_ERROR;
	HXENC_INPUT_T encIn = {};
	HXENC_H264_OUTPUT_T encOut = {};

	UINT32 stream_size = 0;

	unsigned long flags;

	if (handle == NULL || handle->inst == NULL) {
		VENC_ERROR("handle or inst is NULL\n");
		return RET_ERROR;
	}

	if (pstEncode == NULL) {
		VENC_ERROR("pstEncode is NULL\n");
		return RET_ERROR;
	}

	ENC_API_LOCK();

	if (handle->isFirst) {
		memset(handle->headerData, 0, 64);

		encIn.pOutBuf = (UINT32 *)handle->headerData;
		encIn.outBufSize = sizeof(handle->headerData);

		ret = HXENC_H264StrmStart(handle->inst, &encIn, &encOut);

		if (ret != HXENC_OK) {
			ENC_API_UNLOCK();
			VENC_ERROR("Error - HXENC_H264StrmStart\n");
			return RET_ERROR;
		}

		memcpy(handle->headerData, encIn.pOutBuf, encOut.streamSize);
		handle->headerLength = encOut.streamSize;

		memset(&encIn, 0x0, sizeof(encIn));
		memset(&encOut, 0x0, sizeof(encOut));

		handle->isFirst = FALSE;
		encIn.codingType = HXENC_INTRA_FRAME;
		encIn.timeIncrement = 0;
	} else {
		if (handle->setIDRFrame == TRUE) {
			encIn.codingType = HXENC_INTRA_FRAME;
			handle->setIDRFrame = FALSE;
		} else {
			if (handle->gopLength != 0 &&
				(handle->intraPreiodCount >= handle->gopLength))
				encIn.codingType = HXENC_INTRA_FRAME;
			else
				encIn.codingType = HXENC_PREDICTED_FRAME;
		}

		encIn.timeIncrement = pstEncode->timeIncrement;
	}

	encIn.busLuma = pstEncode->bus_luma;
	encIn.busChromaU = pstEncode->bus_chroma_u;
	encIn.busChromaV = pstEncode->bus_chroma_v;

	encIn.busOutBuf = pstEncode->bus_output;
	encIn.outBufSize = pstEncode->out_buf_size;

	VENC_TRACE("bus_output=0x%08X, out_buf_size=%d\n", encIn.busOutBuf,
			   encIn.outBufSize);

	encIn.pOutBuf = vmap_phys(encIn.busOutBuf, encIn.outBufSize);

	if (encIn.codingType == HXENC_INTRA_FRAME) {
		handle->intraPreiodCount = 0;

		if (encIn.pOutBuf != NULL) {
			memset(encIn.pOutBuf, 0x0, sizeof(handle->headerData));
			memcpy(encIn.pOutBuf, handle->headerData,
				   sizeof(handle->headerData));

			encIn.pOutBuf += sizeof(handle->headerData);
			encIn.busOutBuf += sizeof(handle->headerData);
			encIn.outBufSize -= sizeof(handle->headerData);
			stream_size += sizeof(handle->headerData);
		}
	}

	ENC_API_UNLOCK();

	ret = HXENC_H264StrmEncode(handle->inst, &encIn, &encOut);

	ENC_API_LOCK();

	vunmap_phys(encIn.pOutBuf - stream_size);

	if (ret != HXENC_OK && ret != HXENC_FRAME_READY) {
		goto func_exit;
	}

	handle->codedFrameCount++;
	handle->intraPreiodCount++;

	stream_size += encOut.streamSize;
	pstEncode->stream_size = stream_size;
	pstEncode->codingType = encOut.codingType;

func_exit:
	ENC_API_UNLOCK();
	return ret;
}

int ENC_VP8Create(ENC_CTX_T *handle)
{
	HXENC_RET_T ret;
	HXENC_CONFIG_T config = {};
	HXENC_PREPROCESSING_CFG_T preCfg = {};
	HXENC_RATECTRL_T rcCfg = {};
	HXENC_CODINGCTRL_T codingCfg = {};

	VENC_TRACE("START\n");

	if (handle == NULL) {
		return RET_INVALID_PARAMS;
	}

	config.width = handle->width;
	config.height = handle->height;
	config.stride = handle->width;
	config.eFrameType = handle->interlaced ? 1 : HXENC_FRAME_TYPE_PROGRESSIVE;
	config.frameRateDenom = 1;
	config.frameRateNum = handle->framerate * config.frameRateDenom;
	config.coreid = handle->id;

	if ((ret = HXENC_VP8Init(&config, (HXENC_VP8INST_T *)&handle->inst)) !=
		HXENC_OK) {
		VENC_ERROR("HXENC_H264Init - failed.(%d)\n", ret);
		goto func_error;
	}

	preCfg.inputWidth = handle->width;
	if (handle->interlaced)
		preCfg.inputHeight = handle->height / 2;
	else
		preCfg.inputHeight = handle->height;
	preCfg.inputType = handle->imageType;
	preCfg.videoStabilization = 0;

	if ((ret = HXENC_VP8SetPreProcessing(handle->inst, &preCfg)) != HXENC_OK) {
		VENC_ERROR("HXENC_H264SetPreProcessing - failed.(%d)\n", ret);
		goto func_error;
	}

	if (handle->gopLength > 0) {
		rcCfg.bEnableGOPLength = TRUE;
		rcCfg.gopLength = handle->gopLength;
	}
	if (handle->fixedQp > 0) {
		rcCfg.bEnableFixedQP = TRUE;
		rcCfg.qp = handle->fixedQp;
	} else if (handle->bitrate > 0) {
		rcCfg.bEnableTargetBitrate = TRUE;
		rcCfg.bitPerSecond = handle->bitrate * 1000;
		rcCfg.bEnableCBR = FALSE;
	}

	if ((ret = HXENC_VP8SetRateCtrl((HXENC_VP8INST_T)handle->inst, &rcCfg)) !=
		HXENC_OK) {
		VENC_ERROR("HXENC_VP8SetRateCtrl - failed.(%d)\n", ret);
		goto func_error;
	}

	if (handle->interlaced) {
		codingCfg.fieldOrder = handle->topFieldFirst ? 1 : 0;

		if ((ret = HXENC_VP8SetCodingCtrl(handle->inst, &codingCfg)) !=
			HXENC_OK) {
			VENC_ERROR("HXENC_H264SetCodingCtrl - failed.(%d)\n", ret);
			goto func_error;
		}
	}

	VENC_TRACE("END\n");
	return RET_OK;

func_error:
	if (handle != NULL && handle->inst != NULL) {
		HXENC_VP8Release(handle->inst);
		handle->inst = NULL;
	}

	return RET_ERROR;
}

int ENC_VP8Encode(ENC_CTX_T *handle, LX_VENC_ENC_ENCODE_T *pstEncode)
{
	HXENC_RET_T ret = HXENC_ERROR;
	HXENC_INPUT_T encIn = {};
	HXENC_VP8_OUTPUT_T encOut = {};

	UINT32 stream_size = 0;
	UINT32 offset = 0;
	void *stream = NULL;

	unsigned long flags;
	int i = 0;

	if (handle == NULL || handle->inst == NULL) {
		VENC_ERROR("handle or inst is NULL\n");
		return RET_ERROR;
	}

	if (pstEncode == NULL) {
		VENC_ERROR("pstEncode is NULL\n");
		return RET_ERROR;
	}

	ENC_API_LOCK();

	if (handle->isFirst) {
		encIn.codingType = HXENC_INTRA_FRAME;
		handle->isFirst = FALSE;
		encIn.timeIncrement = 0;
	} else {
		if (handle->setIDRFrame == TRUE) {
			encIn.codingType = HXENC_INTRA_FRAME;
			handle->setIDRFrame = FALSE;
		} else {
			if (handle->gopLength != 0 &&
				(handle->intraPreiodCount >= handle->gopLength))
				encIn.codingType = HXENC_INTRA_FRAME;
			else
				encIn.codingType = HXENC_PREDICTED_FRAME;
		}

		encIn.timeIncrement = pstEncode->timeIncrement;
	}

	if (encIn.codingType == HXENC_INTRA_FRAME) {
		handle->intraPreiodCount = 0;
	}

	encIn.busLuma = pstEncode->bus_luma;
	encIn.busChromaU = pstEncode->bus_chroma_u;
	encIn.busChromaV = pstEncode->bus_chroma_v;

	encIn.busOutBuf = pstEncode->bus_output;
	encIn.outBufSize = pstEncode->out_buf_size;

	VENC_TRACE("codingType=%d, bus_output=0x%08X, out_buf_size=%d\n",
			   encIn.codingType, encIn.busOutBuf, encIn.outBufSize);

	encIn.pOutBuf = vmap_phys(encIn.busOutBuf, encIn.outBufSize);
	ENC_API_UNLOCK();

	ret = HXENC_VP8StrmEncode(handle->inst, &encIn, &encOut);

	ENC_API_LOCK();

	if (ret != HXENC_OK && ret != HXENC_FRAME_READY) {
		goto func_exit;
	}

	handle->codedFrameCount++;
	handle->intraPreiodCount++;

	for (i = 0; i < 9; i++) {
		if (encOut.streamSize[i] > 0) {
			stream_size += encOut.streamSize[i];
		}
	}

	stream = encIn.pOutBuf;

	// copy to result buffer
	for (i = 0; i < 9; i++) {
		if (encOut.streamSize[i] > 0) {
			memcpy(stream + offset, encOut.pOutBuf[i], encOut.streamSize[i]);
			offset += encOut.streamSize[i];

			VENC_TRACE("encOut={ .streamSize[%d]=%d }\n", i,
					   encOut.streamSize[i]);
		}
	}

	VENC_TRACE("encOut={ .frameSize=%d }\n", encOut.frameSize);

	pstEncode->stream_size = stream_size;
	pstEncode->codingType = encOut.codingType;

func_exit:
	vunmap_phys(encIn.pOutBuf);

	ENC_API_UNLOCK();

	return ret;
}

int ENC_Create(int id, LX_VENC_ENC_CREATE_T *pstCreate)
{
	int ret = RET_ERROR;
	ENC_CTX_T *handle = NULL;

	if (pstCreate == NULL) {
		return RET_INVALID_PARAMS;
	}

	if (id < 0)
		return RET_INVALID_PARAMS;
	else {
		handle = &enc_ctx_list[id];
		//ctx init
		handle->id = id;
		handle->isFirst = TRUE;
		handle->codecType = pstCreate->codecType;

		spin_lock_init(&handle->lock);
	}

	handle->width = pstCreate->width;
	handle->height = pstCreate->height;
	handle->imageType = pstCreate->imageType;
	handle->framerate = pstCreate->framerate;
	handle->gopLength = pstCreate->gopLength;
	handle->bitrate = pstCreate->bitrate;
	handle->fixedQp = pstCreate->fixedQp;
	handle->interlaced = pstCreate->interlaced;
	handle->topFieldFirst = pstCreate->topFieldFirst;

	if (handle->codecType == LX_VENC_ENCODE_TYPE_VP8) {
		ret = ENC_VP8Create(handle);
	} else {
		ret = ENC_H264Create(handle);
	}

	// return handle id
	pstCreate->id = handle->id;

	return ret;
}

int ENC_Destroy(int id, LX_VENC_ENC_DESTROY_T *pstDestroy)
{
	int ret = RET_ERROR;
	ENC_CTX_T *handle = NULL;

	if (pstDestroy == NULL)
		return RET_INVALID_PARAMS;

	if (pstDestroy->id < 0)
		return RET_INVALID_PARAMS;
	else
		handle = &enc_ctx_list[pstDestroy->id];

	if (handle->codecType == LX_VENC_ENCODE_TYPE_VP8)
		ret = HXENC_VP8Release(handle->inst);
	else
		ret = HXENC_H264Release(handle->inst);

	handle->id = -1;
	handle->inst = NULL;

	return ret;
}

int ENC_Encode(int id, LX_VENC_ENC_ENCODE_T *pstEncode)
{
	int ret = RET_ERROR;
	ENC_CTX_T *handle = NULL;
	unsigned long flags;

	if (pstEncode == NULL)
		return RET_INVALID_PARAMS;

	if (pstEncode->id < 0)
		return RET_INVALID_PARAMS;
	else
		handle = &enc_ctx_list[pstEncode->id];

	if (handle == NULL) {
		VENC_ERROR("handle is NULL\n");
		return RET_ERROR;
	}

	ENC_API_LOCK();

	H1EncodeSetTime(id, 0);

	ENC_API_UNLOCK();

	if (handle->codecType == LX_VENC_ENCODE_TYPE_VP8) {
		ret = ENC_VP8Encode(handle, pstEncode);
	} else {
		ret = ENC_H264Encode(handle, pstEncode);
	}

	ENC_API_LOCK();
	pstEncode->duration = H1EncodeGetTime(id);
	ENC_API_UNLOCK();

	return ret;
}

int ENC_SetRateCtrl(int id, LX_VENC_ENC_RC_T *pstRateCtrl)
{
	HXENC_RET_T ret = HXENC_ERROR;
	HXENC_RATECTRL_T rcCfg = { 0 };
	ENC_CTX_T *handle = NULL;

	if (pstRateCtrl == NULL)
		return RET_INVALID_PARAMS;

	if (pstRateCtrl->id < 0)
		return RET_INVALID_PARAMS;
	else
		handle = &enc_ctx_list[pstRateCtrl->id];

	if (handle == NULL) {
		VENC_ERROR("handle is NULL\n");
		return RET_ERROR;
	}

	switch (pstRateCtrl->rcType) {
	case LX_VENC_RC_TYPE_VBR:
		rcCfg.bEnableTargetBitrate = TRUE;
		rcCfg.bitPerSecond = pstRateCtrl->value * 1000;
		rcCfg.bEnableCBR = FALSE;
		break;
	case LX_VENC_RC_TYPE_CBR:
		rcCfg.bEnableTargetBitrate = TRUE;
		rcCfg.bitPerSecond = pstRateCtrl->value * 1000;
		rcCfg.bEnableCBR = TRUE;
		break;
	case LX_VENC_RC_TYPE_FIXED_QP:
		rcCfg.bEnableFixedQP = TRUE;
		rcCfg.qp = pstRateCtrl->value;
		break;
	default:
		return RET_ERROR;
	}

	if (handle->codecType == LX_VENC_ENCODE_TYPE_VP8) {
		if ((ret = HXENC_VP8SetRateCtrl(handle->inst, &rcCfg)) != HXENC_OK)
			VENC_ERROR("HXENC_VP8SetRateCtrl - failed.(%d)\n", ret);
	} else {
		if ((ret = HXENC_H264SetRateCtrl(handle->inst, &rcCfg)) != HXENC_OK)
			VENC_ERROR("HXENC_H264SetRateCtrl - failed.(%d)\n", ret);
	}

	return ret;
}
