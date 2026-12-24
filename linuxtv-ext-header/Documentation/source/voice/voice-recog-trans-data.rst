Voice recognition transfer data
===============================

History
--------

.. _s2.kim: s2.kim@lge.com

======= ========== ============ =======
Version Date       Changed by   Comment
======= ========== ============ =======
1.0.1   2019-04-02 s2.kim_      First
1.0.2   2019-12-06 s2.kim_      Update document
1.0.3   2021-06-12 yongwoo.yoo_ Update document
======= ========== ============ =======

Overview
--------

It is the function for Voice recognition(voiceinput) module.

Requirement
^^^^^^^^^^^

Function Implementation
^^^^^^^^^^^^^^^^^^^^^^^

Description
"""""""""""

This function supports to transfer the data between SoC and TV side.

The data is about the far-field voice recognition, such as a voice-model DB
file or an audio data that the user said trigger-word when TV is on
stand-by mode.

Command & parameters
""""""""""""""""""""

.. code-block:: cpp
  :linenos:

  #define VOICE_DEVICE_PATH "/dev/voice0"
  #define VOICE_SET_DATA 0
  #define VOICE_GET_DATA 1
  #define VOICE_SET_MIC_TUNING 2
  #define VOICE_GET_MIC_TUNING 3
  #define VOICE_SET_DFT_MODE   4


  /**
  * The voice_data_type is a mandatory parameter of a voice_trans_data structure.
  * And the others parameter is optional along the 'voice_data_type'.
  *
  * - VOICE_ONOFF: can be or not supported the function of WoV(wake on voice)
  *   - param: [in/out] wake_on_voice_on_off (boolean)
  *     if supported: 1(true)
  *     if not: 0(false)
  *     It can be worked both VOICE_GET_DATA and VOICE_SET_DATA operation.
  *
  * - VOICE_TRIGGER_AUDIO_DATA: triggered audio data from WoV
  *   - param: [in] data_ptr
  *            [out] trigger_from_enrolled (boolean)
  *     The allocated memory is necessary to copy data from SoC.
  *     The allocated memory size can be aquired from 'data_size' value using VOICE_TRIGGER_AUDIO_DATA_SIZE operation.
  *     The 'trigger_from_enrolled' is indicated that this audio word is triggered from enrolled model DB.
  *
  * - VOICE_TRIGGER_AUDIO_DATA_SIZE: triggered audio data size from WoV
  *   - param: [out] data_size
  *     getting the triggered audio data's size
  *
  * - VOICE_MODEL_DB_DATA: model data for WoV (for single core environment)
  *   - param: [in] data_ptr
  *            [in] data_size
  *            [in] version_major
  *            [in] version_minor
  *     if setting model data is completed successfully, the SoC have to set version info and remember it.
  *
  * - VOICE_MODEL_DB_DATA_DSP_SEARCH: search model data for WoV (for DSP environment)
  *   - param: [in] data_ptr
  *            [in] data_size
  *            [in] version_major
  *            [in] version_minor
  *     For DSP env, the model data have to be set both search and acoustic model.
  *
  * - VOICE_MODEL_DB_DATA_DSP_ACOUSTIC: acoustic model data for WoV (for DSP environment)
  *   - param: [in] data_ptr
  *            [in] data_size
  *            [in] version_major
  *            [in] version_minor
  *     For DSP env, the model data have to be set both search and acoustic model.
  *
  * - VOICE_MODEL_DB_VERSION: version of model data (major, minor)
  *   - param: [out] version_major
  *            [out] version_minor
  *     The SoC return the version info that saved from VOICE_MODEL_DB_DATA(_DSP_*) operation.
  *
  */

  typedef enum {
      VOICE_ONOFF = 0,
      VOICE_TRIGGER_AUDIO_DATA,
      VOICE_TRIGGER_AUDIO_DATA_SIZE,
      VOICE_MODEL_DB_DATA,
      VOICE_MODEL_DB_DATA_DSP_SEARCH,
      VOICE_MODEL_DB_DATA_DSP_ACOUSTIC,
      VOICE_ENROLL_MODEL_DB_DATA_DSP_SEARCH,
      VOICE_ENROLL_MODEL_DB_DATA_DSP_ACOUSTIC,
      VOICE_ENROLL_MODEL_DB_DATA_UNSET,
      VOICE_MODEL_DB_VERSION
  } voice_data_type;

  typedef enum {
    VOICE_PREPROCESSOR_LGAI = 0,
    VOICE_PREPROCESSOR_DSPC
  } voice_preprocessor_type;

  typedef struct {
      voice_data_type data_type;
      unsigned int wake_on_voice_on_off;
      char *data_ptr;
      unsigned int data_size;
      unsigned int version_major;
      unsigned int version_minor;
      unsigned int trigger_from_enrolled;
      voice_preprocessor_type preprocessor_type;
} voice_trans_data;

  typedef struct {
          unsigned int highpass_filter_on_off;
          unsigned int highpass_filter_coeff;
          unsigned int gain_soft_mute;
          unsigned int gain_sinc_shift;
          unsigned int s_cycles;
          unsigned int pdm_data_valid_delay;
  } voice_mic_tuning_data_t;

  #define VOICE_IOCTL_MAGIC   'v'

  #define VOICE_EXT_S_CTL                                                        \
      _IOW(VOICE_IOCTL_MAGIC, VOICE_SET_DATA, voice_trans_data)
  #define VOICE_EXT_G_CTL                                                        \
      _IOWR(VOICE_IOCTL_MAGIC, VOICE_GET_DATA, voice_trans_data)
  #define VOICE_EXT_SET_MIC_TUNING                                                        \
      _IOW(VOICE_IOCTL_MAGIC, VOICE_SET_MIC_TUNING, voice_mic_tuning_data_t)
  #define VOICE_EXT_GET_MIC_TUNING                                                        \
      _IOWR(VOICE_IOCTL_MAGIC, VOICE_GET_MIC_TUNING, voice_mic_tuning_data_t)
  #define VOICE_EXT_SET_DFT_MODE                                                        \
      _IOW(VOICE_IOCTL_MAGIC, VOICE_SET_DFT_MODE, unsigned int)

  /* Example codes of application layer
  *   int fd = open(VOICE_DEVICE_PATH, O_RDWR);
  *   ioctl(fd, VOICE_EXT_S_CTL, &voice_trans_data);
  *   ioctl(fd, VOICE_EXT_G_CTL, &voice_trans_data);
  *   ioctl(fd, VOICE_EXT_SET_MIC_TUNING, &voice_mic_tuning_data_t);
  *   ioctl(fd, VOICE_EXT_GET_MIC_TUNING, &voice_mic_tuning_data_t);
  *   ioctl(fd, VOICE_EXT_SET_DFT_MODE, &int);
  */

voice_trans_data

=============== ================================== ==================== ======
ioctl request   data_type (mandatory)              Input                Output
=============== ================================== ==================== ======
VOICE_EXT_S_CTL VOICE_ONOFF                        wake_on_voice_on_off
VOICE_EXT_S_CTL | VOICE_MODEL_DB_DATA              | data_ptr
                | VOICE_MODEL_DB_DATA_DSP_SEARCH   | data_size
                | VOICE_MODEL_DB_DATA_DSP_ACOUSTIC | version_major
                                                   | version_minor
VOICE_EXT_G_CTL VOICE_ONOFF                                             wake_on_voice_on_off
VOICE_EXT_G_CTL VOICE_TRIGGER_AUDIO_DATA           data_ptr (allocated  trigger_from_enrolled
                                                   memory pointer)
VOICE_EXT_G_CTL VOICE_TRIGGER_AUDIO_DATA_SIZE                           data_size
VOICE_EXT_G_CTL VOICE_MODEL_DB_VERSION                                  | version_major
                                                                        | version_minor
=============== ================================== ==================== ======

voice_mic_tuning_data_t

======================== ========================= ========================
ioctl request            Input                     Output
======================== ========================= ========================
VOICE_EXT_SET_MIC_TUNING | highpass_filter_on_off
                         | highpass_filter_coeff
                         | gain_soft_mute
                         | gain_sinc_shift
                         | s_cycles
                         | pdm_data_valid_delay
VOICE_EXT_GET_MIC_TUNING                           | highpass_filter_on_off
                                                   | highpass_filter_coeff
                                                   | gain_soft_mute
                                                   | gain_sinc_shift
                                                   | s_cycles
                                                   | pdm_data_valid_delay
======================== ========================= ========================

Examples
^^^^^^^^

Example 1-1: Send model DB data
"""""""""""""""""""""""""""""""

.. code-block:: cpp
  :linenos:

  std::ifstream modelDB ("/example/modelDB.snsr", std::ifstream::binary);
  if(modelDB) {
      modelDB.seekg (0, modelDB.end);
      unsigned int size = modelDB.tellg();
      modelDB.seekg (0);

      char* buffer = new char[size];
      modelDB.read (buffer, size);

      voice_trans_data data_t;
      data_t.data_type = VOICE_MODEL_DB_DATA;
      data_t.data_ptr = buffer;
      data_t.data_size = size;
      data_t.version_major = 1; // set model DB major version
      data_t.version_minor = 3; // set model DB minor version

      int fd = open(VOICE_DEVICE_PATH, O_RDWR);
      if(-1 != fd) {
          if(0 == ioctl(fd, VOICE_EXT_S_CTL, &data_t)) {
              printf("Model DB data is transferred successfully.\n");
          }
          close(fd);
      }

      delete[] buffer;
      modelDB.close();
  }

Example 1-2: Send model DB data (enrolled model DB)
"""""""""""""""""""""""""""""""""""""""""""""""""""

.. code-block:: cpp
  :linenos:

  std::ifstream modelDB ("/example/enrolled_modelDB_search.bin", std::ifstream::binary);
  if(modelDB) {
      modelDB.seekg (0, modelDB.end);
      unsigned int size = modelDB.tellg();
      modelDB.seekg (0);

      char* buffer = new char[size];
      modelDB.read (buffer, size);

      voice_trans_data data_t;
      data_t.data_type = VOICE_ENROLL_MODEL_DB_DATA_DSP_SEARCH;
      data_t.data_ptr = buffer;
      data_t.data_size = size;

      int fd = open(VOICE_DEVICE_PATH, O_RDWR);
      if(-1 != fd) {
          if(0 == ioctl(fd, VOICE_EXT_S_CTL, &data_t)) {
              printf("Enrolled Model DB data(search) is transferred successfully.\n");
          }
          close(fd);
      }

      delete[] buffer;
      modelDB.close();
  }

Example 2: Receive triggered audio data
"""""""""""""""""""""""""""""""""""""""

.. code-block:: cpp
  :linenos:

  int fd = open(VOICE_DEVICE_PATH, O_RDWR);
  if(-1 != fd) {
      voice_trans_data data_t;
      data_t.data_type = VOICE_TRIGGER_AUDIO_DATA_SIZE;
      data_t.data_size = 0;

      if(0 == ioctl(fd, VOICE_EXT_G_CTL, &data_t)) {
          data_t.data_ptr = (char*)malloc(data_t.data_size);
          data_t.data_type = VOICE_TRIGGER_AUDIO_DATA;
          data_t.trigger_from_enrolled = false;

          if(0 == ioctl(fd, VOICE_EXT_G_CTL, &data_t)) {
              printf("received data (size:%d)\n", data_t.data_size);
          }

          if(data_t.trigger_from_enrolled)
              printf("This audio is triggered by an enrolled user.\n");

          free(data_t.data_ptr);
      }
      close(fd);
  }

Example 3: Receive model DB data's version info.
""""""""""""""""""""""""""""""""""""""""""""""""

.. code-block:: cpp
  :linenos:

  voice_trans_data data_t;
  data_t.data_type = VOICE_MODEL_DB_VERSION;
  data_t.version_major = 0;
  data_t.version_minor = 0;

  int fd = open(VOICE_DEVICE_PATH, O_RDWR);
  if(-1 != fd) {
      unsigned int versionMajor = 0;
      unsigned int versionMinor = 0;

      if(0 == ioctl(fd, VOICE_EXT_G_CTL, &data_t)) {
          versionMajor = data_t.version_major;
          versionMinor = data_t.version_major;

          printf("received model DB's version: (%d,%d)\n", versionMajor, versionMinor);
      }
      close(fd);
  }

Example 4: Set & get the on/off value for WoV.
""""""""""""""""""""""""""""""""""""""""""""""

.. code-block:: cpp
  :linenos:

  voice_trans_data data_t;
  data_t.data_type = VOICE_ONOFF;
  data_t.wake_on_voice_on_off = true;
  int fd = open(VOICE_DEVICE_PATH, O_RDWR);
  if(-1 != fd) {
      if(0 == ioctl(fd, VOICE_EXT_S_CTL, &data_t)) {
          data_t.wake_on_voice_on_off = false; // initialized
          if(0 == ioctl(fd, VOICE_EXT_G_CTL, &data_t)) {
              printf("received on-off value: [%d]\n", data_t.wake_on_voice_on_off);
              if(data_t.wake_on_voice_on_off)
                  printf("WoV is enabled successfully.\n");
          }
      }
      close(fd);
  }

Example 5: Set & get the mic tuning value.
""""""""""""""""""""""""""""""""""""""""""

.. code-block:: cpp
  :linenos:

  voice_mic_tuning_data_t mic_t;
  mic_t.highpass_filter_on_off = 1;
  mic_t.highpass_filter_coeff = 2;
  mic_t.gain_soft_mute = 1;
  mic_t.gain_sinc_shift = 3;
  mic_t.s_cycles = 4;
  mic_t.pdm_data_valid_delay = 5;

  int fd = open(VOICE_DEVICE_PATH, O_RDWR);
  if(-1 != fd) {
      if(0 == ioctl(fd, VOICE_EXT_SET_MIC_TUNING, &mic_t)) {
          printf("Set & get the mic tuning value successfully.\n");
      }
      close(fd);
  }

Example 6: Send DFT Mode On/Off.
""""""""""""""""""""""""""""""""

.. code-block:: cpp
  :linenos:

  int dftModeOn = true;
  int fd = open(VOICE_DEVICE_PATH, O_RDWR);
  if(-1 != fd) {
      if(0 == ioctl(fd, VOICE_EXT_SET_DFT_MODE, &dftModeOn)) {
          printf("DFT mode is transferred successfully.\n");
      }
      close(fd);
  }

Return value
^^^^^^^^^^^^

On success, zero is returned.

On error, -1 is returned, and errno is set appropriately from generic error codes.

Remark
^^^^^^

Data Types
----------

* No data types

Function Calls
--------------

* no function calls
