
headers_fwload := kdriver_fwload:fwload.h
$(foreach p,$(headers_fwload),$(eval $(call install_headers,$(p))))

