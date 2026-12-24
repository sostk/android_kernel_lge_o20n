#ifndef _AUDIO_ADEBUG_H_
#define _AUDIO_ADEBUG_H_

struct adebug;
struct aipc;

struct adebug *adebug_create (struct aipc *ipc);
void adebug_destroy (struct adebug *dbg);

#endif
