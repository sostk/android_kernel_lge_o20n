
#ifndef __AUD_COMMON_IPC_REG_OFFS_H_
#define __AUD_COMMON_IPC_REG_OFFS_H_


/*
 * Memory Configuration Register
 */
#define AUD_IPCOFFS_MEM_SHARE_BASE                (0x000)    /* Shared memory base addr*/
#define AUD_IPCOFFS_MEM_DSP0_BASE                 (0x004)    /* DSP0 base address*/
#define AUD_IPCOFFS_MEM_DSP1_BASE                 (0x008)    /* DSP1 base address*/
#define AUD_IPCOFFS_MEM_IPC_A2P_BASE              (0x00c)    /* Base address of the IPC from ARM to Present DSP*/
#define AUD_IPCOFFS_MEM_IPC_A2P_SIZE              (0x010)    /* Size of the IPC from ARM to Present DSP*/
#define AUD_IPCOFFS_MEM_IPC_P2A_BASE              (0x014)    /* Base address of the IPC from Present DSP to ARM*/
#define AUD_IPCOFFS_MEM_IPC_P2A_SIZE              (0x018)    /* Size of the IPC from Present DSP to ARM*/
#define AUD_IPCOFFS_MEM_IPC_A2D_BASE              (0x01c)    /* Base address of the IPC from ARM to Decoding DSP*/
#define AUD_IPCOFFS_MEM_IPC_A2D_SIZE              (0x020)    /* Size of the IPC from ARM to Decoding DSP*/
#define AUD_IPCOFFS_MEM_IPC_D2A_BASE              (0x024)    /* Base address of the IPC from Decoding DSP to ARM*/
#define AUD_IPCOFFS_MEM_IPC_D2A_SIZE              (0x028)    /* Size of the IPC from Decoding DSP to ARM*/
#define AUD_IPCOFFS_MEM_IPC_D2P_BASE              (0x02c)    /* Base address of the IPC from Decoding DSP to Present DSP*/
#define AUD_IPCOFFS_MEM_IPC_D2P_SIZE              (0x030)    /* Size of the IPC from Decoding DSP to Present DSP*/
#define AUD_IPCOFFS_MEM_IPC_P2D_BASE              (0x034)    /* Base address of the IPC from Present DSP to Decoding DSP*/
#define AUD_IPCOFFS_MEM_IPC_P2D_SIZE              (0x038)    /* Size of the IPC from Present DSP to Decoding DSP*/
#define AUD_IPCOFFS_MEM_IPC_DBGP_BASE             (0x03c)    /* Base address of the IPC used for Present DSP debug msg*/
#define AUD_IPCOFFS_MEM_IPC_DBGP_SIZE             (0x040)    /* Size of the IPC used for Present DSP debug msg*/
#define AUD_IPCOFFS_MEM_IPC_DBGD_BASE             (0x044)    /* Base address of the IPC used for Decoding DSP debug msg*/
#define AUD_IPCOFFS_MEM_IPC_DBGD_SIZE             (0x048)    /* Size of the IPC used for Decoding DSP debug msg*/
#define AUD_IPCOFFS_MEM_SE_PARAM_BASE             (0x04c)    /* Base address of Sound Engine Parameter table*/
#define AUD_IPCOFFS_MEM_SE_PARAM_SIZE             (0x050)    /* Size of Sound Engine Parameter table*/
#define AUD_IPCOFFS_DSP0_IRAM_START               (0x054)    /* Start Address for IRAM images of DSP0*/
#define AUD_IPCOFFS_DSP0_IRAM_SIZE                (0x058)    /* Size for IRAM images of DSP1*/
#define AUD_IPCOFFS_DSP1_IRAM_START               (0x05c)    /* Start Address for IRAM images of DSP0*/
#define AUD_IPCOFFS_DSP1_IRAM_SIZE                (0x060)    /* Size for IRAM images of DSP1*/
#define AUD_IPCOFFS_DSP_CMD_DDR_START             (0x064)    /* Start Address for CMD DDR of DSP*/
#define AUD_IPCOFFS_DSP_CMD_DDR_SIZE              (0x068)    /* Size for CMD DDR of DSP*/
#define AUD_IPCOFFS__NOT_DEF_00                   (0x06c)    /* reserved*/



/*
 * Communication Register
 */
#define AUD_IPCOFFS_IPC_A2P_RPTR                  (0x070)    /* Read pointer of the IPC from ARM to Present DSP*/
#define AUD_IPCOFFS_IPC_A2P_WPTR                  (0x074)    /* Write pointer of the IPC from ARM to Present DSP*/
#define AUD_IPCOFFS_IPC_P2A_RPTR                  (0x078)    /* Read pointer of the IPC from Present DSP to ARM*/
#define AUD_IPCOFFS_IPC_P2A_WPTR                  (0x07c)    /* Write pointer of the IPC from Present DSP to ARM*/
#define AUD_IPCOFFS_IPC_A2D_RPTR                  (0x080)    /* Read pointer of the IPC from ARM to Decoding DSP*/
#define AUD_IPCOFFS_IPC_A2D_WPTR                  (0x084)    /* Write pointer of the IPC from ARM to Decoding DSP*/
#define AUD_IPCOFFS_IPC_D2A_RPTR                  (0x088)    /* Read pointer of the IPC from Decoding DSP to ARM*/
#define AUD_IPCOFFS_IPC_D2A_WPTR                  (0x08c)    /* Write pointer of the IPC from Decoding DSP to ARM*/
#define AUD_IPCOFFS_IPC_D2P_RPTR                  (0x090)    /* Read pointer of the IPC from Decoding DSP to Present DSP*/
#define AUD_IPCOFFS_IPC_D2P_WPTR                  (0x094)    /* Write pointer of the IPC from Decoding DSP to Present DSP*/
#define AUD_IPCOFFS_IPC_P2D_RPTR                  (0x098)    /* Read pointer of the IPC from Present DSP to Decoding DSP*/
#define AUD_IPCOFFS_IPC_P2D_WPTR                  (0x09c)    /* Write pointer of the IPC from Present DSP to Decoding DSP*/
#define AUD_IPCOFFS_IPC_DBGP_RPTR                 (0x0a0)    /* Read pointer of the IPC used for Present DSP debug msg*/
#define AUD_IPCOFFS_IPC_DBGP_WPTR                 (0x0a4)    /* Write pointer of the IPC used for Present DSP debug msg*/
#define AUD_IPCOFFS_IPC_DBGD_RPTR                 (0x0a8)    /* Read pointer of the IPC used for Decoding DSP debug msg*/
#define AUD_IPCOFFS_IPC_DBGD_WPTR                 (0x0ac)    /* Write pointer of the IPC used for Decoding DSP debug msg*/
#define AUD_IPCOFFS__NOT_DEF_01                   (0x0b0)    /* reserved*/
#define AUD_IPCOFFS__NOT_DEF_02                   (0x0b4)    /* reserved*/
#define AUD_IPCOFFS__NOT_DEF_03                   (0x0b8)    /* reserved*/
#define AUD_IPCOFFS__NOT_DEF_04                   (0x0bc)    /* reserved*/



/*
 * Inter Buffer Status Register
 */
#define AUD_IPCOFFS_BUF_MPB0_WO                   (0x0c0)    /* MPB0 write offset register
                                                    Type Name : AUD_BUF_OFFSET_REG_T
                                                    [ 0:27] offset               Offset
                                                    [28:31] chk_bit              Check bit. Shoud be 0x1A*/
#define AUD_IPCOFFS_BUF_MPB0_RO                   (0x0c4)    /* MPB0 read offset register
                                                    Type Name : AUD_BUF_OFFSET_REG_T
                                                    [ 0:27] offset               Offset
                                                    [28:31] chk_bit              Check bit. Shoud be 0x1A*/
#define AUD_IPCOFFS_BUF_MPB0_WI                   (0x0c8)    /* MPB0 write index register
                                                    Type Name : AUD_BUF_INDEX_REG_T
                                                    [ 0:26] index                1-based index
                                                    [   27] is_allocated         A flag determining whether index is allocated.
                                                                                 Only the write index is valid and should be concerned.
                                                    [28:31] chk_bit              Check bit. Shoud be 0x1A*/
#define AUD_IPCOFFS_BUF_MPB0_RI                   (0x0cc)    /* MPB0 read index register
                                                    Type Name : AUD_BUF_INDEX_REG_T
                                                    [ 0:26] index                1-based index
                                                    [   27] is_allocated         A flag determining whether index is allocated.
                                                                                 Only the write index is valid and should be concerned.
                                                    [28:31] chk_bit              Check bit. Shoud be 0x1A*/
#define AUD_IPCOFFS_BUF_MPB1_WO                   (0x0d0)    /* MPB1 write offset register
                                                    Type Name : AUD_BUF_OFFSET_REG_T
                                                    [ 0:27] offset               Offset
                                                    [28:31] chk_bit              Check bit. Shoud be 0x1A*/
#define AUD_IPCOFFS_BUF_MPB1_RO                   (0x0d4)    /* MPB1 read offset register
                                                    Type Name : AUD_BUF_OFFSET_REG_T
                                                    [ 0:27] offset               Offset
                                                    [28:31] chk_bit              Check bit. Shoud be 0x1A*/
#define AUD_IPCOFFS_BUF_MPB1_WI                   (0x0d8)    /* MPB1 write index register
                                                    Type Name : AUD_BUF_INDEX_REG_T
                                                    [ 0:26] index                1-based index
                                                    [   27] is_allocated         A flag determining whether index is allocated.
                                                                                 Only the write index is valid and should be concerned.
                                                    [28:31] chk_bit              Check bit. Shoud be 0x1A*/
#define AUD_IPCOFFS_BUF_MPB1_RI                   (0x0dc)    /* MPB1 read index register
                                                    Type Name : AUD_BUF_INDEX_REG_T
                                                    [ 0:26] index                1-based index
                                                    [   27] is_allocated         A flag determining whether index is allocated.
                                                                                 Only the write index is valid and should be concerned.
                                                    [28:31] chk_bit              Check bit. Shoud be 0x1A*/
#define AUD_IPCOFFS_BUF_MPB2_WO                   (0x0e0)    /* MPB2 write offset register
                                                    Type Name : AUD_BUF_OFFSET_REG_T
                                                    [ 0:27] offset               Offset
                                                    [28:31] chk_bit              Check bit. Shoud be 0x1A*/
#define AUD_IPCOFFS_BUF_MPB2_RO                   (0x0e4)    /* MPB2 read offset register
                                                    Type Name : AUD_BUF_OFFSET_REG_T
                                                    [ 0:27] offset               Offset
                                                    [28:31] chk_bit              Check bit. Shoud be 0x1A*/
#define AUD_IPCOFFS_BUF_MPB2_WI                   (0x0e8)    /* MPB2 write index register
                                                    Type Name : AUD_BUF_INDEX_REG_T
                                                    [ 0:26] index                1-based index
                                                    [   27] is_allocated         A flag determining whether index is allocated.
                                                                                 Only the write index is valid and should be concerned.
                                                    [28:31] chk_bit              Check bit. Shoud be 0x1A*/
#define AUD_IPCOFFS_BUF_MPB2_RI                   (0x0ec)    /* MPB2 read index register
                                                    Type Name : AUD_BUF_INDEX_REG_T
                                                    [ 0:26] index                1-based index
                                                    [   27] is_allocated         A flag determining whether index is allocated.
                                                                                 Only the write index is valid and should be concerned.
                                                    [28:31] chk_bit              Check bit. Shoud be 0x1A*/
#define AUD_IPCOFFS_BUF_MPB3_WO                   (0x0f0)    /* MPB3 write offset register
                                                    Type Name : AUD_BUF_OFFSET_REG_T
                                                    [ 0:27] offset               Offset
                                                    [28:31] chk_bit              Check bit. Shoud be 0x1A*/
#define AUD_IPCOFFS_BUF_MPB3_RO                   (0x0f4)    /* MPB3 read offset register
                                                    Type Name : AUD_BUF_OFFSET_REG_T
                                                    [ 0:27] offset               Offset
                                                    [28:31] chk_bit              Check bit. Shoud be 0x1A*/
#define AUD_IPCOFFS_BUF_MPB3_WI                   (0x0f8)    /* MPB3 write index register
                                                    Type Name : AUD_BUF_INDEX_REG_T
                                                    [ 0:26] index                1-based index
                                                    [   27] is_allocated         A flag determining whether index is allocated.
                                                                                 Only the write index is valid and should be concerned.
                                                    [28:31] chk_bit              Check bit. Shoud be 0x1A*/
#define AUD_IPCOFFS_BUF_MPB3_RI                   (0x0fc)    /* MPB3 read index register
                                                    Type Name : AUD_BUF_INDEX_REG_T
                                                    [ 0:26] index                1-based index
                                                    [   27] is_allocated         A flag determining whether index is allocated.
                                                                                 Only the write index is valid and should be concerned.
                                                    [28:31] chk_bit              Check bit. Shoud be 0x1A*/
#define AUD_IPCOFFS_BUF_SYS_SINK2_WO              (0x100)    /* System sink 2 Buffer write offset register
                                                    Type Name : AUD_BUF_OFFSET_REG_T
                                                    [ 0:27] offset               Offset
                                                    [28:31] chk_bit              Check bit. Shoud be 0x1A*/
#define AUD_IPCOFFS_BUF_SYS_SINK2_RO              (0x104)    /* System sink 2 Buffer read offset register
                                                    Type Name : AUD_BUF_OFFSET_REG_T
                                                    [ 0:27] offset               Offset
                                                    [28:31] chk_bit              Check bit. Shoud be 0x1A*/
#define AUD_IPCOFFS_BUF_SYS_SINK2_WI              (0x108)    /* System sink 2 Buffer write index register
                                                    Type Name : AUD_BUF_INDEX_REG_T
                                                    [ 0:26] index                1-based index
                                                    [   27] is_allocated         A flag determining whether index is allocated.
                                                                                 Only the write index is valid and should be concerned.
                                                    [28:31] chk_bit              Check bit. Shoud be 0x1A*/
#define AUD_IPCOFFS_BUF_SYS_SINK2_RI              (0x10c)    /* System sink 2 Buffer read index register
                                                    Type Name : AUD_BUF_INDEX_REG_T
                                                    [ 0:26] index                1-based index
                                                    [   27] is_allocated         A flag determining whether index is allocated.
                                                                                 Only the write index is valid and should be concerned.
                                                    [28:31] chk_bit              Check bit. Shoud be 0x1A*/
#define AUD_IPCOFFS_BUF_SYS_SINK3_WO              (0x110)    /* System sink 3 Buffer write offset register
                                                    Type Name : AUD_BUF_OFFSET_REG_T
                                                    [ 0:27] offset               Offset
                                                    [28:31] chk_bit              Check bit. Shoud be 0x1A*/
#define AUD_IPCOFFS_BUF_SYS_SINK3_RO              (0x114)    /* System sink 3 Buffer read offset register
                                                    Type Name : AUD_BUF_OFFSET_REG_T
                                                    [ 0:27] offset               Offset
                                                    [28:31] chk_bit              Check bit. Shoud be 0x1A*/
#define AUD_IPCOFFS_BUF_SYS_SINK3_WI              (0x118)    /* System sink 3 Buffer write index register
                                                    Type Name : AUD_BUF_INDEX_REG_T
                                                    [ 0:26] index                1-based index
                                                    [   27] is_allocated         A flag determining whether index is allocated.
                                                                                 Only the write index is valid and should be concerned.
                                                    [28:31] chk_bit              Check bit. Shoud be 0x1A*/
#define AUD_IPCOFFS_BUF_SYS_SINK3_RI              (0x11c)    /* System sink 3 Buffer read index register
                                                    Type Name : AUD_BUF_INDEX_REG_T
                                                    [ 0:26] index                1-based index
                                                    [   27] is_allocated         A flag determining whether index is allocated.
                                                                                 Only the write index is valid and should be concerned.
                                                    [28:31] chk_bit              Check bit. Shoud be 0x1A*/
#define AUD_IPCOFFS_BUF_SYS_SINK4_WO              (0x120)    /* System sink 4 Buffer write offset register
                                                    Type Name : AUD_BUF_OFFSET_REG_T
                                                    [ 0:27] offset               Offset
                                                    [28:31] chk_bit              Check bit. Shoud be 0x1A*/
#define AUD_IPCOFFS_BUF_SYS_SINK4_RO              (0x124)    /* System sink 4 Buffer read offset register
                                                    Type Name : AUD_BUF_OFFSET_REG_T
                                                    [ 0:27] offset               Offset
                                                    [28:31] chk_bit              Check bit. Shoud be 0x1A*/
#define AUD_IPCOFFS_BUF_SYS_SINK4_WI              (0x128)    /* System sink 4 Buffer write index register
                                                    Type Name : AUD_BUF_INDEX_REG_T
                                                    [ 0:26] index                1-based index
                                                    [   27] is_allocated         A flag determining whether index is allocated.
                                                                                 Only the write index is valid and should be concerned.
                                                    [28:31] chk_bit              Check bit. Shoud be 0x1A*/
#define AUD_IPCOFFS_BUF_SYS_SINK4_RI              (0x12c)    /* System sink 4 Buffer read index register
                                                    Type Name : AUD_BUF_INDEX_REG_T
                                                    [ 0:26] index                1-based index
                                                    [   27] is_allocated         A flag determining whether index is allocated.
                                                                                 Only the write index is valid and should be concerned.
                                                    [28:31] chk_bit              Check bit. Shoud be 0x1A*/
#define AUD_IPCOFFS_BUF_REVERSE_WO                (0x130)    /* DSP1 to DSP0 Buffer write offset register
                                                    Type Name : AUD_BUF_OFFSET_REG_T
                                                    [ 0:27] offset               Offset
                                                    [28:31] chk_bit              Check bit. Shoud be 0x1A*/
#define AUD_IPCOFFS_BUF_REVERSE_RO                (0x134)    /* DSP1 to DSP0 Buffer read offset register
                                                    Type Name : AUD_BUF_OFFSET_REG_T
                                                    [ 0:27] offset               Offset
                                                    [28:31] chk_bit              Check bit. Shoud be 0x1A*/
#define AUD_IPCOFFS_BUF_REVERSE_WI                (0x138)    /* DSP1 to DSP0 Buffer write index register
                                                    Type Name : AUD_BUF_INDEX_REG_T
                                                    [ 0:26] index                1-based index
                                                    [   27] is_allocated         A flag determining whether index is allocated.
                                                                                 Only the write index is valid and should be concerned.
                                                    [28:31] chk_bit              Check bit. Shoud be 0x1A*/
#define AUD_IPCOFFS_BUF_REVERSE_RI                (0x13c)    /* DSP1 to DSP0 Buffer read index register
                                                    Type Name : AUD_BUF_INDEX_REG_T
                                                    [ 0:26] index                1-based index
                                                    [   27] is_allocated         A flag determining whether index is allocated.
                                                                                 Only the write index is valid and should be concerned.
                                                    [28:31] chk_bit              Check bit. Shoud be 0x1A*/
#define AUD_IPCOFFS__NOT_DEF_05                   (0x140)    /* reserved*/
#define AUD_IPCOFFS__NOT_DEF_06                   (0x144)    /* reserved*/
#define AUD_IPCOFFS__NOT_DEF_07                   (0x148)    /* reserved*/
#define AUD_IPCOFFS__NOT_DEF_08                   (0x14c)    /* reserved*/
#define AUD_IPCOFFS__NOT_DEF_09                   (0x150)    /* reserved*/
#define AUD_IPCOFFS__NOT_DEF_0A                   (0x154)    /* reserved*/
#define AUD_IPCOFFS__NOT_DEF_0B                   (0x158)    /* reserved*/
#define AUD_IPCOFFS__NOT_DEF_0C                   (0x15c)    /* reserved*/



/*
 * LG AAD Register
 */
#define AUD_IPCOFFS_AAD_AGC1                      (0x160)    /*
                                                    Type Name : AUD_AAD_AGC1_T
                                                    [ 0:4 ] agc_feedback         ReadOut value of AGC.
                                                    [ 5:7 ] reserved_0           reserved field(not assigned field)
                                                    [ 8:15] manual_gain          Overwritten Gain.
                                                                                 15   ; Select Manual Write Mode When '1'
                                                                                 12:8 ; Write Data
                                                    [   16] auto_freeze          1 ; Checks AGCfeedback & controls it between 0 ~ 1F
                                                    [17:23] reserved_1           reserved field(not assigned field)
                                                    [   24] agc_enable           0 ; Disabled
                                                                                 1 ; Enabled
                                                    [25:31] reserved             reserved*/
#define AUD_IPCOFFS_AAD_AGC2                      (0x164)    /*
                                                    Type Name : AUD_AAD_AGC2_T
                                                    [ 0:9 ] peak_sif             Readout instant SIF Magnitude
                                                    [10:15] reserved_0           reserved field(not assigned field)
                                                    [16:24] target_mag           Target Magnitude of incomming SIF between 0 to 0x1FF. Unsigned.
                                                    [25:31] reserved             reserved*/
#define AUD_IPCOFFS__NOT_DEF_0D                   (0x168)    /* reserved*/
#define AUD_IPCOFFS__NOT_DEF_0E                   (0x16c)    /* reserved*/
#define AUD_IPCOFFS_AAD_BAND_INFO                 (0x170)    /*
                                                    Type Name : AUD_AAD_BAND_INFO_T
                                                    [ 0:3 ] stereo_search_result 0 ; BG A2
                                                                                 1 ; BG FM-Mono/NICAM
                                                                                 4 ; DK1 FM-Stereo
                                                                                 5 ; DK2 FM-Stereo
                                                                                 6 ; DK3 FM-Stereo
                                                                                 7 ; DK  FM-Mono/NICAM
                                                                                 15; Unknown
                                                    [ 4:31] reserved             reserved*/
#define AUD_IPCOFFS_AAD_SYS_INFO                  (0x174)    /*
                                                    Type Name : AUD_AAD_SYS_INFO_T
                                                    [ 0:3 ] sif_system           0 ; BG A2
                                                                                 1 ; BG FM-Mono/NICAM
                                                                                 2 ; L  AM-Mono/NICAM
                                                                                 3 ; I  FM-Mono/NICAM
                                                                                 4 ; DK1 FM-Stereo
                                                                                 5 ; DK2 FM-Stereo
                                                                                 6 ; DK3 FM-Stereo
                                                                                 7 ; DK  FM-Mono/NICAM
                                                                                 8 ; MN  A2
                                                                                 10; MN  BTSC
                                                                                 15; Unknown
                                                    [ 4:31] reserved             reserved*/
#define AUD_IPCOFFS_AAD_STATUS                    (0x178)    /*
                                                    Type Name : AUD_AAD_STATUS_T
                                                    [    0] car1_good            1 ; When either of AMNoise or CNR1 is good.
                                                                                 0 ; Bad
                                                    [    1] car2_good            1 ; When either of CNR2 or SAP is valid.
                                                                                 0 ; Bad
                                                    [    2] sound_status         1 ; Good
                                                                                 0 ; Bad
                                                    [    3] sound_car            0 ; Analog
                                                                                 1 ; Digital ( NICAM )
                                                    [    4] stereo               1 ; Stereo for A2 ID, BTSC Pilot and NICAM
                                                    [    5] nicam                1 ; NICAM signal is detected
                                                    [    6] bisap                1 ; Bilingual(A2, NICAM) or SAP(BTSC)
                                                    [    7] band_detect_enable   1 ; Band detect complete
                                                    [ 8:31] reserved             reserved*/
#define AUD_IPCOFFS__NOT_DEF_0F                   (0x17c)    /* reserved*/
#define AUD_IPCOFFS__NOT_DEF_10                   (0x180)    /* reserved*/
#define AUD_IPCOFFS__NOT_DEF_11                   (0x184)    /* reserved*/
#define AUD_IPCOFFS__NOT_DEF_12                   (0x188)    /* reserved*/
#define AUD_IPCOFFS__NOT_DEF_13                   (0x18c)    /* reserved*/
#define AUD_IPCOFFS__NOT_DEF_14                   (0x190)    /* reserved*/
#define AUD_IPCOFFS_AAD_C1_MAG_CNR                (0x194)    /*
                                                    Type Name : AUD_AAD_C1_MAG_CNR_T
                                                    [ 0:15] car1_cnr             DB scale
                                                                                 0x4000 : 48
                                                                                 0x2000 : 42
                                                                                 0x1000 : 36
                                                                                  0x800 : 30
                                                                                  0x400 : 24
                                                                                  0x200 : 18
                                                                                  0x100 : 12
                                                                                   0x80 :  6
                                                                                   0x40 :  0
                                                                                   0x20 : -6
                                                                                   0x10 : -12
                                                                                   0x08 : -18
                                                    [16:31] car1_mag             Magnitude of carrier1*/
#define AUD_IPCOFFS__NOT_DEF_15                   (0x198)    /* reserved*/
#define AUD_IPCOFFS_AAD_C1_NOISE_AM_NOISE         (0x19c)    /*
                                                    Type Name : AUD_AAD_C1_NOISE_AM_NOISE_T
                                                    [ 0:15] car1_am_noise        Carrier1AMPhaseNoise
                                                    [16:31] car1_noise           Noise magnitude of carrier1*/
#define AUD_IPCOFFS__NOT_DEF_16                   (0x1a0)    /* reserved*/
#define AUD_IPCOFFS_AAD_C2_MAG_CNR                (0x1a4)    /*
                                                    Type Name : AUD_AAD_C2_MAG_CNR_T
                                                    [ 0:15] car2_cnr             DB scale
                                                                                 0x4000 : 48
                                                                                 0x2000 : 42
                                                                                 0x1000 : 36
                                                                                  0x800 : 30
                                                                                  0x400 : 24
                                                                                  0x200 : 18
                                                                                  0x100 : 12
                                                                                   0x80 :  6
                                                                                   0x40 :  0
                                                                                   0x20 : -6
                                                                                   0x10 : -12
                                                                                   0x08 : -18
                                                    [16:31] car2_mag             Magnitude of carrier2*/
#define AUD_IPCOFFS__NOT_DEF_17                   (0x1a8)    /* reserved*/
#define AUD_IPCOFFS_AAD_C2_NOISE_DQPSK_NOISE      (0x1ac)    /*
                                                    Type Name : AUD_AAD_C2_NOISE_DQPSK_NOISE_T
                                                    [ 0:15] dqpsk_noise          dqpsk noise
                                                    [16:31] car2_noise           Noise magnitude of carrier2*/
#define AUD_IPCOFFS_AAD_SAP_MAG_NOISE             (0x1b0)    /*
                                                    Type Name : AUD_AAD_SAP_MAG_NOISE_T
                                                    [ 0:15] sap_noise            SAP noise
                                                    [16:31] sap_mag              SAP magnitude*/
#define AUD_IPCOFFS_AAD_NICAM_INFO                (0x1b4)    /*
                                                    Type Name : AUD_AAD_NICAM_INFO_T
                                                    [    0] frame_flag           Frame flag bit. Consecutive eight '1' indicates start of a frame.
                                                    [ 1:2 ] nicam_mode           0 ; Stereo
                                                                                 1 ; One Mono and One Data channel
                                                                                 2 ; Bilingual
                                                                                 3 ; Single data channel
                                                    [    3] reserved_0           reserved field(not assigned field)
                                                    [    4] ad_same              Analog == Digital same contents
                                                    [    5] frame_sync_lock      NICAM Decoder is on SyncLock state
                                                    [    6] sync_searchng        NICAM Decoder is searching for Sync
                                                    [ 7:15] reserved_1           reserved field(not assigned field)
                                                    [16:31] nicam_error_rate     NICAM Error rate*/
#define AUD_IPCOFFS_AAD_PLL_INFO                  (0x1b8)    /*
                                                    Type Name : AUD_AAD_PLL_INFO_T
                                                    [ 0:7 ] pilot_mag            Average Magnitude of Pilot
                                                    [ 8:15] id_bi_mag            Average Magnitude of A2 bilingual ID
                                                    [16:23] id_st_mag            Average Magnitude of A2 Stereo ID
                                                    [24:31] reserved             reserved*/
#define AUD_IPCOFFS_AAD_OUT_CONT                  (0x1bc)    /*
                                                    Type Name : AUD_AAD_OUT_CONT_T
                                                    [ 0:3 ] a2_output_result     this register shows channel mode when auto sound mode is enabled.
                                                                                 0 ; Mono
                                                                                 1 ; Stereo
                                                                                 2 ; A(for Bilingual Main)
                                                                                 3 ; B(for Bilingual Sub)
                                                                                 4 ; A+B(for Bilingual Main+Sub/2)
                                                    [ 4:7 ] btsc_output_result   this register shows channel mode when auto sound mode is enabled.
                                                                                 0 ; Mono
                                                                                 1 ; Stereo
                                                                                 2 ; SAP
                                                    [ 8:11] nicam_output_result  this register shows channel mode when auto sound mode is enabled.
                                                                                 0 ; AM/FM-Mono
                                                                                 1 ; Nicam - Mono
                                                                                 2 ; Nicam - Stereo
                                                                                 3 ; Nicam - A(for Bilingual Main)
                                                                                 4 ; Nicam - B(for Bilingual Sub)
                                                                                 5 ; Nicam - A+B(for Bilingual Main+Sub/2)"
                                                    [12:31] reserved             reserved*/
#define AUD_IPCOFFS_DEC00_CLOCK_BASE_TIME         (0x1c0)    /* Decoder0 clock base time for Audio Master Mode*/
#define AUD_IPCOFFS_DEC00_STREAM_BASE_TIME        (0x1c4)    /* Decoder0 stream base(time-stamp) time for Audio Master Mode*/
#define AUD_IPCOFFS_DEC01_CLOCK_BASE_TIME         (0x1c8)    /* Decoder1 clock base time for Audio Master Mode*/
#define AUD_IPCOFFS_DEC01_STREAM_BASE_TIME        (0x1cc)    /* Decoder1 stream base(time-stamp) time for Audio Master Mode*/
#define AUD_IPCOFFS_DEC02_CLOCK_BASE_TIME         (0x1d0)    /* Decoder2 clock base time for Audio Master Mode*/
#define AUD_IPCOFFS_DEC02_STREAM_BASE_TIME        (0x1d4)    /* Decoder2 stream base(time-stamp) time for Audio Master Mode*/
#define AUD_IPCOFFS_DEC03_CLOCK_BASE_TIME         (0x1d8)    /* Decoder3 clock base time for Audio Master Mode*/
#define AUD_IPCOFFS_DEC03_STREAM_BASE_TIME        (0x1dc)    /* Decoder3 stream base(time-stamp) time for Audio Master Mode*/
#define AUD_IPCOFFS_FIRST_BASETIME_VALID          (0x1e0)    /* First Basetime Valid Flag for Audio Master Mode*/
#define AUD_IPCOFFS_INPUTCTRL2_EASE_GAIN          (0x1e4)    /* INPUTCTRL2 ease gain*/
#define AUD_IPCOFFS_INPUTCTRL3_EASE_GAIN          (0x1e8)    /* INPUTCTRL3 ease gain*/
#define AUD_IPCOFFS_LIP2_STATE                    (0x1ec)    /* LIP2 lipsync status
                                                    Type Name : AUD_LIP2_STATE_T
                                                    [ 0:7 ] skip                 LIP2 skip count
                                                    [ 8:15] repeat               LIP2 repeat count
                                                    [16:23] discontinuity        LIP2 discountinuity count
                                                    [24:31] free_run             LIP2 free_run count*/
#define AUD_IPCOFFS_LIP3_STATE                    (0x1f0)    /* LIP3 lipsync status
                                                    Type Name : AUD_LIP3_STATE_T
                                                    [ 0:7 ] skip                 LIP3 skip count
                                                    [ 8:15] repeat               LIP3 repeat count
                                                    [16:23] discontinuity        LIP3 discountinuity count
                                                    [24:31] free_run             LIP3 free_run count*/
#define AUD_IPCOFFS_LIP12_STATE                   (0x1f4)    /* LIP12 lipsync status
                                                    Type Name : AUD_LIP12_STATE_T
                                                    [ 0:7 ] skip                 LIP12 skip count
                                                    [ 8:15] repeat               LIP12 repeat count
                                                    [16:23] discontinuity        LIP12 discountinuity count
                                                    [24:31] free_run             LIP12 free_run count*/
#define AUD_IPCOFFS_LIP13_STATE                   (0x1f8)    /* LIP13 lipsync status
                                                    Type Name : AUD_LIP13_STATE_T
                                                    [ 0:7 ] skip                 LIP13 skip count
                                                    [ 8:15] repeat               LIP13 repeat count
                                                    [16:23] discontinuity        LIP13 discountinuity count
                                                    [24:31] free_run             LIP13 free_run count*/
#define AUD_IPCOFFS_PRESENTED_PTS_LIP2            (0x1fc)    /* presented pts at lip2*/
#define AUD_IPCOFFS_PRESENTED_PTS_LIP3            (0x200)    /* presented pts at lip3*/
#define AUD_IPCOFFS__NOT_DEF_29                   (0x204)    /* reserved*/
#define AUD_IPCOFFS__NOT_DEF_2A                   (0x208)    /* reserved*/
#define AUD_IPCOFFS__NOT_DEF_2B                   (0x20c)    /* reserved*/
#define AUD_IPCOFFS_REPORTING_MEDIA_TIME          (0x210)    /* represent media time which is used for ic certification*/
#define AUD_IPCOFFS__NOT_DEF_2D                   (0x214)    /* reserved*/
#define AUD_IPCOFFS__NOT_DEF_2E                   (0x218)    /* reserved*/
#define AUD_IPCOFFS__NOT_DEF_2F                   (0x21c)    /* reserved*/
#define AUD_IPCOFFS_IRQ_COMMAND                   (0x220)    /* reserved*/
#define AUD_IPCOFFS__NOT_DEF_31                   (0x224)    /* reserved*/
#define AUD_IPCOFFS__NOT_DEF_32                   (0x228)    /* reserved*/
#define AUD_IPCOFFS__NOT_DEF_33                   (0x22c)    /* reserved*/
#define AUD_IPCOFFS__NOT_DEF_34                   (0x230)    /* reserved*/
#define AUD_IPCOFFS__NOT_DEF_35                   (0x234)    /* reserved*/
#define AUD_IPCOFFS__NOT_DEF_36                   (0x238)    /* reserved*/
#define AUD_IPCOFFS__NOT_DEF_37                   (0x23c)    /* reserved*/
#define AUD_IPCOFFS_PCMSUB_IN_CNT                 (0x240)    /* count at pcm sub interrupt*/ // TBD
#define AUD_IPCOFFS_PCMSUB_IN_GSTC                (0x244)    /* count at pcm sub gstc*/ // TBD
#define AUD_IPCOFFS__NOT_DEF_3A                   (0x248)    /* reserved*/
#define AUD_IPCOFFS__NOT_DEF_3B                   (0x24c)    /* reserved*/
#define AUD_IPCOFFS_INPUTCTRL0_EASE_GAIN          (0x250)    /* INPUTCTRL0 ease gain*/
#define AUD_IPCOFFS_INPUTCTRL1_EASE_GAIN          (0x254)    /* INPUTCTRL1 ease gain*/
#define AUD_IPCOFFS_OFF_SCHEDULER                 (0x258)    /* disable scheduler
                                                    Type Name : AUD_OFF_SCHEDULER_T
                                                    [ 0:15] dsp0                 1 is dsp0 scheduler off, 0 is dsp0 scheduler on
                                                    [16:31] dsp1                 1 is dsp1 scheduler off, 0 is dsp1 scheduler on*/
#define AUD_IPCOFFS_LIP0_STATE                    (0x25c)    /* LIP0 lipsync status
                                                    Type Name : AUD_LIP0_STATE_T
                                                    [ 0:7 ] skip                 LIP0 skip count
                                                    [ 8:15] repeat               LIP0 repeat count
                                                    [16:23] discontinuity        LIP0 discountinuity count
                                                    [24:31] free_run             LIP0 free_run count*/
#define AUD_IPCOFFS_LIP1_STATE                    (0x260)    /* LIP1 lipsync status
                                                    Type Name : AUD_LIP1_STATE_T
                                                    [ 0:7 ] skip                 LIP1 skip count
                                                    [ 8:15] repeat               LIP1 repeat count
                                                    [16:23] discontinuity        LIP1 discountinuity count
                                                    [24:31] free_run             LIP1 free_run count*/
#define AUD_IPCOFFS_LIP10_STATE                   (0x264)    /* LIP10 lipsync status
                                                    Type Name : AUD_LIP10_STATE_T
                                                    [ 0:7 ] skip                 LIP10 skip count
                                                    [ 8:15] repeat               LIP10 repeat count
                                                    [16:23] discontinuity        LIP10 discountinuity count
                                                    [24:31] free_run             LIP10 free_run count*/
#define AUD_IPCOFFS_LIP11_STATE                   (0x268)    /* LIP11 lipsync status
                                                    Type Name : AUD_LIP11_STATE_T
                                                    [ 0:7 ] skip                 LIP11 skip count
                                                    [ 8:15] repeat               LIP11 repeat count
                                                    [16:23] discontinuity        LIP11 discountinuity count
                                                    [24:31] free_run             LIP11 free_run count*/
#define AUD_IPCOFFS_DEBUG_DEC_CNT                 (0x26c)    /* interval frame of pts print in dec */
#define AUD_IPCOFFS_MUTE_INFO_OUTCTRL             (0x270)    /*
                                                    Type Name : AUD_MUTE_INFO_OUTCTRL_T
                                                    [    0] spk_out              1 is mute on, 0 is mute off
                                                    [    1] hp_out               1 is mute on, 0 is mute off
                                                    [    2] scart_out            1 is mute on, 0 is mute off
                                                    [    3] spdif_pcm_out        1 is mute on, 0 is mute off
                                                    [    4] spdif_es_out         1 is mute on, 0 is mute off
                                                    [ 5:31] reserved             reserved*/
#define AUD_IPCOFFS_PRESENTED_PTS_LIP0            (0x274)    /* presented pts at lip0*/
#define AUD_IPCOFFS_PRESENTED_PTS_LIP1            (0x278)    /* presented pts at lip1*/
#define AUD_IPCOFFS_TPM_BUFSIZE                   (0x27c)    /*
                                                    Type Name : AUD_TPM_BUFSIZE_T
                                                    [ 0:15] free_size            tmp_free_size >> 8
                                                    [16:31] max_size             tmp_max_size >> 8*/
#define AUD_IPCOFFS_TPA_BUFSIZE                   (0x280)    /*
                                                    Type Name : AUD_TPA_BUFSIZE_T
                                                    [ 0:15] free_size            tma_free_size >> 8
                                                    [16:31] max_size             tma_max_size >> 8*/
#define AUD_IPCOFFS_ADC_IN_CNT                    (0x284)    /* count at adc interrupt*/
#define AUD_IPCOFFS_ADC_IN_GSTC                   (0x288)    /* count at adc interrupt*/
#define AUD_IPCOFFS_AAD_IN_CNT                    (0x28c)    /* count at aad interrupt*/
#define AUD_IPCOFFS_AAD_IN_GSTC                   (0x290)    /* gstc at aad interrupt*/
#define AUD_IPCOFFS_HDMI0_IN_CNT                  (0x294)    /* count at hdmi0 interrupt*/
#define AUD_IPCOFFS_HDMI0_IN_GSTC                 (0x298)    /* gstc at hdmi0 interrupt*/
#define AUD_IPCOFFS_HDMI1_IN_CNT                  (0x29c)    /* count at hdmi1 interrupt*/
#define AUD_IPCOFFS_HDMI1_IN_GSTC                 (0x2a0)    /* gstc at hdmi1 interrupt*/
#define AUD_IPCOFFS_DBG_DSP0_RESET                (0x2a4)    /* Status register for DSP0 reset counter*/
#define AUD_IPCOFFS_DBG_DSP1_RESET                (0x2a8)    /* Status register for DSP1 reset counter
                                                    Type Name : AUD_DBG_DSP1_RESET_T
                                                    [ 0:15] dsp_reset_count      DSP1 reset counter from KDRV
                                                    [16:23] clock_reset_count    SPK, SPDIF clock reset counter
                                                    [24:31] gstc_number          the number of GSTC that is used in DSP core*/
#define AUD_IPCOFFS_DSP0_GSTC                     (0x2ac)    /* write gstc on dsp0 for check alive */
#define AUD_IPCOFFS_DSP1_GSTC                     (0x2b0)    /* write gstc on dsp1 for check alive*/
#define AUD_IPCOFFS_PCM_FS                        (0x2b4)    /* sampling frequency at pcm interrupt*/ // TBD
#define AUD_IPCOFFS_LEVELMO_L                     (0x2b8)    /* input level monitoring - Left channel*/
#define AUD_IPCOFFS_LEVELMO_R                     (0x2bc)    /* input level monitoring - Right channel*/
#define AUD_IPCOFFS__NOT_DEF_001                  (0x2c0)    /* reserved*/
#define AUD_IPCOFFS__NOT_DEF_002                  (0x2c4)    /* reserved*/
#define AUD_IPCOFFS__NOT_DEF_003                  (0x2c8)    /* reserved*/
#define AUD_IPCOFFS__NOT_DEF_004                  (0x2cc)    /* reserved*/
#define AUD_IPCOFFS__NOT_DEF_005                  (0x2d0)    /* reserved*/
#define AUD_IPCOFFS__NOT_DEF_006                  (0x2d4)    /* reserved*/
#define AUD_IPCOFFS_DSP0_RUNMOD                   (0x2d8)    /* DSP0 Running Module*/ // TBD
#define AUD_IPCOFFS_DSP1_RUNMOD                   (0x2dc)    /* DSP1 Running Module*/ // TBD
#define AUD_IPCOFFS_PCM_IN_CNT                    (0x2e0)    /* count at pcm interrupt*/ // TBD
#define AUD_IPCOFFS_PCM_IN_GSTC                   (0x2e4)    /* count at pcm gstc*/ // TBD
#define AUD_IPCOFFS_VER_CHIP                      (0x2e8)    /* chip type*/



/*
 * Debug Register
 */
#define AUD_IPCOFFS_DBG_PRINT_MASK                (0x2ec)    /* Debug print mask register*/



/*
 * Version Register
 */
#define AUD_IPCOFFS_VER_DSP0_COMMON               (0x2f0)    /* The version of the common layer in DSP0
                                                    Type Name : AUD_VER_REG_T
                                                    [ 0:3 ] ext                  Extended identifier for special usage
                                                    [ 4:11] flag                 Sepcial version flag
                                                    [12:19] fix                  Increased when some bug fixed
                                                    [20:27] minor                Increased when new feature is integrated
                                                    [28:31] major                Increased when the architecture has been changed.*/
#define AUD_IPCOFFS_VER_DSP1_COMMON               (0x2f4)    /* The version of the common layer in DSP1
                                                    Type Name : AUD_VER_REG_T
                                                    [ 0:3 ] ext                  Extended identifier for special usage
                                                    [ 4:11] flag                 Sepcial version flag
                                                    [12:19] fix                  Increased when some bug fixed
                                                    [20:27] minor                Increased when new feature is integrated
                                                    [28:31] major                Increased when the architecture has been changed.*/
#define AUD_IPCOFFS_VER_DSP0                      (0x2f8)    /* The version of the DSP0 F/W
                                                    Type Name : AUD_VER_REG_T
                                                    [ 0:3 ] ext                  Extended identifier for special usage
                                                    [ 4:11] flag                 Sepcial version flag
                                                    [12:19] fix                  Increased when some bug fixed
                                                    [20:27] minor                Increased when new feature is integrated
                                                    [28:31] major                Increased when the architecture has been changed.*/
#define AUD_IPCOFFS_VER_DSP1                      (0x2fc)    /* The version of the DSP1 F/W
                                                    Type Name : AUD_VER_REG_T
                                                    [ 0:3 ] ext                  Extended identifier for special usage
                                                    [ 4:11] flag                 Sepcial version flag
                                                    [12:19] fix                  Increased when some bug fixed
                                                    [20:27] minor                Increased when new feature is integrated
                                                    [28:31] major                Increased when the architecture has been changed.*/

/*
 * Buffer Controller Register
 */
#define AUD_IPCOFFS__NOT_DEF_3C                   (0x300)    /* reserved*/
#define AUD_IPCOFFS__NOT_DEF_3D                   (0x304)    /* reserved*/
#define AUD_IPCOFFS__NOT_DEF_3E                   (0x308)    /* reserved*/
#define AUD_IPCOFFS__NOT_DEF_3F                   (0x30c)    /* reserved*/
#define AUD_IPCOFFS__NOT_DEF_40                   (0x310)    /* reserved*/
#define AUD_IPCOFFS__NOT_DEF_41                   (0x314)    /* reserved*/
#define AUD_IPCOFFS__NOT_DEF_42                   (0x318)    /* reserved*/
#define AUD_IPCOFFS__NOT_DEF_43                   (0x31c)    /* reserved*/
#define AUD_IPCOFFS__NOT_DEF_44                   (0x320)    /* reserved*/
#define AUD_IPCOFFS__NOT_DEF_45                   (0x324)    /* reserved*/
#define AUD_IPCOFFS__NOT_DEF_46                   (0x328)    /* reserved*/
#define AUD_IPCOFFS__NOT_DEF_47                   (0x32c)    /* reserved*/
#define AUD_IPCOFFS__NOT_DEF_48                   (0x330)    /* reserved*/
#define AUD_IPCOFFS__NOT_DEF_49                   (0x334)    /* reserved*/
#define AUD_IPCOFFS__NOT_DEF_4A                   (0x338)    /* reserved*/
#define AUD_IPCOFFS__NOT_DEF_4B                   (0x33c)    /* reserved*/
#define AUD_IPCOFFS__NOT_DEF_4C                   (0x340)    /* reserved*/
#define AUD_IPCOFFS__NOT_DEF_4D                   (0x344)    /* reserved*/
#define AUD_IPCOFFS__NOT_DEF_4E                   (0x348)    /* reserved*/
#define AUD_IPCOFFS__NOT_DEF_4F                   (0x34c)    /* reserved*/
#define AUD_IPCOFFS__NOT_DEF_50                   (0x350)    /* reserved*/
#define AUD_IPCOFFS__NOT_DEF_51                   (0x354)    /* reserved*/
#define AUD_IPCOFFS__NOT_DEF_52                   (0x358)    /* reserved*/
#define AUD_IPCOFFS__NOT_DEF_53                   (0x35c)    /* reserved*/
#define AUD_IPCOFFS__NOT_DEF_54                   (0x360)    /* reserved*/
#define AUD_IPCOFFS__NOT_DEF_55                   (0x364)    /* reserved*/
#define AUD_IPCOFFS__NOT_DEF_56                   (0x368)    /* reserved*/
#define AUD_IPCOFFS__NOT_DEF_57                   (0x36c)    /* reserved*/
#define AUD_IPCOFFS__NOT_DEF_58                   (0x370)    /* reserved*/
#define AUD_IPCOFFS__NOT_DEF_59                   (0x374)    /* reserved*/
#define AUD_IPCOFFS__NOT_DEF_5A                   (0x378)    /* reserved*/
#define AUD_IPCOFFS__NOT_DEF_5B                   (0x37c)    /* reserved*/
#define AUD_IPCOFFS__NOT_DEF_5C                   (0x380)    /* reserved*/
#define AUD_IPCOFFS__NOT_DEF_5D                   (0x384)    /* reserved*/
#define AUD_IPCOFFS__NOT_DEF_5E                   (0x388)    /* reserved*/
#define AUD_IPCOFFS__NOT_DEF_5F                   (0x38c)    /* reserved*/
#define AUD_IPCOFFS__NOT_DEF_60                   (0x390)    /* reserved*/
#define AUD_IPCOFFS__NOT_DEF_61                   (0x394)    /* reserved*/
#define AUD_IPCOFFS__NOT_DEF_62                   (0x398)    /* reserved*/
#define AUD_IPCOFFS__NOT_DEF_63                   (0x39c)    /* reserved*/
#define AUD_IPCOFFS__NOT_DEF_64                   (0x3a0)    /* reserved*/
#define AUD_IPCOFFS__NOT_DEF_65                   (0x3a4)    /* reserved*/
#define AUD_IPCOFFS__NOT_DEF_66                   (0x3a8)    /* reserved*/
#define AUD_IPCOFFS__NOT_DEF_67                   (0x3ac)    /* reserved*/
#define AUD_IPCOFFS__NOT_DEF_68                   (0x3b0)    /* reserved*/
#define AUD_IPCOFFS__NOT_DEF_69                   (0x3b4)    /* reserved*/
#define AUD_IPCOFFS__NOT_DEF_6A                   (0x3b8)    /* reserved*/
#define AUD_IPCOFFS__NOT_DEF_6B                   (0x3bc)    /* reserved*/
#define AUD_IPCOFFS_IPC_AADI0BC_BASE              (0x3c0)    /* Base Address of eARC Buffer Controller*/
#define AUD_IPCOFFS_IPC_AADI0BC_SIZE              (0x3c4)    /* Size of eARC Buffer Controller*/
#define AUD_IPCOFFS_IPC_AADI0BC_AMFL              (0x3c8)    /* Almost empty level of eARC Buffer Controller (used size)*/
#define AUD_IPCOFFS_IPC_AADI0BC_UL                (0x3cc)    /* Unit level of eARC Buffer Controller*/
#define AUD_IPCOFFS_IPC_AADI1BC_BASE              (0x3d0)    /* Base Address of eARC Buffer Controller*/
#define AUD_IPCOFFS_IPC_AADI1BC_SIZE              (0x3d4)    /* Size of eARC Buffer Controller*/
#define AUD_IPCOFFS_IPC_AADI1BC_AMFL              (0x3d8)    /* Almost empty level of eARC Buffer Controller (used size)*/
#define AUD_IPCOFFS_IPC_AADI1BC_UL                (0x3dc)    /* Unit level of eARC Buffer Controller*/
#define AUD_IPCOFFS_IPC_AADI1NBC_BASE             (0x3e0)    /* Base Address of eARC Buffer Controller*/
#define AUD_IPCOFFS_IPC_AADI1NBC_SIZE             (0x3e4)    /* Size of eARC Buffer Controller*/
#define AUD_IPCOFFS_IPC_AADI1NBC_AMFL             (0x3e8)    /* Almost empty level of eARC Buffer Controller (used size)*/
#define AUD_IPCOFFS_IPC_AADI1NBC_UL               (0x3ec)    /* Unit level of eARC Buffer Controller*/
#define AUD_IPCOFFS_IPC_AADI2BC_BASE              (0x3f0)    /* Base Address of eARC Buffer Controller*/
#define AUD_IPCOFFS_IPC_AADI2BC_SIZE              (0x3f4)    /* Size of eARC Buffer Controller*/
#define AUD_IPCOFFS_IPC_AADI2BC_AMFL              (0x3f8)    /* Almost empty level of eARC Buffer Controller (used size)*/
#define AUD_IPCOFFS_IPC_AADI2BC_UL                (0x3fc)    /* Unit level of eARC Buffer Controller*/

#endif

