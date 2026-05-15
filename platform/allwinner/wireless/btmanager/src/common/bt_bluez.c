/*
* Copyright (c) 2018-2022 Allwinner Technology Co. Ltd. All rights reserved.
* Author: BT Team
* Date: 2022.03.12
* Description: establish connection with bluez by dbus.
*/

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>

#include <bluetooth/bluetooth.h>
#include <bluetooth/hci.h>
#include <bluetooth/hci_lib.h>

#include "bt_log.h"
#include "bt_alarm.h"
#include "bt_adapter.h"
#include "bt_bluez_signals.h"
#include "bt_device.h"
#include "common.h"

enum bluez_state {
    MG_IDLE = 0,
    MG_INITIALIZING,
    MG_INIT_FAILED,
    MG_RUNNING,
};

struct bluez_worker {
    pthread_t thread;
    GMainLoop *loop;
    enum bluez_state state;
};

static struct bluez_worker workers;

bluez_mg_t bluez_mg = {
    .dbus = NULL,
};

static void *bt_routine(void *arg)
{
    int try = 0;
    gchar *address;
    GError *err = NULL;
    struct hci_dev_info hci_devs;
    struct bt_adapter adapter;
    int ret = 0;

    pthread_detach(pthread_self());
    workers.state = MG_INITIALIZING;
    BTMG_DEBUG("bt main loop thread start,thread id:%d", (int)pthread_self());
    if (hci_devinfo(0, &hci_devs) != 0) {
        BTMG_ERROR("hci device is null");
        ret = -1;
        goto end;
    }

    address = g_dbus_address_get_for_bus_sync(G_BUS_TYPE_SYSTEM, NULL, NULL);
    if ((bluez_mg.dbus = g_dbus_connection_new_for_address_sync(
                 address,
                 G_DBUS_CONNECTION_FLAGS_AUTHENTICATION_CLIENT |
                         G_DBUS_CONNECTION_FLAGS_MESSAGE_BUS_CONNECTION,
                 NULL, NULL, &err)) == NULL) {
        BTMG_ERROR("Couldn't obtain D-Bus connection: %s", err->message);
        g_error_free(err);
        g_free(address);
        ret = -1;
        goto end;
    }

    if (bt_adapter_get_power_state() == BTMG_ADAPTER_ON) {
        BTMG_DEBUG("bt adapter power state = ON");
        if (btmg_check_hci_communication() < 0) {
            BTMG_ERROR("hci0 is abnormal. Please close it and restart the hciattach initialization process!");
            ret = -1;
            goto end2;
        }
    } else {
        BTMG_DEBUG("bt adapter power state = OFF");
    }

    if (bt_pro_info->is_smp_enabled == false) {
        bluez_subscribe_signals();
    }
    workers.loop = g_main_loop_new(NULL, FALSE);
    for (try = 0; try < 3; try++) {
        BTMG_DEBUG("set adapter power,try:%d", try + 1);
        if (bt_adapter_set_power(true) != -1)
            break;
        ms_sleep(500);
    }
    if (try == 3) {
        system("hciconfig hci0 up");
        BTMG_ERROR("********reset hci0********");
        try = 0;
    }

    ms_sleep(200);

    if (btmg_check_hci_communication() < 0) {
        BTMG_ERROR("hci0 is abnormal. Please close it and restart the hciattach initialization process!\n\r");
        ret = -1;
        goto end3;
    }

    bt_adapter_set_scan_mode("piscan");

    // bt_adapter_set_max_link_num(3); //XR829 don't need it on high version
    if (bt_adapter_get_info(&adapter) < 0) {
        BTMG_ERROR("get adapter info fail");
        ret = -1;
        goto end3;
    }

    BTMG_INFO("bt adapter info:\n \
            address:%s\n \
            Name: %s\n \
            Alias: %s\n \
            Discoverable: %d\n \
            DiscoverableTimeout: %d\n",
               adapter.address, adapter.name, adapter.alias, adapter.discoverable,
               adapter.discover_timeout);
    bt_adapter_free(&adapter);
    workers.state = MG_RUNNING;
    g_main_loop_run(workers.loop);

    BTMG_DEBUG("bt main loop start quit");
    g_main_loop_unref(workers.loop);
    workers.loop = NULL;

    if (btmg_check_hci_communication() < 0) {
        BTMG_ERROR("hci0 is abnormal. Please close it!\n\r");
        ret = -2;
        goto end3;
    }

    bt_adapter_set_scan_mode("nopiscan");

    bt_adapter_set_power(false);

end3:
    if (bt_pro_info->is_smp_enabled == false) {
        bluez_unsubscribe_signals();
    }

end2:
    err = NULL;
    g_dbus_connection_close_sync(bluez_mg.dbus, NULL, &err);
    if (err != NULL) {
        BTMG_ERROR("close gdbus failed: %s", err->message);
        g_error_free(err);
        err = NULL;
    }
    g_free(address);
    g_object_unref(bluez_mg.dbus);
    bluez_mg.dbus = NULL;

end:
    if (ret == -1) {
        workers.state = MG_INIT_FAILED;
    } else {
        workers.state = MG_IDLE;
    }

    BTMG_DEBUG("bt main loop thread exit");
    pthread_exit(NULL);
}

int bt_bluez_init(void)
{
    int ret = BT_OK;

    BTMG_DEBUG("enter");
    if ((ret = pthread_create(&workers.thread, NULL, bt_routine, NULL)) != 0) {
        BTMG_ERROR("Couldn't create bt_routine thread:%s", strerror(ret));
        return BT_ERROR;
    }

    while (workers.state != MG_RUNNING) {
        ms_sleep(200);
        BTMG_DEBUG("wait bt main loop init..., state:%d", workers.state);
        if (workers.state == MG_INIT_FAILED) {
            BTMG_ERROR("bt main loop init fail");
            ret = BT_ERROR;
            break;
        }
    }

    return ret;
}

int bt_bluez_deinit(void)
{
    BTMG_DEBUG("enter");
    int timeout = 5000; // 5秒超时
    int waited = 0;

    if (workers.state == MG_RUNNING) {
        if (workers.loop != NULL) {
            g_main_loop_quit(workers.loop);
        }

        while (workers.state == MG_RUNNING && waited < timeout) {
            ms_sleep(200);
            waited += 200;
            BTMG_DEBUG("wait bt main loop quit,state:%d, waited:%dms", workers.state, waited);
        }

        if (workers.state != MG_IDLE) {
            BTMG_ERROR("bt main loop quit failed after %dms, state:%d", timeout, workers.state);
            return BT_ERROR;
        }
    } else {
        BTMG_DEBUG("bluez_worker don't running,state:%d", workers.state);
        return BT_ERROR;
    }

    return BT_OK;
}
