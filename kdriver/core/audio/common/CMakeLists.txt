# @@@LICENSE
#
# Copyright (c) 2018 LG Electronics, Inc.
#
# LICENSE@@@

project (audcommon)

# ---
# add inclusion directories
include_directories(${KDRIVER_SRC_DIR}/include)
include_directories(${CMAKE_CURRENT_SOURCE_DIR})
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/user)
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/../../logs)

# libaudcommon.so
add_library(audcommon SHARED
    user/common/logm_user.c
    buffer/data.c
    buffer/meta_data.c
    util/utils.c
    )

target_link_libraries(audcommon
    logs
    pthread
    )
set_target_properties(audcommon PROPERTIES VERSION 1.0.0 SOVERSION 1)
install(TARGETS audcommon LIBRARY DESTINATION lib)

install(FILES
    user/common/aud_config_build.h
    user/common/logm_user.h
    common/link.h
    DESTINATION include/audcommon/common)
install(FILES
    buffer/data.h
    buffer/meta_data.h
    DESTINATION include/audcommon/buffer)
install(FILES
    util/utils.h
    DESTINATION include/audcommon/util)

configure_file (libaudcommon.pc.in libaudcommon.pc @ONLY)
install (FILES ${CMAKE_CURRENT_BINARY_DIR}/libaudcommon.pc DESTINATION lib/pkgconfig)


# libaa.so
add_library(aa SHARED
    user/acontroller.c
    user/adebug.c
    user/aimc.c
    user/aipc.c
    user/autils.c
    user/os_wrapper.c
    imc/adec_imc.c
    util/adec_rbtree.c
    common/link.c
    buffer/adec_inter_buf_reader.c
    buffer/adec_inter_buf_writer.c
    buffer/adec_common_buf.c
    buffer/adec_buf_evt.c
    buffer/adec_buf_dbg.c
    manager/module_registry.c
    manager/module_connector.c
    module/adec_module_list.c
    module/bypass2.c
    module/fakesink.c
    module/module_glue.c
    module/module.c
    module/bin.c
    module/object.c
    module/starter.c
    )
target_include_directories(aa PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/user
    )
target_link_libraries(aa
    logs
    audcommon
    pthread
    dl
    )
set_target_properties (aa PROPERTIES VERSION 2.0.0 SOVERSION 2)
install(TARGETS aa LIBRARY DESTINATION lib)
install(FILES
    user/acontroller.h
    user/adebug.h
    user/aipc.h
    user/autils.h
    DESTINATION include/aa)
install(FILES
    buffer/data.h
    buffer/event.h
    buffer/adec_buf.h
    buffer/adec_common_buf.h
    buffer/adec_au_info.h
    DESTINATION include/aa/buffer)
install(FILES
    util/utils.h
    DESTINATION include/aa/util)
install(FILES
    imc/aimc.h
    imc/adec_imc_evt.h
    imc/adec_imc_cmd.h
    DESTINATION include/aa/imc)
install(FILES
    imc/cmd/module_cmd_reform.h
    imc/cmd/module_cmd_mpegh.h
    imc/cmd/module_cmd_se.h
    DESTINATION include/aa/imc/cmd)
install(FILES
    imc/evt/module_evt_dec.h
    DESTINATION include/aa/imc/evt)
install(FILES
    manager/module_registry.h
    manager/module_connector.h
    DESTINATION include/aa/manager)
install(FILES
    module/object.h
    module/uid.h
    module/module.h
    module/adec_module.h
    module/adec_module_list.h
    module/adec_module_def.h
    DESTINATION include/aa/module)
install(FILES
    common/link2.h
    common/adec_processor_adap.h
    common/adec_media_type.h
    common/log.h
    common/adec_log.h
    common/adec_common.h
    common/adec_config.h
    common/adec_error.h
    common/adec_error_def.h
    common/adec_mem_if.h
    common/adec_debug.h
    common/adec_debug_index.h
    common/aud_config.h
    DESTINATION include/aa/common)
install(FILES
    os/wrapper.h
    os/wrapper_user.h
    DESTINATION include/aa/os)
install(FILES
    platform/adec_platform_arm.h
    DESTINATION include/aa/platform)

configure_file (libaa.pc.in libaa.pc @ONLY)
install (FILES ${CMAKE_CURRENT_BINARY_DIR}/libaa.pc DESTINATION lib/pkgconfig)


# whistle
add_executable(whistle
    user/whistle.c
    )
target_include_directories(whistle PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/user
    )
target_link_libraries(whistle
    logs
    audcommon
    aa
    pthread
    dl
    )
