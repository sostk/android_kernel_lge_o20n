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
 *  main configuration file for demod device
 *	demod device will teach you how to make device driver with new platform.
 *
 *  author		jeongpil.yun (jeongpil.yun@lge.com)
 *  version		1.0
 *  date		2009.12.30
 *  note		Additional information.
 *
 *  @addtogroup lg1150_demod
 *	@{
 */

/*----------------------------------------------------------------------------------------
	Control Constants
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
	File Inclusions
----------------------------------------------------------------------------------------*/
#include "demod_impl.h"
#include "hma_alloc.h"

/*----------------------------------------------------------------------------------------
	Constant Definitions
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
	Macro Definitions
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
	Type Definitions
----------------------------------------------------------------------------------------*/
DEMOD_MEM_CFG_T gMemCfgDEMOD =
{
		.memory_name	= "demod_isdbt",		/* ISDB-T running memory */
		.memory_base	= 0x00000000,
		.memory_size	= 0x00000000,		/* 12 MB for ISDB-T de-interleaving */
};

DEMOD_MEM_CFG_T gMemCfgDEMOD_DVB_TDI =
{
		.memory_name	= "demod_tdi",		/* DVBT2 running memory */
		.memory_base	= 0x00000000,
		.memory_size	= 0x00000000,		/* 5.5 MB for TDI */
};

DEMOD_MEM_CFG_T gMemCfgDEMOD_DVB_DJB =
{
		.memory_name	= "demod_djb",		/* DVBT2/S2 running memory */
		.memory_base	= 0x00000000,
		.memory_size	= 0x00000000,		/* 1.1 MB for DJB */
};

DEMOD_MEM_CFG_T gMemCfgDEMOD_DVB_RISIC =
{
		.memory_name	= "demod_risic",		/* demod FW running memory */
		.memory_base	= 0x00000000,
		.memory_size	= 0x00000000		/* 0.5MB for RISIC */
};

// ###### chungiii should be check FW memoty map when bringup
#if defined(CHIP_NAME_o20)
DEMOD_MEM_CFG_T gMemCfgDEMOD_FW =
{
		.memory_name	= "demod_fw",		/* demod FW running memory */
		.memory_base	= 0x00000000,
		.memory_size	= 0x00080000			/* max 512KB for demod FW */
};
#elif defined(CHIP_NAME_e60)
DEMOD_MEM_CFG_T gMemCfgDEMOD_FW =
{
		.memory_name	= "demod_fw",		/* demod FW running memory */
		.memory_base	= 0x00000000,
		.memory_size	= 0x00080000			/* max 512KB for demod FW */
};
#elif defined(CHIP_NAME_m19)
DEMOD_MEM_CFG_T gMemCfgDEMOD_FW =
{
		.memory_name	= "demod_fw",		/* demod FW running memory */
		.memory_base	= 0x00000000,
		.memory_size	= 0x00018000			/* max 96KB for demod FW */
};
#else // other chipset
DEMOD_MEM_CFG_T gMemCfgDEMOD_FW =
{
		.memory_name	= "demod_fw",		/* demod FW running memory */
		.memory_base	= 0x00000000,
		.memory_size	= 0x00010000			/* max 64KB for demod FW */
};
#endif

DEMOD_MEM_CFG_T gMemCfgDEMOD_DTMB =
{
		.memory_name	= "demod_dtmb",		/* demod FW running memory */
		.memory_base	= 0x00000000,
		.memory_size	= 0x00000000		/* 4MB for demod DTMB */
};

/*----------------------------------------------------------------------------------------
	External Function Prototype Declarations
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
	External Variables
----------------------------------------------------------------------------------------*/

extern BOOLEAN		gPanama;



/*----------------------------------------------------------------------------------------
	global Variables
----------------------------------------------------------------------------------------*/



/*----------------------------------------------------------------------------------------
	Static Function Prototypes Declarations
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
	Static Variables
----------------------------------------------------------------------------------------*/


/*========================================================================================
	Implementation Group
========================================================================================*/
void    DEMOD_SetupMemMap (void)
{
	switch(lx_chip())
	{
#ifdef INCLUDE_L18_CHIP_KDRV
		case LX_CHIP_L18:
		{
			gMemCfgDEMOD.memory_size 		 = 0x00C00000; /* 12 MB for ISDB-T de-interleaving */
			gMemCfgDEMOD_DVB_TDI.memory_size = 5670000;
			gMemCfgDEMOD_DVB_DJB.memory_size = 1160000;
		}
		break;
#endif

#ifdef INCLUDE_O18_CHIP_KDRV
		case LX_CHIP_O18:
		{
			gMemCfgDEMOD.memory_size			= (12<<20);	/* 12MB */
			gMemCfgDEMOD_DVB_TDI.memory_size	= 5670000;	/* DVB_TDI share memory with gMemCfgDEMOD */
			gMemCfgDEMOD_DVB_DJB.memory_size	= 1160000;	/* DVB_DJB share memory with gMemCfgDEMOD */
			gMemCfgDEMOD_DTMB.memory_size		= 4000000;	/* DTMB share memory with gMemCfgDEMOD */
		}
		break;
#endif
#ifdef INCLUDE_M19_CHIP_KDRV
		case LX_CHIP_M19:
		{
			gMemCfgDEMOD.memory_size			= (12<<20); /* 12MB */
			gMemCfgDEMOD_DVB_TDI.memory_size	= 5670000;	/* DVB_TDI share memory with gMemCfgDEMOD */
			gMemCfgDEMOD_DVB_DJB.memory_size	= 1160000;	/* DVB_DJB share memory with gMemCfgDEMOD */
			gMemCfgDEMOD_DVB_RISIC.memory_size	= 512000;	/* DVB_RISIC share memory with gMemCfgDEMOD */
		}
		break;
#endif
#ifdef INCLUDE_O20_CHIP_KDRV
		case LX_CHIP_O20:
		{
			gMemCfgDEMOD.memory_size			= (12<<20); /* 12MB */
			gMemCfgDEMOD_DVB_TDI.memory_size	= 0x00580000;//5767168;//5670000;	/* DVB_TDI share memory with gMemCfgDEMOD 5.5MB?*/
			gMemCfgDEMOD_DVB_DJB.memory_size	= 0x00100000;//1048576?;//1160000;	/* DVB_DJB share memory with gMemCfgDEMOD 1MB*/
			gMemCfgDEMOD_DTMB.memory_size		= 0x00400000;//4194304;	/* DTMB share memory with gMemCfgDEMOD 4MB*/
			gMemCfgDEMOD_DVB_RISIC.memory_size	= 0x00080000;//524288;	/* DVB_RISIC share memory with gMemCfgDEMOD 0.5MB*/
		}
		break;
#endif
#ifdef INCLUDE_E60_CHIP_KDRV
		case LX_CHIP_E60:
		{
			gMemCfgDEMOD.memory_size			= (12<<20); /* 12MB */
			gMemCfgDEMOD_DVB_TDI.memory_size	= 0x00580000;//5767168;//5670000;	/* DVB_TDI share memory with gMemCfgDEMOD 5.5MB?*/
			gMemCfgDEMOD_DVB_DJB.memory_size	= 0x00100000;//1048576?;//1160000;	/* DVB_DJB share memory with gMemCfgDEMOD 1MB*/
			gMemCfgDEMOD_DTMB.memory_size		= 0x00400000;//4194304; /* DTMB share memory with gMemCfgDEMOD 4MB*/
			gMemCfgDEMOD_DVB_RISIC.memory_size	= 0x00080000;//524288;	/* DVB_RISIC share memory with gMemCfgDEMOD 0.5MB*/
		}
		break;
#endif

		default:
		{
			gMemCfgDEMOD.memory_size 		 = 0x00C00000; /* 12 MB for ISDB-T de-interleaving */
			gMemCfgDEMOD_DVB_TDI.memory_size = 0;
			gMemCfgDEMOD_DVB_DJB.memory_size = 0;
		}
		break;
	}
}

static int	DEMOD_HmaAlloc( DEMOD_MEM_CFG_T* mem )
{
	/* memory allocation already succeeded !! */
	if(0x0 != mem->memory_base) return RET_OK;

	/* DO not allocate zero-sized memory */
	if(0x0 == mem->memory_size) return RET_OK;

	mem->memory_base = hma_alloc("te_shared", mem->memory_size, PAGE_SIZE);

	if(mem->memory_base)
	{
		DEMOD_WARN("++ demod alloc ok (%s %dKB@0x%08x))\n", mem->memory_name, mem->memory_size>>10, mem->memory_base);
		return RET_OK;
	}
	else
	{
		DEMOD_ERROR("++ demod alloc error (%s %d KB)\n", mem->memory_name, mem->memory_size>>10);
		return RET_ERROR;
	}
}



void	DEMOD_RegisterMemMap( char* mode )
{
	static BOOLEAN	mem_alloc_ok = FALSE;

	DEMOD_CHECK_ERROR(NULL==mode, return, "<!> NULL mode, check codes\n");

	/* memory allocation already succeeded !! */
	if(mem_alloc_ok) return;

	if(lx_chip() == LX_CHIP_M19)
	{
		if(!strncmp(mode,"dvb",4))
		{
			DEMOD_CHECK_ERROR(RET_OK != DEMOD_HmaAlloc(&gMemCfgDEMOD_DTMB), 	goto func_exit, "register failed\n");
			DEMOD_CHECK_ERROR(RET_OK != DEMOD_HmaAlloc(&gMemCfgDEMOD_DVB_TDI), 	goto func_exit, "register failed\n");
			DEMOD_CHECK_ERROR(RET_OK != DEMOD_HmaAlloc(&gMemCfgDEMOD_DVB_DJB), 	goto func_exit, "register failed\n");
			DEMOD_CHECK_ERROR(RET_OK != DEMOD_HmaAlloc(&gMemCfgDEMOD_DVB_RISIC),goto func_exit, "register failed\n");
			mem_alloc_ok = TRUE;
		}
		else if(!strncmp(mode,"isdbt",5))
		{
			DEMOD_CHECK_ERROR(RET_OK != DEMOD_HmaAlloc(&gMemCfgDEMOD), goto func_exit, "register failed\n");
			mem_alloc_ok = TRUE;
		}
	}
	else if(lx_chip() == LX_CHIP_O20)
	{

		 if(gPanama==TRUE)
		{

			if((!strncmp(mode,"dvb",4)) || (!strncmp(mode,"isdbt",7)))
			{
				//DEMOD_CHECK_ERROR(RET_OK != DEMOD_HmaAlloc_Shared(&gMemCfgDEMOD), goto func_exit, "register failed\n");
				DEMOD_CHECK_ERROR(RET_OK != DEMOD_HmaAlloc(&gMemCfgDEMOD), goto func_exit, "register failed\n");

				gMemCfgDEMOD_DVB_TDI.memory_base	= gMemCfgDEMOD.memory_base;
				gMemCfgDEMOD_DVB_DJB.memory_base	= gMemCfgDEMOD_DVB_TDI.memory_base + 0x00580000;
				gMemCfgDEMOD_DVB_RISIC.memory_base	= gMemCfgDEMOD_DVB_DJB.memory_base + 0x00100000;

				
				DEMOD_WARN("[panama] gMemCfgDEMOD_DVB_TDI.base[0x%x],gMemCfgDEMOD_DVB_TDI.size[%d]\n",gMemCfgDEMOD_DVB_TDI.memory_base , gMemCfgDEMOD_DVB_TDI.memory_size);
				DEMOD_WARN("[panama] gMemCfgDEMOD_DVB_DJB.base[0x%x],gMemCfgDEMOD_DVB_DJB.size[%d]\n",gMemCfgDEMOD_DVB_DJB.memory_base , gMemCfgDEMOD_DVB_DJB.memory_size);
				DEMOD_WARN("[panama] gMemCfgDEMOD_DVB_RISIC.base[0x%x],gMemCfgDEMOD_DVB_RISIC.size[%d]\n",gMemCfgDEMOD_DVB_RISIC.memory_base , gMemCfgDEMOD_DVB_RISIC.memory_size);
				
				DEMOD_WARN("[panama] ISDBT gMemCfgDEMOD.base[0x%x],gMemCfgDEMOD.size[%d]\n",gMemCfgDEMOD.memory_base , gMemCfgDEMOD.memory_size);
				mem_alloc_ok = TRUE;
			}
		}
		else
		{
			if(!strncmp(mode,"dvb",4))
			{
	//			DEMOD_CHECK_ERROR(RET_OK != DEMOD_HmaAlloc(&gMemCfgDEMOD_DTMB), 	goto func_exit, "register failed\n");
				DEMOD_CHECK_ERROR(RET_OK != DEMOD_HmaAlloc(&gMemCfgDEMOD_DVB_TDI),	goto func_exit, "register failed\n");
				DEMOD_CHECK_ERROR(RET_OK != DEMOD_HmaAlloc(&gMemCfgDEMOD_DVB_DJB),	goto func_exit, "register failed\n");
				DEMOD_CHECK_ERROR(RET_OK != DEMOD_HmaAlloc(&gMemCfgDEMOD_DVB_RISIC),goto func_exit, "register failed\n");
				mem_alloc_ok = TRUE;
	
				DEMOD_WARN("gMemCfgDEMOD_DVB_TDI.base[0x%x],gMemCfgDEMOD_DVB_TDI.size[%d] \n",gMemCfgDEMOD_DVB_TDI.memory_base , gMemCfgDEMOD_DVB_TDI.memory_size);
				DEMOD_WARN("gMemCfgDEMOD_DVB_DJB.base[0x%x],gMemCfgDEMOD_DVB_DJB.size[%d] \n",gMemCfgDEMOD_DVB_DJB.memory_base , gMemCfgDEMOD_DVB_DJB.memory_size);
				DEMOD_WARN("gMemCfgDEMOD_DVB_RISIC.base[0x%x],gMemCfgDEMOD_DVB_RISIC.size[%d] \n",gMemCfgDEMOD_DVB_RISIC.memory_base , gMemCfgDEMOD_DVB_RISIC.memory_size);
	
				
			}
			else if(!strncmp(mode,"isdbt",5))
			{
				DEMOD_CHECK_ERROR(RET_OK != DEMOD_HmaAlloc(&gMemCfgDEMOD), goto func_exit, "register failed\n");
				mem_alloc_ok = TRUE;
				printk("################ISDBT[0218] gMemCfgDEMOD.base[0x%x],gMemCfgDEMOD.size[%d] =  \n",gMemCfgDEMOD.memory_base , gMemCfgDEMOD.memory_size);
			}
			else if(!strncmp(mode,"dtmb",4))
			{
				DEMOD_CHECK_ERROR(RET_OK != DEMOD_HmaAlloc(&gMemCfgDEMOD_DTMB), 	goto func_exit, "register failed\n");
	//			DEMOD_CHECK_ERROR(RET_OK != DEMOD_HmaAlloc(&gMemCfgDEMOD_DVB_TDI),	goto func_exit, "register failed\n");
	//			DEMOD_CHECK_ERROR(RET_OK != DEMOD_HmaAlloc(&gMemCfgDEMOD_DVB_DJB),	goto func_exit, "register failed\n");
	//			DEMOD_CHECK_ERROR(RET_OK != DEMOD_HmaAlloc(&gMemCfgDEMOD_DVB_RISIC),goto func_exit, "register failed\n");
				mem_alloc_ok = TRUE;
			}
		}

	}
	else if(lx_chip() == LX_CHIP_E60)
	{

		 if(gPanama==TRUE)
		{
		
			if((!strncmp(mode,"dvb",4)) || (!strncmp(mode,"isdbt",7)))
			{
				//DEMOD_CHECK_ERROR(RET_OK != DEMOD_HmaAlloc_Shared(&gMemCfgDEMOD), goto func_exit, "register failed\n");
				DEMOD_CHECK_ERROR(RET_OK != DEMOD_HmaAlloc(&gMemCfgDEMOD), goto func_exit, "register failed\n");
		
				gMemCfgDEMOD_DVB_TDI.memory_base	= gMemCfgDEMOD.memory_base;
				gMemCfgDEMOD_DVB_DJB.memory_base	= gMemCfgDEMOD_DVB_TDI.memory_base + 0x00580000;
				gMemCfgDEMOD_DVB_RISIC.memory_base	= gMemCfgDEMOD_DVB_DJB.memory_base + 0x00100000;
		
				
				DEMOD_WARN("[panama] gMemCfgDEMOD_DVB_TDI.base[0x%x],gMemCfgDEMOD_DVB_TDI.size[%d]\n",gMemCfgDEMOD_DVB_TDI.memory_base , gMemCfgDEMOD_DVB_TDI.memory_size);
				DEMOD_WARN("[panama] gMemCfgDEMOD_DVB_DJB.base[0x%x],gMemCfgDEMOD_DVB_DJB.size[%d]\n",gMemCfgDEMOD_DVB_DJB.memory_base , gMemCfgDEMOD_DVB_DJB.memory_size);
				DEMOD_WARN("[panama] gMemCfgDEMOD_DVB_RISIC.base[0x%x],gMemCfgDEMOD_DVB_RISIC.size[%d]\n",gMemCfgDEMOD_DVB_RISIC.memory_base , gMemCfgDEMOD_DVB_RISIC.memory_size);
				
				DEMOD_WARN("[panama] ISDBT gMemCfgDEMOD.base[0x%x],gMemCfgDEMOD.size[%d]\n",gMemCfgDEMOD.memory_base , gMemCfgDEMOD.memory_size);
				mem_alloc_ok = TRUE;
				printk("################[E60][0728] gMemCfgDEMOD.base[0x%x],gMemCfgDEMOD.size[%d] =  \n",gMemCfgDEMOD.memory_base , gMemCfgDEMOD.memory_size);
			}
		}
		else
		{

			if(!strncmp(mode,"dvb",4))
			{
				DEMOD_CHECK_ERROR(RET_OK != DEMOD_HmaAlloc(&gMemCfgDEMOD_DVB_TDI), 	goto func_exit, "register failed\n");
				DEMOD_CHECK_ERROR(RET_OK != DEMOD_HmaAlloc(&gMemCfgDEMOD_DVB_DJB), 	goto func_exit, "register failed\n");
				DEMOD_CHECK_ERROR(RET_OK != DEMOD_HmaAlloc(&gMemCfgDEMOD_DVB_RISIC),goto func_exit, "register failed\n");
				mem_alloc_ok = TRUE;
			}
			else if(!strncmp(mode,"isdbt",5))
			{
				DEMOD_CHECK_ERROR(RET_OK != DEMOD_HmaAlloc(&gMemCfgDEMOD), 			goto func_exit, "register failed\n");
				mem_alloc_ok = TRUE;
			}
			else if(!strncmp(mode,"dtmb",4))
			{
				DEMOD_CHECK_ERROR(RET_OK != DEMOD_HmaAlloc(&gMemCfgDEMOD_DTMB), 	goto func_exit, "register failed\n");
				mem_alloc_ok = TRUE;
			}
		}
	}
	else
	{
		/* add your code if new chip supports memory share */
		return;
	}

func_exit:
	DEMOD_WARN("<!> demod(%s) memory register (%s)\n", mode, (mem_alloc_ok)? "ok":"failed");
}

/** @} */


