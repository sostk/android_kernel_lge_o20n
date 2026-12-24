
headers_hma := kdriver_hma:hma_alloc.h
headers_hma += kdriver_hma:hma_drv.h
headers_hma += kdriver_hma:hma_drv_ext.h
$(foreach p,$(headers_hma),$(eval $(call install_headers,$(p))))

$(eval $(call build_doxygen_document,hma))

