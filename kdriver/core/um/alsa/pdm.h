#ifndef _PDM_H_
#define _PDM_H_

struct pdm_mic_tuning_data{
    unsigned int highpass_filter_on_off;
    unsigned int highpass_filter_coeff;
    unsigned int gain_soft_mute;
    unsigned int gain_sinc_shift;
    unsigned int s_cycles;
    unsigned int pdm_data_valid_delay;
};

int pdm_set_mic_tuning_data (struct pdm_mic_tuning_data *tuning_data);
int pdm_get_mic_tuning_data (struct pdm_mic_tuning_data tunign_data[]);
int pdm_set_pull_down(bool on);

#endif /* _PDM_H_ */
