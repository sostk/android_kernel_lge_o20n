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

/*! \file DEMOD_module.c
 * \brief DEMOD module control Drivers linux module
 */


/**
 *	Necessary includes for device drivers
 */
#include <linux/init.h>
#include <linux/module.h>
#include <linux/kernel.h>	/**< printk() */
#include <linux/slab.h> 	/**< kmalloc() */
#include <linux/fs.h> 		/**< everything\ldots{} */
#include <linux/types.h> 	/**< size_t */
#include <linux/fcntl.h>	/**< O_ACCMODE */
#include <asm/uaccess.h>
#include <linux/ioport.h>	/**< For request_region, check_region etc */
#include <asm/io.h>			/**< For ioremap_nocache */
#include <linux/workqueue.h>		/**< For working queue */
#include <linux/interrupt.h>
#include <linux/printk.h>   /**< For print_hex_dump */

#ifdef KDRV_CONFIG_PM	// added by SC Jung for quick booting
#include <linux/platform_device.h>
#endif
#include "os_util.h"
//#include "base_dev_cfg.h"
#include "base_device.h"
//#include "sys_regs.h"
#include "ctop_regs.h"
#include "demod_drv.h"
#include "demod_module.h"
#include "demod_impl.h"
#include "sys_regs.h"
#include "i2c_core.h"


/******************************************************************************
 *				DEFINES
 *****************************************************************************/
#if defined(DEMOD_CONFIG_EXT)
#define I2C_TRY_MAX_CNT 2

#define I2C_CLK_800KHZ    0x0008
#define I2C_CLK_400KHZ    0x0006
#endif

/**
 *	Global variables of the driver
 */


LX_DEMOD_I2C_DESCRIPT_T	gGBBI2cDev; //jeongpil.yun
LX_DEMOD_I2C_DESCRIPT_T	gABBI2cDev; //jeongpil.yun


extern DEMOD_HAL_T		g_demod_hal;
extern BOOLEAN 			_gIsABBOpen;
extern BOOLEAN 			_gATSC_SW_Init;
extern BOOLEAN 			_gIsFWDn;
extern BOOLEAN 			_gIs_ioremap;

#if defined(DEMOD_CONFIG_LGDBB)
extern	void	DEMOD_L9_InitHAL( DEMOD_HAL_T*	hal );
extern 	void	DEMOD_H13_InitHAL( DEMOD_HAL_T* hal );
extern 	void	DEMOD_H14GBB_InitHAL( DEMOD_HAL_T* hal );
extern 	void	DEMOD_M14A0_InitHAL( DEMOD_HAL_T* hal );
extern 	void	DEMOD_M14B0_InitHAL( DEMOD_HAL_T* hal );
extern 	void	DEMOD_H15GBB_InitHAL( DEMOD_HAL_T* hal );
//extern 	void	DEMOD_H14EUBB_InitHAL( DEMOD_HAL_T* hal );
extern 	void	DEMOD_M16_InitHAL( DEMOD_HAL_T* hal );
extern 	void	DEMOD_M16P_InitHAL( DEMOD_HAL_T* hal );
extern 	void	DEMOD_L18F_InitHAL( DEMOD_HAL_T* hal );
extern 	void	DEMOD_O18_InitHAL( DEMOD_HAL_T* hal );
extern 	void	DEMOD_M19_InitHAL( DEMOD_HAL_T* hal );
#endif

#if defined(DEMOD_CONFIG_LGDBB_IPC)
extern 	void	DEMOD_O20_InitHAL( DEMOD_HAL_T* hal );
extern 	void	DEMOD_E60_InitHAL( DEMOD_HAL_T* hal );
#endif

BOOLEAN		gPanama = FALSE;


volatile UINT32 *gpDEMOD_L18Ax = NULL;
volatile UINT32 *gpDEMOD_O18Ax = NULL;
volatile UINT32 *gpDEMOD_M19Ax = NULL;
volatile UINT32 *gpDEMOD_O20Ax = NULL;
volatile UINT32 *gpDEMOD_E60Ax = NULL;


volatile UINT32  g_DEMOD_DebugDummy1[1024] = {0};

volatile UINT32 *gpDEMOD_O18Ax1 = NULL;

volatile UINT32  g_DEMOD_DebugDummy2[1024] = {0};

volatile UINT32 *gpDEMOD_O18Ax2 = NULL;


#define AUTO_INCREMENT	(0x40) // bit 6: 1- Auto increment, 0- Poll


/******************************************************************************
 *				DATA STRUCTURES
 *****************************************************************************/
/**
 *	Structure that declares the usual file
 *	access functions
 */


/******************************************************************************
 *				Local function
 *****************************************************************************/
/**
 *	Structure that declares the usual file
 *	access functions
 */


int DEMOD_APB_Read(UINT32 addr, UINT32 *pval)
{
	addr = (addr >> 2);
	if(lx_chip() == LX_CHIP_O18)
	{
		if(gpDEMOD_O18Ax == NULL)
		{
			DEMOD_PRINT_ALWAYS("[DEMOD_CORE] gpDEMOD_O18Ax == NULL\n");
			return RET_ERROR;
		}
		*pval = *(gpDEMOD_O18Ax+addr);
		//DEMOD_PRINT_ALWAYS("################check DEMOD_APB_Read[0x%x]\n", *pval);
	}
	else if(lx_chip() == LX_CHIP_M19)
	{
		if(gpDEMOD_M19Ax == NULL)
		{
			DEMOD_PRINT_ALWAYS("[DEMOD_CORE] gpDEMOD_M19Ax == NULL\n");
			return RET_ERROR;
		}
		*pval = *(gpDEMOD_M19Ax+addr);
	}
	else if(lx_chip() == LX_CHIP_O20)
	{
		if(gpDEMOD_O20Ax == NULL)
		{
			DEMOD_PRINT_ALWAYS("[DEMOD_CORE] gpDEMOD_O20Ax == NULL\n");
			return RET_ERROR;
		}

		if (addr > (DEMOD_O20_SYSTEM_REG_SIZE >> 2))
			DEMOD_ERROR("memory addr out of range 0x%08X\n", addr);
		else
			*pval = *(gpDEMOD_O20Ax+addr);
	}
	else if(lx_chip() == LX_CHIP_E60)
	{
		if(gpDEMOD_E60Ax == NULL)
		{
			DEMOD_PRINT_ALWAYS("[DEMOD_CORE] gpDEMOD_E60Ax == NULL\n");
			return RET_ERROR;
		}

		if (addr > (DEMOD_E60_SYSTEM_REG_SIZE >> 2))
			DEMOD_ERROR("memory addr out of range 0x%08X\n", addr);
		else
			*pval = *(gpDEMOD_E60Ax+addr);
	}
	else if(lx_chip() == LX_CHIP_L18)
	{
		if(gpDEMOD_L18Ax == NULL)
		{
			DEMOD_PRINT_ALWAYS("[DEMOD_CORE] gpDEMOD_L18Ax == NULL\n");
			return RET_ERROR;
		}
		*pval = *(gpDEMOD_L18Ax+addr);
	}
	else
	{
	}
	return RET_OK;
}


int DEMOD_APB_Write(UINT32 addr, UINT32 *val)
{
	addr = (addr >> 2);


    if( lx_chip() == LX_CHIP_E60 )
	{
		if(gpDEMOD_E60Ax == NULL)
		{
			DEMOD_PRINT_ALWAYS("[DEMOD_CORE] gpDEMOD_E60Ax == NULL\n");
			return RET_ERROR;
		}

		if (addr > (DEMOD_E60_SYSTEM_REG_SIZE >> 2))
			DEMOD_ERROR("memory addr out of range 0x%08X\n", addr);
		else
			*(gpDEMOD_E60Ax+addr) = *val;
	}
    else if( lx_chip() == LX_CHIP_O20 )
	{
		if(gpDEMOD_O20Ax == NULL)
		{
			DEMOD_PRINT_ALWAYS("[DEMOD_CORE] gpDEMOD_O20Ax == NULL\n");
			return RET_ERROR;
		}

		if (addr > (DEMOD_O20_SYSTEM_REG_SIZE >> 2))
			DEMOD_ERROR("memory addr out of range 0x%08X\n", addr);
		else
			*(gpDEMOD_O20Ax+addr) = *val;
	}
    else if( lx_chip() == LX_CHIP_M19 )
	{
		if(gpDEMOD_M19Ax == NULL)
		{
			DEMOD_PRINT_ALWAYS("[DEMOD_CORE] gpDEMOD_M19Ax == NULL\n");
			return RET_ERROR;
		}

		*(gpDEMOD_M19Ax+addr) = *val;
	}
	else if ( lx_chip() == LX_CHIP_O18 )
	{
		if(gpDEMOD_O18Ax == NULL)
		{
			DEMOD_PRINT_ALWAYS("[DEMOD_CORE] gpDEMOD_O18Ax == NULL\n");
			return RET_ERROR;
		}

		if ( (gpDEMOD_O18Ax == gpDEMOD_O18Ax1) && (gpDEMOD_O18Ax == gpDEMOD_O18Ax2))
		{
			if (addr < 0xFD)
			{
				*(gpDEMOD_O18Ax+addr) = *val;
			}
			else
			{
				DEMOD_PRINT_ALWAYS("([DEMOD_CORE] ##### MCU Address range exceeded  #####\n");
				return RET_ERROR;
			}
		}
		else
		{
			DEMOD_PRINT_ALWAYS("[DEMOD_CORE] ##### gpDEMOD_O18Ax #####\n");
			print_hex_dump(KERN_ALERT, "", DUMP_PREFIX_OFFSET, 16, 1, (const void *)gpDEMOD_O18Ax, strlen((const char *)gpDEMOD_O18Ax), 0);
			DEMOD_PRINT_ALWAYS("[DEMOD_CORE] ##### gpDEMOD_O18Ax1 #####\n");
			print_hex_dump(KERN_ALERT, "", DUMP_PREFIX_OFFSET, 16, 1, (const void *)gpDEMOD_O18Ax1, strlen((const char *)gpDEMOD_O18Ax1), 0);
			DEMOD_PRINT_ALWAYS("[DEMOD_CORE] ##### gpDEMOD_O18Ax2 #####\n");
			print_hex_dump(KERN_ALERT, "", DUMP_PREFIX_OFFSET, 16, 1, (const void *)gpDEMOD_O18Ax2, strlen((const char *)gpDEMOD_O18Ax2), 0);
			return RET_ERROR;
		}
	}
	else if ( lx_chip() == LX_CHIP_L18 )
	{
		if(gpDEMOD_L18Ax == NULL)
		{
			DEMOD_PRINT_ALWAYS("[DEMOD_CORE] gpDEMOD_L18Ax == NULL\n");
			return RET_ERROR;
		}
		*(gpDEMOD_L18Ax+addr) = *val;
	}
	else
	{
	}

	return RET_OK;
}

/***********************************************************************************
************************************************************************************/
/**
 * DEMOD_I2C_open.
 * Open I2C device
 *
 * @param portI2C [IN] I2C channel index
 * @param deviceID [IN] GBB chip address
 * @param *pHandle [OUT] handle
 * @return if Succeeded - RET_OK else-RET_ERROR
 * @see
 * @author 	Jeongpil.yun (jeongpil.yun@lge.com)
*/
int DEMOD_I2C_open(UINT8 portI2C, UINT16 deviceID)
{
#if defined(DEMOD_CONFIG_CROSS_PLATFORM)
	gGBBI2cDev.portI2C = DEMOD_I2C_PORT;
	gGBBI2cDev.slvAddr = DEMOD_I2C_ADDR;
#else
	gGBBI2cDev.portI2C = portI2C;
	gGBBI2cDev.slvAddr = deviceID;
#endif
	gGBBI2cDev.handle = I2C_DevOpen(gGBBI2cDev.portI2C - 1);

	I2C_DevSetClock(gGBBI2cDev.handle, I2C_CLOCK_400KHZ);
	DEMOD_INFO("[DEMOD_CORE] portI2C num = %d, slave addr = 0x%02X\n",gGBBI2cDev.portI2C, gGBBI2cDev.slvAddr);

	return RET_OK;
}
EXPORT_SYMBOL(DEMOD_I2C_open);

/***********************************************************************************
************************************************************************************/
/**
 * DEMOD_I2C_Close.
 * Close I2C device
 *
 * @param none [IN] void
 *  @return if Succeeded - RET_OK else-RET_ERROR
 * @see
 * @author 	Jeongpil.yun (jeongpil.yun@lge.com)
*/
int DEMOD_I2C_Close(void)
{
	gGBBI2cDev.slvAddr	  = 0;

	I2C_DevClose(gGBBI2cDev.handle);

	return RET_OK;
}
/***********************************************************************************
************************************************************************************/
/**
 * DEMOD_I2C_Read.
 * Read the GBB register value throuth IIC
 *
 * @param address [IN] 	UINT16 - Slave address
 * @param nBytes  [IN] 	UINT16 - data length
 * @param pData   [OUT] UINT8  - data
 *  @return if Succeeded - RET_OK else-RET_ERROR
 * @see
 * @author 	Jeongpil.yun (jeongpil.yun@lge.com)
*/
int DEMOD_I2C_Read( UINT16 address, UINT16 nBytes, UINT8 *pData)
{
#if defined(DEMOD_CONFIG_EXT)
	int i = 0, ret;
	unsigned int i2c_try_cnt = I2C_TRY_MAX_CNT;
	struct i2c_msg msgs[2];
	struct i2c_adapter *adap;
	u8 buf[2];

	adap = i2c_get_adapter(gGBBI2cDev.portI2C - 1);

	buf[0] = (u8) ((address >> 8) & 0xff);
	buf[1] = (u8) (address & 0xff);

	msgs[0].addr =  (gGBBI2cDev.slvAddr	>> 1) & 0x7f;
	msgs[0].flags = I2C_CLK_400KHZ;
	msgs[0].len = 2;
	msgs[0].buf = buf;

	msgs[1].addr = msgs[0].addr;
	msgs[1].flags = I2C_M_RD | I2C_CLK_400KHZ;
	msgs[1].len = nBytes;
	msgs[1].buf = pData;

	ret = i2c_transfer(adap, msgs, 2);

	i2c_put_adapter(adap);

	if (ret < 0)
	{
		DEMOD_ERROR("[DEMOD_CORE] FAIL, i2c_transfer(Port[0x%0x, 0x%x] A[0x%0x] D[0x%0x], nBytes[%d])\n",
						gGBBI2cDev.portI2C, gGBBI2cDev.slvAddr, address, *pData, nBytes);

		return RET_ERROR;
	}
	DEMOD_DEBUG("[DEMOD_CORE] SUCCESS, i2c_transfer(Port[0x%0x, 0x%x] A[0x%0x] D[0x%0x], nBytes[%d])\n",
					gGBBI2cDev.portI2C, gGBBI2cDev.slvAddr, address, *pData, nBytes);

#else
	LX_I2C_RW_DATA_T data;

	data.slaveAddr 		= gGBBI2cDev.slvAddr;
	data.subAddrSize 	= 2;
	data.subAddr[0] 	= (UINT8)((address >> 8) & 0xFF);
	data.subAddr[1] 	= (UINT8)(address & 0xFF);
	data.buf 			= pData;
	data.bufSize 		= nBytes;
	data.clock 			= I2C_CLOCK_400KHZ;
	data.flag 			= 0;

	if (nBytes != I2C_DevTransfer(gGBBI2cDev.handle, &data, I2C_READ_MODE))
	{
		DEMOD_PRINT("[DEMOD_CORE] FAIL, I2C_DevTransfer(Port[0x%0x, 0x%x] A[0x%0x] D[0x%0x], READ)\n",
					gGBBI2cDev.portI2C,gGBBI2cDev.slvAddr, address, *pData);
		return RET_ERROR;
	}

#endif
	return RET_OK;
}

/***********************************************************************************
************************************************************************************/
/**
 * DEMOD_I2C_Write.
 * Write the GBB register value throuth IIC
 *
 * @param address [IN] 	UINT16 - Slave address
 * @param nBytes  [IN] 	UINT16 - data length
 * @param pData   [OUT] UINT8  - register data
 *  @return if Succeeded - RET_OK else-RET_ERROR
 * @see
 * @author 	Jeongpil.yun (jeongpil.yun@lge.com)
*/
int DEMOD_I2C_Write( UINT16 address, UINT16 nBytes, UINT8 *pData)
{
#if defined(DEMOD_CONFIG_EXT)
	int i = 0, ret;
	unsigned int i2c_try_cnt = I2C_TRY_MAX_CNT;
	unsigned char buffers[300];

	struct i2c_msg msg;
	struct i2c_adapter *adap;

	adap = i2c_get_adapter(gGBBI2cDev.portI2C - 1);

	memset(buffers, 0, sizeof(buffers));

	buffers[0] = (u8) ((address >> 8) & 0x00ff);
	buffers[1] = (u8) (address & 0x00ff);

	for (i = 0; i < nBytes; i++) {
		buffers[i+2] = pData[i];
	}

	msg.addr = (gGBBI2cDev.slvAddr >> 1) & 0x7f;
	msg.flags = I2C_CLK_400KHZ;
	msg.len = nBytes+2;
	msg.buf = (char *)buffers;

	ret = i2c_transfer(adap, &msg, 1);

	i2c_put_adapter(adap);

	if (ret < 0)
	{
		DEMOD_ERROR("[DEMOD_CORE] FAIL, i2c_transfer(Port[0x%0x, 0x%x] A[0x%0x] D[0x%0x], nBytes[%d])\n",
						gGBBI2cDev.portI2C, gGBBI2cDev.slvAddr, address, *pData, nBytes);

		return RET_ERROR;
	}
	DEMOD_DEBUG("[DEMOD_CORE] SUCCESS, i2c_transfer(Port[0x%0x, 0x%x] A[0x%0x] D[0x%0x], nBytes[%d])\n",
					gGBBI2cDev.portI2C, gGBBI2cDev.slvAddr, address, *pData, nBytes);

#else
	LX_I2C_RW_DATA_T data;

	data.slaveAddr 		= gGBBI2cDev.slvAddr;
	data.subAddrSize 	= 2;
	data.subAddr[0] 	= (UINT8)((address >> 8) & 0xFF);
	data.subAddr[1] 	= (UINT8)(address & 0xFF);
	data.buf 			= pData;
	data.bufSize 		= nBytes;
	data.clock 			= I2C_CLOCK_400KHZ;
	data.flag 			= 0;

	if (nBytes != I2C_DevTransfer(gGBBI2cDev.handle, &data, I2C_WRITE_MODE))
	{
		DEMOD_ERROR("[DEMOD_CORE] FAIL, I2C_DevTransfer(Port[0x%0x, 0x%x] A[0x%0x] D[0x%0x], nBytes[%d], WRITE)\n",
						gGBBI2cDev.portI2C, gGBBI2cDev.slvAddr, address, *pData, nBytes);
		return RET_ERROR;
	}
#endif

	return RET_OK;
}

/***********************************************************************************
************************************************************************************/
/**
 * DEMOD_ANALOG_I2C_open.
 * Open I2C device
 *
 * @param portI2C [IN] I2C channel index
 * @param deviceID [IN] GBB chip address
 * @param *pHandle [OUT] handle
 * @return if Succeeded - RET_OK else-RET_ERROR
 * @see
 * @author 	Jeongpil.yun (jeongpil.yun@lge.com)
*/
int DEMOD_ANALOG_I2C_open(UINT8 portI2C, UINT16 deviceID)
{
	gABBI2cDev.portI2C = 7;
	if( lx_chip() == LX_CHIP_M16 )
	{
		gABBI2cDev.slvAddr	  = 0xe0;
		DEMOD_PRINT_ALWAYS("[DEMOD_CORE] M16 DEMOD_ANALOG_I2C_open \n");
	}
	else if( lx_chip() == LX_CHIP_M16P )
	{
		gABBI2cDev.slvAddr	  = 0xe0;
		DEMOD_PRINT_ALWAYS("[DEMOD_CORE] M16P DEMOD_ANALOG_I2C_open \n");
	}
	else if( lx_chip() == LX_CHIP_L18F )
	{
		gABBI2cDev.slvAddr	  = 0xe0;
		DEMOD_PRINT_ALWAYS("[DEMOD_CORE] L18F DEMOD_ANALOG_I2C_open \n");
	}
	else if( lx_chip() == LX_CHIP_O18 )
	{
		gABBI2cDev.slvAddr	  = 0xe0;
		DEMOD_PRINT_ALWAYS("[DEMOD_CORE] O18 DEMOD_ANALOG_I2C_open \n");
	}
	else if( lx_chip() == LX_CHIP_M19 )
	{
		gABBI2cDev.slvAddr	  = 0xe0;
		DEMOD_PRINT_ALWAYS("[DEMOD_CORE] M19 DEMOD_ANALOG_I2C_open \n");
	}
	else if( lx_chip() == LX_CHIP_O20 )
	{
		gABBI2cDev.slvAddr	  = 0xe0;
		DEMOD_PRINT_ALWAYS("[DEMOD_CORE] O20 DEMOD_ANALOG_I2C_open \n");
	}
	else if( lx_chip() == LX_CHIP_E60 )
	{
		gABBI2cDev.slvAddr	  = 0xe0;
		DEMOD_PRINT_ALWAYS("[DEMOD_CORE] E60 DEMOD_ANALOG_I2C_open \n");
	}
	else
	{
		gABBI2cDev.slvAddr	  = 0x10;
		DEMOD_PRINT_ALWAYS("[DEMOD_CORE] M14 DEMOD_ANALOG_I2C_open \n");
	}

	gABBI2cDev.handle 	=  I2C_DevOpen( portI2C-1);
	_gIsABBOpen 		= TRUE;

	I2C_DevSetClock(gABBI2cDev.handle, I2C_CLOCK_400KHZ);
	DEMOD_PRINT("[DEMOD_CORE] portI2C num = %d, slave addr = %d \n",gABBI2cDev.portI2C,gABBI2cDev.slvAddr );

	return RET_OK;
}

/***********************************************************************************
************************************************************************************/
/**
 * DEMOD_ANALOG_I2C_Close.
 * Close I2C device
 *
 * @param none [IN] void
 *  @return if Succeeded - RET_OK else-RET_ERROR
 * @see
 * @author 	Jeongpil.yun (jeongpil.yun@lge.com)
*/
int DEMOD_ANALOG_I2C_Close(void)
{
	gABBI2cDev.slvAddr	  = 0;

	I2C_DevClose(gABBI2cDev.handle);

	return RET_OK;
}

/***********************************************************************************
************************************************************************************/
/**
 * DEMOD_ANALOG_I2C_Read.
 * Read the GBB register value throuth IIC
 *
 * @param address [IN] 	UINT16 - Slave address
 * @param nBytes  [IN] 	UINT16 - data length
 * @param pData   [OUT] UINT8  - data
 *  @return if Succeeded - RET_OK else-RET_ERROR
 * @see
 * @author 	Jeongpil.yun (jeongpil.yun@lge.com)
*/
int DEMOD_ANALOG_I2C_Read (UINT16 address, UINT16 nBytes, UINT8 *pData)
{
	LX_I2C_RW_DATA_T data;
#if 0
		typedef struct LX_I2C_RW_DATA
		{
			UINT8	slaveAddr;		// Device slave ID
			UINT8	subAddrSize;	// Address length in bytes
			UINT8	subAddr[4]; 	// Starting address inside the device
			UINT8	*buf;			// buffer
			UINT32	bufSize;		// size of buffer
			UINT32	clock;			// Clock
			UINT32	flag;
		} LX_I2C_RW_DATA_T;
#endif
	data.slaveAddr 		= gABBI2cDev.slvAddr;
	data.subAddrSize 	= 2;
	data.subAddr[0] 	= (UINT8)(((address >> 8) & 0xFF) | AUTO_INCREMENT);
	data.subAddr[1] 	= (UINT8)(address & 0xFF);
	data.buf 		= pData;
	data.bufSize 		= nBytes;
	data.clock 		= I2C_CLOCK_400KHZ;
	data.flag 		= 0;

	if (nBytes != I2C_DevTransfer(gABBI2cDev.handle, &data, I2C_READ_MODE))
	{
		DEMOD_PRINT_ALWAYS("[DEMOD_CORE] FAIL, I2C_DevTransfer(Port[0x%0x, 0x%x] A[0x%0x] D[0x%0x])  \n",
					gABBI2cDev.portI2C,gABBI2cDev.slvAddr, address, *pData);
		return RET_ERROR;
	}

	return RET_OK;
}

/***********************************************************************************
************************************************************************************/
/**
 * DEMOD_ANALOG_I2C_Write.
 * Write the GBB register value throuth IIC
 *
 * @param address [IN] 	UINT16 - Slave address
 * @param nBytes  [IN] 	UINT16 - data length
 * @param pData   [OUT] UINT8  - register data
 *  @return if Succeeded - RET_OK else-RET_ERROR
 * @see
 * @author 	Jeongpil.yun (jeongpil.yun@lge.com)
*/
int DEMOD_ANALOG_I2C_Write (UINT16 address, UINT16 nBytes, UINT8 *pData)
{
	LX_I2C_RW_DATA_T data;
#if 0
	typedef struct LX_I2C_RW_DATA
	{
		UINT8	slaveAddr;		// Device slave ID
		UINT8	subAddrSize;	// Address length in bytes
		UINT8	subAddr[4]; 	// Starting address inside the device
		UINT8	*buf;			// buffer
		UINT32	bufSize;		// size of buffer
		UINT32	clock;			// Clock
		UINT32	flag;
	} LX_I2C_RW_DATA_T;
#endif
/*
	int KADP_I2C_Read(LX_I2C_HANDLE_T handle,
					UINT8 slaveAddr,
					UINT8 *subAddr,
					UINT8 subAddrSize,
					UINT8 *buf,
					UINT32 bufSize)
*/

	data.slaveAddr 		= gABBI2cDev.slvAddr;
	data.subAddrSize 	= 2;
	data.subAddr[0] 	= (UINT8)(((address >> 8) & 0xFF) | AUTO_INCREMENT);
	data.subAddr[1] 	= (UINT8)(address & 0xFF);
	data.buf 		= pData;
	data.bufSize 		= nBytes;
	data.clock 		= I2C_CLOCK_400KHZ;
	data.flag 		= 0;

	if (nBytes != I2C_DevTransfer(gABBI2cDev.handle, &data, I2C_WRITE_MODE))
	{
		DEMOD_PRINT_ALWAYS("[DEMOD_CORE] FAIL, chungiii I2C_DevTransfer(Port[0x%0x, 0x%x] A[0x%0x] D[0x%0x])  \n",
					gABBI2cDev.portI2C,gABBI2cDev.slvAddr, address, *pData);
		return RET_ERROR;

	}

	return RET_OK;

}



/***********************************************************************************
************************************************************************************/
/**
 * DEMOD_Test_I2C_Read.
 * Read the GBB register value throuth IIC
 *
 * @param address [IN] 	UINT16 - Slave address
 * @param nBytes  [IN] 	UINT16 - data length
 * @param pData   [OUT] UINT8  - data
 *  @return if Succeeded - RET_OK else-RET_ERROR
 * @see
 * @author 	Jeongpil.yun (jeongpil.yun@lge.com)
*/
int ADC_Test_I2C_Read (UINT8 slvAddr, UINT8 address, UINT16 nBytes, UINT8 *pData)
{

	LX_I2C_RW_DATA_T data;

#if 0
	typedef struct LX_I2C_RW_DATA
	{
		UINT8	slaveAddr;		// Device slave ID
		UINT8	subAddrSize;	// Address length in bytes
		UINT8	subAddr[4]; 	// Starting address inside the device
		UINT8	*buf;			// buffer
		UINT32	bufSize;		// size of buffer
		UINT32	clock;			// Clock
		UINT32	flag;
	} LX_I2C_RW_DATA_T;
#endif
	data.slaveAddr 		= slvAddr;
	data.subAddrSize 	= 1;
	data.subAddr[0] 	= address;
	data.buf 		= pData;
	data.bufSize 		= nBytes;
	data.clock 		= I2C_CLOCK_100KHZ;
	data.flag 		= 0;

	if (nBytes != I2C_DevTransfer(gGBBI2cDev.handle, &data, I2C_READ_MODE))
	{
		DEMOD_PRINT("[DEMOD_CORE] FAIL, I2C_DevTransfer(Port[0x%0x, 0x%x] A[0x%0x] D[0x%0x])  \n",
					gGBBI2cDev.portI2C,slvAddr, address, *pData);
		return RET_ERROR;
	}
	return RET_OK;
}

/***********************************************************************************
************************************************************************************/
/**
 * DEMOD_Test_I2C_Write.
 * Write the GBB register value throuth IIC
 *
 * @param address [IN] 	UINT16 - Slave address
 * @param nBytes  [IN] 	UINT16 - data length
 * @param pData   [OUT] UINT8  - register data
 *  @return if Succeeded - RET_OK else-RET_ERROR
 * @see
 * @author 	Jeongpil.yun (jeongpil.yun@lge.com)
*/
int ADC_Test_I2C_Write (UINT8 slvAddr, UINT8 address, UINT16 nBytes, UINT8 *pData)
{
	LX_I2C_RW_DATA_T data;
#if 0
	typedef struct LX_I2C_RW_DATA
	{
		UINT8	slaveAddr;		// Device slave ID
		UINT8	subAddrSize;	// Address length in bytes
		UINT8	subAddr[4]; 	// Starting address inside the device
		UINT8	*buf;			// buffer
		UINT32	bufSize;		// size of buffer
		UINT32	clock;			// Clock
		UINT32	flag;
	} LX_I2C_RW_DATA_T;
#endif
	data.slaveAddr 		= slvAddr;
	data.subAddrSize 	= 1;
	data.subAddr[0] 	= address;
//	data.subAddr[1] 	= (UINT8)(address & 0xFF);
	data.buf 		= pData;
	data.bufSize 		= nBytes;
	data.clock 		= I2C_CLOCK_100KHZ;
	data.flag 		= 0;

	if (nBytes != I2C_DevTransfer(gGBBI2cDev.handle, &data, I2C_WRITE_MODE))
	{
		DEMOD_PRINT("[DEMOD_CORE] FAIL, I2C_DevTransfer(Port[0x%0x, 0x%x] A[0x%0x] D[0x%0x])  \n",
					gGBBI2cDev.portI2C,slvAddr, address, *pData);
		return RET_ERROR;
	}
	return RET_OK;

}

/***********************************************************************************
************************************************************************************/
/**
 * DEMOD_ADC_Control.
 * Select the adc voltage range.
 *
 * @param address [IN] 	votageSel - LX_DEMOD_ADC_VOLTAGE_SEL_T (1V or 2V)
 *  @return if Succeeded - RET_OK else-RET_ERROR
 * @see
 * @author 	Jeongpil.yun (jeongpil.yun@lge.com)
*/
int DEMOD_ADC_Control (LX_DEMOD_ADC_VOLTAGE_SEL_T votageSel)
{
#if 1
	UINT8 	subaddress;
	UINT8 	wrdata;
	UINT8 	slaveAddr;
	UINT16 	nbyte;

	if( LX_DEMOD_ADC_SEL_1V == votageSel)
	{
		subaddress 	= 0x1b;
		wrdata 		= 0x9;
		slaveAddr 	= 0x80;
		nbyte 		= 1;

		if(nbyte != ADC_Test_I2C_Write(slaveAddr, subaddress, 1, &wrdata))
		{
			DEMOD_PRINT("[DEMOD_CORE] FAIL, ADC_Test_I2C_Write(H[0x%0x, 0x%x] A[0x%0x] D[0x%0x]) \n",
						gGBBI2cDev.portI2C, slaveAddr, subaddress, wrdata);

//			return RET_ERROR;
		}
		DEMOD_PRINT("[DEMOD_CORE] SUCCESS ADC_Test_I2C_Write(H[0x%0x, 0x%x] A[0x%0x] D[0x%0x]) \n",
					gGBBI2cDev.portI2C, slaveAddr, subaddress, wrdata);
		subaddress 	= 0x1c;
		wrdata 		= 0xa9;
		slaveAddr 	= 0x80;
		nbyte 		= 1;

		if(nbyte != ADC_Test_I2C_Write(slaveAddr, subaddress, 1, &wrdata))
		{
			DEMOD_PRINT("[DEMOD_CORE] FAIL, ADC_Test_I2C_Write(H[0x%0x, 0x%x] A[0x%0x] D[0x%0x]) \n",
						gGBBI2cDev.portI2C, slaveAddr, subaddress, wrdata);
//			return RET_ERROR;
		}
		DEMOD_PRINT("[DEMOD_CORE] SUCCESS ADC_Test_I2C_Write(H[0x%0x, 0x%x] A[0x%0x] D[0x%0x]) \n",
					gGBBI2cDev.portI2C, slaveAddr, subaddress, wrdata);

		subaddress 	= 0x1d;
		wrdata 		= 0x3;
		slaveAddr 	= 0x80;
		nbyte 		= 1;

		if(nbyte != ADC_Test_I2C_Write(slaveAddr, subaddress, 1, &wrdata))
		{
			DEMOD_PRINT("[DEMOD_CORE] FAIL, ADC_Test_I2C_Write(H[0x%0x, 0x%x] A[0x%0x] D[0x%0x]) \n",
						gGBBI2cDev.portI2C, slaveAddr, subaddress, wrdata);

//			return RET_ERROR;

		}
		DEMOD_PRINT("[DEMOD_CORE] SUCCESS ADC_Test_I2C_Write(H[0x%0x, 0x%x] A[0x%0x] D[0x%0x]) \n",
					gGBBI2cDev.portI2C, slaveAddr, subaddress, wrdata);


		subaddress 	= 0x1e;
		wrdata 		= 0x19;
		slaveAddr 	= 0x80;
		nbyte 		= 1;

		if(nbyte != ADC_Test_I2C_Write(slaveAddr, subaddress, 1, &wrdata))
		{
			DEMOD_PRINT("[DEMOD_CORE] FAIL, ADC_Test_I2C_Write(H[0x%0x, 0x%x] A[0x%0x] D[0x%0x]) \n",
						gGBBI2cDev.portI2C, slaveAddr, subaddress, wrdata);

//			return RET_ERROR;

		}
		DEMOD_PRINT("[DEMOD_CORE] SUCCESS ADC_Test_I2C_Write(H[0x%0x, 0x%x] A[0x%0x] D[0x%0x]) \n",
					gGBBI2cDev.portI2C, slaveAddr, subaddress, wrdata);


		subaddress 	= 0x1f;
		wrdata 		= 0x00;
		slaveAddr 	= 0x80;
		nbyte 		= 1;

		if(nbyte != ADC_Test_I2C_Write(slaveAddr, subaddress, 1, &wrdata))
		{
			DEMOD_PRINT("[DEMOD_CORE] FAIL, ADC_Test_I2C_Write(H[0x%0x, 0x%x] A[0x%0x] D[0x%0x]) \n",
						gGBBI2cDev.portI2C, slaveAddr, subaddress, wrdata);

//			return RET_ERROR;

		}
//		DEMOD_PRINT("^Y^[KDRV_DEMOD] SUCCESS ADC_Test_I2C_Write(H[0x%0x, 0x%x] A[0x%0x] D[0x%0x]) \n",
//					gGBBI2cDev.portI2C, slaveAddr, subaddress, wrdata);
	}
	else
	{

	}
#endif
	return RET_OK;

}

int DEMOD_DBB_I2C_Read (UINT16 address, UINT16 nBytes, UINT8 *pData)
{
	DEMOD_PRINT("[DEMOD_CORE] Start \n");

	if(NULL == g_demod_hal.DBB_I2C_Read)
		DEMOD_NOT_SUPPORTED(__F__);

	if( RET_OK != g_demod_hal.DBB_I2C_Read(address, nBytes,pData))
		DEMOD_RETURN_FAIL(__F__);

	DEMOD_PRINT("[DEMOD_CORE] End \n");

	return RET_OK;
}

int DEMOD_DBB_I2C_Write (UINT16 address, UINT16 nBytes, UINT8 *pData)
{
	DEMOD_PRINT("[DEMOD_CORE] Start \n");

	if(NULL == g_demod_hal.DBB_I2C_Write)
		DEMOD_NOT_SUPPORTED(__F__);

	if( RET_OK != g_demod_hal.DBB_I2C_Write(address, nBytes,pData))
		DEMOD_RETURN_FAIL(__F__);

	DEMOD_PRINT("[DEMOD_CORE] End \n");

	return RET_OK;
}

int DEMOD_DBB_APB_DEBUG_Read (UINT16 address, UINT32 *pData)
{
	DEMOD_PRINT("[DEMOD_CORE] Start \n");

	if(NULL == g_demod_hal.DBB_APB_DEBUG_Read)
		DEMOD_NOT_SUPPORTED(__F__);

	if( RET_OK != g_demod_hal.DBB_APB_DEBUG_Read(address, pData))
		DEMOD_RETURN_FAIL(__F__);

	DEMOD_PRINT("[DEMOD_CORE] End \n");

	return RET_OK;
}

int DEMOD_DBB_APB_Read (UINT16 address, UINT32 *pData)
{
	DEMOD_PRINT("[DEMOD_CORE] Start \n");

	if(NULL == g_demod_hal.DBB_APB_Read)
		DEMOD_NOT_SUPPORTED(__F__);

	if( RET_OK != g_demod_hal.DBB_APB_Read(address, pData))
		DEMOD_RETURN_FAIL(__F__);

	DEMOD_PRINT("[DEMOD_CORE] End \n");

	return RET_OK;
}

int DEMOD_DBB_APB_Write (UINT16 address, UINT32 *pData)
{
	DEMOD_PRINT("[DEMOD_CORE] Start \n");

	if(NULL == g_demod_hal.DBB_APB_Write)
		DEMOD_NOT_SUPPORTED(__F__);

	if( RET_OK != g_demod_hal.DBB_APB_Write(address, pData))
		DEMOD_RETURN_FAIL(__F__);

	DEMOD_PRINT("[DEMOD_CORE] End \n");

	return RET_OK;
}

int DEMOD_DBB_PDB_Write (UINT32 value)
{
	DEMOD_PRINT("[DEMOD_CORE] Start \n");

	if(NULL == g_demod_hal.DBB_PDB_Write)
		DEMOD_NOT_SUPPORTED(__F__);

	if( RET_OK != g_demod_hal.DBB_PDB_Write(value))
		DEMOD_RETURN_FAIL(__F__);

	DEMOD_PRINT("[DEMOD_CORE] End \n");

	return RET_OK;
}

/***********************************************************************************
************************************************************************************/
/**
 * DEMOD_ResetHW.
 * Reset GBB demod ID.
 *
 * @param none  [IN/OUT]
 * @return if Succeeded - RET_OK else-RET_ERROR
 * @see
 * @author 	Jeongpil.yun (jeongpil.yun@lge.com)
*/

int DEMOD_ResetHW (void)
{
	DEMOD_PRINT("[DEMOD_CORE] Start \n");

	if(NULL == g_demod_hal.ResetHW)
		DEMOD_NOT_SUPPORTED(__F__);

	if( RET_OK != g_demod_hal.ResetHW())
		DEMOD_RETURN_FAIL(__F__);

	return RET_OK;
}
EXPORT_SYMBOL(DEMOD_ResetHW);

/***********************************************************************************
************************************************************************************/
/**
 * DEMOD_OperModeReset.
 * Reset GBB demod ID.
 *
 * @param none  [IN/OUT]
 * @return if Succeeded - RET_OK else-RET_ERROR
 * @see
 * @author 	Jeongpil.yun (jeongpil.yun@lge.com)
*/

int DEMOD_OperModeReset (LX_DEMOD_OPER_MODE_T operMode)
{
	DEMOD_PRINT("[DEMOD_CORE] Start \n");

	if(NULL == g_demod_hal.OperModeReset)
		DEMOD_NOT_SUPPORTED(__F__);

	if( RET_OK != g_demod_hal.OperModeReset(operMode))
		DEMOD_RETURN_FAIL(__F__);

	return RET_OK;
}
EXPORT_SYMBOL(DEMOD_OperModeReset);

/***********************************************************************************
************************************************************************************/
/**
 * DEMOD_SetI2C.
 * select normal mode
 *
 * @param none  [IN/OUT]
 * @return if Succeeded - RET_OK else-RET_ERROR
 * @see
 * @author 	Jeongpil.yun (jeongpil.yun@lge.com)
*/

int DEMOD_SetI2C (void)
{
	DEMOD_PRINT("[DEMOD_CORE] Start \n");

	if(NULL == g_demod_hal.SetI2C)
		DEMOD_NOT_SUPPORTED(__F__);

	if( RET_OK != g_demod_hal.SetI2C())
		DEMOD_RETURN_FAIL(__F__);

	DEMOD_PRINT("[DEMOD_CORE] End \n");
	return RET_OK;
}


int DEMOD_Get_I2C_Handle (UINT8 portI2C, UINT16 deviceID)
{
	DEMOD_PRINT("[DEMOD_CORE] Start \n");

	if(NULL == g_demod_hal.Get_I2C_Handle)
		DEMOD_NOT_SUPPORTED(__F__);

	if( RET_OK != g_demod_hal.Get_I2C_Handle(portI2C, deviceID))
		DEMOD_RETURN_FAIL(__F__);

	DEMOD_PRINT("[DEMOD_CORE] End \n");

	return RET_OK;
}

int DEMOD_FW_Initialize (void)
{
	DEMOD_PRINT("[DEMOD_CORE] Start \n");

	if(NULL == g_demod_hal.FW_Initialize)
		DEMOD_NOT_SUPPORTED(__F__);

	if( RET_OK != g_demod_hal.FW_Initialize())
	{
		_gIsFWDn = FALSE;
		DEMOD_RETURN_FAIL(__F__);
	}
	_gIsFWDn = TRUE;
	DEMOD_PRINT("[DEMOD_CORE] End \n");

	return RET_OK;
}
EXPORT_SYMBOL(DEMOD_FW_Initialize);

int DEMOD_SAT_FW_Initialize (void)
{
	DEMOD_PRINT("[DEMOD_CORE] Start \n");

	if(NULL == g_demod_hal.SAT_FW_Initialize)
		DEMOD_NOT_SUPPORTED(__F__);

	if( RET_OK != g_demod_hal.SAT_FW_Initialize())
	{
		_gIsFWDn = FALSE;
		DEMOD_RETURN_FAIL(__F__);
	}
	_gIsFWDn = TRUE;
	DEMOD_PRINT("[DEMOD_CORE] End \n");

	return RET_OK;
}
EXPORT_SYMBOL(DEMOD_SAT_FW_Initialize);

int DEMOD_ALL_FW_Initialize (void)
{
	DEMOD_PRINT("[DEMOD_CORE] Start \n");

	if(NULL == g_demod_hal.ALL_FW_Initialize)
		DEMOD_NOT_SUPPORTED(__F__);

	if( RET_OK != g_demod_hal.ALL_FW_Initialize())
	{
		_gIsFWDn = FALSE;
		DEMOD_RETURN_FAIL(__F__);
	}
	_gIsFWDn = TRUE;
	DEMOD_PRINT("[DEMOD_CORE] End \n");

	return RET_OK;
}
EXPORT_SYMBOL(DEMOD_ALL_FW_Initialize);

int DEMOD_DVB_C_reset (void)
{
	DEMOD_PRINT("[DEMOD_CORE] Start \n");

	if(NULL == g_demod_hal.DVB_C_reset)
		DEMOD_NOT_SUPPORTED(__F__);

	if( RET_OK != g_demod_hal.DVB_C_reset())
		DEMOD_RETURN_FAIL(__F__);

	DEMOD_PRINT("[DEMOD_CORE] End \n");

	return RET_OK;
}
EXPORT_SYMBOL(DEMOD_DVB_C_reset);

BOOLEAN KHAL_DEMOD_FWdn (void)
{
	if (_gIsFWDn == TRUE)
	{
		return TRUE;
	}
	else
	{
		return FALSE;
	}
}
EXPORT_SYMBOL(KHAL_DEMOD_FWdn);

void KHAL_DEMOD_Init_gIsFWDn (BOOLEAN done)
{
	if ( done == TRUE)
	{
		_gIsFWDn = FALSE;
	}
	else
	{
		_gIsFWDn = TRUE;
	}
}
EXPORT_SYMBOL(KHAL_DEMOD_Init_gIsFWDn);

BOOLEAN KHAL_DEMOD_Ioremap (void)
{
	if (_gIs_ioremap == TRUE)
	{
		return TRUE;
	}
	else
	{
		return FALSE;
	}
}
EXPORT_SYMBOL(KHAL_DEMOD_Ioremap);

void KHAL_DEMOD_Init_gIs_ioremap (BOOLEAN done)
{
	if ( done == TRUE)
	{
		_gIs_ioremap = FALSE;
	}
	else
	{
		_gIs_ioremap = TRUE;
	}
}
EXPORT_SYMBOL(KHAL_DEMOD_Init_gIs_ioremap);

int DEMOD_FW_Configuration_Initialize (LX_DEMOD_OPER_MODE_T operMode)
{
	DEMOD_PRINT("[DEMOD_CORE] Start \n");

	if(NULL == g_demod_hal.FW_Configuration_Initialize)
		DEMOD_NOT_SUPPORTED(__F__);

	if( RET_OK != g_demod_hal.FW_Configuration_Initialize(operMode))
		DEMOD_RETURN_FAIL(__F__);

	DEMOD_PRINT("[DEMOD_CORE] Received operMode = 0x%x \n", operMode);
	DEMOD_PRINT("[DEMOD_CORE] End \n");

	return RET_OK;
}

int DEMOD_API_Suspend(void)
{
	DEMOD_PRINT("[DEMOD_CORE] Start \n");

	if(NULL == g_demod_hal.API_Suspend)
		DEMOD_NOT_SUPPORTED(__F__);

	if( RET_OK != g_demod_hal.API_Suspend())
		DEMOD_RETURN_FAIL(__F__);

	return RET_OK;
}

int DEMOD_DVB_SW_Init (void)
{
	DEMOD_PRINT("[DEMOD_CORE] Start \n");

	if(NULL == g_demod_hal.DVB_SW_Init)
		DEMOD_NOT_SUPPORTED(__F__);

	if( RET_OK != g_demod_hal.DVB_SW_Init())
		DEMOD_RETURN_FAIL(__F__);

	DEMOD_PRINT("[DEMOD_CORE] End \n");
	_gATSC_SW_Init = FALSE;

	return RET_OK;
}
EXPORT_SYMBOL(DEMOD_DVB_SW_Init);

int DEMOD_DTMB_SW_Init (void)
{
	DEMOD_PRINT("[DEMOD_CORE] Start \n");

	if(NULL == g_demod_hal.DTMB_SW_Init)
		DEMOD_NOT_SUPPORTED(__F__);

	if( RET_OK != g_demod_hal.DTMB_SW_Init())
		DEMOD_RETURN_FAIL(__F__);

	DEMOD_PRINT("[DEMOD_CORE] End \n");

	return RET_OK;
}
EXPORT_SYMBOL(DEMOD_DTMB_SW_Init);

int DEMOD_ATSC_SW_Init (void)
{
	DEMOD_PRINT("[DEMOD_CORE] Start \n");

	if(NULL == g_demod_hal.ATSC_SW_Init)
		DEMOD_NOT_SUPPORTED(__F__);

	if( RET_OK != g_demod_hal.ATSC_SW_Init())
		DEMOD_RETURN_FAIL(__F__);

	DEMOD_PRINT("[DEMOD_CORE] End \n");
	_gATSC_SW_Init = TRUE;

	return RET_OK;
}
EXPORT_SYMBOL(DEMOD_ATSC_SW_Init);

int DEMOD_VSB_SetDemod_Simple (void)
{
	DEMOD_PRINT("[DEMOD_CORE] Start \n");

	if(NULL == g_demod_hal.VSB_SetDemod_Simple)
		DEMOD_NOT_SUPPORTED(__F__);

	if( RET_OK != g_demod_hal.VSB_SetDemod_Simple())
		DEMOD_RETURN_FAIL(__F__);

	DEMOD_PRINT("[DEMOD_CORE] End \n");

	return RET_OK;
}

/***********************************************************************************
************************************************************************************/
/**
 * DEMOD_SetInclk.
 * select inclk mode
 *
 * @param inclk  [IN] LX_DEMOD_INCLK_SEL_T
 * @return if Succeeded - RET_OK else-RET_ERROR
 * @see
 * @author 	Jeongpil.yun (jeongpil.yun@lge.com)
*/

int DEMOD_SetInclk (LX_DEMOD_INCLK_SEL_T *inclk)
{
	DEMOD_PRINT("[DEMOD_CORE] Start \n");

	if(NULL == g_demod_hal.SetInclk)
		DEMOD_NOT_SUPPORTED(__F__);

	if( RET_OK != g_demod_hal.SetInclk(inclk))
		DEMOD_RETURN_FAIL(__F__);

	DEMOD_PRINT("[DEMOD_CORE] End \n");

	return RET_OK;
}

int DEMOD_ANALOG_ResetHW (void)
{
	DEMOD_PRINT("[DEMOD_CORE] Start \n");

	if(NULL == g_demod_hal.ADEMOD_ResetHW)
		DEMOD_NOT_SUPPORTED(__F__);

	if( RET_OK != g_demod_hal.ADEMOD_ResetHW())
		DEMOD_RETURN_FAIL(__F__);

	DEMOD_PRINT("[DEMOD_CORE] End \n");

	return RET_OK;
}

/***********************************************************************************
************************************************************************************/
/**
 * DEMOD_SetI2C.
 * select normal mode
 *
 * @param none  [IN/OUT]
 * @return if Succeeded - RET_OK else-RET_ERROR
 * @see
 * @author 	Jeongpil.yun (jeongpil.yun@lge.com)
*/

int DEMOD_ANALOG_SetI2C (void)
{
	DEMOD_PRINT("[DEMOD_CORE] Start \n");

	if(NULL == g_demod_hal.ADEMOD_SetI2C)
		DEMOD_NOT_SUPPORTED(__F__);

	if( RET_OK != g_demod_hal.ADEMOD_SetI2C())
		DEMOD_RETURN_FAIL(__F__);

	DEMOD_PRINT("[DEMOD_CORE] End \n");
	return RET_OK;
}

/***********************************************************************************
************************************************************************************/
/**
 * DEMOD_SetInclk.
 * select inclk mode
 *
 * @param inclk  [IN] LX_DEMOD_INCLK_SEL_T
 * @return if Succeeded - RET_OK else-RET_ERROR
 * @see
 * @author 	Jeongpil.yun (jeongpil.yun@lge.com)
*/

int DEMOD_AdcInit (void)
{
	DEMOD_PRINT("[DEMOD_CORE] Start \n");

	if(NULL == g_demod_hal.AdcInit)
		DEMOD_NOT_SUPPORTED(__F__);

	if( RET_OK != g_demod_hal.AdcInit())
		DEMOD_RETURN_FAIL(__F__);

	DEMOD_PRINT("[DEMOD_CORE] End \n");

	return RET_OK;
}

int DEMOD_SetPll (LX_DEMOD_OPER_MODE_T operMode)
{
	DEMOD_PRINT("[DEMOD_CORE] Start \n");

	if(NULL == g_demod_hal.SetPll)
		DEMOD_NOT_SUPPORTED(__F__);

	if( RET_OK != g_demod_hal.SetPll(operMode))
		DEMOD_RETURN_FAIL(__F__);

	DEMOD_PRINT("[DEMOD_CORE] End \n");
	return RET_OK;
}

int DEMOD_SetADC (LX_DEMOD_OPER_MODE_T operMode)
{
	DEMOD_PRINT("[DEMOD_CORE] Start \n");

	if(NULL == g_demod_hal.SetADC)
		DEMOD_NOT_SUPPORTED(__F__);

	if( RET_OK != g_demod_hal.SetADC(operMode))
		DEMOD_RETURN_FAIL(__F__);

	DEMOD_PRINT("[DEMOD_CORE] End \n");

	return RET_OK;
}

int DEMOD_SAT_DiSeqContol (BOOLEAN OnOff)
{
	DEMOD_PRINT("[DEMOD_CORE] Start \n");

	if(NULL == g_demod_hal.SAT_DiSeqContol)
		DEMOD_NOT_SUPPORTED(__F__);

	if( RET_OK != g_demod_hal.SAT_DiSeqContol(OnOff))
		DEMOD_RETURN_FAIL(__F__);

	DEMOD_PRINT("[DEMOD_CORE] End \n");

	return RET_OK;
}
EXPORT_SYMBOL(DEMOD_SAT_DiSeqContol);

/** initialize HAL function list
 *
 */
static void DEMOD_InitHAL (void )
{
	DEMOD_PRINT("[DEMOD_CORE] Start \n");
	memset( &g_demod_hal, 0x0, sizeof(DEMOD_HAL_T));

    /* initialize HAL (Hardware Abstraction Layer) */
	if(0)
	{
	}
#if defined(DEMOD_CONFIG_LGDBB)
#ifdef INCLUDE_M16P_CHIP_KDRV
	else if( lx_chip() == LX_CHIP_M16P )
	{
		DEMOD_M16P_InitHAL( &g_demod_hal );
		DEMOD_PRINT_ALWAYS("[DEMOD_CORE] M16P DEMOD_InitHAL \n");
	}
#endif
#if 1
#ifdef INCLUDE_L18_CHIP_KDRV
	else if( lx_chip() ==  LX_CHIP_L18 )
	{
		DEMOD_L18F_InitHAL( &g_demod_hal );
		DEMOD_PRINT_ALWAYS("[DEMOD_CORE] L18F DEMOD_InitHAL \n");
	}
#endif
#endif
#ifdef INCLUDE_O18_CHIP_KDRV
	else if( lx_chip() == LX_CHIP_O18 )
	{
		DEMOD_O18_InitHAL( &g_demod_hal );
		DEMOD_PRINT_ALWAYS("[DEMOD_CORE] O18 DEMOD_InitHAL \n");
	}
#endif
#ifdef INCLUDE_M19_CHIP_KDRV
	else if( lx_chip() == LX_CHIP_M19 )
	{
		DEMOD_M19_InitHAL( &g_demod_hal );
		DEMOD_PRINT_ALWAYS("[DEMOD_CORE] M19 DEMOD_InitHAL \n");
	}
#endif
#endif //if defined(DEMOD_CONFIG_LGDBB)

#if defined(DEMOD_CONFIG_LGDBB_IPC)
#if defined(DEMOD_CHIP_NAME_o20)
	else if( lx_chip() == LX_CHIP_O20 )
	{
		DEMOD_O20_InitHAL( &g_demod_hal );
		DEMOD_PRINT_ALWAYS("[DEMOD_CORE] O20 DEMOD_InitHAL \n");
	}
#endif
#if defined(DEMOD_CHIP_NAME_e60)
	else if( lx_chip() == LX_CHIP_E60 )
	{
		DEMOD_E60_InitHAL( &g_demod_hal );
		DEMOD_PRINT_ALWAYS("[DEMOD_CORE] E60 DEMOD_InitHAL \n");
	}
#endif
#endif //#if defined(DEMOD_CONFIG_LGDBB_IPC)
	else
	{
		DEMOD_PRINT_ALWAYS("[DEMOD_CORE] DEMOD_InitHAL FAIL CHECK CHIP REV \n");
	}
	DEMOD_PRINT("[DEMOD_CORE] DEMOD_InitHAL End \n");
}

/**
* ADC Module exit
*
* @parm void
* @return int
*/
int DEMOD_exit (void)
{
	int ret = RET_OK;

	return ret;
}
/**
* ADC Module initialize
*
* @parm void
* @return int
*/
int DEMOD_InitHW (void)
{
	int 		ret = RET_OK;
	UINT32		base_addr;

	LX_DEMOD_INCLK_SEL_T inclk = LX_DEMOD_ARM_SETTING;
	DEMOD_PRINT_ALWAYS("[DEMOD_CORE] Start \n");
	DEMOD_InitHAL();

	//gPanama = FALSE;
	DEMOD_PRINT_ALWAYS("[DEMOD_CORE] check panama[%d]\n", gPanama);
	
	if( RET_OK != DEMOD_ResetHW())
	{
		ret = RET_ERROR;
	}

	if( lx_chip() == LX_CHIP_M16 )
	{
		if( RET_OK != DEMOD_ANALOG_Set_AbbMode(TRUE))
		{
			ret = RET_ERROR;
		}
	}
	if( lx_chip() == LX_CHIP_M16P )
	{
		if( RET_OK != DEMOD_ANALOG_Set_AbbMode(FALSE))
		{
			ret = RET_ERROR;
		}
	}

	if( lx_chip() == LX_CHIP_E60 )
	{	
		gpDEMOD_E60Ax=(volatile UINT32 *)ioremap(DEMOD_E60_BASE_ADDR, DEMOD_E60_SYSTEM_REG_SIZE);

		if(gpDEMOD_E60Ax == NULL)
		{
			DEMOD_PRINT_ALWAYS("[DEMOD_CORE] ERROR E60 can't allocate for register\n");
			_gIs_ioremap = FALSE;
			return -1;
		}
		
//		DEMOD_PRINT_ALWAYS("[DEMOD_CORE] 2 0x%x\n",gpDEMOD_E60Ax);
//		base_addr = (*gpDEMOD_E60Ax);
//		DEMOD_PRINT_ALWAYS("[DEMOD_CORE] 3 0x%x\n",base_addr);
		
		DEMOD_PRINT_ALWAYS("[DEMOD_CORE] APB IO ADDR 0x%08X\n", DEMOD_E60_BASE_ADDR);
		DEMOD_PRINT_ALWAYS("[DEMOD_CORE] Check reading E60 BASE ADDR through APB[0x%x]\n", base_addr);
		_gIs_ioremap = TRUE;
	}
	else if( lx_chip() == LX_CHIP_O20 )
	{
//		gpDEMOD_M19Ax=(volatile UINT32 *)ioremap(DEMOD_M19_BASE_ADDR, sizeof(DEMOD_M19_SYSTEM_REG_SIZE));
		gpDEMOD_O20Ax=(volatile UINT32 *)ioremap(DEMOD_O20_BASE_ADDR, DEMOD_O20_SYSTEM_REG_SIZE);

		if(gpDEMOD_O20Ax == NULL)
		{
			DEMOD_PRINT_ALWAYS("[DEMOD_CORE] ERROR O20 can't allocate for register\n");
			_gIs_ioremap = FALSE;
			return -1;
		}
		base_addr = (*gpDEMOD_O20Ax);
		DEMOD_PRINT_ALWAYS("[DEMOD_CORE] APB IO ADDR 0x%08X\n", DEMOD_O20_BASE_ADDR);
		DEMOD_PRINT_ALWAYS("[DEMOD_CORE] Check reading O20 BASE ADDR through APB[0x%x]\n", base_addr);
		_gIs_ioremap = TRUE;
	}
	else if( lx_chip() == LX_CHIP_M19 )
	{
//		gpDEMOD_M19Ax=(volatile UINT32 *)ioremap(DEMOD_M19_BASE_ADDR, sizeof(DEMOD_M19_SYSTEM_REG_SIZE));
		gpDEMOD_M19Ax=(volatile UINT32 *)ioremap(DEMOD_M19_BASE_ADDR, DEMOD_M19_SYSTEM_REG_SIZE);

		if(gpDEMOD_M19Ax == NULL)
		{
			DEMOD_PRINT_ALWAYS("[DEMOD_CORE] ERROR M19 can't allocate for register\n");
			_gIs_ioremap = FALSE;
			return -1;
		}
		base_addr = (*gpDEMOD_M19Ax);
		DEMOD_PRINT_ALWAYS("[DEMOD_CORE] Check reading M19 BASE ADDR through APB[0x%x]\n", base_addr);
		_gIs_ioremap = TRUE;
	}
	else if( lx_chip() == LX_CHIP_O18 )
	{
//		gpDEMOD_O18Ax = gpDEMOD_O18Ax1 = gpDEMOD_O18Ax2 = (volatile UINT32 *)ioremap(DEMOD_O18_BASE_ADDR, sizeof(DEMOD_O18_SYSTEM_REG_SIZE));
		gpDEMOD_O18Ax = gpDEMOD_O18Ax1 = gpDEMOD_O18Ax2 = (volatile UINT32 *)ioremap(DEMOD_O18_BASE_ADDR, DEMOD_O18_SYSTEM_REG_SIZE);

		if(gpDEMOD_O18Ax == NULL)
		{
			DEMOD_PRINT_ALWAYS("[DEMOD_CORE] ERROR O18 can't allocate for register\n");
			_gIs_ioremap = FALSE;
			return -1;
		}
		base_addr = (*gpDEMOD_O18Ax);
		DEMOD_PRINT_ALWAYS("[DEMOD_CORE] Check reading O18 BASE ADDR through APB[0x%x]\n", base_addr);
		_gIs_ioremap = TRUE;
	}
	else if (lx_chip() == LX_CHIP_L18)
	{
//		gpDEMOD_L18Ax=(volatile UINT32 *)ioremap(DEMOD_L18_BASE_ADDR, sizeof(DEMOD_L18_SYSTEM_REG_SIZE));
		gpDEMOD_L18Ax=(volatile UINT32 *)ioremap(DEMOD_L18_BASE_ADDR, DEMOD_L18_SYSTEM_REG_SIZE);
		if(gpDEMOD_L18Ax == NULL)
		{
			DEMOD_PRINT_ALWAYS("[DEMOD_CORE] ERROR L18 can't allocate for register\n");
			return -1;
		}
	}
	else if( lx_chip() == LX_CHIP_M17 )
	{
		_gIs_ioremap = TRUE;
		DEMOD_PRINT_ALWAYS("[DEMOD_CORE] M16pp DEMOD_InitHW check _gIs_ioremap[%d] \n", _gIs_ioremap);
	}
	else
	{	
		DEMOD_PRINT_ALWAYS("[DEMOD_CORE] Invalid Chip version \n");
	}

	DEMOD_PRINT_ALWAYS("[DEMOD_CORE] DEMOD_SetI2C\n");

	if( RET_OK != DEMOD_SetI2C())
	{
		ret = RET_ERROR;
	}

	DEMOD_PRINT_ALWAYS("[DEMOD_CORE] DEMOD_AdcInit\n");

	if( RET_OK != DEMOD_AdcInit())
	{
		ret = RET_ERROR;
	}

	DEMOD_PRINT_ALWAYS("[DEMOD_CORE] DEMOD_SetInclk\n");

	if( RET_OK != DEMOD_SetInclk(&inclk))
	{
		ret = RET_ERROR;
	}

	DEMOD_PRINT("[DEMOD_CORE] End \n");

	return ret;
}

int DEMOD_Reg_Close (void)
{
	int ret = RET_OK;

	if ( lx_chip() == LX_CHIP_E60 )
	{
		if (gpDEMOD_E60Ax) iounmap((void *)gpDEMOD_E60Ax);
	}
	else if ( lx_chip() == LX_CHIP_O20 )
	{
		if (gpDEMOD_O20Ax) iounmap((void *)gpDEMOD_O20Ax);
	}
	else if ( lx_chip() == LX_CHIP_M19 )
	{
		if (gpDEMOD_M19Ax) iounmap((void *)gpDEMOD_M19Ax);
	}
    else if( lx_chip() == LX_CHIP_O18 )
	{
		if (gpDEMOD_O18Ax != gpDEMOD_O18Ax1 && gpDEMOD_O18Ax1 != gpDEMOD_O18Ax2 && gpDEMOD_O18Ax != gpDEMOD_O18Ax2)
		{
			if (gpDEMOD_O18Ax) iounmap((void *)gpDEMOD_O18Ax);

			if (gpDEMOD_O18Ax1) iounmap((void *)gpDEMOD_O18Ax1);

			if (gpDEMOD_O18Ax2) iounmap((void *)gpDEMOD_O18Ax2);
		}
		else
		{
			if (gpDEMOD_O18Ax) iounmap((void *)gpDEMOD_O18Ax);
		}
	}
	else if ( lx_chip() == LX_CHIP_L18 )
	{
		if (gpDEMOD_L18Ax) iounmap((void *)gpDEMOD_L18Ax);
	}
	else
	{
		DEMOD_PRINT_ALWAYS("[DEMOD_CORE] Invalid Chip version \n");
	}
	return ret;
}


#if 0
#endif

void KHAL_DEMOD_PanamaOn (BOOLEAN On)
{
	if (On == TRUE)
	{
		gPanama = TRUE;
		DEMOD_PRINT_ALWAYS("[DEMOD_CORE] [panama] [%d] ON \n", gPanama);
	}
	else
	{
		gPanama = FALSE;
		DEMOD_PRINT_ALWAYS("[DEMOD_CORE] [panama][%d] OFF \n", gPanama);
	}
}
EXPORT_SYMBOL(KHAL_DEMOD_PanamaOn);


