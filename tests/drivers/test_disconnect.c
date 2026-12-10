#define DT_DRV_COMPAT aun44_test_disconnect

#include <zephyr/bluetooth/conn.h>
#include <zephyr/bluetooth/hci.h>
#include <zephyr/device.h>
#include <zephyr/init.h>
#include <zephyr/kernel.h>

static void disconnect(struct bt_conn *conn, void *data) {
    bt_conn_disconnect(conn, BT_HCI_ERR_REMOTE_USER_TERM_CONN);
}

static void disconnect_all(struct k_work *work) {
    bt_conn_foreach(BT_CONN_TYPE_LE, disconnect, NULL);
}

static K_WORK_DELAYABLE_DEFINE(disconnect_work, disconnect_all);

static int test_disconnect_init(void) {
    k_work_schedule(&disconnect_work, K_MSEC(DT_INST_PROP(0, at_ms)));
    return 0;
}

SYS_INIT(test_disconnect_init, APPLICATION, CONFIG_APPLICATION_INIT_PRIORITY);
