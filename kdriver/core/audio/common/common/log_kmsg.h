/*
 * Copyright (c) 2017 by SIC Lab. LG Electronics Inc.
 *
 * This program or software including the accompanying associated documentation
 * (“Software”) is the proprietary software of LG Electronics Inc. and or its
 * licensors, and may only be used, duplicated, modified or distributed pursuant
 * to the terms and conditions of a separate written license agreement between you
 * and LG Electronics Inc. (“Authorized License”). Except as set forth in an
 * Authorized License, LG Electronics Inc. grants no license (express or implied),
 * rights to use, or waiver of any kind with respect to the Software, and LG
 * Electronics Inc. expressly reserves all rights in and to the Software and all
 * intellectual property therein. If you have no Authorized License, then you have
 * no rights to use the Software in any ways, and should immediately notify LG
 * Electronics Inc. and discontinue all use of the Software.
 *
 * Alternatively, this file may be used under the terms of the GNU
 * General Public License version 2.0 as published by the Free Software
 * Foundation and appearing in the file LICENSE.GPL included in the
 * packaging of this file.  Please review the following information to
 * ensure the GNU General Public License version 2.0 requirements will be
 * met: https://www.gnu.org/licenses/old-licenses/gpl-2.0.html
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

#if (ADEC_OPT_CODE == CODE_KERNEL)
#define logm_define(name,level)  logm__define(name,,level)
#define logm_error(name,format, args...) logm__error(name,,format, ##args)
#define logm_warning(name,format, args...) logm__warning(name,,format, ##args)
#define logm_noti(name,format, args...) logm__noti(name,,format, ##args)
#define logm_info(name,format, args...) logm__info(name,,format, ##args)
#define logm_debug(name,format, args...) logm__debug(name,,format, ##args)
#define logm_trace(name,format, args...) logm__trace(name,,format, ##args)
#define logm_enabled(name,level) logm__enabled(name,,level)
#else
#define logm_define(name,level)  logm__define(name,c,level)
#define logm_error(name,format, args...) logm__error(name,c,format, ##args)
#define logm_warning(name,format, args...) logm__warning(name,c,format, ##args)
#define logm_noti(name,format, args...) logm__noti(name,c,format, ##args)
#define logm_info(name,format, args...) logm__info(name,c,format, ##args)
#define logm_debug(name,format, args...) logm__debug(name,c,format, ##args)
#define logm_trace(name,format, args...) logm__trace(name,c,format, ##args)
#define logm_enabled(name,level) logm__enabled(name,c,level)
#endif

#define logm_print(format, args...)   printk(format, ##args)


#define logm__define(name,prefix,level) \
	int log_level_##name##prefix __attribute__((unused)) = level; \
	EXPORT_SYMBOL(log_level_##name##prefix); \
	module_param_named (log_##name##prefix, log_level_##name##prefix, int, 0644); \
	void _vdec_set_log_level_##name##prefix (int _level) \
	{ log_level_##name##prefix = _level; }


#define logm__error(name,prefix,format, args...)	do{ \
	extern int log_level_##name##prefix; \
	if ((log_level_##name##prefix>=log_level_error  ) || (log_level_##name##prefix==-1)) \
	_log_print (KERN_ERR,     #name, "ERROR", format, ##args); }while(0)
#define logm__warning(name,prefix,format, args...)	do{ \
	extern int log_level_##name##prefix; \
	if ((log_level_##name##prefix>=log_level_warning) || (log_level_##name##prefix==-2)) \
	_log_print (KERN_WARNING, #name, "WARN ", format, ##args); }while(0)
#define logm__noti(name,prefix,format, args...)	do{ \
	extern int log_level_##name##prefix; \
	if ((log_level_##name##prefix>=log_level_noti   ) || (log_level_##name##prefix==-3)) \
	_log_print (KERN_NOTICE,  #name, "NOTI ", format, ##args); }while(0)
#define logm__info(name,prefix,format, args...)	do{ \
	extern int log_level_##name##prefix; \
	if ((log_level_##name##prefix>=log_level_info   ) || (log_level_##name##prefix==-4)) \
	_log_print (KERN_INFO,    #name, "INFO ", format, ##args); }while(0)
#define logm__debug(name,prefix,format, args...)	do{ \
	extern int log_level_##name##prefix; \
	if ((log_level_##name##prefix>=log_level_debug  ) || (log_level_##name##prefix==-5)) \
	_log_print (KERN_DEBUG,   #name, "DEBUG", format, ##args); }while(0)
#define logm__trace(name,prefix,format, args...)	do{ \
	extern int log_level_##name##prefix; \
	if ((log_level_##name##prefix>=log_level_trace  ) || (log_level_##name##prefix==-6)) \
	_log_print (KERN_DEBUG,   #name, "TRACE", format, ##args); }while(0)

#define logm__enabled(name,prefix,level)	({ \
	extern int log_level_##name##prefix; \
	((log_level_##name##prefix>=level) || (log_level_##name##prefix == -level)); \
	})


#endif
