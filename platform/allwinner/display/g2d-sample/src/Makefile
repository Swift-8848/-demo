OBJ_DIR := .staging/
RELEASE_DIR := release/

Srcs := g2d_bld_dmabuf.c \
		g2d_fill_dmabuf.c \
		g2d_lbc_rot.c \
		g2d_mixer_task.c \
		g2d_performance.c \
		g2d_mixer_performance.c \
		g2d_bitblt_test.c \
		g2d_mixed_fun_test.c

Objs := $(OBJ_DIR)/g2d_bld_dmabuf.o \
		$(OBJ_DIR)/g2d_fill_dmabuf.o \
		$(OBJ_DIR)/g2d_lbc_rot.o \
		$(OBJ_DIR)/g2d_mixer_task.o \
		$(OBJ_DIR)/g2d_performance.o \
		$(OBJ_DIR)/g2d_mixer_performance.o \
		$(OBJ_DIR)/g2d_bitblt_test.o \
		$(OBJ_DIR)/g2d_mixed_fun_test.o

Release := $(RELEASE_DIR)/g2d_bld_dmabuf \
		$(RELEASE_DIR)/g2d_fill_dmabuf \
		$(RELEASE_DIR)/g2d_lbc_rot \
		$(RELEASE_DIR)/g2d_mixer_task \
		$(RELEASE_DIR)/g2d_performance \
		$(RELEASE_DIR)/g2d_mixer_performance \
		$(RELEASE_DIR)/g2d_bitblt_test \
		$(RELEASE_DIR)/g2d_mixed_fun_test

all: prepare $(Release)

$(RELEASE_DIR)/g2d_bld_dmabuf: $(OBJ_DIR)/g2d_bld_dmabuf.o
	$(CC) -o $@ $^ $(LDFLAGS)
$(RELEASE_DIR)/g2d_fill_dmabuf: $(OBJ_DIR)/g2d_fill_dmabuf.o
	$(CC) -o $@ $^ $(LDFLAGS)
$(RELEASE_DIR)/g2d_lbc_rot: $(OBJ_DIR)/g2d_lbc_rot.o
	$(CC) -o $@ $^ $(LDFLAGS)
$(RELEASE_DIR)/g2d_mixer_task: $(OBJ_DIR)/g2d_mixer_task.o
	$(CC) -o $@ $^ $(LDFLAGS)
$(RELEASE_DIR)/g2d_performance: $(OBJ_DIR)/g2d_performance.o
	$(CC) -o $@ $^ $(LDFLAGS)
$(RELEASE_DIR)/g2d_mixer_performance: $(OBJ_DIR)/g2d_mixer_performance.o
	$(CC) -o $@ $^ $(LDFLAGS)
$(RELEASE_DIR)/g2d_bitblt_test: $(OBJ_DIR)/g2d_bitblt_test.o
	$(CC) -o $@ $^ $(LDFLAGS)
$(RELEASE_DIR)/g2d_mixed_fun_test: $(OBJ_DIR)/g2d_mixed_fun_test.o
	$(CC) -o $@ $^ $(LDFLAGS)

$(OBJ_DIR)/g2d_bld_dmabuf.o: g2d_bld_dmabuf.c
	$(CC) $(CFLAGS) -c $< -o $@
$(OBJ_DIR)/g2d_fill_dmabuf.o: g2d_fill_dmabuf.c
	$(CC) $(CFLAGS) -c $< -o $@
$(OBJ_DIR)/g2d_lbc_rot.o: g2d_lbc_rot.c
	$(CC) $(CFLAGS) -c $< -o $@
$(OBJ_DIR)/g2d_mixer_task.o: g2d_mixer_task.c
	$(CC) $(CFLAGS) -c $< -o $@
$(OBJ_DIR)/g2d_performance.o: g2d_performance.c
	$(CC) $(CFLAGS) -c $< -o $@
$(OBJ_DIR)/g2d_mixer_performance.o: g2d_mixer_performance.c
	$(CC) $(CFLAGS) -c $< -o $@
$(OBJ_DIR)/g2d_bitblt_test.o: g2d_bitblt_test.c
	$(CC) $(CFLAGS) -c $< -o $@
$(OBJ_DIR)/g2d_mixed_fun_test.o: g2d_mixed_fun_test.c
	$(CC) $(CFLAGS) -c $< -o $@

prepare:
	@if [ ! -e "$(OBJ_DIR)" ];then mkdir "$(OBJ_DIR)";fi
	@if [ ! -e "$(RELEASE_DIR)" ];then mkdir "$(RELEASE_DIR)";fi

install:

clean:
	rm -f $(Objs) $(Release)

.PHONY: all install clean prepare
