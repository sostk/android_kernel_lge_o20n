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

#ifndef _ADEC_BUF_H_
#define _ADEC_BUF_H_

#ifdef _OUT_
#undef _OUT_
#endif

#ifdef _IN_OUT_
#undef _IN_OUT_
#endif

#define _OUT_
#define _IN_OUT_

#include "common/link.h"
#include "common/adec_config.h"
#include "module/adec_module.h"
#include "buffer/adec_common_buf.h"
#include "buffer/event.h"
#include "adec_au_info.h"

typedef enum _ADEC_BUF_TYPE_T
{
    INTER_BUF_READER_TYPE,
    INTER_BUF_WRITER_TYPE,
    MULTI_SINK_BUF_TYPE,
    MULTI_SINK_BUF_CLIENT_TYPE,
    INTERNAL_BUF_TYPE,
} ADEC_BUF_TYPE_T;

struct PrivBufLink
{
    AdecModule *module;
    int attached_port;

    struct link link;
};

struct aud_starter;
struct _ADEC_PROCESSOR_ADAP_IF_T;

typedef struct _ADEC_BUF_T
{
    ADEC_COMMON_BUF_STATUS_T    status;

    ADEC_COMMON_BUF_T           *commonBuf;
    void *boundary_buf;
    void *data;
    struct _ADEC_PROCESSOR_ADAP_IF_T *adap;

    /* unique buffer identifier on system wide for shared buffer */
    unsigned int offset;

    /* module connection information of input and output of this buffer */
    AdecModuleLink input;
    AdecModuleLink output;

    struct PrivBufLink privbuf;

    struct aud_starter *module_starter;

    ////////////////////////////////////////////////////////////////////////////
    // Clear Function
    ////////////////////////////////////////////////////////////////////////////

    /**
     *  Initialize buffer.
     *  Clear all information in the buffer.
     *  @param _buf : The pointer of the structure of the buffer.
     *  @return 0 : success.
     *  @return otherwise : err.
     */
    int (*init)(struct _ADEC_BUF_T* _buf);

    ////////////////////////////////////////////////////////////////////////////
    // Status Function
    ////////////////////////////////////////////////////////////////////////////

    /**
     *  Get size of the free buffer.
     *  @param _buf : The pointer of the structure of the buffer.
     *  @return GT or ET 0 : buffer size
     *  @return otherwise : err.
     */
    int (*get_free_size)(struct _ADEC_BUF_T* _buf);

    /**
     *  Get size of the free buffer.
     *  @param _buf : The pointer of the structure of the buffer.
     *  @return GT or ET 0 : buffer size
     *  @return otherwise : err.
     */
    int (*get_pass_size)(struct _ADEC_BUF_T* _buf);

    /**
     *  Get used buffer size.
     *  @param _buf : The pointer of the structure of the buffer.
     *  @return GT or ET 0 : buffer size
     *  @return otherwise : err.
     */
    int (*get_used_size)(struct _ADEC_BUF_T* _buf);

    /**
     *  Get count of the total au, stored in this buffer.
     *  @param _buf : The pointer of the structure of the buffer.
     *  @return GT or ET 0 : AU Count
     *  @return otherwise : err.
     */
    int (*get_au_cnt)(struct _ADEC_BUF_T* _buf);

    ////////////////////////////////////////////////////////////////////////////
    // Property Function
    ////////////////////////////////////////////////////////////////////////////

    /**
     *  Get allocated size of the buffer.
     *  @param _buf : The pointer of the structure of the buffer.
     *  @return GT or ET 0 : buffer size
     *  @return otherwise : err.
     */
    int (*get_max_size)(struct _ADEC_BUF_T* _buf);

    /**
     *  Get count of the max au. The length of the index table.
     *  @param _buf : The pointer of the structure of the buffer.
     *  @return GT or ET 0 : AU Count
     *  @return otherwise : err.
     */
    int (*get_max_au)(struct _ADEC_BUF_T* _buf);

    /**
     *  Get the max access unit size. This value means the maximum size can be read at once.
     *  @param _buf : The pointer of the structure of the buffer.
     *  @return GT or ET 0 : buffer size
     *  @return otherwise : err.
     */
    int (*get_max_au_length)(struct _ADEC_BUF_T* _buf);

    ////////////////////////////////////////////////////////////////////////////
    // Write Function
    ////////////////////////////////////////////////////////////////////////////

    /**
     *  Complete previous AU and create new au.
     *   All data, feeded after creating au, will be contained in this AU.
     *  @param _info : Pointer of the structure contains information about the AU.
     *  @param _buf : The pointer of the structure of the buffer.
     *  @return 0 : success.
     *  @return otherwise : err.
     */
    int (*create_new_au)(
        ADEC_AU_INFO_T* _info,
        struct _ADEC_BUF_T* _buf);

    void *(*request_mem)(
        ADEC_AU_INFO_T* _info,
        unsigned int size,
        struct _ADEC_BUF_T* _buf);

    /**
     *  Write data in the buffer. New data will belong to previously created AU.
     *  @param _src : Pointer of the data to be written.
     *  @param _length : Size of the data.
     *  @param _buf : The pointer of the structure of the buffer.
     *  @return 0 : success.
     *  @return otherwise : err.
     */
    int (*write_data)(
        unsigned char* _src,
        int _length,
        struct _ADEC_BUF_T* _buf);

    /**
     *  Complete previous AU.
     *   All data, feeded after creating au, will be contained in this AU.
     *  @param _buf : The pointer of the structure of the buffer.
     *  @return 0 : success.
     *  @return otherwise : err.
     */
    int (*finish_au)(
        struct _ADEC_BUF_T* _buf);

    /**
     *  Create new AU, and write data.
     *  @param _src : Pointer of the data to be written.
     *  @param _length : Size of the data.
     *  @param _info : Pointer of the structure contains information about the AU.
     *  @param _buf : The pointer of the structure of the buffer.
     *  @return 0 : success.
     *  @return otherwise : err.
     */
    int (*insert_au)(
        unsigned char* _src,
        int _length,
        ADEC_AU_INFO_T* info,
        struct _ADEC_BUF_T* _buf);

    /**
     *  Update current AU info as new one.
     *  @param _info : Pointer of the structure contains information about the AU.
     *  @param _buf : The pointer of the structure of the buffer.
     *  @return 0 : success.
     *  @return otherwise : err.
     */
    int (*update_au)(
        ADEC_AU_INFO_T* info,
        struct _ADEC_BUF_T* _buf);

    // Read Function
    /**
     *  Get AU info.
     *  @param _index : 0-base index of the AU, want to read, from the reading position.
     *  @param _offset : Out parameter. Offset of the start of the AU from the current read PTR.
     *  @param _au_info : Out parameter. Pointer of the structure contains information about the AU.
     *  @param _buf : The pointer of the structure of the buffer.
     *  @return 0 : success.
     *  @return otherwise : err.
     */
    int (*get_au_info)(int index,
        _OUT_ int* _offset,
        _OUT_ ADEC_AU_INFO_T* _au_info,
        struct _ADEC_BUF_T* _buf);

    /**
     *  Get AU info, currently read.
     *  @param _offset : Out parameter. Offset of the start of the AU from the current read PTR.
     *  @param _au_info : Out parameter. Pointer of the structure contains information about the AU.
     *  @param _buf : The pointer of the structure of the buffer.
     *  @return 0 : success.
     *  @return otherwise : err.
     */
    int (*get_current_info)(_OUT_ int* offset,
        _OUT_ ADEC_AU_INFO_T* _au_info,
        struct _ADEC_BUF_T* _buf);

    /**
     *  Read actual data.
     *  @param _dst : Out parameter. Pointer of the data in the buffer.
     *  @param _size : In & Out parameter. Size of the data want to read.
     *      Actualy read size will be retrieved by this parameter.
     *  @param _au_in_data : Out parameter. Total au the data contains.
     *  @param _buf : The pointer of the structure of the buffer.
     *  @return 0 : success.
     *  @return otherwise : err.
     */
    int (*read_data)(_OUT_ unsigned char** _dst,
        _IN_OUT_ int* _size,
        _OUT_ int* _au_in_data,
        struct _ADEC_BUF_T* _buf);

    /**
     *  Flush buffer. Increase read Ptr.
     *  @param _size : Size of the data, already has been read.
     *  @param _buf : The pointer of the structure of the buffer.
     *  @return 0 : success.
     *  @return otherwise : err.
     */
    int (*flush_data)(
        int _size,
        struct _ADEC_BUF_T* _buf);

    /**
     *  Read data as AU.
     *  @param _dst : Out parameter. Pointer of the data in the buffer.
     *  @param _size : Out parameter. Actualy read size will be retrieved by this parameter.
     *  @param _au_cnt : Number of AU you want to read.
     *  @param _buf : The pointer of the structure of the buffer.
     *  @return 0 : success.
     *  @return otherwise : err.
     */
    int (*read_au)(_OUT_ unsigned char** _dst,
        _OUT_ int* _size,
        _IN_OUT_ int* _au_cnt,
        struct _ADEC_BUF_T* _buf);

    /**
     *  propagate event to connected modules
     *  @param event : event type.
     *  @param _param : event parameter.
     *  @param _buf : The pointer of the structure of the buffer.
     *  @return 0 : success.
     *  @return otherwise : err.
     */
    int (*event)(
        ADEC_EVENT_T event,
        _IN_OUT_ void* _param,
        struct _ADEC_BUF_T* _buf);

#if (ADEC_OPT_BUF_USE_REPEAT == 1)
    int (*set_repeat)(int _cnt,
        struct _ADEC_BUF_T* _buf);
#endif

    int (*request_data)(struct _ADEC_BUF_T* _buf);

    int (*ref)(struct _ADEC_BUF_T* _buf);
    int (*unref)(struct _ADEC_BUF_T* _buf);

    /**
     * RTTI support for ADEC_BUF_T
     */
    ADEC_BUF_TYPE_T buf_type;

#if (ADEC_OPT_CODE == CODE_KERNEL)
    /* pointer of (struct aud_buf_cfg) that contains this */
    void *parent;
#endif

#if (ADEC_OPT_CODE == CODE_USER)
    unsigned int buf_instance;

    /* FIXME: add list for reading buffer */
    void* last_read_buf;
    int last_read_size;
#endif

    /**
     * Non-zero means buffer is disabled with ADEC_BUF_EVENT_ENABLE_DISABLE
     * event.
     */
    int disabled;
    unsigned int flags;
#define ADEC_BUF_FLAG_HAVE_SIG          (1<<0)

    /* Reference counting */
    ADEC_MUTEX(ref_count_mutex);
    int ref_count;

    ADEC_MUTEX(lock);

    struct aimc *aimc;
}ADEC_BUF_T;

#endif
