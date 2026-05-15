Target = trecorderdemo
## set the include path for compile flags.
SourceIncludePath := -I$(STAGING_DIR)/usr/include/allwinner/include -I$(STAGING_DIR)/usr/include/allwinner -I./inc -I../libcedarc/include
CompileFlags = $(CFLAGS) $(SourceIncludePath)

ifeq ($(ENABLE_CEDARC),y)
CompileFlags += -DENABLE_CEDARC

LoadFlags += -ltrecorder -lawrecorder -lvencoder -laencoder \
               -lcdx_base -lcdx_muxer -lcdc_base -lVE \
               -lMemAdapter  -lpthread -luapi -lawion -ldl -lrt -lz -lasound -lvdecoder -lm
else
LoadFlags += -ltrecorder -lawrecorder -laencoder \
               -lcdx_base -lcdx_muxer -lpthread -ldl -lrt -lz -lasound -lm
endif

$(Target): trecordertest.c
	$(CC) -o $@ $^ $(CompileFlags) $(LDFLAGS) $(LoadFlags)
