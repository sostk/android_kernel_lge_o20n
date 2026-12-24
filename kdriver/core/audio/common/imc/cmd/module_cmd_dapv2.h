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


#ifndef __MODULE_CMD_DAPV2_H__
#define __MODULE_CMD_DAPV2_H__

#include "imc/adec_imc_cmd.h"

/**
 * IMC CMD for DAP
*/
#define DAP_CMD_SET_PARAM              ADEC_CMD(ADEC_CMD_MOD_ID(CMD_DAP, 0x1), DapCmdSetParam)
#define DAP_CMD_SET_CHANNEL            ADEC_CMD(ADEC_CMD_MOD_ID(CMD_DAP, 0x2), DapCmdSetChannel)
#define DAP_CMD_SET_VIRTUALIZER_MODE   ADEC_CMD(ADEC_CMD_MOD_ID(CMD_DAP, 0x3), DapCmdSetVirtualizerMode)
#define DAP_CMD_SET_MIX_LFE_TO_LR      ADEC_CMD(ADEC_CMD_MOD_ID(CMD_DAP, 0x4), DapCmdSetMixLFEtoLR)
#define DAP_CMD_SET_LFE_TO_LR_GAIN     ADEC_CMD(ADEC_CMD_MOD_ID(CMD_DAP, 0x5), DapCmdSetLFEtoLRGain)
#define DAP_CMD_SET_SPEAKER_CONFIG     ADEC_CMD(ADEC_CMD_MOD_ID(CMD_DAP, 0x6), DapCmdSetSpeakerConfig)

// MS12 IC Certification
#define DAP_CMD_SET_DAP_DRC_MODE                           ADEC_CMD(ADEC_CMD_MOD_ID(CMD_DAP, 0x80), DapCmdSetDapDrcMode)
#define DAP_CMD_SET_POST_GAIN                              ADEC_CMD(ADEC_CMD_MOD_ID(CMD_DAP, 0x81), DapCmdSetPostGain)
#define DAP_CMD_SET_SERIALIZED_CONFIG_PARAMS               ADEC_CMD(ADEC_CMD_MOD_ID(CMD_DAP, 0x82), DapCmdSetSerializedConfigParams)


/**
 * DAP parameter size
*/
#define SIZE_OF_DAP_ENABLED_MODE                    sizeof(DapSetEnabledMode)
#define SIZE_OF_DAP_DIALOG_ENHANCER                 sizeof(DapSetDialogEnhancer)
#define SIZE_OF_DAP_VOLUME_LEVELER                  sizeof(DapSetVolumeLeveler)
#define SIZE_OF_DAP_VOLUME_MODELER                  sizeof(DapSetVolumeModeler)
#define SIZE_OF_DAP_VOLUME_MAXIMIZER                sizeof(DapSetVolumeMaximizer)
#define SIZE_OF_DAP_AUDIO_OPTIMIZER                 sizeof(DapSetAudioOptimizer)
#define SIZE_OF_DAP_PROCESS_OPTIMIZER               sizeof(DapSetProcessOptimizer)
#define SIZE_OF_DAP_SURROUND_DECODER                sizeof(DapSetSurroundDecoder)
#define SIZE_OF_DAP_SURROUND_COMPRESSOR             sizeof(DapSetSurroundCompressor)
#define SIZE_OF_DAP_SPEAKER_VIRTUALIZER             sizeof(DapSetSpeakerVirtualizer)
#define SIZE_OF_DAP_INTELLIGENT_EQUALIZER           sizeof(DapSetIntelligentEqualizer)
#define SIZE_OF_DAP_MEDIA_INTELLIGENCE              sizeof(DapSetMediaIntelligence)
#define SIZE_OF_DAP_GRAPHIC_EQUALIZER               sizeof(DapSetGraphicEqualizer)
#define SIZE_OF_DAP_PERCEPTUAL_HEIGHT_FILTER        sizeof(DapSetPerceptualHeightFilter)
#define SIZE_OF_DAP_BASS_ENHANCER                   sizeof(DapSetBassEnhancer)
#define SIZE_OF_DAP_BASS_EXTRACTION                 sizeof(DapSetBassExtraction)
#define SIZE_OF_DAP_AUDIO_REGULATOR                 sizeof(DapSetAudioRegulator)
#define SIZE_OF_DAP_VIRTUAL_BASS                    sizeof(DapSetVirtualBass)
#define SIZE_OF_DAP_SYS_PARAM                       sizeof(DapSetSysParam)

/**
 * DAP memory offset
*/
#define ACC_SIZE_OF_DAP_ENABLED_MODE                    (0)
#define ACC_SIZE_OF_DAP_DIALOG_ENHANCER                 (ACC_SIZE_OF_DAP_ENABLED_MODE + SIZE_OF_DAP_ENABLED_MODE)
#define ACC_SIZE_OF_DAP_VOLUME_LEVELER                  (ACC_SIZE_OF_DAP_DIALOG_ENHANCER + SIZE_OF_DAP_DIALOG_ENHANCER)
#define ACC_SIZE_OF_DAP_VOLUME_MODELER                  (ACC_SIZE_OF_DAP_VOLUME_LEVELER + SIZE_OF_DAP_VOLUME_LEVELER)
#define ACC_SIZE_OF_DAP_VOLUME_MAXIMIZER                (ACC_SIZE_OF_DAP_VOLUME_MODELER + SIZE_OF_DAP_VOLUME_MODELER)
#define ACC_SIZE_OF_DAP_AUDIO_OPTIMIZER                 (ACC_SIZE_OF_DAP_VOLUME_MAXIMIZER + SIZE_OF_DAP_VOLUME_MAXIMIZER)
#define ACC_SIZE_OF_DAP_PROCESS_OPTIMIZER               (ACC_SIZE_OF_DAP_AUDIO_OPTIMIZER + SIZE_OF_DAP_AUDIO_OPTIMIZER)
#define ACC_SIZE_OF_DAP_SURROUND_DECODER                (ACC_SIZE_OF_DAP_PROCESS_OPTIMIZER + SIZE_OF_DAP_PROCESS_OPTIMIZER)
#define ACC_SIZE_OF_DAP_SURROUND_COMPRESSOR             (ACC_SIZE_OF_DAP_SURROUND_DECODER + SIZE_OF_DAP_SURROUND_DECODER)
#define ACC_SIZE_OF_DAP_SPEAKER_VIRTUALIZER             (ACC_SIZE_OF_DAP_SURROUND_COMPRESSOR + SIZE_OF_DAP_SURROUND_COMPRESSOR)
#define ACC_SIZE_OF_DAP_INTELLIGENT_EQUALIZER           (ACC_SIZE_OF_DAP_SPEAKER_VIRTUALIZER + SIZE_OF_DAP_SPEAKER_VIRTUALIZER)
#define ACC_SIZE_OF_DAP_MEDIA_INTELLIGENCE              (ACC_SIZE_OF_DAP_INTELLIGENT_EQUALIZER + SIZE_OF_DAP_INTELLIGENT_EQUALIZER)
#define ACC_SIZE_OF_DAP_GRAPHIC_EQUALIZER               (ACC_SIZE_OF_DAP_MEDIA_INTELLIGENCE + SIZE_OF_DAP_MEDIA_INTELLIGENCE)
#define ACC_SIZE_OF_DAP_PERCEPTUAL_HEIGHT_FILTER        (ACC_SIZE_OF_DAP_GRAPHIC_EQUALIZER + SIZE_OF_DAP_GRAPHIC_EQUALIZER)
#define ACC_SIZE_OF_DAP_BASS_ENHANCER                   (ACC_SIZE_OF_DAP_PERCEPTUAL_HEIGHT_FILTER + SIZE_OF_DAP_PERCEPTUAL_HEIGHT_FILTER)
#define ACC_SIZE_OF_DAP_BASS_EXTRACTION                 (ACC_SIZE_OF_DAP_BASS_ENHANCER + SIZE_OF_DAP_BASS_ENHANCER)
#define ACC_SIZE_OF_DAP_AUDIO_REGULATOR                 (ACC_SIZE_OF_DAP_BASS_EXTRACTION + SIZE_OF_DAP_BASS_EXTRACTION)
#define ACC_SIZE_OF_DAP_VIRTUAL_BASS                    (ACC_SIZE_OF_DAP_AUDIO_REGULATOR + SIZE_OF_DAP_AUDIO_REGULATOR)
#define ACC_SIZE_OF_DAP_SYS_PARAM                       (ACC_SIZE_OF_DAP_DIALOG_ENHANCER)


#define DAP_MAX_BAND_COUNT      20
#define DAP_MAX_CHANNEL_COUNT   8


/**
 * DAP의 Audio Coding Mode를 정의
 */
typedef enum _DAP_ACMOD_T
{
    DAP_ACMOD_MONO    = 1,
    DAP_ACMOD_STEREO  = 2,
    DAP_ACMOD_5_1     = 7,
    DAP_ACMOD_7_1     = 21,
    DAP_ACMOD_5_1_2   = 28,
    DAP_ACMOD_7_1_2   = 22
} DAP_ACMOD_T;

/**
 * IMC CMD Parameter of DAP (input and output channel configuration)
 */
typedef struct _DapCmdSetChannel
{
    unsigned int        nChannelInBuf;              ///< Number of channel of input buffer {6(5.1ch), 8(5.1.2ch)}
    unsigned int        nChannelOutBuf;             ///< Number of channel of output buffer {2(2.0ch)}
    DAP_ACMOD_T         ACModeInput;                ///< AC Mode of input
} DapCmdSetChannel;

/**
 * IMC CMD Parameter of DAP (virtualizer mode setting)
 */
typedef struct _DapCmdSetVirtualizerMode
{
    unsigned int        modeVirtualizer;            ///< Virtualizer mode setting, 0: off, 1: on, 2: auto
} DapCmdSetVirtualizerMode;

/**
 * IMC CMD Parameter of DAP (b_dap_lfe_to_lr setting)
 */
typedef struct _DapCmdSetMixLFEtoLR
{
    unsigned int        blfeMix;                    ///< Mix LFE into L/R output channels, 0 : LFE is not mixed (default), 1 : mixed
} DapCmdSetMixLFEtoLR;

/**
 * IMC CMD Parameter of DAP (dap_lfe_to_lr_gain setting)
 */
typedef struct _DapCmdSetLFEtoLRGain
{
    unsigned int        lrGain;                     ///< Gain applied to LFE, dB : -96 ... 0
} DapCmdSetLFEtoLRGain;

/**
 * IMC CMD Parameter of DAP (dap_speaker_config setting)
 */
typedef struct _DapCmdSetSpeakerConfig
{
    unsigned int        speakerConfig;              ///< Speaker Configuration, 0 : stereo speaker, 1 : 2.0.2 speaker
} DapCmdSetSpeakerConfig;

/**
 * IMC CMD Parameter of DAP (DAP function parameter)
*/
typedef struct _DapCmdSetParam{
    unsigned int funcId;
    unsigned int paramAddr;
} DapCmdSetParam;

/**
 * MS12 IC Certification (DRC mode for multichannel and DAP output)
*/
typedef struct _DapCmdSetDapDrcMode
{
    int mode;                                           ///0 = Line (Default)
                                                        ///1 = RF
} DapCmdSetDapDrcMode;

/**
 * MS12 IC Certification (Post gain)
*/
typedef struct _DapCmdSetPostGain
{
    int gain;               // [-2080,480,4bit], default 0, dap_cpdp_postgain_set_testbench()
} DapCmdSetPostGain;

/**
 * MS12 IC Certification (Serialized Configuration Params)
*/
typedef struct _DapCmdSetSerializedConfigParams
{
    int size;               // [0, 16384] if 0, no params.
    unsigned int param_addr;
} DapCmdSetSerializedConfigParams;


/**
 * ID of DAP functions
*/
enum dapFuncId {
    DAP_ID_DIALOG_ENHANCER = 0,
    DAP_ID_VOLUME_LEVELER,
    DAP_ID_VOLUME_MODELER,
    DAP_ID_VOLUME_MAXIMIZER,
    DAP_ID_AUDIO_OPTIMIZER,
    DAP_ID_PROCESS_OPTIMIZER,
    DAP_ID_SURROUND_DECODER,
    DAP_ID_SURROUND_COMPRESSOR,
    DAP_ID_SPEAKER_VIRTUALIZER,
    DAP_ID_INTELLIGENT_EQUALIZER,
    DAP_ID_MEDIA_INTELLIGENCE,
    DAP_ID_GRAPHIC_EQUALIZER,
    DAP_ID_PERCEPTUAL_HEIGHT_FILTER,
    DAP_ID_BASS_ENHANCER,
    DAP_ID_BASS_EXTRACTION,
    DAP_ID_AUDIO_REGULATOR,
    DAP_ID_VIRTUAL_BASS,
    DAP_ID_SYS_PARAM,                           // set all API functions
    DAP_ID_SET_ENABLED_PARAM,                   // set all API functions that have been set.
    MAX_DAP_ID_FUNCTION_API,                    // Max Number of API Functions (up to 32)
    DAP_ID_VIRTUALIZER_MODE,
    DAP_ID_SPEAKER_VIRTUALIZER_FRONT,
    DAP_ID_SPEAKER_VIRTUALIZER_SURROUND,
    DAP_ID_SPEAKER_VIRTUALIZER_HEIGHT,
    DAP_ID_MI_IEQ_STEERING,
    DAP_ID_MI_LEVELER_STEERING,
    DAP_ID_MI_DIALOG_ENHANCER,
    DAP_ID_MI_SURROUND_COMPRESSOR,
    DAP_ID_PREGAIN,                            // It is not supported, default 0dB
    DAP_ID_POSTGAIN,                           // Implement to IMC CMD for IC Certification, default 0dB
    DAP_ID_SYSTEMGAIN,                         // It is not supported, default 0dB
    DAP_ID_IEQ_AMOUNT,
    DAP_ID_DE_AMOUNT,
    DAP_ID_LEVELER_AMOUNT,
    MAX_DAP_ID                                 // others (specific tuning parameters)
};

/**
 * gain table
 * value = [min,max,frac_bits]
 * gain calculate: value (dB) = value / (2^frac_bits)
 * e.g., [-480,480,4] -> [-30dB:0.0625dB:30dB]
*/

/**
 * DAP Bands Definition
*/
typedef struct DAP_BANDS
{
    unsigned int   bands;
    unsigned int   freqs[DAP_MAX_BAND_COUNT];
    signed int     gains[DAP_MAX_BAND_COUNT];
} DAP_BANDS_T;

/**
 * DAP Bands Definition
*/
typedef struct DAP_OPTIMIZER_BANDS
{
    unsigned int   bands;
    unsigned int   freqs[DAP_MAX_BAND_COUNT];
    signed int     gains[DAP_MAX_CHANNEL_COUNT][DAP_MAX_BAND_COUNT];
} DAP_OPTIMIZER_BANDS_T;

/**
 * Set Process Optimizer command를 정의한 구조체.
*/
typedef struct _DapSetProcessOptimizer
{
    signed int             bIsEnable;           // dap_cpdp_process_optimizer_enable_set()
    DAP_OPTIMIZER_BANDS_T  stBands;             // bands [1,20], freq [20,20000], gain [-480,480,4], dap_cpdp_process_optimizer_bands_set()
} DapSetProcessOptimizer;

/**
 * Set Surround Decoder command를 정의한 구조체.
*/
typedef struct _DapSetSurroundDecoder
{
    signed int    bIsEnable;                    // disable 0, enable !0,  dap_cpdp_surround_decoder_enable_set()
} DapSetSurroundDecoder;

/**
 * Set Speaker Virtualizer command를 정의한 구조체.
*/
typedef struct _DapSetSpeakerVirtualizer
{
    unsigned int  frontSpeakerAngle;            // [1,30], default 5, dap_cpdp_virtualizer_front_speaker_angle_set()
    unsigned int  surroundSpeakerAngle;         // [1,30], default 5, dap_cpdp_virtualizer_surround_speaker_angle_set()
    unsigned int  heightSpeakerAngle;           // [1,30], default 5, dap_cpdp_virtualizer_height_speaker_angle_set()
} DapSetSpeakerVirtualizer;

/**
 * Set Surround Compressor command를 정의한 구조체.
*/
typedef struct _DapSetSurroundCompressor
{
    signed int    boost;                        // [0,96,4], default 96, dap_cpdp_surround_boost_set()
} DapSetSurroundCompressor;

/**
 * Set Volume Leveler command를 정의한 구조체.
*/
typedef struct _DapSetVolumeLeveler
{
    signed int    bIsEnable;                    // disable 0, enable !0, default 0, dap_cpdp_volume_leveler_enable_set()
    signed int    aggressiveness;               // [0,10], default 7, dap_cpdp_volume_leveler_amount_set()
    signed int    inputTargetLevel;             // [-640,0,4], default -320, dap_cpdp_volume_leveler_in_target_set()
    signed int    outputTargetLevel;            // [-640,0,4], default -320, dap_cpdp_volume_leveler_out_target_set()
} DapSetVolumeLeveler;

/**
 * Set Volume Modeler command를 정의한 구조체.
*/
typedef struct _DapSetVolumeModeler
{
    signed int    bIsEnable;                    // disable 0, enable !0, default 0, dap_cpdp_volume_modeler_enable_set()
    signed int    calibration;                  // [-320,320,4], default 0, dap_cpdp_volume_modeler_calibration_set()
} DapSetVolumeModeler;

/**
 * Set Intelligent Equalizer command를 정의한 구조체.
*/
typedef struct _DapSetIntelligentEqualizer
{
    signed int    bIsEnable;                    // disable 0, enable !0, default 0, dap_cpdp_ieq_enable_set()
    DAP_BANDS_T   stTargetCurveConfig;          // bands [1,20], freqs (centers) [20,20000], gains (targets) [-480,480,4]
    signed int    strength;                     // [0,16,4], default 10, dap_cpdp_ieq_amount_set()
} DapSetIntelligentEqualizer;

/**
 * Set Dialog Enhancer command를 정의한 구조체.
*/
typedef struct _DapSetDialogEnhancer
{
    signed int    bIsEnable;                    // disable 0, enable !0, default 0, dap_cpdp_de_enable_set()
    signed int    amount;                       // [0,16,4], default 0, dap_cpdp_de_amount_set()
    signed int    ducking;                      // [0,16,4], default 0, dap_cpdp_de_ducking_set()
} DapSetDialogEnhancer;
// Dialog Enhancer Media Intelligence Control 추가 작업

/**
 * Set Volume Maximizer command를 정의한 구조체.
*/
typedef struct _DapSetVolumeMaximizer
{
    signed int    boost;                        // [0,192,4], default 144, dap_cpdp_volmax_boost_set()
} DapSetVolumeMaximizer;

/**
 * Set Graphic EQ command를 정의한 구조체.
*/
typedef struct _DapSetGraphicEqualizer
{
    signed int    bIsEnable;                    // disable 0, enable !0, default 0, dap_cpdp_graphic_equalizer_enable_set()
    DAP_BANDS_T   stBands;                      // bands [0,20], freqs [20,20000], gains [-576,576,4], dap_cpdp_graphic_equalizer_bands_set()
                                                // default_bands 10, default_freqs {32,64,125,250,500,1000,2000,4000,8000,16000}, default_gains {0,0,0,0,0,0,0,0,0,0}
} DapSetGraphicEqualizer;

/**
 * Set Audio Optimizer command를 정의한 구조체.
*/
typedef struct _DapSetAudioOptimizer
{
    signed int             bIsEnable;           // disable 0, enable !0, default 0, dap_cpdp_audio_optimizer_enable_set()
    DAP_OPTIMIZER_BANDS_T  stBands;             // bands [1,20], freqs [20,20000], gains [-480,480,4], dap_cpdp_audio_optimizer_bands_set()
                                                // default_bands 10, default_freqs {32,64,125,250,500,1000,2000,4000,8000,16000}, default_gains (NULL)
} DapSetAudioOptimizer;

/**
 * Set Perceptual Height Filter command를 정의한 구조체.
*/
typedef struct _DapSetPerceptualHeightFilter{
    signed int    mode;                         // disable 0, front_firing 1, up_firing 2 , default 0, dap_cpdp_height_filter_mode_set()
} DapSetPerceptualHeightFilter;

/**
 * Set Bass Enhancer command를 정의한 구조체.
*/
typedef struct _DapSetBassEnhancer
{
    signed int    bIsEnable;                    // disable 0, enable !0, default 0, dap_cpdp_bass_enhancer_enable_set()
    unsigned int  boost;                        // [0,384,4], default 192, dap_cpdp_bass_enhancer_boost_set()
    unsigned int  cutoffFreq;                   // [20,20000], default 200, dap_cpdp_bass_enhancer_cutoff_frequency_set()
    signed int    width;                        // [2,64,4], default 16, dap_cpdp_bass_enhancer_width_set()
} DapSetBassEnhancer;

/**
 * Set Bass Extraction command를 정의한 구조체.
*/
typedef struct _DapSetBassExtraction
{
    signed int    bIsEnable;                    // disable 0, enable !0, default 0, dap_cpdp_bass_extraction_enable_set()
    unsigned int  cutoffFreq;                   // [45,200], default 200, dap_cpdp_bass_extraction_cutoff_frequency_set()
} DapSetBassExtraction;

/**
 * DAP Regulator Tuning을 정의한 구조체.
*/
typedef struct DAP_REGULATOR_TUNING
{
    unsigned int    bands;                               // [1,20], default 2
    unsigned int    center[DAP_MAX_BAND_COUNT];          // [20,20000], default {20,20000}
    signed int      lowThresholds[DAP_MAX_BAND_COUNT];   // [-2080,0,4], default {-192,-192}
    signed int      highThresholds[DAP_MAX_BAND_COUNT];  // [-2080,0,4], default {0,0}
    signed int      isolate[DAP_MAX_BAND_COUNT];         // not isolated 0, isolated 1
} DAP_REGULATOR_TUNING_T;

/**
 * Set Audio Regulator command를 정의한 구조체.
*/
typedef struct _DapSetAudioRegulator{
    signed int              bIsEnable;                   // disable 0, enable !0, default 0, dap_cpdp_regulator_enable_set()
    DAP_REGULATOR_TUNING_T  stTuning;                    // dap_cpdp_regulator_tuning_set()
    signed int              overdrive;                   // [0,192,4], default 0, dap_cpdp_regulator_overdrive_set()
    signed int              timbrePreservationAmount;    // [0,16,4], default 16, dap_cpdp_regulator_timbre_preservation_set()
    signed int              distortionRelaxationAmount;  // [0,144,4], default 96, dap_cpdp_regulator_relaxation_amount_set()
    signed int              operatingMode;               // peak protection mode 0, speaker distortion mode !0, default 0, dap_cpdp_regulator_speaker_distortion_enable_set()
} DapSetAudioRegulator;

/**
 * Audio Regulator Visualization command를 정의한 구조체.
*/
typedef struct DAP_VISUALIZATION_DATA
{
    unsigned int  bands;                                 // max 20
    signed int    gains[DAP_MAX_BAND_COUNT];             // [-2080,0,4]
    signed int    exciations[DAP_MAX_BAND_COUNT];        // [-2080,0,4]
} DAP_VISUALIZATION_DATA_T;

/**
 * Get Audio Regulator command를 정의한 구조체.
*/
typedef struct _DapGetAudioRegulator{
    DAP_VISUALIZATION_DATA_T  visualizationDataExport;   // dap_cpdp_regulator_tuning_info_get()
} DapGetAudioRegulator;

/**
 * Virtual Bass Band를 정의한 구조체.
*/
typedef struct DAP_VIRTUALBASS_BANDS
{
    unsigned int  num;                          // default 3,
    signed int    subgains[DAP_MAX_BAND_COUNT]; // [-480,0,4], default {-32,-144,-192}
} DAP_VIRTUALBASS_BANDS_T;

/**
 * Set Virtual Bass command를 정의한 구조체.
*/
typedef struct _DapSetVirtualBass
{
    signed int               mode;              // 0:delay, 1:2nd_order, 2:2nd_3rd_order, 3:2nd_3rd_4th_order, default 0, dap_cpdp_virtual_bass_mode_set()
    unsigned int             lowSrcFreq;        // [30,90], default 35, dap_cpdp_virtual_bass_src_freqs_set()
    unsigned int             highSrcFreq;       // [90,270], default 160, dap_cpdp_virtual_bass_src_freqs_set()
    signed int               overallGain;       // [-480,0,4], default 0, dap_cpdp_virtual_bass_overall_gain_set()
    signed int               slopeGain;         // [-3,0], default 0, dap_cpdp_virtual_bass_slope_gain_set()
    DAP_VIRTUALBASS_BANDS_T  stSubGains;        // dap_cpdp_virtual_bass_subgains_set()
    unsigned int             lowMixedFreq;      // [0,375], default 94, dap_cpdp_virtual_bass_mix_freqs_set()
    unsigned int             highMixedFreq;     // [281,938], default 469, dap_cpdp_virtual_bass_mix_freqs_set()
} DapSetVirtualBass;

/**
 * Set Media Intelligence command를 정의한 구조체.
*/
typedef struct _DapSetMediaIntelligence
{
    signed int      bIsEnable;                              // disable 0, enable !0, It cannot be changed after initialization.
    signed int      bIsMiIntelligentEqSteeringEnable;       // disable 0, enable !0, default 0, dap_cpdp_mi2ieq_steering_enable_set()
    signed int      bIsMiVolumeLevelerSteeringEnable;       // disable 0, enable !0, default 0, dap_cpdp_mi2dv_leveler_steering_enable_set()
    signed int      bIsMiDialogEnhancerSteeringEnable;      // disable 0, enable !0, default 0, dap_cpdp_mi2dialog_enhancer_steering_enable_set()
    signed int      bIsMiSurroundCompressorSteeringEnable;  // disable 0, enable !0, default 0, dap_cpdp_mi2surround_compressor_steering_enable_set()
    // DapSetIntelligentEqualizer  stIntelligenceEqualizer;
    // DapSetVolumeLeveler         stVolumeLeveler;
    // DapSetDialogEnhancer        stDialogEnhancer;
    // DapSetSurroundCompressor    stSurroundCompressor;
} DapSetMediaIntelligence;

/**
 * Set System Param command를 정의한 구조체.
*/
typedef struct _DapSetSysParam
{
    DapSetDialogEnhancer            stDialogEnhancer;
    DapSetVolumeLeveler             stVolumeLeveler;
    DapSetVolumeModeler             stVolumeModeler;
    DapSetVolumeMaximizer           stVolumeMaximizer;
    DapSetAudioOptimizer            stAudioOptimizer;
    DapSetProcessOptimizer          stProcessOptimizer;
    DapSetSurroundDecoder           stSurroundDecoder;
    DapSetSurroundCompressor        stSurroundCompressor;
    DapSetSpeakerVirtualizer        stSpeakerVirtualizer;
    DapSetIntelligentEqualizer      stIntelligentEqualizer;
    DapSetMediaIntelligence         stMediaIntelligence;
    DapSetGraphicEqualizer          stGraphicEqualizer;
    DapSetPerceptualHeightFilter    stPerceptualHeightFilter;
    DapSetBassEnhancer              stBassEnhancer;
    DapSetBassExtraction            stBassExtraction;
    DapSetAudioRegulator            stAudioRegulator;
    DapSetVirtualBass               stVirtualBass;
} DapSetSysParam;

/**
 * Set Enabled Mode command를 정의한 구조체.
*/
typedef struct _DapSetEnabledMode
{
    unsigned int enabledModeFlag;  // 32bit flag for enabled mode
} DapSetEnabledMode;

#endif // #ifndef __MODULE_CMD_DAPV2_H__
