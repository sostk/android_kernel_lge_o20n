
libs += libaudcommon.so

objs_libaudcommon.so += user/common/logm_user.o
objs_libaudcommon.so += buffer/data.o
objs_libaudcommon.so += buffer/meta_data.o
objs_libaudcommon.so += util/utils.o

CFLAGS_libaudcommon.so += -I$(src)
CFLAGS_libaudcommon.so += $(call pkgconfig,--cflags,liblogs)
CFLAGS_libaudcommon.so += -I$(src)/user
LDFLAGS_libaudcommon.so += $(call pkgconfig,--libs,liblogs)
LDFLAGS_libaudcommon.so += -lpthread

headers_libaudcommon.so += audcommon/common:user/common/aud_config_build.h
headers_libaudcommon.so += audcommon/common:user/common/logm_user.h
headers_libaudcommon.so += audcommon/common:common/link.h
headers_libaudcommon.so += audcommon/buffer:buffer/data.h
headers_libaudcommon.so += audcommon/buffer:buffer/meta_data.h
headers_libaudcommon.so += audcommon/util:util/utils.h

$(eval $(call configure_pkgconfig,libaudcommon.pc,libaudcommon.pc.in))


libs += libaa.so
objs_libaa.so += user/acontroller.o
objs_libaa.so += user/adebug.o
objs_libaa.so += user/aimc.o
objs_libaa.so += user/aipc.o
objs_libaa.so += user/autils.o
objs_libaa.so += user/os_wrapper.o
objs_libaa.so += imc/adec_imc.o
objs_libaa.so += util/adec_rbtree.o
objs_libaa.so += common/link.o
objs_libaa.so += buffer/adec_inter_buf_reader.o
objs_libaa.so += buffer/adec_inter_buf_writer.o
objs_libaa.so += buffer/adec_common_buf.o
objs_libaa.so += buffer/adec_buf_evt.o
objs_libaa.so += buffer/adec_buf_dbg.o
objs_libaa.so += manager/module_registry.o
objs_libaa.so += manager/module_connector.o
objs_libaa.so += module/adec_module_list.o
objs_libaa.so += module/bypass2.o
objs_libaa.so += module/fakesink.o
objs_libaa.so += module/module_glue.o
objs_libaa.so += module/module.o
objs_libaa.so += module/bin.o
objs_libaa.so += module/object.o
objs_libaa.so += module/starter.o
CFLAGS_libaa.so += -I$(INSTALL_DIR_INCLUDE)/kdriver
CFLAGS_libaa.so += -I$(src)
CFLAGS_libaa.so += $(call pkgconfig,--cflags,libaudcommon)
LDFLAGS_libaa.so += -lpthread
LDFLAGS_libaa.so += -ldl
LDFLAGS_libaa.so += $(call pkgconfig,--libs,libaudcommon)
headers_libaa.so += aa:user/acontroller.h
headers_libaa.so += aa:user/adebug.h
headers_libaa.so += aa:user/aipc.h
headers_libaa.so += aa:user/autils.h
headers_libaa.so += aa/buffer:buffer/event.h
headers_libaa.so += aa/buffer:buffer/adec_buf.h
headers_libaa.so += aa/buffer:buffer/adec_common_buf.h
headers_libaa.so += aa/buffer:buffer/adec_au_info.h
headers_libaa.so += aa/imc:imc/aimc.h
headers_libaa.so += aa/imc:imc/adec_imc_evt.h
headers_libaa.so += aa/imc:imc/adec_imc_cmd.h
headers_libaa.so += aa/imc/cmd:imc/cmd/module_cmd_reform.h
headers_libaa.so += aa/imc/cmd:imc/cmd/module_cmd_mpegh.h
headers_libaa.so += aa/imc/cmd:imc/cmd/module_cmd_se.h
headers_libaa.so += aa/imc/evt:imc/evt/module_evt_dec.h
headers_libaa.so += aa/manager:manager/module_registry.h
headers_libaa.so += aa/manager:manager/module_connector.h
headers_libaa.so += aa/module:module/object.h
headers_libaa.so += aa/module:module/uid.h
headers_libaa.so += aa/module:module/module.h
headers_libaa.so += aa/module:module/adec_module.h
headers_libaa.so += aa/module:module/adec_module_list.h
headers_libaa.so += aa/module:module/adec_module_def.h
headers_libaa.so += aa/common:common/link2.h
headers_libaa.so += aa/common:common/adec_processor_adap.h
headers_libaa.so += aa/common:common/adec_media_type.h
headers_libaa.so += aa/common:common/log.h
headers_libaa.so += aa/common:common/adec_log.h
headers_libaa.so += aa/common:common/adec_common.h
headers_libaa.so += aa/common:common/adec_config.h
headers_libaa.so += aa/common:common/adec_error.h
headers_libaa.so += aa/common:common/adec_error_def.h
headers_libaa.so += aa/common:common/adec_mem_if.h
headers_libaa.so += aa/common:common/adec_debug.h
headers_libaa.so += aa/common:common/adec_debug_index.h
headers_libaa.so += aa/common:common/aud_config.h
headers_libaa.so += aa/os:os/wrapper.h
headers_libaa.so += aa/os:os/wrapper_user.h
headers_libaa.so += aa/platform:platform/adec_platform_arm.h

$(eval $(call configure_pkgconfig,libaa.pc,libaa.pc.in))


apps += whistle
objs_whistle += user/whistle.o
CFLAGS_whistle += $(call pkgconfig,--cflags,libaa)
LDFLAGS_whistle += $(call pkgconfig,--libs,libaa)
