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

/** @file
 *
 *  main driver implementation for se device.
 *	se device will teach you how to make device driver with new platform.
 *
 *  author		stan.kim@lge.com
 *  version		1.0
 *  date		2012.05
 *  note		Additional information.
 *
 *  @addtogroup
 */

/*----------------------------------------------------------------------------------------
	Control Constants
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
	File Inclusions
----------------------------------------------------------------------------------------*/
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/version.h>
#include <linux/rmap.h>
#include <linux/cdev.h>
#include <linux/platform_device.h>
#include <linux/sched.h>
#include <linux/kthread.h>
#include <linux/dma-mapping.h>
#include <linux/dmaengine.h>
#include <linux/completion.h>
#include <linux/netlink.h>
#include <linux/skbuff.h>
#include <net/sock.h>

#include <asm/io.h>
#include <asm/memory.h>
#include <asm/uaccess.h>
#include <asm/cacheflush.h>

#include "se_drv_impl.h"

/*----------------------------------------------------------------------------------------
	Constant Definitions
----------------------------------------------------------------------------------------*/
#define SMC_THREAD_SCHED_FIFO_PRIORITY	92
#define SMC_THREAD_SCHED_NORMAL_PRIORITY	0

#define SE_TZ_SCHED_WAIT		100		// 100usec
#define SE_USE_YIELD_AS_WAIT	1

#define SE_WAIT					100		// 100usec
#define SE_WAIT_RETRY			50000	// Max : SE_DMA_WAIT_RETRY * SE_DMA_WAIT = 5sec
#define SE_WAIT_LOOP			0x1000000	// > DMA 10MBytes

#ifndef _SE_STANDALONE_

#define SE_USE_NET_LINK			1
#define SE_ACK_MSG_TIMEOUT		3000	// 3000msec
#else	// _SE_STANDALONE_
#define SE_USE_NET_LINK			0

#endif	// _SE_STANDALONE_

/*----------------------------------------------------------------------------------------
	Macro Definitions
----------------------------------------------------------------------------------------*/
#ifndef _SE_STANDALONE_

#define SE_ERROR(fmt, args...)	DBG_PRINT(_gSeInfo.debugFd, LX_LOGM_LEVEL_ERROR, fmt, ##args)
#define SE_WARN(fmt, args...)	DBG_PRINT(_gSeInfo.debugFd, LX_LOGM_LEVEL_WARNING, fmt, ##args)
#define SE_NOTI(fmt, args...)	DBG_PRINT(_gSeInfo.debugFd, LX_LOGM_LEVEL_NOTI, fmt, ##args)
#define SE_INFO(fmt, args...)	DBG_PRINT(_gSeInfo.debugFd, LX_LOGM_LEVEL_INFO, fmt, ##args)
#define SE_DEBUG(fmt, args...)	DBG_PRINT(_gSeInfo.debugFd, LX_LOGM_LEVEL_DEBUG, fmt, ##args)
#define SE_TRACE(fmt, args...)	DBG_PRINT(_gSeInfo.debugFd, LX_LOGM_LEVEL_TRACE, fmt, ##args)

#else	// _SE_STANDALONE_

#define SE_ERROR(fmt, args...)	printk("E:%s(%d):"fmt, __FUNCTION__, __LINE__, ##args)
#define SE_WARN(fmt, args...)	printk("W:%s(%d):"fmt, __FUNCTION__, __LINE__, ##args)
#define SE_NOTI(fmt, args...)	printk("N:%s(%d):"fmt, __FUNCTION__, __LINE__, ##args)
#define SE_INFO(fmt, args...)	printk("I:%s(%d):"fmt, __FUNCTION__, __LINE__, ##args)
#define SE_DEBUG(fmt, args...)	printk("D:%s(%d):"fmt, __FUNCTION__, __LINE__, ##args)
#define SE_TRACE(fmt, args...)	printk("T:%s(%d):"fmt, __FUNCTION__, __LINE__, ##args)

#endif	// _SE_STANDALONE_

#define SE_CHECK(arg, process)	if (arg) {\
									SE_ERROR("%s(%d)\n", __FILE__, __LINE__);\
									process;\
								}

/*----------------------------------------------------------------------------------------
	Type Definitions
----------------------------------------------------------------------------------------*/
typedef enum {
	TZ_SUCCESS					= 8000,
	TZ_TIMER_SCHED				= TZ_SUCCESS + 4,
} TZ_RETURN_T;

#define TZ_CMD_INIT_IF                (0x02)
#define TZ_FAIL                       (-8000)
#define TZ_FAIL_NOT_INIT              (TZ_FAIL - 8)

/*----------------------------------------------------------------------------------------
	External Function Prototype Declarations
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
	External Variables
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
	global Variables
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
	Static Function Prototypes Declarations
----------------------------------------------------------------------------------------*/
static int _SE_Open(struct inode *inode, struct file *filp);
static int _SE_Close(struct inode *inode, struct file *filp);
static int _SE_MMAP(struct file *file, struct vm_area_struct *vma);
#if (LINUX_VERSION_CODE < KERNEL_VERSION(2,6,36))
static int _SE_IOCTL(struct inode *inode, struct file *file, unsigned int cmd, unsigned long arg);
#endif
static long _SE_UNLOCKED_IOCTL(struct file *file, unsigned int cmd, unsigned long arg);
#ifdef CONFIG_COMPAT
static long _SE_COMPAT_IOCTL(struct file *file, unsigned int cmd, unsigned long arg);
#endif

/*----------------------------------------------------------------------------------------
	Static Variables
----------------------------------------------------------------------------------------*/

// SE Device Info
static struct _SeInfo_tag {
	uint32_t chip;
	uint32_t platform;

	int debugFd;

	// For TZ Operation
	struct task_struct *pTzOperationThread;

	struct completion compTzOperationStart;
	struct completion compTzOperationEnd;

	uint32_t tzArgs[8];
	int tzResult;

	uint8_t *pWaitMap;
	uint32_t *pWait;
#if (SE_USE_YIELD_AS_WAIT==0)
	wait_queue_head_t waitQueue;
#endif

	BOOLEAN bCachedMap;
	BOOLEAN bResume;

	OS_SEM_T lock;		// Operation Lock
	OS_SEM_T msgLock;	// message Lock

	struct sock *pNlSock;
	int nlPid;
	struct completion compNlRecvMsg;
	BOOLEAN bCompNlRecvMsg;

	char *pNlRetMsg;
	int nlRetMsgLength;

	// For Device
	dev_t devNum;
	struct cdev cDev;
	struct file_operations fileOperations;
} _gSeInfo = {
	.debugFd			= -1,
	.pTzOperationThread = NULL,

	.pWaitMap			= NULL,
	.pWait				= NULL,

	.bCachedMap			= FALSE,
	.bResume			= FALSE,

	.pNlSock			= NULL,
	.nlPid				= -1,
	.bCompNlRecvMsg		= FALSE,

	.pNlRetMsg			= NULL,
	.nlRetMsgLength		= 0,

	.fileOperations 	= {
		.open			= _SE_Open,
		.release		= _SE_Close,
#if (LINUX_VERSION_CODE < KERNEL_VERSION(2,6,36))
		.ioctl			= _SE_IOCTL,
#else
		.unlocked_ioctl = _SE_UNLOCKED_IOCTL,
#ifdef CONFIG_COMPAT
		.compat_ioctl	= _SE_COMPAT_IOCTL,
#endif
#endif
		.mmap			= _SE_MMAP,
		.read			= NULL,
		.write			= NULL,
	},
};


static int b_restored = 0;

/* webOS did it before kexec, and the secure world still runs. A second time never ends. */
static int b_invoked_init_cmd = 1;

/*========================================================================================
    Implementation Group : Stand Alone
========================================================================================*/

#ifdef _SE_STANDALONE_

#define		LX_MAX_DEVICE_NAME		12
static char* kdrv_dev_node_name( struct device* dev, umode_t* mode)
{
	return kasprintf(GFP_KERNEL, "lg/%s", dev_name(dev));
}

static struct class kdrv_dev_class = {	.name = "lg",
										.devnode = kdrv_dev_node_name, };

static void OS_CreateDeviceClass(dev_t dev, const char* fmt, ...)
{
	va_list args;
	char dev_name[LX_MAX_DEVICE_NAME];

	va_start(args, fmt);
	vsnprintf(dev_name, LX_MAX_DEVICE_NAME, fmt, args);
	va_end(args);

	device_create(&kdrv_dev_class, NULL, dev, NULL, dev_name );
}


static void *vmap_phys(phys_addr_t addr, unsigned long size)
{
	return ioremap_wc(addr, size);
}

static void vunmap_phys(void *addr)
{
	iounmap(addr);
}

#endif	// _SE_STANDALONE_

/*========================================================================================
    Implementation Group : SE NetLink
========================================================================================*/

#if (SE_USE_NET_LINK==1)
static int _SE_nlSendMsg(void *pMsg, int msgLength)
{
	struct nlmsghdr *pNlh;
	struct sk_buff *pSkb;

	SE_CHECK(_gSeInfo.pNlSock==NULL, return -1);
	if (_gSeInfo.nlPid < 0) {
		SE_NOTI("Not ready to send\n");
		return -1;
	}

	pSkb = nlmsg_new(msgLength, 0);
	SE_CHECK(pSkb==NULL, { SE_ERROR("Failed to allocate new skb\n"); return -1; } );

	pNlh = nlmsg_put(pSkb, 0, 0, NLMSG_DONE, msgLength, 0);
	NETLINK_CB(pSkb).dst_group = 0; /* not in mcast group */
	memcpy(nlmsg_data(pNlh), pMsg, msgLength);

	init_completion(&_gSeInfo.compNlRecvMsg);
	_gSeInfo.bCompNlRecvMsg = TRUE;

	if (nlmsg_unicast(_gSeInfo.pNlSock, pSkb, _gSeInfo.nlPid) < 0) {	// Send message
		SE_NOTI("Failed to sending to user\n");
		return -1;
	}

	// Wait Response
	if (wait_for_completion_timeout(&_gSeInfo.compNlRecvMsg, msecs_to_jiffies(SE_ACK_MSG_TIMEOUT))<=0) {
		_gSeInfo.bCompNlRecvMsg = FALSE;
		SE_WARN("Response timeout\n");
	}

	return 0;
}

static void _SE_nlRecvMsg(struct sk_buff *pSkb)
{
	struct nlmsghdr *pNlh;
	char *pMsg;

	pNlh = (struct nlmsghdr *)pSkb->data;
	_gSeInfo.nlPid = pNlh->nlmsg_pid;	// pid of sending process
	pMsg = (char *)nlmsg_data(pNlh);

	if ((_gSeInfo.pNlRetMsg != NULL)&&(_gSeInfo.nlRetMsgLength > 0)) {
		strncpy(_gSeInfo.pNlRetMsg, pMsg, _gSeInfo.nlRetMsgLength);
		*(_gSeInfo.pNlRetMsg + _gSeInfo.nlRetMsgLength - 1) = '0';
	}

	if (_gSeInfo.bCompNlRecvMsg==TRUE) {
		_gSeInfo.bCompNlRecvMsg = FALSE;
		complete(&_gSeInfo.compNlRecvMsg);
	}
	SE_DEBUG("%d:%d\n", pNlh->nlmsg_pid, pNlh->nlmsg_len);
}
#endif

int SE_SendMsgToUser(void *pMsg, int msgLength, void *pRetMsg, int retMsgLength)
{
#if (SE_USE_NET_LINK==1)
	BOOLEAN bLock = TRUE;
	int result;

	if (OS_LockMutex(&_gSeInfo.msgLock)) {
		SE_WARN("Lock failed\n");
		bLock = FALSE;
	}

	_gSeInfo.pNlRetMsg = pRetMsg, _gSeInfo.nlRetMsgLength = retMsgLength;
	result = _SE_nlSendMsg(pMsg, msgLength);
	_gSeInfo.pNlRetMsg = NULL, _gSeInfo.nlRetMsgLength = 0;

	if (bLock) {
		OS_UnlockMutex(&_gSeInfo.msgLock);
	}

	return result;
#else
	return 0;
#endif
}

/*========================================================================================
    Implementation Group : SE CDEV
========================================================================================*/

#ifdef __aarch64__
static noinline int __TzCmd(u64 _x0, u64 _x1, u64 _x2, u64 _x3,
				u64 _x4, u64 _x5, u64 _x6, u64 _x7 )
{
	asm volatile(
		__asmeq("%0", "x0")
		__asmeq("%1", "x1")
		__asmeq("%2", "x2")
		__asmeq("%3", "x3")
		__asmeq("%4", "x4")
		__asmeq("%5", "x5")
		__asmeq("%6", "x6")
		__asmeq("%7", "x7")
		"smc	#0\n"
	: "+r"(_x0)
	: "r"(_x1), "r"(_x2), "r"(_x3), "r"(_x4), "r"(_x5), "r"(_x6), "r"(_x7));

	return _x0;
}

static void _TzCmd(void)
{
	u64 ret;

	ret = __TzCmd( _gSeInfo.tzArgs[0], _gSeInfo.tzArgs[1],
			_gSeInfo.tzArgs[2], _gSeInfo.tzArgs[3],
			_gSeInfo.tzArgs[4], _gSeInfo.tzArgs[5],
			_gSeInfo.tzArgs[6], _gSeInfo.tzArgs[7] );

	_gSeInfo.tzArgs[0] = ret;
}
#else

#include <asm/opcodes-sec.h>

static void _TzCmd(void)
{
	isb();
	dsb();
	dmb();

	asm volatile (
        "LDM    %1, {r0-r7}\n"
        __SMC(0)
	"MOV    %0, r0\n"
        : "=r" (_gSeInfo.tzArgs[0])
        : "r"  (_gSeInfo.tzArgs)
        : "r0", "r1", "r2", "r3", "r4", "r5", "r6", "r7", "r12"
    );
}
#endif

static int _RunTzCmd(void)
{
	const unsigned long end = jiffies + 10 * HZ;
	const u32 command = _gSeInfo.tzArgs[0];

	do {
		_TzCmd();
		if ((TZ_RETURN_T)_gSeInfo.tzArgs[0]==TZ_TIMER_SCHED) {
#if (SE_USE_YIELD_AS_WAIT==0)
			/*
			; Set current process state to interruptible sleep.
			*/
			set_current_state(TASK_INTERRUPTIBLE);

			/*
			; Take a nap and wake up after specified time.
			*/
			if (schedule_timeout(usecs_to_jiffies(SE_TZ_SCHED_WAIT))<0)	// Just Check
				SE_ERROR("Negative return in schedule_timeout()\n");
#else	// for performance
			yield();
#endif
			if (time_after(jiffies, end)) {
				printk(KERN_ERR "se: no answer in 10 seconds, command 0x%x given up\n", command);
				_gSeInfo.tzArgs[0] = TZ_FAIL;
				return -1;
			}
		}
	} while ((TZ_RETURN_T)_gSeInfo.tzArgs[0]==TZ_TIMER_SCHED);

	if ((TZ_RETURN_T)_gSeInfo.tzArgs[0]==TZ_SUCCESS)
		return 0;

	SE_NOTI("TZ Return (0x%x)\n", _gSeInfo.tzArgs[0]);
	return -1;
}

static int smc_kthread(void *pArg)
{
	while (!kthread_should_stop()) {
		wait_for_completion(&_gSeInfo.compTzOperationStart);
		init_completion(&_gSeInfo.compTzOperationStart);

		_gSeInfo.tzResult = _RunTzCmd();

		complete(&_gSeInfo.compTzOperationEnd);
	}
	SE_NOTI("Stop thread\n");

	return 0;
}

static int _waitScResponse(void)
{
	int i;

	if (_gSeInfo.pWait==NULL)
		return 0;	// Not ready to Wait Signal

#if (SE_USE_YIELD_AS_WAIT==0)
	for (i=0; i<SE_WAIT_RETRY; i++) {
		if (*_gSeInfo.pWait==0) {
			return 0;
		}
		wait_event_timeout_interruptible(_gSeInfo.waitQueue, (*_gSeInfo.pWait==0), usecs_to_jiffies(SE_WAIT));
	}
#else	// for performance
	for (i=0; i<SE_WAIT_LOOP; i++) {
	/*
		if (*_gSeInfo.pWait==0) {
			return 0;
		}
		yield();
	*/
		rmb();
		if(readl_relaxed(_gSeInfo.pWait))
			yield();
		else
			return 0;
	}
#endif

	SE_ERROR("Time out!\n");
	return -EIO;

}

static int check_invoked_init_cmd(unsigned long arg)
{
	u32 cmd_x0;

	get_user(cmd_x0, (u32 __user *)arg);

	if (cmd_x0 != TZ_CMD_INIT_IF && b_invoked_init_cmd == 0) {

		printk("Warn: Please, need to init, (0x%x)\n", cmd_x0);

		return -1;
	}

	return 0;
}

static int _runTzOperation(unsigned long arg)
{
	SE_CHECK(copy_from_user((void *)_gSeInfo.tzArgs, (void __user *)arg, sizeof(_gSeInfo.tzArgs)), return -EIO);

	complete(&_gSeInfo.compTzOperationStart);
	wait_for_completion(&_gSeInfo.compTzOperationEnd);
	init_completion(&_gSeInfo.compTzOperationEnd);

	SE_CHECK(copy_to_user((void __user *)arg, (void *)_gSeInfo.tzArgs, sizeof(_gSeInfo.tzArgs)), return -EIO);
	if (_gSeInfo.tzResult)
		return -EIO;

	b_invoked_init_cmd = 1;

	return _waitScResponse();
}

static int _wait(unsigned long arg)
{
	uint32_t pageAddr;

	if (_gSeInfo.pWaitMap==NULL) {
		SE_CHECK(arg==0, return -EIO);

		pageAddr = arg & (~(PAGE_SIZE-1));
		_gSeInfo.pWaitMap = vmap_phys(pageAddr, PAGE_SIZE);
		SE_CHECK(_gSeInfo.pWaitMap==NULL, return -EIO);

		_gSeInfo.pWait = (uint32_t *)(_gSeInfo.pWaitMap + (arg - pageAddr));
#if (SE_USE_YIELD_AS_WAIT==0)
		init_waitqueue_head(&_gSeInfo.waitQueue);
#endif
	}

	return _waitScResponse();
}

static int _getMemInfo(unsigned long arg)
{
	SE_MEMCFG_T memCfg;

	memCfg.idx = 0, memCfg.base = gpMemCfgSE->base, memCfg.size = gpMemCfgSE->size;
	SE_CHECK(copy_to_user((void __user *)arg, (void *)&memCfg, sizeof(SE_MEMCFG_T)), return -EIO);
	memCfg.idx = 1, memCfg.base = gpMemCfgSE_TZFW->base, memCfg.size = gpMemCfgSE_TZFW->size;
	SE_CHECK(copy_to_user((void __user *)(arg+sizeof(SE_MEMCFG_T)), (void *)&memCfg, sizeof(SE_MEMCFG_T)), return -EIO);

	return 0;
}

static int _cacheCtrl(unsigned long arg)
{
	SE_CACHE_CTRL_T cacheCtrl;

	SE_CHECK(copy_from_user((void *)&cacheCtrl, (void __user *)arg, sizeof(SE_CACHE_CTRL_T)), return -EIO);

	switch (cacheCtrl.operation) {
		case SE_CACHE_MAP :
			_gSeInfo.bCachedMap = TRUE;
			break;

		case SE_CACHE_INVALIDATE :
#if LINUX_VERSION_CODE >= KERNEL_VERSION(4,4,0)
			__dma_map_area((void *)cacheCtrl.vaddr, cacheCtrl.size, DMA_FROM_DEVICE);//v7_dma_inv_range
#ifndef __aarch64__
			outer_inv_range((phys_addr_t)cacheCtrl.paddr, (phys_addr_t)cacheCtrl.paddr + cacheCtrl.size);
#endif
#else	//	LINUX_VERSION_CODE < KERNEL_VERSION(4,4,0)
			dmac_map_area(cacheCtrl.vaddr, cacheCtrl.size, DMA_FROM_DEVICE);//v7_dma_inv_range
			outer_inv_range((phys_addr_t)cacheCtrl.paddr, (phys_addr_t)cacheCtrl.paddr + cacheCtrl.size);
#endif
			break;

		case SE_CACHE_CLEAN :
#if LINUX_VERSION_CODE >= KERNEL_VERSION(4,4,0)
			__dma_map_area((void *)cacheCtrl.vaddr, cacheCtrl.size, DMA_TO_DEVICE);//v7_dma_clean_range
#ifndef __aarch64__
			outer_clean_range((phys_addr_t)cacheCtrl.paddr, (phys_addr_t)cacheCtrl.paddr + cacheCtrl.size);
#endif
#else	//	LINUX_VERSION_CODE < KERNEL_VERSION(4,4,0)
			dmac_map_area(cacheCtrl.vaddr, cacheCtrl.size, DMA_TO_DEVICE);//v7_dma_clean_range
			outer_clean_range((phys_addr_t)cacheCtrl.paddr, (phys_addr_t)cacheCtrl.paddr + cacheCtrl.size);
#endif
			break;

		default :
			SE_ERROR("Not defined(%d)\n", cacheCtrl.operation);
			return -EINVAL;
	}

	return 0;
}

static int _sendMsg(unsigned long arg)
{
	unsigned char msg[SE_IOW_SEND_MSG_LENGTH];

	// Message
	SE_CHECK(copy_from_user((void *)msg, (void __user *)arg, sizeof(msg)), return -EIO);

	// Send
	if (SE_SendMsgToUser(msg, sizeof(msg), msg, sizeof(msg))) {
		SE_ERROR("Failed Send Msg\n");
		return -EINVAL;
	}

	// Result
	SE_CHECK(copy_to_user((void __user *)arg, (void *)msg, sizeof(msg)), return -EIO);

	return 0;
}

static long _SE_UNLOCKED_IOCTL(struct file *file, unsigned int cmd, unsigned long arg)
{
	long result = -ENOTTY;

	if (OS_LockMutex(&_gSeInfo.lock)) {
		SE_ERROR("Lock failed\n");
		return -EIO;
	}

//	wmb();

	switch (cmd) {
		case SE_IORW_RUN_TZ_OP :

			if (check_invoked_init_cmd(arg) < 0) {

				put_user(TZ_FAIL_NOT_INIT, (u32 __user *)arg);

				OS_UnlockMutex(&_gSeInfo.lock);

				return -EIO;
			}

			result = _runTzOperation(arg);

			break;

		case SE_IOR_WAIT :
			result = _wait(arg);
			break;

		case SE_IOW_CACHE_CTRL :
			result = _cacheCtrl(arg);
			break;

		case SE_IOW_GET_MEM_INFO :
			result = _getMemInfo(arg);
			break;

		case SE_IORW_SEND_MSG :
			result = _sendMsg(arg);
			break;

		case SE_IO_CHECK_PERMISSION :
			if (!capable(CAP_SYS_RAWIO))
				result = 0;	// If doesn't have permission, return 0.
			break;

		case SE_IO_CHECK_RESUME :
			if (_gSeInfo.bResume==TRUE)
				result = 0;	// Return SUCCESS
			_gSeInfo.bResume = FALSE;	// Clean Resume Flag
			break;

		case SE_IOR_GET_RESUME_STATUS :
		{
			unsigned int status = 0;

			if (_gSeInfo.bResume == TRUE) {
				status += SE_DRV_STATUS_AFTER_RESUME;
				_gSeInfo.bResume = FALSE;
				SE_NOTI("catched resume(%x)\n", status);
			}

			if (b_restored == 1) {
				status += SE_DRV_STATUS_AFTER_RESTORE;
				b_restored = 0;
				SE_NOTI("catched restore(%x)\n", status);
			}

			//SE_NOTI("catched status = %u\n", status);

			put_user(status, (unsigned int __user *)arg);

			result = 0;

			break;
		}

		case SE_IOR_GET_SMC_THREAD_SCHED_POLICY :
		{

			struct task_struct *p =_gSeInfo.pTzOperationThread;

			if(p->policy == SCHED_NORMAL || p->policy == SCHED_FIFO)
			{
				result = p->policy;
			}
			else
			{
				result = -EIO;
			}

			break;
		}

		case SE_IOWR_SET_SMC_THREAD_SCHED_POLICY:
		{
			int retval = -EIO;
			int req_policy;
			struct task_struct *p =_gSeInfo.pTzOperationThread;
			struct sched_param param = {0, };

			SE_CHECK(copy_from_user((void *)&req_policy, (void __user *)arg, sizeof(req_policy)), return -EIO);

			if(req_policy == SCHED_FIFO)
				param.sched_priority = SMC_THREAD_SCHED_FIFO_PRIORITY;
			else if(req_policy == SCHED_NORMAL)
				param.sched_priority = SMC_THREAD_SCHED_NORMAL_PRIORITY;

			retval = sched_setscheduler_nocheck(_gSeInfo.pTzOperationThread, req_policy, &param);

			if(retval != 0)
			{
				SE_ERROR("Can't change priority\n");
			}

			result = retval;

			break;
		}

		default :
			SE_ERROR("Not defined(%d)\n", cmd);
			break;
	}

	OS_UnlockMutex(&_gSeInfo.lock);

	return result;
}

#ifdef CONFIG_COMPAT
static long _SE_COMPAT_IOCTL(struct file *file, unsigned int cmd, unsigned long arg)
{
	return _SE_UNLOCKED_IOCTL(file, cmd, arg);
}
#endif

#if (LINUX_VERSION_CODE < KERNEL_VERSION(2,6,36))
static int _SE_IOCTL(struct inode *inode, struct file *file, unsigned int cmd, unsigned long arg)
{
	return (int)_SE_UNLOCKED_IOCTL(file, cmd, arg);
}
#endif

static int _SE_MMAP(struct file *file, struct vm_area_struct *vma)
{
#if (LINUX_VERSION_CODE < KERNEL_VERSION(3,10,0))
		vma->vm_flags |= VM_RESERVED;//to prevent swapout
#else
		vma->vm_flags |= VM_IO|VM_DONTEXPAND|VM_DONTDUMP;//to prevent swapout
#endif

	/*
	 * Normal Bufferable Memory
	 * - pgprot_writecombine() : Normal Bufferable
	 * - pgprot_noncached() : Strongly Ordered
	 */
	if (_gSeInfo.bCachedMap==FALSE)
		vma->vm_page_prot = pgprot_writecombine(vma->vm_page_prot);

	_gSeInfo.bCachedMap = FALSE;

	return remap_pfn_range(vma, vma->vm_start, vma->vm_pgoff,
		vma->vm_end - vma->vm_start, vma->vm_page_prot);
}

static int _SE_Open(struct inode *inode, struct file *filp)
{
	return 0;
}

static int _SE_Close(struct inode *inode, struct file *filp)
{

/*
    Deprecated:
        Can't make a guarantee for a sending messages to user
        when user process is closing with a signal.
*/
#if 0
	char msg[16];
	int pidClose;

	pidClose = (int)task_tgid_nr(current);
	if (_gSeInfo.nlPid==pidClose) {
		SE_NOTI("Closed by Receiver\n");
		return 0;
	}

	//	NOTE :
	//	To wait finishing ioctl of closing process, it can protect tz param.
	//	During ioctl operation in closing process, shold be wait ioctl done
	//	to avoid tz param chaning in user level Close Handler.
	//	Lock & Unlock can wait ioctl done.
	if (OS_LockMutex(&_gSeInfo.lock)) {
		SE_ERROR("Lock failed\n");
		return -EIO;
	}
	OS_UnlockMutex(&_gSeInfo.lock);

	snprintf(msg, sizeof(msg), "close:%d", pidClose);
	if (SE_SendMsgToUser(msg, strlen(msg)+1, NULL, 0)) {
		SE_NOTI("Failed Send Msg\n");
	}

	return 0;

#endif
	pr_info("sedrv release(%d)\n", (int)task_tgid_nr(current));

	return 0;
}

static int se_suspend(struct device *dev)
{
	(void)dev;

#ifdef KDRV_CONFIG_PM_SE
	SE_NOTI("Suspend\n");
#endif
	return 0;
}

static int se_resume(struct device *dev)
{
	(void)dev;

#ifdef KDRV_CONFIG_PM_SE
	SE_NOTI("Resume\n");
#endif
	_gSeInfo.bResume = TRUE;

	return 0;
}


static int se_restore(struct device *dev)
{
	if (_gSeInfo.pWait != NULL) {
		if (*_gSeInfo.pWait != 0) {
			SE_NOTI("noti: *_gSeInfo.pWait = %u\n", *_gSeInfo.pWait);
			*_gSeInfo.pWait = 0;
		}
	}

	b_restored = 1;

	b_invoked_init_cmd = 0;

	SE_NOTI("Restore\n");

	return 0;
}

static int _SE_Probe(struct platform_device *pdev)
{
	SE_NOTI("Probe\n");

	return 0;
}

static int  _SE_Remove(struct platform_device *pdev)
{
	SE_NOTI("Remove\n");

	return 0;
}

static void _SE_Release(struct device *dev)
{
	SE_NOTI("Release\n");
}

/*
 *	module platform driver structure
 */

static struct dev_pm_ops se_pm_ops = {
	.suspend = se_suspend,
	.resume = se_resume,
	.restore = se_restore,
};

static struct platform_driver _se_driver =
{
	.probe		= _SE_Probe,
	.remove		= _SE_Remove,
	.driver		= {
		.name = SE_MODULE,
		.pm = &se_pm_ops,
	},
};

static struct platform_device _se_device = {
	.name = SE_MODULE,
	.id = -1,
	.dev = {
		.release = _SE_Release,
	},
};

/*========================================================================================
    Implementation Group : SE Module
========================================================================================*/
/** Initialize the device environment before the real H/W initialization
 *
 *  @note main usage of this function is to initialize the HAL layer and memory size adjustment
 *  @note it's natural to keep this function blank :)
 */
void SE_PreInit(void)
{
    /* TODO: do something */
}

int SE_Init(void)
{
#ifndef _SE_STANDALONE_

	/* Get the handle of debug output for se device.
	*
	* Most module should open debug handle before the real initialization of module.
	* As you know, debug_util offers 4 independent debug outputs for your device driver.
	* So if you want to use all the debug outputs, you should initialize each debug output
	* using OS_DEBUG_EnableModuleByIndex() function.
	*/
	_gSeInfo.debugFd = DBG_OPEN(SE_MODULE);
	if (_gSeInfo.debugFd < 0) {
		printk("[SE] can't get debug handle\n");
	}
	else {
		OS_DEBUG_EnableModule(_gSeInfo.debugFd);
		OS_DEBUG_EnableModuleByIndex(_gSeInfo.debugFd, LX_LOGM_LEVEL_ERROR, DBG_COLOR_RED );		// error
		OS_DEBUG_EnableModuleByIndex(_gSeInfo.debugFd, LX_LOGM_LEVEL_WARNING, DBG_COLOR_YELLOW );	// warn
		OS_DEBUG_EnableModuleByIndex(_gSeInfo.debugFd, LX_LOGM_LEVEL_NOTI, DBG_COLOR_NONE );		// noti
		OS_DEBUG_EnableModuleByIndex(_gSeInfo.debugFd, LX_LOGM_LEVEL_INFO, DBG_COLOR_NONE );		// info
		//OS_DEBUG_EnableModuleByIndex(_gSeInfo.debugFd, LX_LOGM_LEVEL_DEBUG, DBG_COLOR_NONE );		// debug
		//OS_DEBUG_EnableModuleByIndex(_gSeInfo.debugFd, LX_LOGM_LEVEL_TRACE, DBG_COLOR_GREEN );		// trace
		//OS_DEBUG_EnableModuleByIndex ( g_gfx_debug_fd, LX_LOGM_LEVEL_TRACE + 1, DBG_COLOR_NONE );		// user macro
	}

	_gSeInfo.chip = lx_chip_rev();
	_gSeInfo.platform = lx_chip_plt();

#else	// _SE_STANDALONE_

	_gSeInfo.chip = 0;
	_gSeInfo.platform = 0;

#endif	// _SE_STANDALONE_

	SE_InitCfg();

#if 0	// Currently Not Used
	switch (_gSeInfo.platform) {
		case LX_CHIP_PLATFORM_GP :
			break;

		case LX_CHIP_PLATFORM_COSMO :
			break;

		default :
			SE_WARN("Unknown Platform Setting : Use default\n");
			break;
	}

	switch (_gSeInfo.chip) {
		case LX_CHIP_REV(L9,A0):
		case LX_CHIP_REV(L9,A1):
		case LX_CHIP_REV(L9,B0):
		case LX_CHIP_REV(L9,B1):
		case LX_CHIP_REV(H13,A0):
		case LX_CHIP_REV(H13,A1):
		case LX_CHIP_REV(H13,B0):
		case LX_CHIP_REV(M14,A0):
		case LX_CHIP_REV(M14,A1):
		case LX_CHIP_REV(H14,A0):
			break;

		default :
			SE_WARN("Unknown Chip Setting : Use default\n");
			break;
	}
#endif

	// for Sync of tz operation thread
	init_completion(&_gSeInfo.compTzOperationStart);
	init_completion(&_gSeInfo.compTzOperationEnd);

	// for Operations
	OS_InitMutex(&_gSeInfo.lock, OS_SEM_ATTR_DEFAULT);
	OS_InitMutex(&_gSeInfo.msgLock, OS_SEM_ATTR_DEFAULT);

	// Thread create
	_gSeInfo.pTzOperationThread = kthread_create(smc_kthread, NULL, "smc_kthread");
	if (IS_ERR(_gSeInfo.pTzOperationThread)) {
		SE_ERROR("while kthread_create()\n");
		_gSeInfo.pTzOperationThread = NULL;
		return -EIO;
	}


	// Set Real-Time Priority
	{
		struct sched_param param = { 0 };

		param.sched_priority = SMC_THREAD_SCHED_NORMAL_PRIORITY;
		if (sched_setscheduler(_gSeInfo.pTzOperationThread, SCHED_NORMAL, &param)!=0) {
			SE_ERROR("Can't change priority\n");
		}
	}

	// Start thread
	wake_up_process(_gSeInfo.pTzOperationThread);

	// Register Driver
	if (platform_driver_register(&_se_driver)) {
		SE_ERROR("platform_driver_register error\n");
	}
	else {
		if (platform_device_register(&_se_device)) {
			SE_ERROR("platform_device_register error\n");
			platform_driver_unregister(&_se_driver);
		}
 	}

	// Register Device
	_gSeInfo.devNum = MKDEV(SE_MAJOR, SE_MINOR);
	SE_CHECK(register_chrdev_region(_gSeInfo.devNum, 1, SE_MODULE), return -EIO);
	cdev_init(&_gSeInfo.cDev, &_gSeInfo.fileOperations);
	SE_CHECK(cdev_add(&_gSeInfo.cDev, _gSeInfo.devNum, 1), return -EIO);
	OS_CreateDeviceClass(_gSeInfo.devNum, "%s%d", SE_MODULE, 0);

#if (SE_USE_NET_LINK==1)
	// NetLink Socket
	{
		struct netlink_kernel_cfg cfg = {
			.input = _SE_nlRecvMsg,
		};

		_gSeInfo.pNlSock = netlink_kernel_create(&init_net, SE_NETLINK, &cfg);
		SE_CHECK(_gSeInfo.pNlSock==NULL, ;);
	}
#endif

	// initialize proc system
	SE_PROC_Init();

	return 0;
}

void SE_Cleanup(void)
{
	// cleanup proc system
	SE_PROC_Cleanup();

	// Stop Thread
	if (_gSeInfo.pTzOperationThread!=NULL) {
		kthread_stop(_gSeInfo.pTzOperationThread);
		complete(&_gSeInfo.compTzOperationStart);
		_gSeInfo.pTzOperationThread = NULL;
	}

	// iounmap
	if (_gSeInfo.pWaitMap!=NULL)
		vunmap_phys(_gSeInfo.pWaitMap);

#if (SE_USE_NET_LINK==1)
	// Release NetLink Socket
	netlink_kernel_release(_gSeInfo.pNlSock);
#endif
}

///////////////////////////////////////////////////////////////////////////////////////////////////
#if !defined(KDRV_GLOBAL_LINK) || defined(MAKE_SE_MODULE)
#if defined(CONFIG_LG_BUILTIN_KDRIVER) && defined(CONFIG_LGSNAP) && !defined(MAKE_SE_MODULE)
user_initcall_grp("kdrv",SE_Init);
#else
module_init(SE_Init);
#endif
module_exit(SE_Cleanup);

MODULE_AUTHOR("LGE");
MODULE_DESCRIPTION("SE driver");
MODULE_LICENSE("GPL");
#endif
/** @} */

