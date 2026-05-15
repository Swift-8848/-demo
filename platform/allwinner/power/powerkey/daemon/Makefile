TARGET	= powerkey_daemon

INCLUDES    += -I./include
LIBS		+= -lpthread


SRCS = main.c \
	powerkey_input.c

LOCAL_CFLAGS = $(INCLUDES)

LOCAL_CFLAGS += -DCONFIG_TLOG_LEVEL=OPTION_TLOG_LEVEL_WARNING

$(TARGET): $(SRCS)
	$(CC) $(CFLAGS) $(LOCAL_CFLAGS) $(LDFLAGS) $^ -o $@ $(LIBS)

####################################################################
all: $(TARGET) install

install: $(TARGET)
ifndef INSTALL_PREFIX
	@echo "INSTALL_PREFIX is not set or is empty. Skipping installation."
else
	mkdir -p $(INSTALL_PREFIX)
	cp $(TARGET) $(INSTALL_PREFIX)
endif

clean:
	rm -rf $(TARGET)

.PHONY: all clean install
