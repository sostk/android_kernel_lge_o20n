
#include <linux/version.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/uaccess.h>
#include <linux/platform_device.h>

#include "linux/voice-ext/voice-ext.h"

#include "fwload_drv.h"
#include "core/audio/alsa/pdm.h"

#define debug(fmt,args...)	do{ if (debug_level > 0) printk(KERN_DEBUG"%16s.%d: "fmt,__func__,__LINE__,##args); }while(0)
#define info(fmt,args...)	printk(KERN_INFO"%16s.%d: "fmt,__func__,__LINE__,##args)
#define warn(fmt,args...)	printk(KERN_WARNING"%16s.%d: "fmt,__func__,__LINE__,##args)
#define error(fmt,args...)	printk(KERN_ERR"%16s.%d: "fmt,__func__,__LINE__,##args)

static int debug_level = 1;
module_param(debug_level, int, 0640);

static int major;
module_param(major, int, 0440);

static int drv_open(struct inode *inode, struct file *file)
{
	return 0;
}

extern bool wov_disabled;
extern bool wov_use_dspc;
extern bool wov_trigger_by_eft;

static int ver_major;
static int ver_minor;

static int ve_set_data(voice_trans_data * data)
{
	const char *image_name = NULL;

	info("set type %d\n", data->data_type);

	switch (data->data_type) {
	case VOICE_MODEL_DB_DATA:
		// ???
		ver_major = data->version_major;
		ver_minor = data->version_minor;
		return 0;

	case VOICE_MODEL_DB_DATA_DSP_SEARCH:
		image_name = "gram";
		break;

	case VOICE_MODEL_DB_DATA_DSP_ACOUSTIC:
		image_name = "net";
		break;

	case VOICE_ENROLL_MODEL_DB_DATA_DSP_SEARCH:
		image_name = "gram2";
		break;

	case VOICE_ENROLL_MODEL_DB_DATA_DSP_ACOUSTIC:
		image_name = "net2";
		break;

	case VOICE_ENROLL_MODEL_DB_DATA_UNSET:
		fwload_free_imagen2("wov", "gram2");
		fwload_free_imagen2("wov", "net2");
		info("Unset gram2 and net2\n");
		return 0;

	case VOICE_MODEL_DB_VERSION:
		ver_major = data->version_major;
		ver_minor = data->version_minor;
		info("version %d.%d\n", ver_major, ver_minor);
		return 0;

	case VOICE_ONOFF:
		wov_disabled = !data->wake_on_voice_on_off;
        wov_use_dspc = !!(data->preprocessor_type == VOICE_PREPROCESSOR_DSPC);
		info("%sable wov with %s\n", wov_disabled ? "dis" : "en", wov_use_dspc ? "dspc" : "lgai");
		return 0;

	default:
		error("unknown type. %d\n", data->data_type);
		return -EINVAL;
	}

	if (!image_name) {
		error("unknown image type. %d\n", data->data_type);
		return -EINVAL;
	}

	return fwload_backup_image2_user("wov", image_name, data->data_ptr,
					 data->data_size);
}

union ioctl_args {
	voice_trans_data trans_data;
	voice_mic_tuning_data_t mic_tuning_data;
	unsigned int dft_mode;
};

static int ve_get_trigger(voice_trans_data * data)
{
	struct image *trig0, *trig1;
	int written;
	int ret;

	trig0 = fwload_search_image2("wov", "trig0");
	trig1 = fwload_search_image2("wov", "trig1");

	if (!trig0)
		return 0;

	if (data->data_type == VOICE_TRIGGER_AUDIO_DATA_SIZE) {
		if (trig1)
			return trig0->backup_size + trig1->backup_size;

		return trig0->backup_size;
	}

	written = 0;
	if (data->data_size < written + trig0->backup_size) {
		error("small data size. require %d\n",
		      written + trig0->backup_size);
		return -EINVAL;
	}

	ret = copy_to_user(data->data_ptr, trig0->backup, trig0->backup_size);
	if (ret)
		return -EFAULT;
	written += trig0->backup_size;

	if (trig1) {
		if (data->data_size < written + trig1->backup_size) {
			error("small data size. require %d\n",
			      written + trig1->backup_size);
			return -EINVAL;
		}

		ret =
		    copy_to_user(data->data_ptr + written, trig1->backup,
				 trig1->backup_size);
		if (ret)
			return -EFAULT;
		written += trig1->backup_size;
	}

	data->data_size = written;
	data->trigger_from_enrolled = wov_trigger_by_eft;
	info("%d bytes of trigger data by %s\n", written,
	     wov_trigger_by_eft ? "eft" : "ft");

	return 0;
}

static int ve_get_data(voice_trans_data * data)
{
	info("set type %d\n", data->data_type);

	switch (data->data_type) {
	case VOICE_TRIGGER_AUDIO_DATA_SIZE:
		data->data_size = ve_get_trigger(data);
		info("trigger size %d\n", data->data_size);
		return 0;

	case VOICE_TRIGGER_AUDIO_DATA:
		return ve_get_trigger(data);

	case VOICE_MODEL_DB_VERSION:
		data->version_major = ver_major;
		data->version_minor = ver_minor;
		info("version %d.%d\n", ver_major, ver_minor);
		break;

	case VOICE_ONOFF:
		data->wake_on_voice_on_off = wov_disabled ? 0 : 1;
		info("on/off %d\n", data->wake_on_voice_on_off);
		break;

	default:
		error("unknown type. %d\n", data->data_type);
		return -EINVAL;
	}

	return 0;
}

static int ve_set_mic_tuning(voice_mic_tuning_data_t * data)
{
	struct pdm_mic_tuning_data tuning_data = { 0, };

	tuning_data.highpass_filter_on_off = data->highpass_filter_on_off;
	tuning_data.highpass_filter_coeff = data->highpass_filter_coeff;
	tuning_data.gain_soft_mute = data->gain_soft_mute;
	tuning_data.gain_sinc_shift = data->gain_sinc_shift;
	tuning_data.s_cycles = data->s_cycles;
	tuning_data.pdm_data_valid_delay = data->pdm_data_valid_delay;

	if (pdm_set_mic_tuning_data(&tuning_data) != 0) {
		warn("Set tuning data fail\n");
		return -EIO;
	}

	return 0;
}

static int ve_get_mic_tuning(voice_mic_tuning_data_t * data)
{
	struct pdm_mic_tuning_data tuning_data[2];

	pdm_get_mic_tuning_data(tuning_data);

	data->highpass_filter_on_off = tuning_data[1].highpass_filter_on_off;
	data->highpass_filter_coeff = tuning_data[1].highpass_filter_coeff;
	data->gain_soft_mute = tuning_data[1].gain_soft_mute;
	data->gain_sinc_shift = tuning_data[1].gain_sinc_shift;
	data->s_cycles = tuning_data[1].s_cycles;
	data->pdm_data_valid_delay = tuning_data[1].pdm_data_valid_delay;

	return 0;
}

static long do_ioctl(struct file *file, unsigned int cmd,
		     union ioctl_args *args)
{
	info("cmd 0x%08x\n", cmd);

	switch (cmd) {
	case VOICE_EXT_G_CTL:
		return ve_get_data(&args->trans_data);

	case VOICE_EXT_S_CTL:
		return ve_set_data(&args->trans_data);

	case VOICE_EXT_SET_MIC_TUNING:
		return ve_set_mic_tuning(&args->mic_tuning_data);

	case VOICE_EXT_GET_MIC_TUNING:
		return ve_get_mic_tuning(&args->mic_tuning_data);

#ifdef VOICE_EXT_SET_DFT_MODE
	case VOICE_EXT_SET_DFT_MODE:
		return pdm_set_pull_down(args->dft_mode != 0);
#endif

	default:
		error("unknown ioctl cmd. 0x%08x\n", cmd);
		return -ENOIOCTLCMD;
	}

	return 0;
}

static long drv_ioctl(struct file *file, unsigned int cmd, unsigned long arg)
{
	union ioctl_args args;
	int ret = 0;

	info("cmd 0x%08x\n", cmd);

	if (_IOC_TYPE(cmd) != VOICE_IOCTL_MAGIC) {
		error("invalid magic. magic=0x%02x\n", _IOC_TYPE(cmd));
		return -ENOIOCTLCMD;
	}
	if (_IOC_DIR(cmd) & _IOC_WRITE) {
		int r;

		debug("copy %d bytes\n", _IOC_SIZE(cmd));
		r = copy_from_user(&args, (void *)arg, _IOC_SIZE(cmd));
		if (r) {
			error("copy_from_user failed\n");
			return -EFAULT;
		}
	}

	ret = do_ioctl(file, cmd, &args);
	if (ret < 0)
		error("ioctl error %d for cmd %08x\n", ret, cmd);

	if (ret >= 0 && _IOC_DIR(cmd) & _IOC_READ) {
		int r;

		r = copy_to_user((void *)arg, &args, _IOC_SIZE(cmd));
		if (r) {
			error("copy_to_user failed\n");
			return -EFAULT;
		}
	}

	return 0;
}

#ifdef CONFIG_COMPAT
/* data type of struct voice_trans_data */
struct voice_trans_data_32 {
	compat_int_t data_type;
	compat_uint_t wake_on_voice_on_off;
	compat_uptr_t data_ptr;
	compat_uint_t data_size;
	compat_uint_t version_major;
	compat_uint_t version_minor;
	compat_uint_t trigger_from_enrolled;
	compat_uint_t preprocessor_type;
};
#define VOICE_EXT_S_CTL_32 _IOW(VOICE_IOCTL_MAGIC, VOICE_SET_DATA, struct voice_trans_data_32)
#define VOICE_EXT_G_CTL_32 _IOWR(VOICE_IOCTL_MAGIC, VOICE_GET_DATA, struct voice_trans_data_32)

static long drv_compat_ioctl(struct file *file, unsigned int cmd,
			     unsigned long arg)
{
	union ioctl_args args;
	int ret = 0;

	info("cmd 0x%08x\n", cmd);

	switch (cmd) {
	case VOICE_EXT_S_CTL_32:
	case VOICE_EXT_G_CTL_32:{
			struct voice_trans_data_32 data_32;
			int copy_result;

			copy_result =
			    copy_from_user(&data_32, (void *)arg,
					   sizeof(data_32));
			if (copy_result)
				return -EFAULT;

			args.trans_data.data_type = data_32.data_type;
			args.trans_data.wake_on_voice_on_off =
			    data_32.wake_on_voice_on_off;
			args.trans_data.data_ptr = compat_ptr(data_32.data_ptr);
			args.trans_data.data_size = data_32.data_size;
			args.trans_data.version_major = data_32.version_major;
			args.trans_data.version_minor = data_32.version_minor;
			args.trans_data.trigger_from_enrolled =
			    data_32.trigger_from_enrolled;
			args.trans_data.preprocessor_type =
			    data_32.preprocessor_type;

			if (cmd == VOICE_EXT_G_CTL_32)
				cmd = VOICE_EXT_G_CTL;
			else
				cmd = VOICE_EXT_S_CTL;

			ret = do_ioctl(file, cmd, &args);
			if (ret < 0)
				error("ioctl error %d for cmd %08x\n", ret,
				      cmd);

			if (ret >= 0 && cmd == VOICE_EXT_G_CTL) {
				data_32.data_type = args.trans_data.data_type;
				data_32.wake_on_voice_on_off =
				    args.trans_data.wake_on_voice_on_off;
				data_32.data_ptr =
				    ptr_to_compat(args.trans_data.data_ptr);
				data_32.data_size = args.trans_data.data_size;
				data_32.version_major =
				    args.trans_data.version_major;
				data_32.version_minor =
				    args.trans_data.version_minor;
				data_32.trigger_from_enrolled =
				    args.trans_data.trigger_from_enrolled;
				data_32.preprocessor_type =
				    args.trans_data.preprocessor_type;

				copy_result =
				    copy_to_user((void *)arg, &data_32,
						 sizeof(data_32));
				if (copy_result)
					return -EFAULT;
			}

			break;
		}

	default:
		ret = drv_ioctl(file, cmd, arg);
		break;
	}

	return ret;
}
#endif

static struct file_operations fops = {
	.open = drv_open,
	.unlocked_ioctl = drv_ioctl,
#ifdef CONFIG_COMPAT
	.compat_ioctl = drv_compat_ioctl,
#endif
	//.release = drv_release,
};

static int ve_probe(struct platform_device *pdev)
{
	info("%s probed\n", pdev->name);

	return 0;
}

static struct platform_driver platform_driver = {
	.probe = ve_probe,
	.driver = {
		   .name = "voice_ext",
		   },
};

static struct platform_device platform_dev = {
	.name = "voice0",
	.driver_override = "voice_ext",
	.id = PLATFORM_DEVID_NONE,
};

static int ve_init(void)
{
	int ret;

	ret = register_chrdev(major, "voice_ext", &fops);
	if (ret < 0) {
		error("register_chrdev() failed. %d\n", ret);
		return ret;
	}
	if (major == 0)
		major = ret;
	debug("major %d\n", major);

	ret = platform_driver_register(&platform_driver);
	if (ret < 0) {
		error("platform_driver_register failed, %d\n", ret);
		return ret;
	}

	device_initialize(&platform_dev.dev);
	platform_dev.dev.devt = MKDEV(major, 0);
	ret = platform_device_add(&platform_dev);
	if (ret < 0) {
		error("platform_device_add() failed. %d\n", ret);
		return ret;
	}

	info("voice ext init.\n");

	return 0;
}

static void ve_exit(void)
{
	info("exit..\n");
	unregister_chrdev(major, "voice_ext");
	platform_device_del(&platform_dev);
	platform_driver_unregister(&platform_driver);
}

MODULE_LICENSE("GPL");
module_init(ve_init);
module_exit(ve_exit);
