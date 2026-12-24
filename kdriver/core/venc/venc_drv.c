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
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/slab.h>
#include <linux/mm.h>
#include <asm/uaccess.h>
#include <asm/irq.h>
#include <asm/io.h>
#include <linux/version.h>
#include <linux/freezer.h>

#include <linux/dma-mapping.h>
#include <linux/dmaengine.h>
#include <asm/cacheflush.h>

#include <linux/platform_device.h>

#include "os_util.h"
#include "base_device.h"
#include "venc_drv.h"
//#include "venc_isr.h"
#include "hxenc/h1encode.h"

/*-----------------------------------------------------------------------------
	Constant Definitions
-----------------------------------------------------------------------------*/

/*-----------------------------------------------------------------------------
	Macro Definitions
-----------------------------------------------------------------------------*/
#ifdef VENC_USE_LOCK
#define VENC_LOCK_INIT() OS_InitMutex(&venc_mutex, OS_SEM_ATTR_DEFAULT)
#define VENC_LOCK() OS_LockMutex(&venc_mutex)
#define VENC_UNLOCK() OS_UnlockMutex(&venc_mutex)
#else
#define VENC_LOCK_INIT()                                                       \
	do {                                                                       \
	} while (0)
#define VENC_LOCK()                                                            \
	do {                                                                       \
	} while (0)
#define VENC_UNLOCK()                                                          \
	do {                                                                       \
	} while (0)
#endif

/*-----------------------------------------------------------------------------
	Type Definitions
-----------------------------------------------------------------------------*/

/**
 *	main control block for venc device.
 *	each minor device has unique control block
 *
 */
typedef struct {
	// BEGIN of common device
	int dev_open_count; ///< check if device is opened or not
	dev_t devno; ///< device number
	struct cdev cdev; ///< char device structure
	// END of command device

	// BEGIN of device specific data
	H1ENCODE_T *h1enc;
	// END of device specific data
} VENC_DEVICE_T;

typedef struct {
	// add here extra parameter
	bool is_suspended;
} VENC_DRVDATA_T;

struct venc {
	int id;

	struct h1_ctx *h1_ctx;
};
typedef struct venc venc_t;

/*-----------------------------------------------------------------------------
	External Function Prototype Declarations
-----------------------------------------------------------------------------*/
extern void VENC_PROC_Init(void);
extern void VENC_PROC_Cleanup(void);

// Clock Gate
extern void ClockGateOn(int id);
extern void ClockGateOff(int id);

/*-----------------------------------------------------------------------------
	External Variables
-----------------------------------------------------------------------------*/

/*-----------------------------------------------------------------------------
	global Functions
-----------------------------------------------------------------------------*/

/*-----------------------------------------------------------------------------
	global Variables
-----------------------------------------------------------------------------*/
int g_venc_debug_fd = -1;
int g_venc_major = VENC_MAJOR;
int g_venc_minor = VENC_MINOR;

#ifdef VENC_USE_LOCK
OS_SEM_T venc_mutex;
#endif

UINT32 gVencCFGFlag;

/*-----------------------------------------------------------------------------
	Static Function Prototypes Declarations
-----------------------------------------------------------------------------*/

/*-----------------------------------------------------------------------------
	Static Variables
-----------------------------------------------------------------------------*/

/**
 * main control block for venc device
*/
static VENC_DEVICE_T *g_venc_device;

/*========================================================================================
	Implementation Group
========================================================================================*/
/**
 *
 * suspending module.
 *
 * @param	struct platform_device *pdev pm_message_t state
 * @return	int 0 : OK , -1 : NOT OK
 *
 */
static int VENC_suspend(struct platform_device *pdev, pm_message_t state)
{
	VENC_DRVDATA_T *drv_data;
	drv_data = platform_get_drvdata(pdev);

	printk("VENC - suspend BEGIN\n");

	// add here the suspend code

	if (drv_data->is_suspended == 1) {
		printk("VENC - suspend FAIL\n");
		return -1; //If already in suspend state, so ignore
	}

	//_VENC_Suspend ();

	drv_data->is_suspended = 1;
	printk("VENC - suspend OK\n");

	return 0;
}

/**
 *
 * resuming module.
 *
 * @param	struct platform_device *
 * @return	int 0 : OK , -1 : NOT OK
 *
 */
static int VENC_resume(struct platform_device *pdev)
{
	VENC_DRVDATA_T *drv_data;
	drv_data = platform_get_drvdata(pdev);

	printk("VENC - resume BEGIN\n");

	if (drv_data->is_suspended == 0) {
		printk("VENC - resume FAIL\n");
		return -1;
	}

	//_VENC_Resume ();

	drv_data->is_suspended = 0;
	printk("VENC - resume OK\n");

	return 0;
}

/**
 *
 * probing module.
 *
 * @param	struct platform_device *pdev
 * @return	int 0 : OK , -1 : NOT OK
 *
 */
int VENC_probe(struct platform_device *pdev)
{
	VENC_DRVDATA_T *drv_data;

	drv_data = (VENC_DRVDATA_T *)kmalloc(sizeof(VENC_DRVDATA_T), GFP_KERNEL);

	// add here driver registering code & allocating resource code

	VENC_NOTI("[%s] done probe\n", VENC_MODULE);
	drv_data->is_suspended = 0;
	platform_set_drvdata(pdev, drv_data);

	return 0;
}

/**
 *
 * module remove function. this function will be called in rmmod fbdev module.
 *
 * @param	struct platform_device
 * @return	int 0 : OK , -1 : NOT OK
 *
 */
static int VENC_remove(struct platform_device *pdev)
{
	VENC_DRVDATA_T *drv_data;

	// add here driver unregistering code & deallocating resource code

	drv_data = platform_get_drvdata(pdev);
	kfree(drv_data);

	VENC_NOTI("released\n");

	return 0;
}

/**
 *
 * module release function. this function will be called in rmmod module.
 *
 * @param	struct device *dev
 * @return	int 0 : OK , -1 : NOT OK
 *
 */
static void VENC_release(struct device *dev)
{
	VENC_NOTI("device released\n");
}

/*
 *	module platform driver structure
 */
static struct platform_driver venc_driver = {
	.probe = VENC_probe,
	.suspend = VENC_suspend,
	.remove = VENC_remove,
	.resume = VENC_resume,
	.driver =
			{
					.name = VENC_MODULE,
			},
};

static struct platform_device venc_device = {
	.name = VENC_MODULE,
	.id = -1,
	.dev =
			{
					.release = VENC_release,
			},
};

static void init_debug_logm(void)
{
	if (g_venc_debug_fd == -1) {
		g_venc_debug_fd = LOGM_ObjRegister(VENC_MODULE);

		LOGM_ObjBitMaskEnable(g_venc_debug_fd, VENC_MSG_ERROR);
		LOGM_ObjBitMaskEnable(g_venc_debug_fd, VENC_MSG_WARN);
		LOGM_ObjBitMaskEnable(g_venc_debug_fd, VENC_MSG_NOTI);
	}
}

/** Initialize the device environment before the real H/W initialization
 *
 *  @note main usage of this function is to initialize the HAL layer and memory size adjustment
 *  @note it's natural to keep this function blank :)
 */
void VENC_PreInit(void)
{
	/* TODO: do something */

	VENC_CFG_Init();
}

/**
 * open handler for venc device
 *
 */
venc_t *venc_open(void)
{
	venc_t *venc;
	struct h1_ctx *ctx;

	venc = kzalloc(sizeof(*venc), GFP_KERNEL);
	if (!venc) {
		VENC_ERROR("alloc fail\n");
		return NULL;
	}

	ctx = H1EncodeOpen();
	if (!ctx) {
		VENC_ERROR("%p, open fail\n", venc);
		kfree(venc);
		return NULL;
	}

	venc->h1_ctx = ctx;

	VENC_INFO("venc:%p, opened\n", venc);

	return venc;
}

static int _open(struct inode *inode, struct file *filp)
{
	venc_t *venc;

	venc = venc_open();
	if (!venc) {
		VENC_WARN("venc open fail\n");
		return -EIO;
	}

	filp->private_data = venc;
	return 0;
}

/**
 * release handler for venc device
 *
 */
int venc_close(venc_t *venc)
{
	if (!venc) {
		VENC_ERROR("venc:%p, invalid\n", venc);
		return -EIO;
	}

	H1EncodeClose(venc->h1_ctx);

	VENC_NOTI("venc:%p, device close\n", venc);
	kfree(venc);

	return 0;
}

static int _close(struct inode *inode, struct file *filp)
{
	venc_t *venc = filp->private_data;
	return venc_close(venc);
}

/**
 * ioctl handler for venc device.
 *
 *
 * note: if you have some critial data, you should protect them using semaphore or spin lock.
 */

long venc_ioctl(venc_t *venc, unsigned int cmd, unsigned long arg,
				int from_user)
{
	int err = 0, ret = 0;

	/*
     * check if IOCTL command is valid or not.
     * - if magic value doesn't match, return error (-ENOTTY)
     * - if command is out of range, return error (-ENOTTY)
     *
     * note) -ENOTTY means "Inappropriate ioctl for device.
     */
	if (_IOC_TYPE(cmd) != VENC_IOC_MAGIC) {
		VENC_WARN("invalid magic. magic=0x%02X\n", _IOC_TYPE(cmd));
		return -ENOTTY;
	}
	if (_IOC_NR(cmd) > VENC_IOC_MAXNR) {
		VENC_WARN("out of ioctl command. cmd_idx=%d\n", _IOC_NR(cmd));
		return -ENOTTY;
	}

	/* TODO : add some check routine for your device */

	/*
     * check if user memory is valid or not.
     * if memory can't be accessed from kernel, return error (-EFAULT)
     */
#if LINUX_VERSION_CODE >= KERNEL_VERSION(5, 4, 0)
	if (_IOC_DIR(cmd) & (_IOC_READ | _IOC_WRITE))
		err = !access_ok((void __user *)arg, _IOC_SIZE(cmd));
#else
	if (_IOC_DIR(cmd) & _IOC_READ)
		err = !access_ok(VERIFY_WRITE, (void __user *)arg, _IOC_SIZE(cmd));
	else if (_IOC_DIR(cmd) & _IOC_WRITE)
		err = !access_ok(VERIFY_READ, (void __user *)arg, _IOC_SIZE(cmd));
#endif
	if (err) {
		VENC_WARN("memory access error. cmd_idx=%d, rw=%c%c, memptr=%p\n",
				  _IOC_NR(cmd), (_IOC_DIR(cmd) & _IOC_READ) ? 'r' : '-',
				  (_IOC_DIR(cmd) & _IOC_WRITE) ? 'w' : '-', (void *)arg);
		return -EFAULT;
	}

	//VENC_TRACE("cmd = %08X (cmd_idx=%d)\n", cmd, _IOC_NR(cmd) );

	switch (cmd) {
	case LX_VENC_IOR_GET_BUFFER_INFO: {
		LX_VENC_BUFFER_T stParam = {};

		H1EncodeGetBufferInfo(venc->h1_ctx, &stParam);

		if (copy_to_user((void *)arg, (void *)&stParam,
						 sizeof(LX_VENC_BUFFER_T))) {
			VENC_ERROR("ioctl: copy_to_user error !!! \n");
			ret = -EFAULT;
			break;
		}
	} break;

	case LX_VENC_IOW_RECORD_SET_INPUT: {
		LX_VENC_RECORD_INPUT_T stParam;

		if (copy_from_user((void *)&stParam, (void *)arg,
						   sizeof(LX_VENC_RECORD_INPUT_T))) {
			VENC_ERROR("ioctl: copy_from_user error !!! \n");
			ret = -EFAULT;
			break;
		}

		ret = H1EncodeSetFramerate(venc->h1_ctx, stParam.ui32FrameRate);
		if (ret != RET_OK) {
			ret = -EFAULT;
			break;
		}
		if (stParam.eInputSource > 0) {
			ret = H1EncodeSetInputSource(venc->h1_ctx, stParam.eInputSource);
			if (ret != RET_OK) {
				ret = -EFAULT;
				break;
			}
		}
		if (stParam.ui16Width > 0 && stParam.ui16Height > 0) {
			ret = H1EncodeSetResolution(venc->h1_ctx, stParam.ui16Width,
										stParam.ui16Height);
			if (ret != RET_OK) {
				ret = -EFAULT;
				break;
			}
		}

		if (stParam.nSARWidth > 0 && stParam.nSARHeight > 0) {
			ret = H1EncodeSetSAR(venc->h1_ctx, stParam.nSARWidth,
								 stParam.nSARHeight);
			if (ret != RET_OK) {
				ret = -EFAULT;
				break;
			}
		}
	} break;

	case LX_VENC_IOW_RECORD_SET_COMMAND: {
		LX_VENC_RECORD_COMMAND_T eCommand;

		if (copy_from_user((void *)&eCommand, (void *)arg,
						   sizeof(LX_VENC_RECORD_COMMAND_T))) {
			VENC_ERROR("ioctl: copy_from_user error !!! \n");
			ret = -EFAULT;
			break;
		}

		ret = H1EncodeCommand(venc->h1_ctx, eCommand);
	} break;

	case LX_VENC_IOW_RECORD_SET_RC: {
		LX_VENC_RECORD_RC_T stParam = {};

		if (copy_from_user((void *)&stParam, (void *)arg, sizeof(stParam))) {
			VENC_ERROR("ioctl: copy_from_user error !!! \n");
			ret = -EFAULT;
			break;
		}

		//printk("LX_VENC_RECORD_RC_T eRcType[%d] value [%d]\n", stParam.eRcType, stParam.value);

		switch (stParam.eRcType) {
		case LX_VENC_RC_TYPE_VBR:
			ret = H1EncodeSetBitrate(venc->h1_ctx, stParam.value * 1000, FALSE);
			break;
		case LX_VENC_RC_TYPE_CBR:
			ret = H1EncodeSetBitrate(venc->h1_ctx, stParam.value * 1000, TRUE);
			break;
		case LX_VENC_RC_TYPE_FIXED_QP:
			ret = H1EncodeSetQPValue(venc->h1_ctx, stParam.value);
			break;
		default:
			ret = RET_ERROR;
			break;
		}

		if (ret != RET_OK) {
			ret = -EFAULT;
			break;
		}
	} break;

	case LX_VENC_IOW_RECORD_SET_GOP: {
		UINT32 ui32_GopNValue;

		if (copy_from_user((void *)&ui32_GopNValue, (void *)arg,
						   sizeof(ui32_GopNValue))) {
			VENC_ERROR("ioctl: copy_from_user error !!! \n");
			ret = -EFAULT;
			break;
		}

		if (H1EncodeSetGOP(venc->h1_ctx, ui32_GopNValue)) {
			ret = -EFAULT;
			break;
		}

	} break;

	case LX_VENC_IO_SET_IDR: {
		if (H1EncodeSetIDR(venc->h1_ctx)) {
			ret = -EFAULT;
			break;
		}

	} break;

	case LX_VENC_IOW_RECORD_GET_INFO: {
		LX_VENC_RECORD_INFO_T stParam;
		UINT16 width, height;
		UINT32 nSarWidth, nSarHeight;
		LX_VENC_RECORD_FRAME_RATE_T eFramerate = LX_VENC_FRAME_RATE_NONE;
		LX_VENC_SOURCE_TYPE_T eSourceType = LX_VENC_SOURCE_TYPE_FIELD;
		UINT32 nFramerate = 0;

		memset(&stParam, 0x00, sizeof(LX_VENC_RECORD_INFO_T));

		if (H1EncodeGetFramerate(venc->h1_ctx, &eFramerate, &nFramerate,
								 &eSourceType) == RET_OK) {
			stParam.ui32FrameRate = eFramerate;
			stParam.nFrameRate = nFramerate;
			stParam.eSourceType = eSourceType;
		}

		// Kadp에 반환할 때는 kbits/s 단위
		stParam.ui32BitRate = H1EncodeGetBitrate(venc->h1_ctx) / 1000;

		stParam.ui8QPLevel = H1EncodeGetQPValue(venc->h1_ctx);
		stParam.ui8GopN = H1EncodeGetGOP(venc->h1_ctx);
		stParam.ui8GopM = 0;
		stParam.ui8GopIdr = 0;

		if (H1EncodeGetResolution(venc->h1_ctx, &width, &height) == RET_OK) {
			stParam.ui16Width = width;
			stParam.ui16Height = height;
		}

		if (H1EncodeGetSAR(venc->h1_ctx, &nSarWidth, &nSarHeight) == RET_OK) {
			stParam.nSarWidth = nSarWidth;
			stParam.nSarHeight = nSarHeight;
		}

		if (copy_to_user((void *)arg, (void *)&stParam,
						 sizeof(LX_VENC_RECORD_INFO_T))) {
			VENC_ERROR("ioctl: copy_to_user error !!! \n");
			ret = -EFAULT;
			break;
		}
	} break;

	case LX_VENC_IOR_RECORD_GET_FRAME_IMAGE: {
		LX_VENC_RECORD_FRAME_IMAGE_T stParam;

		VENC_LOCK();

		ret = H1EncodeGetFrameImage(venc->id, &stParam);

		VENC_UNLOCK();

		if (ret != RET_OK) {
			ret = -EFAULT;
			break;
		}

		if (copy_to_user((void *)arg, (void *)&stParam,
						 sizeof(LX_VENC_RECORD_FRAME_IMAGE_T))) {
			VENC_ERROR("ioctl: copy_to_user error !!! \n");
			ret = -EFAULT;
			break;
		}
	} break;

	case LX_VENC_IOR_RECORD_GET_OUTPUT: {
		LX_VENC_RECORD_OUTPUT_T stParam;

		//Get the current input buffer status
		if (H1EncodeGetOutputBuffer(venc->h1_ctx, &stParam) != RET_OK) {
			ret = -EFAULT;
			break;
		}

		/* After updating all the parameters in local structure, copy it back to user memory */
		if (copy_to_user((void *)arg, (void *)&stParam,
						 sizeof(LX_VENC_RECORD_OUTPUT_T))) {
			VENC_ERROR("ioctl: copy_to_user error !!! \n");
			ret = -EFAULT;
			break;
		}
	} break;

	case LX_VENC_IOW_RECORD_SET_ENCODETYPE: {
		LX_VENC_ENCODE_TYPE_T stParam;

		if (copy_from_user((void *)&stParam, (void *)arg, sizeof(stParam))) {
			VENC_ERROR("ioctl: copy_from_user error !!! \n");
			ret = -EFAULT;
			break;
		}

		if (stParam > LX_VENC_ENCODE_TYPE_MAX)
			ret = RET_INVALID_PARAMS;
		else
			H1EncodeSetEncodeType(venc->h1_ctx, stParam);
	} break;

	case LX_VENC_IOR_RECORD_CHECK_IPCREG: {
		ret = H1EncodeCheckIPCRegister(venc->id);
	} break;

	case LX_VENC_IOWR_ENC_CREATE: {
		LX_VENC_ENC_CREATE_T stParam = {};

		if (copy_from_user((void *)&stParam, (void *)arg, sizeof(stParam))) {
			VENC_ERROR("ioctl: copy_from_user error !!! \n");
			ret = -EFAULT;
			break;
		}

		ret = ENC_Create(venc->id, &stParam);

		if (copy_to_user((void *)arg, (void *)&stParam, sizeof(stParam))) {
			VENC_ERROR("ioctl: copy_to_user error !!! \n");
			ret = -EFAULT;
			break;
		}
	} break;

	case LX_VENC_IOW_ENC_DESTROY: {
		LX_VENC_ENC_DESTROY_T stParam = {};

		if (copy_from_user((void *)&stParam, (void *)arg, sizeof(stParam))) {
			VENC_ERROR("ioctl: copy_from_user error !!! \n");
			ret = -EFAULT;
			break;
		}

		ret = ENC_Destroy(venc->id, &stParam);
	} break;

	case LX_VENC_IOWR_ENC_ENCODE: {
		LX_VENC_ENC_ENCODE_T stParam = {};

		if (copy_from_user((void *)&stParam, (void *)arg, sizeof(stParam))) {
			VENC_ERROR("ioctl: copy_from_user error !!! \n");
			ret = -EFAULT;
			break;
		}

		ret = ENC_Encode(venc->id, &stParam);

		if (copy_to_user((void *)arg, (void *)&stParam, sizeof(stParam))) {
			VENC_ERROR("ioctl: copy_to_user error !!! \n");
			ret = -EFAULT;
			break;
		}
	} break;

	case LX_VENC_IOW_ENC_SET_RC: {
		LX_VENC_ENC_RC_T stParam = {};

		if (copy_from_user((void *)&stParam, (void *)arg, sizeof(stParam))) {
			VENC_ERROR("ioctl: copy_from_user error !!! \n");
			ret = -EFAULT;
			break;
		}

		ret = ENC_SetRateCtrl(venc->id, &stParam);

		if (ret != RET_OK) {
			ret = -EFAULT;
			break;
		}
	} break;

	case LX_VENC_IOWR_CACHE_CTRL: {
	} break;
	default: {
		/* redundant check but it seems more readable */
		ret = -ENOTTY;
	}
	}

	return ret;
}

static long _ioctl(struct file *filp, unsigned int cmd, unsigned long arg)
{
	venc_t *venc = filp->private_data;

	return venc_ioctl(venc, cmd, arg, 1);
}

#ifdef CONFIG_COMPAT
static long VENC_CompatIoctl(struct file *filp, unsigned int cmd,
							 unsigned long arg)
{
	long ret;

	ret = _ioctl(filp, cmd, arg);

	return ret;
}
#endif

static int VENC_Mmap(struct file *file, struct vm_area_struct *vma)
{
	unsigned int offset, size;
	venc_t *venc = file->private_data;
#if (LINUX_VERSION_CODE < KERNEL_VERSION(3, 10, 0))
	vma->vm_flags |= VM_RESERVED; //to prevent swapout
#else
	vma->vm_flags |= VM_IO | VM_DONTEXPAND | VM_DONTDUMP; //to prevent swapout
#endif

	if (!venc->h1_ctx) {
		VENC_WARN("don't have ctx yet\n");
		return -ENXIO;
	}

	if (!venc->h1_ctx->memAUI.u32Phys) {
		VENC_WARN("don't have auib yet\n");
		return -ENXIO;
	}

	if (!venc->h1_ctx->memESB.u32Phys) {
		VENC_WARN("don't have esb yet\n");
		return -ENXIO;
	}

	if (vma->vm_pgoff == (venc->h1_ctx->memAUI.u32Size >> PAGE_SHIFT)) {
		offset = venc->h1_ctx->memESB.u32Phys;
		size = venc->h1_ctx->memESB.u32Size;
	} else {
		offset = venc->h1_ctx->memAUI.u32Phys;
		size = venc->h1_ctx->memAUI.u32Size;
	}

	vma->vm_page_prot = pgprot_writecombine(vma->vm_page_prot);
	VENC_INFO("vm_start %lx, vm_end %lx, vm_pgoff %lx, off %x, size %x\n",
			  vma->vm_start, vma->vm_end, vma->vm_pgoff, offset, size);

	return remap_pfn_range(vma, vma->vm_start, offset >> PAGE_SHIFT, size,
						   vma->vm_page_prot);
}

/**
 * file I/O description for venc device
 *
*/
static struct file_operations g_venc_fops = {
	.open = _open,
	.release = _close,
	.unlocked_ioctl = _ioctl,
#ifdef CONFIG_COMPAT
	.compat_ioctl = VENC_CompatIoctl,
#endif
	.mmap = VENC_Mmap,
};

int VENC_Init(void)
{
	int i;
	int err;
	dev_t dev;

	init_debug_logm();

	if (platform_driver_register(&venc_driver) < 0) {
		VENC_ERROR("[%s] platform driver register failed\n", VENC_MODULE);
	} else {
		if (platform_device_register(&venc_device)) {
			platform_driver_unregister(&venc_driver);
			VENC_ERROR("[%s] platform device register failed\n", VENC_MODULE);
		} else {
			VENC_NOTI("[%s] platform register done\n", VENC_MODULE);
		}
	}

	if (gpstVencConfig == NULL) {
		VENC_ERROR("Can't initialized configuration.\n");

		return -EIO;
	}

	g_venc_device = (VENC_DEVICE_T *)OS_KMalloc(sizeof(VENC_DEVICE_T) *
												gpstVencConfig->num_device);

	if (NULL == g_venc_device) {
		VENC_ERROR("out of memory. can't allocate %zu bytes\n",
				   sizeof(VENC_DEVICE_T) * gpstVencConfig->num_device);
		return -ENOMEM;
	}

	if (g_venc_major) {
		dev = MKDEV(g_venc_major, g_venc_minor);
		err = register_chrdev_region(dev, gpstVencConfig->num_device,
									 VENC_MODULE);
	} else {
		err = alloc_chrdev_region(&dev, g_venc_minor,
								  gpstVencConfig->num_device, VENC_MODULE);
		g_venc_major = MAJOR(dev);
	}

	if (err < 0) {
		VENC_ERROR("can't register venc device\n");
		return -EIO;
	}

	/* TODO : initialize your module not specific minor device */
	VENC_CFG_MemoryMap();
	H1EncodeInitialize();

	for (i = 0; i < gpstVencConfig->num_device; i++) {
		/* initialize cdev structure with predefined variable */
		dev = MKDEV(g_venc_major, g_venc_minor + i);
		cdev_init(&(g_venc_device[i].cdev), &g_venc_fops);
		g_venc_device[i].devno = dev;
		g_venc_device[i].cdev.owner = THIS_MODULE;
		g_venc_device[i].cdev.ops = &g_venc_fops;

		/* TODO: initialize minor device */
		ClockGateOff(i);

		/* END */

		err = cdev_add(&(g_venc_device[i].cdev), dev, 1);

		if (err) {
			VENC_ERROR("error (%d) while adding venc device (%d.%d)\n", err,
					   MAJOR(dev), MINOR(dev));
			return -EIO;
		}

		OS_CreateDeviceClass(g_venc_device[i].devno, "%s%d", VENC_MODULE, i);
	}

	VENC_LOCK_INIT();

	/* initialize proc system */
	VENC_PROC_Init();

	VENC_NOTI("venc device initialized\n");

	return 0;
}

void VENC_Cleanup(void)
{
	int i;
	dev_t dev = MKDEV(g_venc_major, g_venc_minor);
#if 0
    int venc_irq_num = gpstVencConfig->irq_num;
#endif

	/* cleanup proc system */
	VENC_PROC_Cleanup();

	/* remove all minor devicies and unregister current device */
	for (i = 0; i < gpstVencConfig->num_device; i++) {
		/* TODO: cleanup each minor device */

		/* END */
		cdev_del(&(g_venc_device[i].cdev));
	}

	H1EncodeFinalize();

#if 0
    /* TODO : cleanup your module not specific minor device */
    free_irq (venc_irq_num, NULL);
#endif

	unregister_chrdev_region(dev, gpstVencConfig->num_device);

	OS_Free(g_venc_device);

	VENC_NOTI("venc device cleanup.\n");
}

#ifndef KDRV_GLOBAL_LINK
#if defined(CONFIG_LG_BUILTIN_KDRIVER) && defined(CONFIG_LGSNAP)
user_initcall_grp("kdrv", VENC_Init);
#else
module_init(VENC_Init);
#endif
module_exit(VENC_Cleanup);

MODULE_AUTHOR("LGE");
MODULE_DESCRIPTION("VENC Driver");
MODULE_LICENSE("GPL");
#endif
