/*
 * SIC LABORATORY, LG ELECTRONICS INC., SEOUL, KOREA
 * Copyright(c) 2013 by LG Electronics Inc.
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * version 2 as published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 */

/** @file
 *
 *	Linux proc file system utility
 *
 *  author      daeyoung lim ( raxis.lim@lge.com )
 *  version		1.0
 *  date		2009.11.14
 *
 *  @addtogroup lg1150_base
 *	@{
 */

/*----------------------------------------------------------------------------------------
	Control Constants
----------------------------------------------------------------------------------------*/
#define MAX_PROC_LIST	(LX_MAX_DEVICE_NUM*3)

/*----------------------------------------------------------------------------------------
	File Inclusions
----------------------------------------------------------------------------------------*/
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/slab.h>
#include <linux/vmalloc.h>
#include <linux/version.h>

#include <asm/uaccess.h>
#include <asm/io.h>

#include "proc_util.h"
#include "debug_util.h"
#include "os_util.h"

/*----------------------------------------------------------------------------------------
	Constant Definitions
----------------------------------------------------------------------------------------*/
#define	BASE_PROC_NAME		"lg"
#define	LINUXTV_PROC_NAME	"lgtv-driver"

/*----------------------------------------------------------------------------------------
	Macro Definitions
----------------------------------------------------------------------------------------*/
/* proc_util makes proc data using module_id and proc_id */
#define	MK_PROC_DATA(idx,id)		((unsigned long)(((idx)<<16)|(id)))
#define GET_MODULE_ID(data)			(((UINT32)(data))>>16)
#define GET_PROC_ID(data)			(((UINT32)(data))&0xffff)

/*----------------------------------------------------------------------------------------
	Type Definitions
----------------------------------------------------------------------------------------*/
typedef struct
{
	char					module_name[LX_MAX_DEVICE_NAME];
	OS_PROC_DESC_TABLE_T*	module_proc_table;
	struct proc_dir_entry*	module_proc_dir;
	struct proc_dir_entry*	parent_proc_dir;

	int						max_proc_num;
	OS_PROC_READ_FUNC_T		user_reader;
	OS_PROC_WRITE_FUNC_T	user_writer;
}
MOD_PROC_TBL_T;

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
static struct proc_dir_entry* _OS_PROC_CreateEntry( const char* module_name, struct proc_dir_entry* parent_entry, OS_PROC_DESC_TABLE_T* pTable, void* read_func, void* write_func);

#if (LINUX_VERSION_CODE < KERNEL_VERSION(3,10,0))
static int		_OS_PROC_Reader	(char* buffer, char** buffer_location, off_t offset, int buffer_length, int* eof, void* data );
static int		_OS_PROC_Writer	(struct file* file, const char* buffer, unsigned long count, void* data );
#else
static ssize_t 	_OS_PROC_Reader (struct file *file, char __user *buf, size_t size, loff_t *ppos);
static ssize_t	_OS_PROC_Writer (struct file *file, const char __user *buf, size_t size, loff_t *ppos);
#endif

/*----------------------------------------------------------------------------------------
	Static Variables
----------------------------------------------------------------------------------------*/
static OS_SEM_T						_g_proc_sem;
static struct proc_dir_entry*		_g_proc_base_dir = NULL;
static struct proc_dir_entry*		_g_proc_linuxtv_dir = NULL;
static MOD_PROC_TBL_T*				_g_proc_tbl_list = NULL;
#if (LINUX_VERSION_CODE >= KERNEL_VERSION(3,10,0))
static struct file_operations		_g_proc_module_fops;
#endif

/*========================================================================================
	Implementation Group
========================================================================================*/
/** @name Function Definition for Proc Utility
 * function list for proc utility
 *
 * @{
*/

struct proc_dir_entry* OS_PROC_GetBaseEntry(void)
{
	return _g_proc_base_dir;
}

struct proc_dir_entry* OS_PROC_GetLinuxTvEntry(void)
{
	return _g_proc_linuxtv_dir;
}
EXPORT_SYMBOL(OS_PROC_GetLinuxTvEntry);

/**
 * Initialize proc utility system.
 * This function should be called at main device initialization
 *
 * @see base_device_init
*/
void		OS_PROC_Init	  	( void )
{
	OS_InitMutex(&_g_proc_sem, OS_SEM_ATTR_DEFAULT);

	_g_proc_tbl_list = (MOD_PROC_TBL_T*)vmalloc(sizeof(MOD_PROC_TBL_T)*MAX_PROC_LIST);
	__CHECK_IF_ERROR( !_g_proc_tbl_list, printk, /* nop */, "-E- out of memory\n");

	memset( _g_proc_tbl_list, 0x0, sizeof(MOD_PROC_TBL_T)*MAX_PROC_LIST);

#if (LINUX_VERSION_CODE >= KERNEL_VERSION(3,10,0))
	_g_proc_module_fops.read = _OS_PROC_Reader;
	_g_proc_module_fops.write = _OS_PROC_Writer;
#endif

	_g_proc_base_dir = proc_mkdir ( BASE_PROC_NAME, NULL );
	_g_proc_linuxtv_dir = proc_mkdir ( LINUXTV_PROC_NAME, NULL );
}

/**
 * Cleanup proc utility system
 * This function should be called at main deivce cleanup
 *
 * @see base_device_shutdown
*/
void		OS_PROC_Cleanup	( void )
{
	int	ret;

	OS_PROC_FlushEntry( );

	ret = OS_LockMutex(&_g_proc_sem);
	remove_proc_entry ( BASE_PROC_NAME, NULL );
	OS_UnlockMutex(&_g_proc_sem);

	/* remove mutex ? */
}

/**
 * create proc entry for each module
 *
 * @param base_name [IN] module name
 * @param pTable [IN] pointer to proc description table
 * @param read_func [IN] read proc callback for read operation ( application reads something from driver )
 * @param write_func [IN] write proc callback for write operation ( application writes something to driver )
 * @returns RET_OK(0) if success, none zero for otherwise
 *
 * @see OS_PROC_RemoveEntry
 * @see OS_PROC_fush_entry
 *
*/
 struct proc_dir_entry*	OS_PROC_CreateEntryEx( const char* module_name,
				OS_PROC_DESC_TABLE_T* pTable, OS_PROC_READ_FUNC_T read_func, OS_PROC_WRITE_FUNC_T write_func )
{
	return _OS_PROC_CreateEntry( module_name, NULL, pTable, read_func, write_func );
}
EXPORT_SYMBOL(OS_PROC_CreateEntryEx);

 struct proc_dir_entry*	OS_PROC_CreateEntry	( const char* module_name, struct proc_dir_entry* parent_entry,
				OS_PROC_DESC_TABLE_T* pTable, OS_PROC_READ_FUNC_T read_func, OS_PROC_WRITE_FUNC_T write_func )
{
	return _OS_PROC_CreateEntry( module_name, parent_entry, pTable, read_func, write_func );
}
EXPORT_SYMBOL(OS_PROC_CreateEntry);

#if (LINUX_VERSION_CODE < KERNEL_VERSION(3,10,0))
static struct proc_dir_entry*	_OS_PROC_CreateEntry( const char* module_name, struct proc_dir_entry* parent_entry,
				OS_PROC_DESC_TABLE_T*	pTable, void* read_func, void* write_func )
{
	int		i, j;
	int		ret;
	mode_t	entry_mode;
	struct	proc_dir_entry*	proc_entry;
	struct	proc_dir_entry*	module_proc_dir = NULL;

	read_proc_t*		read_proc  = NULL;
	write_proc_t*		write_proc = NULL;

	if ( NULL == module_name || NULL == pTable )
	{
		DBG_PRINT_WARNING("null argument (%c,%c)\n", (module_name)? 'O':'-', (pTable)? 'O':'-');
		return RET_INVALID_PARAMS;
	}

	ret = OS_LockMutex(&_g_proc_sem);

	for (i=0; i< MAX_PROC_LIST; i++ )
	{
		if ( NULL == _g_proc_tbl_list[i].module_proc_table ) { /* found empty */ break; }
	}

	if ( i >= MAX_PROC_LIST )
	{
		DBG_PRINT_WARNING("proc register failed. no empty slot.\n" );
		ret = RET_INVALID_PARAMS; goto function_exit;
	}

	/* if ext mode, internal proc function will be used */
	_g_proc_tbl_list[i].user_reader = read_func;
	_g_proc_tbl_list[i].user_writer= write_func;

	read_proc = _OS_PROC_Reader;
	write_proc= _OS_PROC_Writer;

	/* make proc structure */
	_g_proc_tbl_list[i].module_proc_table = pTable;
	snprintf( _g_proc_tbl_list[i].module_name, LX_MAX_DEVICE_NAME-1, "%s", module_name );

	_g_proc_tbl_list[i].parent_proc_dir = (parent_entry)? parent_entry:_g_proc_base_dir;
	_g_proc_tbl_list[i].module_proc_dir = proc_mkdir ( module_name, _g_proc_tbl_list[i].parent_proc_dir );
	module_proc_dir = _g_proc_tbl_list[i].module_proc_dir;

	for ( j=0; pTable[j].name ; j++ )
	{
		entry_mode = ( pTable[j].flag & OS_PROC_FLAG_WRITE )? 0644: 0444;

		if ( pTable[j].flag & (OS_PROC_FLAG_SEQRD|OS_PROC_FLAG_SEQRW) )
		{
			proc_entry = create_proc_entry( pTable[j].name, entry_mode, _g_proc_tbl_list[i].module_proc_dir );

			/* override operation pointer and private data of proc_entry */
			if ( proc_entry )
			{
				proc_entry->proc_fops	= (struct file_operations *) pTable[j].fop;
				proc_entry->data		= (void*)pTable[j].data;
			}
		}
		else
		{
			proc_entry = create_proc_entry( pTable[j].name, entry_mode, _g_proc_tbl_list[i].module_proc_dir );

			proc_entry->read_proc	= ( pTable[j].flag & OS_PROC_FLAG_READ )? read_proc : NULL;
			proc_entry->write_proc	= ( pTable[j].flag & OS_PROC_FLAG_WRITE)? write_proc: NULL;
			proc_entry->data		= (void*) MK_PROC_DATA( i, pTable[j].id );
		}
	}

	_g_proc_tbl_list[i].max_proc_num = j;

function_exit:
	OS_UnlockMutex(&_g_proc_sem);

	return module_proc_dir;
}
#else
static struct proc_dir_entry* _OS_PROC_CreateEntry( const char* module_name, struct proc_dir_entry* parent_entry,
		OS_PROC_DESC_TABLE_T* pTable, void* read_func, void* write_func )
{
	int i, j;
	int ret;
	mode_t	entry_mode;
	struct	proc_dir_entry*	module_proc_dir = NULL;

	if ( NULL == module_name || NULL == pTable )
	{
		DBG_PRINT_WARNING("null argument (%c,%c)\n", (module_name)? 'O':'-', (pTable)? 'O':'-');
		return NULL;
	}

	ret = OS_LockMutex(&_g_proc_sem);

	for (i=0; i< MAX_PROC_LIST; i++ ) {
		if ( NULL == _g_proc_tbl_list[i].module_proc_table ) { /* found empty */ break; }
	}

	if ( i >= MAX_PROC_LIST ) {
		DBG_PRINT_WARNING("proc register failed. no empty slot.\n" );
		ret = RET_INVALID_PARAMS; goto function_exit;
	}

	/* if ext mode, internal proc function will be used */
	_g_proc_tbl_list[i].user_reader = read_func;
	_g_proc_tbl_list[i].user_writer = write_func;

	/* make proc structure */
	_g_proc_tbl_list[i].module_proc_table = pTable;
	snprintf( _g_proc_tbl_list[i].module_name, LX_MAX_DEVICE_NAME-1, "%s", module_name );

	_g_proc_tbl_list[i].parent_proc_dir = (parent_entry)? parent_entry:_g_proc_base_dir;
	_g_proc_tbl_list[i].module_proc_dir = proc_mkdir ( module_name, _g_proc_tbl_list[i].parent_proc_dir );

	module_proc_dir = _g_proc_tbl_list[i].module_proc_dir;

	for ( j=0; pTable[j].name ; j++ )
	{
		entry_mode = ( pTable[j].flag & OS_PROC_FLAG_WRITE )? 0644: 0444;

		if (pTable[j].flag & (OS_PROC_FLAG_SEQRD|OS_PROC_FLAG_SEQRW))
		{
			proc_create_data( pTable[j].name, entry_mode,
				_g_proc_tbl_list[i].module_proc_dir,
				pTable[j].fop, (void*)pTable[j].data);
		}
		else
		{
			proc_create_data (pTable[j].name, entry_mode,
				_g_proc_tbl_list[i].module_proc_dir,
				&_g_proc_module_fops,
				(void*)MK_PROC_DATA(i,pTable[j].id));
		}
	}
	_g_proc_tbl_list[i].max_proc_num = j;

function_exit:
	OS_UnlockMutex(&_g_proc_sem);

	return module_proc_dir;
}
#endif

/**
 * remove proc entry for each module
 *
 * @param	base_name [IN] base module name
 * @returns RET_OK(0) if success, none zero for otherwise
 *
*/
int			OS_PROC_RemoveEntry ( const char*		module_name )
{
	int		i, j;
	int		ret;
	MOD_PROC_TBL_T	n;

	if ( NULL == module_name )
	{
		DBG_PRINT_WARNING("null argument\n");
		return RET_INVALID_PARAMS;
	}

	ret = OS_LockMutex(&_g_proc_sem);

	for ( i=0 ; i<MAX_PROC_LIST ; i++ )
	{
		if ( !*(_g_proc_tbl_list[i].module_name) ) continue;

		if ( !strcmp ( _g_proc_tbl_list[i].module_name, module_name ) )
		{
			n = _g_proc_tbl_list[i];
			memset( &_g_proc_tbl_list[i], 0x0, sizeof(MOD_PROC_TBL_T) );
			break;
		}
	}

	if ( i >= MAX_PROC_LIST )
	{
		ret = RET_INVALID_PARAMS; goto function_exit;
	}

	for ( j=0; n.module_proc_table[j].name ; j++ )
	{
		remove_proc_entry( n.module_proc_table[j].name, n.module_proc_dir );
	}

	remove_proc_entry ( n.module_name, n.parent_proc_dir );

	ret = 0;

function_exit:
	OS_UnlockMutex(&_g_proc_sem);

	return ret;
}
EXPORT_SYMBOL(OS_PROC_RemoveEntry);

/**
 * flush all proc entries
 *
*/
void		OS_PROC_FlushEntry	( void )
{
	int	i,j;
	int	ret;
	MOD_PROC_TBL_T	n;

    ret = OS_LockMutex(&_g_proc_sem);

	for ( i=0; i<MAX_PROC_LIST ; i++ )
	{
		n = _g_proc_tbl_list[i];

		if ( !n.module_proc_table ) continue;

		n = _g_proc_tbl_list[i];

		for ( j=0; n.module_proc_table[j].name ; j++ )
		{
			remove_proc_entry( n.module_proc_table[j].name, n.module_proc_dir );
		}

		memset( &_g_proc_tbl_list[i], 0x0, sizeof(MOD_PROC_TBL_T) );
		remove_proc_entry ( n.module_name, _g_proc_base_dir );
	}

    OS_UnlockMutex(&_g_proc_sem);
}
#if (LINUX_VERSION_CODE < KERNEL_VERSION(3,10,0))
/* internal read proc function
 * checks basic error condition and calls simple user-defined read proc
 *
 */
static int	_OS_PROC_Reader ( char* buffer, char** buffer_location, off_t offset, int buffer_length, int* eof, void* data )
{
	UINT32	moduleId= GET_MODULE_ID(data);
	UINT32	procId  = GET_PROC_ID(data);

	OS_PROC_READ_FUNC_T	user_reader = NULL;

	if ( offset > 0 )
	{
    	/* we've finished to read, return 0 */ goto read_proc_exit;
	}

	if ( moduleId >= MAX_PROC_LIST )
	{
    	DBG_PRINT_WARNING("unknown module (%d)\n", moduleId );
    	/* we've finished to read, return 0 */ goto read_proc_exit;
	}

    if ( procId >= _g_proc_tbl_list[moduleId].max_proc_num )
    {
    	DBG_PRINT_WARNING("unknown proc (%d)\n", procId );
    	/* we've finished to read, return 0 */ goto read_proc_exit;
    }

	user_reader = _g_proc_tbl_list[moduleId].user_reader;

	if ( user_reader ) return user_reader ( procId, buffer );

read_proc_exit:
	return 0;
}

/* internal read proc function
 * checks basic error condition and calls simple user-defined write proc
 *
 */
static int	_OS_PROC_Writer( struct file* file, const char* buffer, unsigned long count, void* data )
{
    int		i;
    char	msg[OS_PROC_WR_BUF_SZ];
	UINT32	moduleId= GET_MODULE_ID(data);
	UINT32	procId  = GET_PROC_ID(data);

   	OS_PROC_WRITE_FUNC_T	user_writer = NULL;

    /* copy buffer to internal msg */
    if ( count > (OS_PROC_WR_BUF_SZ - 1))
         count = OS_PROC_WR_BUF_SZ - 1;

    for( i = 0; i <count; i++)
    {
    	get_user(msg[i], buffer+i);
    }
    msg[i] = '\0';

	if ( moduleId >= MAX_PROC_LIST )
	{
    	DBG_PRINT_WARNING("unknown module (%d)\n", moduleId );
    	/* we've finished to write, return 0 */ goto write_proc_exit;
	}

	user_writer = _g_proc_tbl_list[moduleId].user_writer;

	if (user_writer) return user_writer ( procId, msg );

write_proc_exit:
	return strlen(msg);
}
#else
static ssize_t _OS_PROC_Reader (struct file *file, char __user *buf, size_t size, loff_t *ppos)
{
	int	op_rc  = RET_ERROR;
	char* kbuf = NULL;

	void* data = PDE_DATA(file->f_inode);
	UINT32 moduleId = GET_MODULE_ID((long)data);
	UINT32 procId = GET_PROC_ID((long)data);

	OS_PROC_READ_FUNC_T user_reader = NULL;
	int len = 0;

	if (moduleId >= MAX_PROC_LIST)
	{
		DBG_PRINT_WARNING("unknown module (%d)\n", moduleId );
		/* we've finished to read, return 0 */
		return -EIO;
	}

	if (*ppos > 0) goto read_proc_exit;

	kbuf = OS_Malloc(OS_PROC_RD_BUF_SZ);
	__CHECK_IF_ERROR( !kbuf, printk, goto read_proc_exit, "can't alloc %d\n", OS_PROC_RD_BUF_SZ);

	user_reader = _g_proc_tbl_list[moduleId].user_reader;

	if (user_reader)
	{
		len = user_reader(procId, kbuf);
		if (len>0)
		{
			__CHECK_IF_ERROR( copy_to_user(buf,kbuf,len) >0, printk, goto read_proc_exit, "can't copy %d bytes\n", len);
		}
	}

	*ppos += len;
	op_rc = RET_OK;	/* all work done */
read_proc_exit:
	if (kbuf) OS_Free(kbuf);
	return (op_rc==RET_OK)? len: 0;
}

static ssize_t _OS_PROC_Writer (struct file *file, const char __user *buf, size_t size, loff_t *ppos)
{
	int i;
	char msg[OS_PROC_WR_BUF_SZ];

	void* data = PDE_DATA(file->f_inode);
	UINT32 moduleId = GET_MODULE_ID((long)data);
	UINT32 procId = GET_PROC_ID((long)data);

	OS_PROC_WRITE_FUNC_T user_writer = NULL;

	if ( moduleId >= MAX_PROC_LIST ) {
		DBG_PRINT_WARNING("unknown module (%d)\n", moduleId );
		/* we've finished to write, return 0 */
		return -EIO;
	}

	/* copy buffer to internal msg */
	if ( size > (OS_PROC_WR_BUF_SZ - 1))
		size = OS_PROC_WR_BUF_SZ - 1;

	for( i = 0; i <size; i++) {
		get_user(msg[i], buf + i);
	}
	msg[i] = '\0';

	user_writer = _g_proc_tbl_list[moduleId].user_writer;

	if (user_writer)
		return user_writer(procId, msg);

	return size;
}
#endif
/** @} */
/** @} */
