library := libota-burnboot.so
lib_src := \
	BurnNandBoot.c \
	BurnSpinor.c \
	BurnSdBoot.c \
	OTA_BurnBoot.c \
	Utils.c

target := ota-burnboot0 ota-burnuboot

ifeq ($(findstring -DOTA_BURNKERNEL=1, $(BURNBOOT_FLAGS)), -DOTA_BURNKERNEL=1)
    $(info ===Detected OTA_BURNKERNEL===)
    target +=ota-burnkernel
else
    $(info ===OTA_BURNKERNEL flag not detected===)
endif

.PHONY: all

all: $(library) $(target)

%: %.c
	$(CC) -L. -lota-burnboot $(CFLAGS) $(LDFLAGS) $^ -o $@

$(target): ${library}

$(library): $(lib_src)
	$(CC) -fPIC -shared $(LDFLAGS) $(BURNBOOT_FLAGS) $^ -o $(library)

clean:
	rm ${library} $(target)
