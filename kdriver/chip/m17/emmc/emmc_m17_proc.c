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
 *  main driver implementation for pm device.
 *	pm device will teach you how to make device driver with new platform.
 *
 *  author		hankyung.yu (hankyung.yu@lge.com)
 *  version		1.0
 *  date			2015.07.17
 *  note			Additional information.
 *
 *  @addtogroup lg1312_emmc
 */

/*----------------------------------------------------------------------------------------
	Control Constants
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
	File Inclusions
----------------------------------------------------------------------------------------*/
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/delay.h>
#include <asm/uaccess.h>
#include "os_util.h"
#include "base_device.h"
#include "emmc_drv.h"
#include "emmc_m17_common.h"
#include "proc_util.h"
#include "debug_util.h"


/*----------------------------------------------------------------------------------------
	Constant Definitions
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
	Macro Definitions
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
	Type Definitions
----------------------------------------------------------------------------------------*/
enum {
	PROC_ID_INTAB,
	PROC_ID_OUTTAB,
	PROC_ID_CLOCK,
	PROC_ID_DS,
	PROC_ID_CNTR_DUMP,
	PROC_ID_TOP_TUMP,
	PROC_ID_MAX,
};

/*----------------------------------------------------------------------------------------
	External Function Prototype Declarations
----------------------------------------------------------------------------------------*/
extern unsigned int m17_CntrRegDump(void);
extern unsigned int m17_TopRegDump(void);

/*----------------------------------------------------------------------------------------
	External Variables
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
	global Variables
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
	Static Function Prototypes Declarations
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
	Static Variables
----------------------------------------------------------------------------------------*/
static OS_PROC_DESC_TABLE_T _g_emmc_m17_device_proc_table[] =
{
	{ "intab",					PROC_ID_INTAB			, OS_PROC_FLAG_READ | OS_PROC_FLAG_WRITE  },
	{ "outtab", 				PROC_ID_OUTTAB			, OS_PROC_FLAG_READ | OS_PROC_FLAG_WRITE  },
	{ "clock",					PROC_ID_CLOCK			, OS_PROC_FLAG_READ | OS_PROC_FLAG_WRITE  },
	{ "driverstrength", 		PROC_ID_DS				, OS_PROC_FLAG_READ | OS_PROC_FLAG_WRITE  },
	{ "cntr_dump", 				PROC_ID_CNTR_DUMP		, OS_PROC_FLAG_READ },
	{ "top_dump", 				PROC_ID_TOP_TUMP		, OS_PROC_FLAG_READ },
	{ NULL, 					PROC_ID_MAX 			, 0 }
};

/*========================================================================================
	Implementation Group
========================================================================================*/

static int	m17_emmc_read_proc(UINT32 procId, char* buffer )
{
	int	ret = 0 ;

	switch( procId ) {
		case PROC_ID_INTAB:
			ret = sprintf( buffer, "%u\n", m17_GetEmmcIntab());
			break;
		case PROC_ID_OUTTAB:
			ret = sprintf( buffer, "%u\n", m17_GetEmmcOuttab());
			break;
		case PROC_ID_CLOCK:
			ret = sprintf( buffer, "%u\n", m17_GetEmmcClock());
			break;
		case PROC_ID_DS:
			ret = sprintf( buffer, "%u\n", m17_GetEmmcHostDS());
			break;
		case PROC_ID_CNTR_DUMP:
			m17_CntrRegDump();
			break;
		case PROC_ID_TOP_TUMP:
			m17_TopRegDump();
			break;
		default:
			ret = -1;
			break;
	}

	return ret;
}


static int m17_emmc_write_proc( UINT32 procId, char* command )
{
	unsigned int input_value;
	unsigned int input_n;

	int ret = 0;

	/* TODO: add your proc_write implementation */
	switch( procId )
	{
		case PROC_ID_INTAB:
			input_n = sscanf(command,"%u\n", &input_value);
			ret = m17_SetEmmcIntab(input_value);
			break;
		case PROC_ID_OUTTAB:
			input_n = sscanf(command,"%u\n", &input_value);
			ret = m17_SetEmmcOuttab(input_value);
			break;
		case PROC_ID_CLOCK:
			input_n = sscanf(command,"%u\n", &input_value);
			ret = m17_SetEmmcClock(input_value);
			break;
		case PROC_ID_DS:
			input_n = sscanf(command,"%u\n", &input_value);
			ret = m17_SetEmmcHostDS(input_value);
			break;
		default:
			ret = -1;
			break;
	}

	return strlen(command);
}

void m17_emmc_proc_init(void)
{
	OS_PROC_CreateEntryEx ( EMMC_MODULE, _g_emmc_m17_device_proc_table,
										m17_emmc_read_proc,
										m17_emmc_write_proc );
}

void m17_emmc_proc_cleanup(void)
{
	OS_PROC_RemoveEntry( EMMC_MODULE );
}

static emmc_proc_t m17_emmc_proc_func =
{
	.init = m17_emmc_proc_init,
	.cleanup = m17_emmc_proc_cleanup,
};

emmc_proc_t* get_m17_emmc_proc(void)
{
	return &m17_emmc_proc_func;
}


