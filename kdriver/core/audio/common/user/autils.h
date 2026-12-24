#ifndef _AUDIO_AUTILS_H_
#define _AUDIO_AUTILS_H_

char *autil_option_str_from_file(const char *basename);
char *autil_option_str_from_env(const char *basename);
char *autil_option_str(const char *basename);
int autil_option_int(const char *basename, int def);

#endif
