/*
* Copyright (c) 2019-2025 Allwinner Technology Co., Ltd. ALL rights reserved.
*
* Allwinner is a trademark of Allwinner Technology Co.,Ltd., registered in
* the the people's Republic of China and other countries.
* All Allwinner Technology Co.,Ltd. trademarks are used with permission.
*
* DISCLAIMER
* THIRD PARTY LICENCES MAY BE REQUIRED TO IMPLEMENT THE SOLUTION/PRODUCT.
* IF YOU NEED TO INTEGRATE THIRD PARTY’S TECHNOLOGY (SONY, DTS, DOLBY, AVS OR MPEGLA, ETC.)
* IN ALLWINNERS’SDK OR PRODUCTS, YOU SHALL BE SOLELY RESPONSIBLE TO OBTAIN
* ALL APPROPRIATELY REQUIRED THIRD PARTY LICENCES.
* ALLWINNER SHALL HAVE NO WARRANTY, INDEMNITY OR OTHER OBLIGATIONS WITH RESPECT TO MATTERS
* COVERED UNDER ANY REQUIRED THIRD PARTY LICENSE.
* YOU ARE SOLELY RESPONSIBLE FOR YOUR USAGE OF THIRD PARTY’S TECHNOLOGY.
*
*
* THIS SOFTWARE IS PROVIDED BY ALLWINNER"AS IS" AND TO THE MAXIMUM EXTENT
* PERMITTED BY LAW, ALLWINNER EXPRESSLY DISCLAIMS ALL WARRANTIES OF ANY KIND,
* WHETHER EXPRESS, IMPLIED OR STATUTORY, INCLUDING WITHOUT LIMITATION REGARDING
* THE TITLE, NON-INFRINGEMENT, ACCURACY, CONDITION, COMPLETENESS, PERFORMANCE
* OR MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE.
* IN NO EVENT SHALL ALLWINNER BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
* SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT
* NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
* LOSS OF USE, DATA, OR PROFITS, OR BUSINESS INTERRUPTION)
* HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT,
* STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
* ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED
* OF THE POSSIBILITY OF SUCH DAMAGE.
*/
#if defined (__SUNXI_DRM__)

#include <stdlib.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>
#include <errno.h>
#include <inttypes.h>
#include "disp_framework.h"

#define DIV_ROUND_UP(n, d) (((n) + (d) - 1) / (d))

#  define DRM_CARD          "/dev/dri/card0"
#  define DRM_CONNECTOR_ID  -1000000ll/*  -1 for the first connected one */

#define DRM_FOURCC DRM_FORMAT_NV21

static struct drm_dev drm_dev;
unsigned int mLayerStatus[CHN_NUM][LYL_NUM];

static uint32_t get_plane_property_id(const char *name)
{
	uint32_t i;

	DISP_DBG_LOG("Find plane property: %s\n", name);

	for (i = 0; i < drm_dev.count_plane_props; ++i)
		if (!strcmp(drm_dev.plane_props[i]->name, name))
			return drm_dev.plane_props[i]->prop_id;

	DISP_DBG_LOG("Unknown plane property: %s\n", name);

	return 0;
}

static uint32_t get_crtc_property_id(const char *name)
{
	uint32_t i;

	DISP_DBG_LOG("Find crtc property: %s\n", name);

	for (i = 0; i < drm_dev.count_crtc_props; ++i)
		if (!strcmp(drm_dev.crtc_props[i]->name, name))
			return drm_dev.crtc_props[i]->prop_id;

	DISP_DBG_LOG("Unknown crtc property: %s\n", name);

	return 0;
}

static uint32_t get_conn_property_id(const char *name)
{
	uint32_t i;

	DISP_DBG_LOG("Find conn property: %s\n", name);

	for (i = 0; i < drm_dev.count_conn_props; ++i)
		if (!strcmp(drm_dev.conn_props[i]->name, name))
			return drm_dev.conn_props[i]->prop_id;

	DISP_DBG_LOG("Unknown conn property: %s\n", name);

	return 0;
}

static void page_flip_handler(int fd, unsigned int sequence, unsigned int tv_sec,
			      unsigned int tv_usec, void *user_data)
{
	DISP_DBG_LOG("flip\n");
}

static int drm_get_plane_props(void)
{
	uint32_t i;

	drmModeObjectPropertiesPtr props = drmModeObjectGetProperties(drm_dev.fd, drm_dev.plane_id,
								      DRM_MODE_OBJECT_PLANE);
	if (!props) {
		printf("drmModeObjectGetProperties failed\n");
		return -1;
	}
	DISP_DBG_LOG("Found %u plane props\n", props->count_props);
	drm_dev.count_plane_props = props->count_props;
	for (i = 0; i < props->count_props; i++) {
		drm_dev.plane_props[i] = drmModeGetProperty(drm_dev.fd, props->props[i]);
		DISP_DBG_LOG("Added plane prop %u:%s\n", drm_dev.plane_props[i]->prop_id, drm_dev.plane_props[i]->name);
	}
	drmModeFreeObjectProperties(props);

	return 0;
}

static int drm_get_crtc_props(void)
{
	uint32_t i;

	drmModeObjectPropertiesPtr props = drmModeObjectGetProperties(drm_dev.fd, drm_dev.crtc_id,
								      DRM_MODE_OBJECT_CRTC);
	if (!props) {
		printf("drmModeObjectGetProperties failed\n");
		return -1;
	}
	DISP_DBG_LOG("Found %u crtc props\n", props->count_props);
	drm_dev.count_crtc_props = props->count_props;
	for (i = 0; i < props->count_props; i++) {
		drm_dev.crtc_props[i] = drmModeGetProperty(drm_dev.fd, props->props[i]);
		DISP_DBG_LOG("Added crtc prop %u:%s\n", drm_dev.crtc_props[i]->prop_id, drm_dev.crtc_props[i]->name);
	}
	drmModeFreeObjectProperties(props);

	return 0;
}

static int drm_get_conn_props(void)
{
	uint32_t i;

	drmModeObjectPropertiesPtr props = drmModeObjectGetProperties(drm_dev.fd, drm_dev.conn_id,
								      DRM_MODE_OBJECT_CONNECTOR);
	if (!props) {
		printf("drmModeObjectGetProperties failed\n");
		return -1;
	}
	DISP_DBG_LOG("Found %u connector props\n", props->count_props);
	drm_dev.count_conn_props = props->count_props;
	for (i = 0; i < props->count_props; i++) {
		drm_dev.conn_props[i] = drmModeGetProperty(drm_dev.fd, props->props[i]);
		DISP_DBG_LOG("Added connector prop %u:%s\n", drm_dev.conn_props[i]->prop_id,
				drm_dev.conn_props[i]->name);
	}
	drmModeFreeObjectProperties(props);

	return 0;
}

static int drm_add_plane_property(const char *name, uint64_t value)
{
	int ret;
	uint32_t prop_id = get_plane_property_id(name);

	if (!prop_id) {
		printf("Couldn't find plane prop %s\n", name);
		return -1;
	}

	ret = drmModeAtomicAddProperty(drm_dev.req, drm_dev.plane_id, get_plane_property_id(name), value);
	if (ret < 0) {
		printf("drmModeAtomicAddProperty (%s:%" PRIu64 ") failed: %d\n", name, value, ret);
		return ret;
	}

	return 0;
}

static int drm_add_crtc_property(const char *name, uint64_t value)
{
	int ret;
	uint32_t prop_id = get_crtc_property_id(name);

	if (!prop_id) {
		printf("Couldn't find crtc prop %s\n", name);
		return -1;
	}

	ret = drmModeAtomicAddProperty(drm_dev.req, drm_dev.crtc_id, get_crtc_property_id(name), value);
	if (ret < 0) {
		printf("drmModeAtomicAddProperty (%s:%" PRIu64 ") failed: %d\n", name, value, ret);
		return ret;
	}

	return 0;
}

static int drm_add_conn_property(const char *name, uint64_t value)
{
	int ret;
	uint32_t prop_id = get_conn_property_id(name);

	if (!prop_id) {
		printf("Couldn't find conn prop %s\n", name);
		return -1;
	}

	ret = drmModeAtomicAddProperty(drm_dev.req, drm_dev.conn_id, get_conn_property_id(name), value);
	if (ret < 0) {
		printf("drmModeAtomicAddProperty (%s:%" PRIu64 ") failed: %d\n", name, value, ret);
		return ret;
	}

	return 0;
}

static int find_plane(unsigned int fourcc, uint32_t *plane_id, uint32_t crtc_id, uint32_t crtc_idx)
{
	drmModePlaneResPtr planes;
	drmModePlanePtr plane;
	unsigned int i;
	unsigned int j;
	int ret = 0;
	unsigned int format = fourcc;

	planes = drmModeGetPlaneResources(drm_dev.fd);
	if (!planes) {
		printf("drmModeGetPlaneResources failed\n");
		return -1;
	}

	DISP_DBG_LOG("drm: found planes %u\n", planes->count_planes);

	for (i = 0; i < planes->count_planes; ++i) {
		plane = drmModeGetPlane(drm_dev.fd, planes->planes[i]);
		if (!plane) {
			printf("drmModeGetPlane failed: %s\n", strerror(errno));
			break;
		}

		if (!(plane->possible_crtcs & (1 << crtc_idx))) {
			drmModeFreePlane(plane);
			continue;
		}

		for (j = 0; j < plane->count_formats; ++j) {
			if (plane->formats[j] == format)
				break;
		}

		if (j == plane->count_formats) {
			drmModeFreePlane(plane);
			continue;
		}

		*plane_id = plane->plane_id;
		drmModeFreePlane(plane);

		DISP_DBG_LOG("found plane %d\n", *plane_id);

		break;
	}

	if (i == planes->count_planes)
		ret = -1;

	drmModeFreePlaneResources(planes);

	return ret;
}

static int drm_find_connector(void)
{
	drmModeConnector *conn = NULL;
	drmModeEncoder *enc = NULL;
	drmModeRes *res;
	int i;

	if ((res = drmModeGetResources(drm_dev.fd)) == NULL) {
		printf("drmModeGetResources() failed");
		return -1;
	}

	if (res->count_crtcs <= 0) {
		printf("no Crtcs");
		goto free_res;
	}

	/* find all available connectors */
	for (i = 0; i < res->count_connectors; i++) {
		conn = drmModeGetConnector(drm_dev.fd, res->connectors[i]);
		if (!conn)
			continue;

#if DRM_CONNECTOR_ID >= 0
		if (conn->connector_id != DRM_CONNECTOR_ID) {
			drmModeFreeConnector(conn);
			continue;
		}
#endif

		if (conn->connection == DRM_MODE_CONNECTED) {
			DISP_DBG_LOG("drm: connector %d: connected\n", conn->connector_id);
		} else if (conn->connection == DRM_MODE_DISCONNECTED) {
			DISP_DBG_LOG("drm: connector %d: disconnected\n", conn->connector_id);
		} else if (conn->connection == DRM_MODE_UNKNOWNCONNECTION) {
			DISP_DBG_LOG("drm: connector %d: unknownconnection\n", conn->connector_id);
		} else {
			DISP_DBG_LOG("drm: connector %d: unknown\n", conn->connector_id);
		}

		if (conn->connection == DRM_MODE_CONNECTED && conn->count_modes > 0)
			break;

		drmModeFreeConnector(conn);
		conn = NULL;
	};

	if (!conn) {
		printf("suitable connector not found\n");
		goto free_res;
	}

	drm_dev.conn_id = conn->connector_id;
	DISP_DBG_LOG("conn_id: %d\n", drm_dev.conn_id);
	drm_dev.mmWidth = conn->mmWidth;
	drm_dev.mmHeight = conn->mmHeight;

	memcpy(&drm_dev.mode, &conn->modes[0], sizeof(drmModeModeInfo));

	if (drmModeCreatePropertyBlob(drm_dev.fd, &drm_dev.mode, sizeof(drm_dev.mode),
				      &drm_dev.blob_id)) {
		printf("error creating mode blob\n");
		goto free_res;
	}

	drm_dev.width = conn->modes[0].hdisplay;
	drm_dev.height = conn->modes[0].vdisplay;

	for (i = 0 ; i < res->count_encoders; i++) {
		enc = drmModeGetEncoder(drm_dev.fd, res->encoders[i]);
		if (!enc)
			continue;

		DISP_DBG_LOG("enc%d enc_id %d conn enc_id %d\n", i, enc->encoder_id, conn->encoder_id);

		if (enc->encoder_id == conn->encoder_id)
			break;

		drmModeFreeEncoder(enc);
		enc = NULL;
	}

	if (enc) {
		drm_dev.enc_id = enc->encoder_id;
		DISP_DBG_LOG("enc_id: %d\n", drm_dev.enc_id);
		drm_dev.crtc_id = enc->crtc_id;
		DISP_DBG_LOG("crtc_id: %d\n", drm_dev.crtc_id);
		drmModeFreeEncoder(enc);
	} else {
		/* Encoder hasn't been associated yet, look it up */
		for (i = 0; i < conn->count_encoders; i++) {
			int crtc, crtc_id = -1;

			enc = drmModeGetEncoder(drm_dev.fd, conn->encoders[i]);
			if (!enc)
				continue;

			for (crtc = 0 ; crtc < res->count_crtcs; crtc++) {
				uint32_t crtc_mask = 1 << crtc;

				crtc_id = res->crtcs[crtc];

				DISP_DBG_LOG("enc_id %d crtc%d id %d mask %x possible %x\n", enc->encoder_id,
						crtc, crtc_id, crtc_mask, enc->possible_crtcs);

				if (enc->possible_crtcs & crtc_mask)
					break;
			}

			if (crtc_id > 0) {
				drm_dev.enc_id = enc->encoder_id;
				DISP_DBG_LOG("enc_id: %d\n", drm_dev.enc_id);
				drm_dev.crtc_id = crtc_id;
				DISP_DBG_LOG("crtc_id: %d\n", drm_dev.crtc_id);
				break;
			}

			drmModeFreeEncoder(enc);
			enc = NULL;
		}

		if (!enc) {
			printf("suitable encoder not found\n");
			goto free_res;
		}

		drmModeFreeEncoder(enc);
	}

	drm_dev.crtc_idx = -1;

	for (i = 0; i < res->count_crtcs; ++i) {
		if (drm_dev.crtc_id == res->crtcs[i]) {
			drm_dev.crtc_idx = i;
			break;
		}
	}

	if (drm_dev.crtc_idx == -1) {
		printf("drm: CRTC not found\n");
		goto free_res;
	}

	DISP_DBG_LOG("crtc_idx: %d\n", drm_dev.crtc_idx);

	return 0;

free_res:
	drmModeFreeResources(res);

	return -1;
}

static int drm_open(const char *path)
{
	int fd, flags;
	uint64_t has_dumb;
	int ret;

	fd = open(path, O_RDWR);
	if (fd < 0) {
		printf("cannot open \"%s\"\n", path);
		return -1;
	}

	/* set FD_CLOEXEC flag */
	if ((flags = fcntl(fd, F_GETFD)) < 0 ||
	     fcntl(fd, F_SETFD, flags | FD_CLOEXEC) < 0) {
		printf("fcntl FD_CLOEXEC failed\n");
		goto err;
	}

	/* check capability */
	ret = drmGetCap(fd, DRM_CAP_DUMB_BUFFER, &has_dumb);
	if (ret < 0 || has_dumb == 0) {
		printf("drmGetCap DRM_CAP_DUMB_BUFFER failed or \"%s\" doesn't have dumb buffer\n", path);
		goto err;
	}

	return fd;
err:
	close(fd);
	return -1;
}

static int drm_setup(unsigned int fourcc)
{
	int ret;
	const char *device_path = NULL;

	device_path = getenv("DRM_CARD\n");
	if (!device_path)
		device_path = DRM_CARD;

	drm_dev.fd = drm_open(device_path);
	if (drm_dev.fd < 0)
		return -1;

	ret = drmSetClientCap(drm_dev.fd, DRM_CLIENT_CAP_ATOMIC, 1);
	if (ret) {
		printf("No atomic modesetting support: %s\n", strerror(errno));
		goto err;
	}

	ret = drm_find_connector();
	if (ret) {
		printf("available drm devices not found\n");
		goto err;
	}

	ret = find_plane(fourcc, &drm_dev.plane_id, drm_dev.crtc_id, drm_dev.crtc_idx);
	if (ret) {
		printf("Cannot find plane\n");
		goto err;
	}

	drm_dev.plane = drmModeGetPlane(drm_dev.fd, drm_dev.plane_id);
	if (!drm_dev.plane) {
		printf("Cannot get plane\n");
		goto err;
	}

	drm_dev.crtc = drmModeGetCrtc(drm_dev.fd, drm_dev.crtc_id);
	if (!drm_dev.crtc) {
		printf("Cannot get crtc\n");
		goto err;
	}

	drm_dev.conn = drmModeGetConnector(drm_dev.fd, drm_dev.conn_id);
	if (!drm_dev.conn) {
		printf("Cannot get connector\n");
		goto err;
	}

	ret = drm_get_plane_props();
	if (ret) {
		printf("Cannot get plane props\n");
		goto err;
	}

	ret = drm_get_crtc_props();
	if (ret) {
		printf("Cannot get crtc props\n");
		goto err;
	}

	ret = drm_get_conn_props();
	if (ret) {
		printf("Cannot get connector props\n");
		goto err;
	}

	drm_dev.drm_event_ctx.version = DRM_EVENT_CONTEXT_VERSION;
	drm_dev.drm_event_ctx.page_flip_handler = page_flip_handler;
	drm_dev.fourcc = fourcc;

	DISP_DBG_LOG("drm: Found plane_id: %u connector_id: %d crtc_id: %d\n",
		drm_dev.plane_id, drm_dev.conn_id, drm_dev.crtc_id);

	DISP_DBG_LOG("drm: %dx%d (%dmm X% dmm) pixel format %c%c%c%c\n",
	     drm_dev.width, drm_dev.height, drm_dev.mmWidth, drm_dev.mmHeight,
	     (fourcc>>0)&0xff, (fourcc>>8)&0xff, (fourcc>>16)&0xff, (fourcc>>24)&0xff);

	return 0;

err:
	close(drm_dev.fd);
	return -1;
}

int drm_allocate_dumb(uint32_t buf_width, uint32_t buf_height, struct drm_buffer *buf)
{
	struct drm_mode_create_dumb creq;
	struct drm_mode_map_dumb mreq;
	uint32_t handles[4] = {0}, pitches[4] = {0}, offsets[4] = {0};
	int ret;

	/* create dumb buffer */
	memset(&creq, 0, sizeof(creq));
	creq.width = buf_width;
	creq.height = buf_height * 3 / 2;
	creq.bpp = 8;
	ret = drmIoctl(drm_dev.fd, DRM_IOCTL_MODE_CREATE_DUMB, &creq);
	if (ret < 0) {
		printf("DRM_IOCTL_MODE_CREATE_DUMB fail\n");
		return -1;
	}

	buf->handle = creq.handle;
	buf->pitch = creq.pitch;
	DISP_DBG_LOG("pitch %d\n", buf->pitch);
	buf->size = creq.size;
	DISP_DBG_LOG("size %ld\n", buf->size);

	/* prepare buffer for memory mapping */
	memset(&mreq, 0, sizeof(mreq));
	mreq.handle = creq.handle;
	ret = drmIoctl(drm_dev.fd, DRM_IOCTL_MODE_MAP_DUMB, &mreq);
	if (ret) {
		printf("DRM_IOCTL_MODE_MAP_DUMB fail\n");
		return -1;
	}

	buf->offset = mreq.offset;

	/* perform actual memory mapping */
	buf->map = mmap(0, creq.size, PROT_READ | PROT_WRITE, MAP_SHARED, drm_dev.fd, mreq.offset);
	if (buf->map == MAP_FAILED) {
		printf("mmap fail\n");
		return -1;
	}

	/* clear the framebuffer to 0 (= full transparency in ARGB8888) */
	memset(buf->map, 0, creq.size);

	/* create framebuffer object for the dumb-buffer */
	handles[0] = creq.handle;
	pitches[0] = creq.pitch;
	offsets[0] = 0;
	pitches[1] = pitches[0];
	offsets[1] = pitches[0] * buf_height;
	handles[1] = creq.handle;
	ret = drmModeAddFB2(drm_dev.fd, buf_width, buf_height, drm_dev.fourcc,
			    handles, pitches, offsets, &buf->fb_handle, 0);
	if (ret) {
		printf("drmModeAddFB fail\n");
		return -1;
	}

	return 0;
}

static int drm_free_dumb(struct drm_buffer *buf)
{
	struct drm_mode_destroy_dumb arg;
	int ret;

	munmap(buf->map, buf->size);
	/* Free DUMB buffers */
	memset(&arg, 0, sizeof(arg));
	arg.handle = buf->handle;

	ret = drmIoctl(drm_dev.fd, DRM_IOCTL_MODE_DESTROY_DUMB, &arg);
	if (ret)
		printf("failed to destroy dumb buffer\n");

	return 0;
}

void drm_wait_vsync(void)
{
	int ret;
	fd_set fds;
	FD_ZERO(&fds);
	FD_SET(drm_dev.fd, &fds);

	do {
		ret = select(drm_dev.fd + 1, &fds, NULL, NULL, NULL);
	} while (ret == -1 && errno == EINTR);

	if (ret < 0) {
		printf("select failed: %s\n", strerror(errno));
		drmModeAtomicFree(drm_dev.req);
		drm_dev.req = NULL;
		return;
	}

	if (FD_ISSET(drm_dev.fd, &fds))
		drmHandleEvent(drm_dev.fd, &drm_dev.drm_event_ctx);

	drmModeAtomicFree(drm_dev.req);
	drm_dev.req = NULL;
}

int drm_dmabuf_set_plane(struct drm_buffer *buf)
{
	int ret;
	static int first = 1;
//	uint32_t flags = DRM_MODE_PAGE_FLIP_EVENT;
	uint32_t flags = 0;

	drm_dev.req = drmModeAtomicAlloc();

	/* On first Atomic commit, do a modeset */
	if (first) {
		drm_add_conn_property("CRTC_ID", drm_dev.crtc_id);

		drm_add_crtc_property("MODE_ID", drm_dev.blob_id);
		drm_add_crtc_property("ACTIVE", 1);

		flags |= DRM_MODE_ATOMIC_ALLOW_MODESET;

		first = 0;
	}

	drm_add_plane_property("FB_ID", buf->fb_handle);
	drm_add_plane_property("CRTC_ID", drm_dev.crtc_id);
	drm_add_plane_property("SRC_X", buf->crop_x);
	drm_add_plane_property("SRC_Y", buf->crop_y);
	drm_add_plane_property("SRC_W", buf->crop_w << 16);
	drm_add_plane_property("SRC_H", buf->crop_h << 16);
	drm_add_plane_property("CRTC_X", buf->rect_x);
	drm_add_plane_property("CRTC_Y", buf->rect_y);
	drm_add_plane_property("CRTC_W", buf->rect_w);
	drm_add_plane_property("CRTC_H", buf->rect_h);

	ret = drmModeAtomicCommit(drm_dev.fd, drm_dev.req, flags, NULL);
	if (ret) {
		printf("drmModeAtomicCommit failed: %s\n", strerror(errno));
		drmModeAtomicFree(drm_dev.req);
		return ret;
	}
	drmModeAtomicFree(drm_dev.req);

	return 0;
}

void drm_get_sizes(int *width, int *height, uint32_t *dpi)
{
	if (width)
		*width = drm_dev.width;

	if (height)
		*height = drm_dev.height;

	if (dpi && drm_dev.mmWidth)
		*dpi = DIV_ROUND_UP(drm_dev.width * 25400, drm_dev.mmWidth * 1000);
}

int drm_init(void)
{
	int ret = 0;

	ret = drm_setup(DRM_FOURCC);
	if (ret) {
		close(drm_dev.fd);
		drm_dev.fd = -1;
		return ret;
	}

	DISP_DBG_LOG("DRM subsystem and buffer mapped successfully\n");
	return ret;
}

int drm_exit(struct drm_buffer *buf)
{
	int ret = 0;

	ret = drm_free_dumb(buf);
	close(drm_dev.fd);
	drm_dev.fd = -1;
	return ret;
}

int LayerRequest(int *pCh, int *pId) {
	DISP_DBG_LOG("(%s %d)\n", __FUNCTION__, __LINE__);
	int ch;
	int id;
#if defined(LUAPI_LAYER_ALLOC_CHN)
		for (id = 0; id < LYL_NUM; id++) {
			for (ch = 0; ch < CHN_NUM; ch++) {
#else
	for (ch = 0; ch < CHN_NUM; ch++) {
		for (id = 0; id < LYL_NUM; id++) {
#endif
			if (!(mLayerStatus[ch][id] & LAYER_STATUS_REQUESTED)) {
				mLayerStatus[ch][id] |= LAYER_STATUS_REQUESTED;
				goto out;
			}
		}
	}
	out: if ((ch == CHN_NUM) && (id == LYL_NUM)) {
		DISP_DBG_LOG("all layer used.\n");
		return RET_FAIL;
	}
	*pCh = ch;
	*pId = id;
	DISP_DBG_LOG("requested: ch:%d, id:%d\n", ch, id);
	return HLAY(ch, id);
}

int LayerRelease(unsigned int hlay) {
	int ret = 0;
	int chn = HD2CHN(hlay);
	int lyl = HD2LYL(hlay);
	if (chn >= 0 && lyl >= 0 && mLayerStatus[chn][lyl])
		mLayerStatus[chn][lyl] = 0;

	return ret;
}

#endif
