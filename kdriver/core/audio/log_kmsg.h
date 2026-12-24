/*
 * SIC LABORATORY, LG ELECTRONICS INC., SEOUL, KOREA
 * Copyright(c) 2017 by LG Electronics Inc.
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
#ifndef _AUDIO_LOG_KMSG_H
#define _AUDIO_LOG_KMSG_H

#include <linux/kernel.h>
#include <linux/module.h>

enum
{
	log_level_none = 0,
	log_level_error,
	log_level_warning,
	log_level_noti,
	log_level_info,
	log_level_debug,
	log_level_trace,
};


#define _log_print(level, modname, levelstr, format, args...)	\
	printk (level "%s%6d %-12s%28s %-4d:" format, levelstr, current->pid, modname, __func__, __LINE__, ##args)


/* we can have multiple log molule */

#define logm_define(name,level) \
	int log_level_##name __attribute__((unused)) = level; \
	EXPORT_SYMBOL(log_level_##name); \
	module_param_named (log_##name, log_level_##name, int, 0644); \
	void _vdec_set_log_level_##name (int _level) \
	{ log_level_##name = _level; }


#define logm_error(name,format, args...)	do{ \
	extern int log_level_##name; \
	if ((log_level_##name>=log_level_error  ) || (log_level_##name==-1)) \
	_log_print (KERN_ERR,     #name, "ERROR", format, ##args); }while(0)
#define logm_warning(name,format, args...)	do{ \
	extern int log_level_##name; \
	if ((log_level_##name>=log_level_warning) || (log_level_##name==-2)) \
	_log_print (KERN_WARNING, #name, "WARN ", format, ##args); }while(0)
#define logm_noti(name,format, args...)	do{ \
	extern int log_level_##name; \
	if ((log_level_##name>=log_level_noti   ) || (log_level_##name==-3)) \
	_log_print (KERN_NOTICE,  #name, "NOTI ", format, ##args); }while(0)
#define logm_info(name,format, args...)	do{ \
	extern int log_level_##name; \
	if ((log_level_##name>=log_level_info   ) || (log_level_##name==-4)) \
	_log_print (KERN_INFO,    #name, "INFO ", format, ##args); }while(0)
#define logm_debug(name,format, args...)	do{ \
	extern int log_level_##name; \
	if ((log_level_##name>=log_level_debug  ) || (log_level_##name==-5)) \
	_log_print (KERN_DEBUG,   #name, "DEBUG", format, ##args); }while(0)
#define logm_trace(name,format, args...)	do{ \
	extern int log_level_##name; \
	if ((log_level_##name>=log_level_trace  ) || (log_level_##name==-6)) \
	_log_print (KERN_DEBUG,   #name, "TRACE", format, ##args); }while(0)

#define logm_enabled(name,level)	({ \
	extern int log_level_##name; \
	((log_level_##name>=level) || (log_level_##name == -level)); \
	})


#endif
