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

#ifndef __ADEC_RBTREE_H__
#define __ADEC_RBTREE_H__

#include "common/adec_common.h"

/* 자료형 */
typedef unsigned int RBKey;

typedef enum _RB_COLOR
{
    RB_COLOR_RED,
    RB_COLOR_BLACK,
}RB_COLOR;

ADEC_RESULT RBTree_CreateTree(void** _tree, void (*_terminator)(void*));                    // 트리 생성
ADEC_RESULT RBTree_InitTree(void* _tree, void (*_terminator)(void*));                       // 트리 초기화
ADEC_RESULT RBTree_DeleteTree(void* _tree);                     // 트리 제거
ADEC_RESULT RBTree_CreateNode(void* _Tree, RBKey _key, void* _info);// 노드 생성

typedef void VisitFuncPtr_Key(RBKey _key);
typedef void VisitFuncPtr_Info(void* _info);

ADEC_RESULT RBTree_Search(void* _Tree, RBKey _key, void** _info);// 데이터 탐색
ADEC_RESULT RBTree_Delete(void* _Tree, RBKey _key);             // 데이터 삭제

#endif

