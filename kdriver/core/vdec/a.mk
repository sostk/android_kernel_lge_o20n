
headers_vdec := kdriver_vdec:include/*.h
$(foreach p,$(headers_vdec),$(eval $(call install_headers,$(p))))

