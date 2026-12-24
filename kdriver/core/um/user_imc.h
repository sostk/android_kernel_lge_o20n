#ifndef _AUDIO_USER_IMC_H_
#define _AUDIO_USER_IMC_H_

struct _IpcHeader;

int auimc_post_imc (int processor_number, struct _IpcHeader *header, void *param);

#endif
