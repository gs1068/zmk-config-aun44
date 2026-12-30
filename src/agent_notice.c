/* AI の待ちを tools/agent.py から DYA Studio と同じ RPC で受け、画面と LED で知らせる。
 * 中身は [版][待っている数]、続けて待ちごとに [種類][長さ][リポジトリ名（ASCII）] */

#include <string.h>

#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

#include <lvgl.h>
#include <zmk/display.h>
#include <zmk/studio/custom.h>

#include "status_agent.h"
#include "status_led.h"

LOG_MODULE_REGISTER(aun44_agent, CONFIG_ZMK_LOG_LEVEL);

#define PAYLOAD_VERSION 2
#define HEADER_SIZE 2
#define ENTRY_HEADER_SIZE 2
/* 帯と電池を交互に見せる。 待ちが複数なら帯のたびに次へ */
#define PHASE_TIME K_SECONDS(3)

static struct zmk_rpc_custom_subsystem_meta agent_meta = {
    .security = ZMK_STUDIO_RPC_HANDLER_UNSECURED,
};

ZMK_RPC_CUSTOM_SUBSYSTEM(aun44__agent, &agent_meta, agent_handle);

struct agent_state {
    uint8_t waiting;
    uint8_t count;
    struct status_agent_entry entries[STATUS_AGENT_ENTRIES];
};

static K_MUTEX_DEFINE(agent_lock);
static struct agent_state received;
static bool restart;
static uint8_t shown_waiting;

static uint8_t phase;

/* 触らずに 30 秒たつと ZMK は画面の更新を止める。 知らせは自分で描かせる */
static void agent_step(struct k_work *work) {
    struct k_work_delayable *dwork = k_work_delayable_from_work(work);
    struct agent_state state;

    k_mutex_lock(&agent_lock, K_FOREVER);
    state = received;
    if (restart) {
        phase = 0;
        restart = false;
    }
    k_mutex_unlock(&agent_lock);

    if (state.count == 0) {
        status_agent_show(NULL);
        lv_refr_now(NULL);
        return;
    }
    const bool bar = phase % 2 == 0;
    status_agent_show(bar ? &state.entries[(phase / 2) % state.count] : NULL);
    lv_refr_now(NULL);
    phase = (phase + 1) % (2 * state.count);
    k_work_reschedule_for_queue(zmk_display_work_q(), dwork, PHASE_TIME);
}

static K_WORK_DELAYABLE_DEFINE(agent_work, agent_step);

static bool parse(const uint8_t *data, size_t size, struct agent_state *out) {
    if (size < HEADER_SIZE || data[0] != PAYLOAD_VERSION) {
        return false;
    }
    *out = (struct agent_state){.waiting = data[1]};
    size_t at = HEADER_SIZE;
    while (out->count < STATUS_AGENT_ENTRIES && at + ENTRY_HEADER_SIZE <= size) {
        struct status_agent_entry *entry = &out->entries[out->count];
        const size_t len = data[at + 1];
        if (at + ENTRY_HEADER_SIZE + len > size) {
            return false;
        }
        const size_t copied = MIN(len, sizeof(entry->repo) - 1);
        entry->kind = data[at];
        memcpy(entry->repo, data + at + ENTRY_HEADER_SIZE, copied);
        entry->repo[copied] = '\0';
        out->count++;
        at += ENTRY_HEADER_SIZE + len;
    }
    return true;
}

static bool agent_handle(const zmk_custom_CallRequest *req, pb_callback_t *encode_response) {
    struct agent_state state;

    if (!parse(req->payload.bytes, req->payload.size, &state)) {
        LOG_WRN("agent: bad payload (%u bytes)", req->payload.size);
        return false;
    }
    k_mutex_lock(&agent_lock, K_FOREVER);
    const bool more = state.waiting > shown_waiting;
    shown_waiting = state.waiting;
    received = state;
    restart = true;
    k_mutex_unlock(&agent_lock);

    if (more) {
        aun44_status_led_show_notice();
    }
    LOG_DBG("agent: %u waiting, %u shown", state.waiting, state.count);
    k_work_reschedule_for_queue(zmk_display_work_q(), &agent_work, K_NO_WAIT);
    return true;
}
