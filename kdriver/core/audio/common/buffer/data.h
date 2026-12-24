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

#ifndef _COMMON_BUFFER_DATA_H_
#define _COMMON_BUFFER_DATA_H_

#include <stdbool.h>
#include "common/link.h"

/*
 * object
 */
struct aud_object
{
    unsigned int user;
    unsigned int type;
    void (*destroy)(struct aud_object *obj);
};
#define aud_object_type(a,b,c,d)        ((a)<<24|(b)<<16|(c)<<8|(d))
#define AUD_OBJECT_TYPE_EVENT           aud_object_type('e','v','n','t')
#define AUD_OBJECT_TYPE_DATA            aud_object_type('d','a','t','a')

struct aud_object *aud_object_get (struct aud_object *o);
void aud_object_put (struct aud_object *o);


/*
 * event
 */
#define AUD_EVENT_TYPE(e)              ((e)->type)

#define AUD_EVENT_PROP_DOWNWARD        0x1
#define AUD_EVENT_PROP_SYNC            0x2

#define AUD_EVENT_IS_DOWNWARD(e)       (((e)->prop)&AUD_EVENT_PROP_DOWNWARD)
#define AUD_EVENT_IS_SYNC(e)           (((e)->prop)&AUD_EVENT_PROP_SYNC)

enum aud_event_type
{
    AUD_EVENT_TYPE_ENABLE_DISABLE,
    AUD_EVENT_TYPE_FIRST_AU,
    AUD_EVENT_TYPE_LAST_AU,
    AUD_EVENT_TYPE_START,
    AUD_EVENT_TYPE_STOP,
    AUD_EVENT_TYPE_MARK,
    AUD_EVENT_TYPE_DISCONNECT,
    AUD_EVENT_TYPE_FLUSH,
    AUD_EVENT_TYPE_RESTART,
    AUD_EVENT_TYPE_LATENCY_CHECK,

    AUD_EVENT_TYPE_CUSTOM,      // must be last
};

struct aud_event_value
{
    struct link value_link;

    char *name;
    enum aud_event_value_type
    {
        aud_event_value_type_int /* deprecated */,
        aud_value_int = aud_event_value_type_int,
        aud_value_bool,
        aud_event_value_type_str /* deprecated */,
        aud_value_str = aud_event_value_type_str,
        aud_event_value_type_data /* deprecated */,
        aud_value_data = aud_event_value_type_data,
        aud_value_fraction,
    } type;
    union
    {
        int i;
        bool b;
        char *s;
        void *d;
        struct
        {
            int num;
            int den;
        } fr;
    } value;
    void *mem;
    unsigned int mem_size;
};

struct aud_event
{
    struct aud_object object;

    enum aud_event_type type;
    unsigned int prop;

    struct link values;

    void *caller;
    unsigned int param_size;
    unsigned char param[0];
};

struct aud_event *aud_event_new (void *param, unsigned int param_size);
struct aud_event *aud_event_new_first (void);
struct aud_event *aud_event_newv_first (const char *name, ...);
struct aud_event *aud_event_new_flush (void);
struct aud_event *aud_event_new_flush_async (void);
struct aud_event *aud_event_new_last (void);
struct aud_event *aud_event_new_start (void);
struct aud_event *aud_event_new_start_up (void);
struct aud_event *aud_event_new_stop (void);
struct aud_event *aud_event_new_mark (void *data, unsigned int size);
struct aud_event *aud_event_new_disconnect (void);
struct aud_event *aud_event_new_disconnect_sync (void);
struct aud_event *aud_event_new_restart (void);
struct aud_event *aud_event_newv_restart (const char *name, ...);
struct aud_event *aud_event_new_latency_check (void);
struct aud_event *aud_event_new_custom (void);
struct aud_event *aud_event_newv_custom (const char *name, ...);

struct aud_event *aud_event_dup (struct aud_event *event);
struct aud_event *aud_event_dup_and_set (struct aud_event *event, const char *name, ...);

#define aud_event_get(event)    (struct aud_event*)aud_object_get(&(event)->object)
#define aud_event_put(event)    aud_object_put(&(event)->object)

int aud_event_value_set_int (struct aud_event *e, const char *name, int v);
int aud_event_value_set_bool (struct aud_event *e, const char *name, bool v);
int aud_event_value_set_str (struct aud_event *e, const char *name, const char *s);
int aud_event_value_set_mem (struct aud_event *e, const char *name, void *data, unsigned int size);
int aud_event_value_set_fraction (struct aud_event *e, const char *name, int num, int den);

int aud_event_value_get_int (struct aud_event *e, const char *name, int def);
bool aud_event_value_get_bool (struct aud_event *e, const char *name, bool def);
const char *aud_event_value_get_str (struct aud_event *e, const char *name, const char *def);
void *aud_event_value_get_mem (struct aud_event *e, const char *name, unsigned int *size);
int aud_event_value_get_fraction (struct aud_event *e, const char *name, int *num, int *den);

void aud_event_value_del (struct aud_event *e, const char *name);
bool aud_event_has_name (struct aud_event *e, const char *name);

const char *aud_event_name (struct aud_event *e);
char *aud_event_str (struct aud_event *e);
char *aud_event_str2 (struct aud_event *e, int name_width, const char *sep);

void *aud_event_serialize (struct aud_event *e, unsigned int *mem_size);
struct aud_event *aud_event_deserialize (void *data, unsigned int size);


struct aud_data_cache;

/*
 * data
 */
struct aud_data
{
    struct aud_object object;

#define AUD_DATA_TYPE(d)        ((d)->info.type)
#define AUD_DATA_INDEX(d)       ((d)->info.index)
#define AUD_DATA_TS(d)          ((d)->info.timestamp)
#define AUD_DATA_TS64(d)        ((d)->info.timestamp64)

    struct aud_data_info
    {
        enum
        {
            type_pcm,
            type_es,
            type_meta,
        } type;
        unsigned int index;
        unsigned int timestamp;
        unsigned long long timestamp64;
    } info;
    void *caller;

    unsigned int size;
    unsigned char *data;

    struct link cache_link;
    struct aud_data_cache *cache;

    int data_allocated;
    struct aud_data *parent;
    unsigned char _data[0];
};

int aud_data_gc (int min_cache_cnt);

/* allocate new data with "size" size. */
struct aud_data *aud_data_new (int size);
struct aud_data *aud_data_new_zero (int size);

/* make new sub aud_data from "data" at offset. */
struct aud_data *aud_data_region (struct aud_data *data, unsigned int offset, int size);

/* split data into two aud_data at offset. returns second splited aud_data. */
/* deprecated. data->size will be motified. */
struct aud_data *aud_data_split (struct aud_data *data, unsigned int offset) __attribute__((deprecated));
int aud_data_split2 (struct aud_data *data, unsigned int offset,
        struct aud_data **d1, struct aud_data **d2);

/* increase use count. returns same data pointer. */
#define aud_data_get(data)      (struct aud_data*)aud_object_get(&(data)->object)

/* decrease use count. if it gets zero, data will be freed. */
#define aud_data_put(data)      aud_object_put(&(data)->object)


/* aud_data_adapter
 * aud_data 로 조각난 데이터를 모으고 합치는 역할을 한다. */
struct aud_data_adapter
{
    struct link holder;
    struct link holder_free;

    unsigned int total_size;
    unsigned int offset;
    void *alloced_map;
};

/* aud_data_adapter_peep() 등으로 얻어진 struct aud_data 에 대해 첫 부분에서
 * 버려하 하는 데이터 크기.
 * aud_data_adapter_flush() 등의 함수로 struct aud_data 의 크기보다 작은 크기의
 * 데이터를 버렸을 때 offset 이 0이 아닌 값을 가질 수 있다. */
#define aud_data_adapter_offset(a)      ((a)->offset)

void aud_data_adapter_init (struct aud_data_adapter *adap);
void aud_data_adapter_cleanup (struct aud_data_adapter *adap);

/* 버퍼 목록 마지막에 data 를 추가한다. data 의 ownership 은 adap 이 가진다. */
void aud_data_adapter_push (struct aud_data_adapter *adap, struct aud_data *data);
void aud_data_adapter_push_front (struct aud_data_adapter *adap, struct aud_data *data);
/* adapter 가 가진 전체 데이터 크기를 리턴한다. */
#define aud_data_adapter_size(a)        ((a)->total_size - (a)->offset)

/* adapter 가 가진 버퍼의 앞에서 size 크기 만큼의 데이터를 버린다. */
int aud_data_adapter_flush (struct aud_data_adapter *adap, unsigned int size);
#define aud_data_adapter_flush_all(adp) aud_data_adapter_flush(adp,aud_data_adapter_size(adp))

/* 제공된 data 위치에 size 만큼 복사한다. */
int aud_data_adapter_copy (struct aud_data_adapter *adap, void *data, unsigned int size);

/* 버퍼 목록에서 첫 size 크기만큼의 연속된 메모리 포인터를 가져온다.
 * 새로 할당된 메모리에 버퍼 목록에서의 버퍼 데이터를 복사하거나 혹은 버퍼
 * 목록의 데이터 포인터를 직접 리턴한다.
 * 리턴 된 포인터는 aud_data_adapter_unmap() 함수를 통해 해지 해야 한다.
 * _map() 함수는 두번 연속해서 호출될 수 없으며, _unmap() 과 쌍이 맞아야 한다.
 * */
void *aud_data_adapter_map (struct aud_data_adapter *adap, unsigned int size);
void aud_data_adapter_unmap (struct aud_data_adapter *adap, void *ptr);

/* aud_data_adapter_map() 과 같다. 리턴된 aud_data 는 aud_data_put() 으로
 * 버린다. */
struct aud_data *aud_data_adapter_get_data (struct aud_data_adapter *adap, unsigned int size);

struct aud_data *aud_data_adapter_peep (struct aud_data_adapter *adap);

/* adap가 가진 데이터 중 가장 앞에 있는 data를 하나 리턴한다.
 * aud_data_adapter_flush ()는 별도로 호출하지 않는다. */
struct aud_data *aud_data_adapter_dequeue (struct aud_data_adapter *adap);
#endif
