/******************************************************************************
 *   TV LABORATORY, LG ELECTRONICS INC., SEOUL, KOREA
 *   Copyright(c) 2018-2020 by LG Electronics Inc.
 *
 *   All rights reserved. No part of this work may be reproduced, stored in a
 *   retrieval system, or transmitted by any means without prior written
 *   permission of LG Electronics Inc.
 *****************************************************************************/

#ifndef _ALSA_EXT_LGSE_H
#define _ALSA_EXT_LGSE_H

/**
 * @brief Get LGSE version for what driver use
 * @li priority : 1
 *
 * if driver use LGSE 7.0 return 70, and if driver use LGSE 6.3 return 63.
 *
 * @b Pseudocode
 * @code
 * lgse_version_get(struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
 * {
 *     // get version param
 *     ucontrol->value.integer.value[0] = version;
 * }
 * @endcode
 *
 * @param[out] mode int
 *
 * @return 0 if it success. Otherwise:
 * @li -EBUSY       Internal driver error happened
 * @li -EINVAL      Invalid argument
 * @li -EALREADY    Operation already in progress
 */
#define LGSE_VERSION "LGSE Version"

/**
 * @brief alsa bytes array max size
 */
#define LGSE_DATA_MAX_SIZE 512

/**
 * @brief Set LGSE Mode
 * @li priority : 3
 *
 * Set some mode flag for LGSE. If the parameter's size is bigger then
 * LGSE_COPY_DATA_SIZE, we should use index for sending a data.
 *
 * @b Pseudocode
 * @code
 * //LGSE_COPY_DATA_SIZE is defined by alsa-ext-lgse.h
 * lgse_mode_put(struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
 * {
 *     int mode = ucontrol->value.integer.value[0];
 *     int deq = ucontrol->value.integer.value[1];
 *     int peq = ucontrol->value.integer.value[2];
 *     // set mode param
 * }
 *
 * lgse_mode_get(struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
 * {
 *     // get mode param
 *     ucontrol->value.integer.value[0] = mode;
 *     ucontrol->value.integer.value[1] = peq;
 *     ucontrol->value.integer.value[2] = deq;
 * }
 * @endcode
 *
 * @param[in] mode int
 * @param[in] deq_mode int
 * @param[in] peq_mode int
 * @param[out] mode int (default : 0)
 * @param[out] deq_mode int (default : 0)
 * @param[out] peq_mode int (default : 0)
 *
 * @return 0 if it success. Otherwise:
 * @li -EBUSY       Internal driver error happened
 * @li -EINVAL      Invalid argument
 * @li -EALREADY    Operation already in progress
 */
#define LGSE_MODE "LGSE Mode"

/**
 * @brief Set LGSE FNxxx
 * @li priority : 3
 *
 * Set Init / Var / Out Parameter value for FNxxx function. If the size of the
 * parameter is larger than LGSE_COPY_DATA_SIZE (512) bytes, add index to allow
 * the data to be transmitted. Implement a function for each String.
 * (LGSE_INIT_FN000, LGSE_VAR_FN000, LGSE_VAR_FN000_1) The values of NUM in
 * String Define refer to the Parameter Size of the above function.
 *
 * This format applies equally to all FNxxx functions.
 *
 * @b Pseudocode
 * @code
 * //LGSE_COPY_DATA_SIZE is defined by alsa-ext-lgse.h
 * lgse_fnxxx_init_put(struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
 * {
 *     memcpy(modes,ucontrol->value.bytes.data,LGSE_DATA_MAX_SIZE);
 *     // set mode param
 * }
 *
 * lgse_fnxxx_init_get(struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
 * {
 *     // get mode param
 *     memcpy(ucontrol->value.bytes.data, modes, LGSE_DATA_MAX_SIZE);
 * }
 * @endcode
 *
 * @param[in] param unsigned char[LGSE_INIT_FN000_NUM]
 * @param[out] param unsigned char[LGSE_INIT_FN000_NUM] param (default : 0)
 *
 * @return 0 if it success. Otherwise:
 * @li -EBUSY       Internal driver error happened
 * @li -EINVAL      Invalid argument
 * @li -EALREADY    Operation already in progress
 */
#define LGSE_INIT_MAIN "LGSE Init Main"
/**
 * @brief parameter for LGSE_INIT_MAIN
 * @see LGSE_INIT_MAIN
 */
#define LGSE_INIT_MAIN_NUM (10 * 4)
/**
 * @see LGSE_INIT_MAIN
 */
#define LGSE_VAR_MAIN "LGSE Var Main"
/**
 * @brief parameter for LGSE_VAR_MAIN
 * @see LGSE_VAR_MAIN
 */
#define LGSE_VAR_MAIN_NUM (3 * 4)

/**
 * @see LGSE_INIT_MAIN
 */
#define LGSE_INIT_FN000 "LGSE Init Fn000"
/**
 * @brief parameter for LGSE_INIT_FN000
 * @see LGSE_INIT_FN000
 */
#define LGSE_INIT_FN000_NUM (295 * 4)
/**
 * @see LGSE_INIT_MAIN
 */
#define LGSE_VAR_FN000 "LGSE Var Fn000"
/**
 * @brief parameter for LGSE_VAR_FN000
 * @see LGSE_VAR_FN000
 */
#define LGSE_VAR_FN000_NUM (1 * 4)

/**
 * @see LGSE_INIT_MAIN
 * For more than two channels input
 */
#define LGSE_VAR_FN000_1 "LGSE Var Fn000_1"

/**
 * @brief parameter for LGSE_VAR_FN000_1
 * @see LGSE_VAR_FN000_1
 */
#define LGSE_VAR_FN000_1_NUM (1 * 4)

/**
 * @see LGSE_INIT_MAIN
 */
#define LGSE_INIT_FN001 "LGSE Init Fn001"
/**
 * @brief parameter for LGSE_INIT_FN001
 * @see LGSE_INIT_FN001
 */
#define LGSE_INIT_FN001_NUM (21 * 4)
/**
 * @see LGSE_INIT_MAIN
 */
#define LGSE_VAR_FN001 "LGSE Var Fn001"
/**
 * @brief parameter for LGSE_VAR_FN001
 * @see LGSE_VAR_FN001
 */
#define LGSE_VAR_FN001_NUM (130 * 4)

/**
 * @see LGSE_INIT_MAIN
 */
#define LGSE_VAR_FN001_1 "LGSE Var Fn001_1"

/**
 * @brief parameter for LGSE_VAR_FN001_1
 * @see LGSE_VAR_FN001_1
 */
#define LGSE_VAR_FN001_1_NUM (130 * 4)

/**
 * @see LGSE_INIT_MAIN
 * For more than two channels input
 */
#define LGSE_INIT_FN002 "LGSE Init Fn002"

/**
 * @brief parameter for LGSE_INIT_FN002
 * @see LGSE_INIT_FN002
 * For more than two channels input
 */
#define LGSE_INIT_FN002_NUM (20 * 4)

/**
 * @see LGSE_INIT_MAIN
 * For more than two channels input
 */
#define LGSE_VAR_FN002 "LGSE Var Fn002"

/**
 * @brief parameter for LGSE_VAR_FN002
 * @see LGSE_VAR_FN002
 */
#define LGSE_VAR_FN002_NUM (100 * 4)

/**
 * @see LGSE_INIT_MAIN
 */
#define LGSE_VAR_FN002_1 "LGSE Var Fn002_1"

/**
 * @brief parameter for LGSE_VAR_FN002_1
 * @see LGSE_VAR_FN002_1
 */
#define LGSE_VAR_FN002_1_NUM (100 * 4)

/**
 * @see LGSE_INIT_MAIN
 */
#define LGSE_VAR_FN004 "LGSE Var Fn004"
/**
 * @brief parameter for LGSE_VAR_FN004
 * @see LGSE_VAR_FN004
 */
#define LGSE_VAR_FN004_NUM (25 * 4)

/**
 * @see LGSE_INIT_MAIN
 * For more than two channels input
 */
#define LGSE_VAR_FN004_1 "LGSE Var Fn004_1"

/**
 * @brief parameter for LGSE_VAR_FN004_1
 * @see LGSE_VAR_FN004_1
 */
#define LGSE_VAR_FN004_1_NUM (25 * 4)

/**
 * @see LGSE_INIT_MAIN
 */
#define LGSE_VAR_FN005 "LGSE Var Fn005"
/**
 * @brief parameter for LGSE_VAR_FN005
 * @see LGSE_VAR_FN005
 */
#define LGSE_VAR_FN005_NUM (15 * 4)

/**
 * @see LGSE_INIT_MAIN
 */
#define LGSE_INIT_FN008 "LGSE Init Fn008"
/**
 * @brief parameter for LGSE_INIT_FN008
 * @see LGSE_INIT_FN008
 */
#define LGSE_INIT_FN008_NUM (108 * 4)
/**
 * @see LGSE_INIT_MAIN
 */
#define LGSE_VAR_FN008 "LGSE Var Fn008"
/**
 * @brief parameter for LGSE_VAR_FN008
 * @see LGSE_VAR_FN008
 */
#define LGSE_VAR_FN008_NUM (11 * 4)

/**
 * @see LGSE_INIT_MAIN
 * For more than two channels input
 */
#define LGSE_VAR_FN008_1 "LGSE Var Fn008_1"

/**
 * @brief parameter for LGSE_VAR_FN008_1
 * @see LGSE_VAR_FN008_1
 */
#define LGSE_VAR_FN008_1_NUM (11 * 4)

/**
 * @see LGSE_INIT_MAIN
 */
#define LGSE_INIT_FN009 "LGSE Init Fn009"
/**
 * @brief parameter for LGSE_INIT_FN009
 * @see LGSE_INIT_FN009
 */
#define LGSE_INIT_FN009_NUM (10 * 4)
/**
 * @see LGSE_INIT_MAIN
 */
#define LGSE_VAR_FN009 "LGSE Var Fn009"
/**
 * @brief parameter for LGSE_VAR_FN009
 * @see LGSE_VAR_FN009
 */
#define LGSE_VAR_FN009_NUM (2 * 4)

/**
 * @see LGSE_INIT_MAIN
 */
#define LGSE_INIT_FN010 "LGSE Init Fn010"
/**
 * @brief parameter for LGSE_INIT_FN010
 * @see LGSE_INIT_FN010
 */
#define LGSE_INIT_FN010_NUM (10 * 4)
/**
 * @see LGSE_INIT_MAIN
 */
#define LGSE_VAR_FN010 "LGSE Var Fn010"
/**
 * @brief parameter for LGSE_VAR_FN010
 * @see LGSE_VAR_FN010
 */
#define LGSE_VAR_FN010_NUM (1 * 4)

/**
 * @see LGSE_INIT_MAIN
 */
#define LGSE_INIT_FN014 "LGSE Init Fn014"
/**
 * @brief parameter for LGSE_INIT_FN014
 * @see LGSE_INIT_FN014
 */
#define LGSE_INIT_FN014_NUM (136 * 4)
/**
 * @see LGSE_INIT_MAIN
 */
#define LGSE_VAR_FN014 "LGSE Var Fn014"
/**
 * @brief parameter for LGSE_VAR_FN014
 * @see LGSE_VAR_FN014
 */
#define LGSE_VAR_FN014_NUM (1 * 4)
/**
 * @see LGSE_INIT_MAIN
 */
#define LGSE_INIT_FN016 "LGSE Init Fn016"
/**
 * @brief parameter for LGSE_INIT_FN016
 * @see LGSE_INIT_FN016
 */
#define LGSE_INIT_FN016_NUM (50 * 4)
/**
 * @see LGSE_INIT_MAIN
 */
#define LGSE_VAR_FN016 "LGSE Var Fn016"
/**
 * @brief parameter for LGSE_VAR_FN016
 * @see LGSE_VAR_FN016
 */
#define LGSE_VAR_FN016_NUM (100 * 4)

/**
 * @see LGSE_INIT_MAIN
 */
#define LGSE_VAR_FN017 "LGSE Var Fn017"
/**
 * @brief parameter for LGSE_VAR_FN017
 * @see LGSE_VAR_FN017
 */
#define LGSE_VAR_FN017_NUM (162 * 4)

/**
 * @see LGSE_INIT_MAIN
 */
#define LGSE_VAR_FN017_2 "LGSE Var Fn017_2"

/**
 * @brief parameter for LGSE_VAR_FN017_2
 * @see LGSE_VAR_FN017_2
 */
#define LGSE_VAR_FN017_2_NUM (200 * 4)

/**
 * @see LGSE_INIT_MAIN
 * For more than two channels input
 */
#define LGSE_VAR_FN017_3 "LGSE Var Fn017_3"

/**
 * @brief parameter for LGSE_VAR_FN017_3
 * @see LGSE_VAR_FN017_3
 */
#define LGSE_VAR_FN017_3_NUM (200 * 4)

/**
 * @see LGSE_INIT_MAIN
 */
#define LGSE_INIT_FN019 "LGSE Init Fn019"
/**
 * @brief parameter for LGSE_INIT_FN019
 * @see LGSE_INIT_FN019
 */
#define LGSE_INIT_FN019_NUM (98 * 4)
/**
 * @see LGSE_INIT_MAIN
 */
#define LGSE_VAR_FN019 "LGSE Var Fn019"
/**
 * @brief parameter for LGSE_VAR_FN019
 * @see LGSE_VAR_FN019
 */
#define LGSE_VAR_FN019_NUM (4 * 4)

/**
 * @see LGSE_INIT_MAIN
 */
#define LGSE_VAR_FN019_1 "LGSE Var Fn019_1"

/**
 * @brief parameter for LGSE_VAR_FN019_1
 * @see LGSE_VAR_FN019_1
 */
#define LGSE_VAR_FN019_1_NUM (200 * 4)

/**
 * @see LGSE_INIT_MAIN
 */
#define LGSE_INIT_FN022 "LGSE Init Fn022"
/**
 * @brief parameter for LGSE_INIT_FN022
 * @see LGSE_INIT_FN022
 */
#define LGSE_INIT_FN022_NUM (6 * 4)
/**
 * @see LGSE_INIT_MAIN
 */
#define LGSE_VAR_FN022 "LGSE Var Fn022"
/**
 * @brief parameter for LGSE_VAR_FN022
 * @see LGSE_VAR_FN022
 */
#define LGSE_VAR_FN022_NUM (480 * 4)

/**
 * @see LGSE_INIT_MAIN
 */
#define LGSE_VAR_FN022_1 "LGSE Var Fn022_1"

/**
 * @brief parameter for LGSE_VAR_FN022_1
 * @see LGSE_VAR_FN022_1
 */
#define LGSE_VAR_FN022_1_NUM (500 * 4)

/**
 * @see LGSE_INIT_MAIN
 * For more than two channels input
 */
#define LGSE_VAR_FN022_2 "LGSE Var Fn022_2"

/**
 * @brief parameter for LGSE_VAR_FN022_2
 * @see LGSE_VAR_FN022_2
 */
#define LGSE_VAR_FN022_2_NUM (500 * 4)

/**
 * @see LGSE_INIT_MAIN
 */
#define LGSE_INIT_FN023 "LGSE Init Fn023"
/**
 * @brief parameter for LGSE_INIT_FN023
 * @see LGSE_INIT_FN023
 */
#define LGSE_INIT_FN023_NUM (188 * 4)

/**
 * @see LGSE_INIT_MAIN
 */
#define LGSE_INIT_FN024 "LGSE Init Fn024"
/**
 * @brief parameter for LGSE_INIT_FN024
 * @see LGSE_INIT_FN024
 */
#define LGSE_INIT_FN024_NUM (12 * 4)

/**
 * @see LGSE_INIT_MAIN
 */
#define LGSE_VAR_FN026 "LGSE Var Fn026"
/**
 * @brief parameter for LGSE_VAR_FN026
 * @see LGSE_VAR_FN026
 */
#define LGSE_VAR_FN026_NUM (200 * 4)

/**
 * @see LGSE_INIT_MAIN
 */
#define LGSE_VAR_FN028 "LGSE Var Fn028"
/**
 * @brief parameter for LGSE_VAR_FN028
 * @see LGSE_VAR_FN028
 */
#define LGSE_VAR_FN028_NUM (2 * 4)

/**
 * @see LGSE_INIT_MAIN
 */
#define LGSE_VAR_FN029 "LGSE Var Fn029"
/**
 * @brief parameter for LGSE_VAR_FN029
 * @see LGSE_VAR_FN029
 */
#define LGSE_VAR_FN029_NUM (200 * 4)

/**
 * @see LGSE_INIT_MAIN
 */
#define LGSE_INIT_FN030 "LGSE Init Fn030"

/**
 * @brief parameter for LGSE_INIT_FN030
 * @see LGSE_INIT_FN030
 */
#define LGSE_INIT_FN030_NUM (20 * 4)

/**
 * @see LGSE_INIT_MAIN
 */
#define LGSE_VAR_FN030 "LGSE Var Fn030"

/**
 * @brief parameter for LGSE_VAR_FN030
 * @see LGSE_VAR_FN030
 */
#define LGSE_VAR_FN030_NUM (50 * 4)

/**
 * @see LGSE_INIT_MAIN
 */
#define LGSE_OUT_FN030 "LGSE Out Fn030"

/**
 * @brief parameter for LGSE_OUT_FN030
 * @see LGSE_OUT_FN030
 */
#define LGSE_OUT_FN030_NUM (58 * 4)

/**
 * @see LGSE_INIT_MAIN
 */
#define LGSE_INIT_FN030_1 "LGSE Init Fn030_1"

/**
 * @brief parameter for LGSE_INIT_FN030_1
 * @see LGSE_INIT_FN030_1
 */
#define LGSE_INIT_FN030_1_NUM (20 * 4)

/**
 * @see LGSE_INIT_MAIN
 */
#define LGSE_VAR_FN030_1 "LGSE Var Fn030_1"

/**
 * @brief parameter for LGSE_VAR_FN030_1
 * @see LGSE_VAR_FN030_1
 */
#define LGSE_VAR_FN030_1_NUM (100 * 4)

/**
 * @see LGSE_INIT_MAIN
 */
#define LGSE_VAR_FN031 "LGSE Var Fn031"

/**
 * @brief parameter for LGSE_VAR_FN031
 * @see LGSE_VAR_FN031
 */
#define LGSE_VAR_FN031_NUM (100 * 4)

/**
 * @see LGSE_INIT_MAIN
 */
#define LGSE_VAR_FN032 "LGSE Var Fn032"

/**
 * @brief parameter for LGSE_VAR_FN032
 * @see LGSE_VAR_FN032
 */
#define LGSE_VAR_FN032_NUM (100 * 4)

#endif
