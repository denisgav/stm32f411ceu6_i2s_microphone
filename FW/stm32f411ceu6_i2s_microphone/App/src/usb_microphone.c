#include "usb_microphone.h"
#include "common_types.h"
#include "usb_descriptors.h"

static const uint32_t sample_rates[] = { MIC_UAC2_SAMPLE_RATES };
_Static_assert(sizeof(sample_rates) / sizeof(sample_rates[0]) == MIC_UAC2_N_SAMPLE_RATES, "Incorrect rate count");
_Static_assert(CFG_TUD_AUDIO_CTRL_BUF_SZ >= 2 + 12 * MIC_UAC2_N_SAMPLE_RATES, "Clock RANGE does not fit EP0 buffer");

static uint32_t current_sample_rate = CFG_TUD_AUDIO_FUNC_1_MAX_SAMPLE_RATE;

//----------------------------------------
// local variables:
//----------------------------------------

static bool streaming;
static bool mute_notification_pending, volume_notification_pending;
// Audio controls
// Current states
bool mute[CFG_TUD_AUDIO_FUNC_1_N_CHANNELS_TX + 1];                  // +1 for master channel 0
uint16_t volume[CFG_TUD_AUDIO_FUNC_1_N_CHANNELS_TX + 1];          // +1 for master channel 0
//----------------------------------------
// Functions declared in the header:
//----------------------------------------
void usb_microphone_init()
{

	// init device stack on configured roothub port
  tusb_rhport_init_t dev_init = { .role = TUSB_ROLE_DEVICE, .speed = TUSB_SPEED_FULL };
  tusb_init(BOARD_TUD_RHPORT, &dev_init);


  // Init values
  streaming = false;
  volume_notification_pending = false;
  mute_notification_pending = false;

  for(int ch_idx=0; ch_idx<(CFG_TUD_AUDIO_FUNC_1_N_CHANNELS_TX + 1); ch_idx++)
  {
    mute[ch_idx] = 0;
    volume[ch_idx] = 0;
  }
}

static usb_microphone_mute_set_cb_t usb_microphone_mute_set_handler = NULL;
static usb_microphone_volume_set_cb_t usb_microphone_volume_set_handler = NULL;
static usb_microphone_current_sample_rate_set_cb_t usb_microphone_current_sample_rate_set_handler = NULL;
static usb_microphone_current_resolution_set_cb_t usb_microphone_current_resolution_set_handler = NULL;
static usb_microphone_current_status_set_cb_t usb_microphone_current_status_set_handler = NULL;

void usb_microphone_set_mute_set_handler(usb_microphone_mute_set_cb_t handler){
  usb_microphone_mute_set_handler = handler;
}
void usb_microphone_set_volume_set_handler(usb_microphone_volume_set_cb_t handler){
  usb_microphone_volume_set_handler = handler;
}

void usb_microphone_set_current_sample_rate_set_handler(usb_microphone_current_sample_rate_set_cb_t handler){
  usb_microphone_current_sample_rate_set_handler = handler;
}

void usb_microphone_set_current_resolution_set_handler(usb_microphone_current_resolution_set_cb_t handler){
  usb_microphone_current_resolution_set_handler = handler;
}

void usb_microphone_set_current_status_set_handler(usb_microphone_current_status_set_cb_t handler){
  usb_microphone_current_status_set_handler = handler;
}



bool usb_microphone_is_muted(void)
{
  return mute[0];
}

void usb_microphone_set_mute(bool muted)
{
  // Only the advertised master control changes; both PCM channels follow it.
  if (mute[0] == muted) return;
  mute[0] = muted;
  if (usb_microphone_mute_set_handler)
    usb_microphone_mute_set_handler(0, muted);
  mute_notification_pending = true;
}

void usb_microphone_toggle_mute(void)
{
  usb_microphone_set_mute(!usb_microphone_is_muted());
}

static void set_master_volume(int32_t db256, bool local)
{
    if (db256 < -90 * 256) db256 = -90 * 256;
    if (db256 > 0) db256 = 0;
    int16_t value = (int16_t)(-(((-db256 + 128) / 256) * 256));
    if (local && volume[0] == (uint16_t)value) return;
    volume[0] = (uint16_t)value;
    volume_notification_pending = local;
    if (usb_microphone_volume_set_handler)
        usb_microphone_volume_set_handler(0, value);
}

void usb_microphone_adjust_volume(int8_t step_db)
{
    set_master_volume((int16_t)volume[0] + step_db * 256, true);
}

void usb_microphone_task()
{
	tud_task_ext(1, false); // Sleep until a USB event or the next millisecond.
    // UAC2 CUR notification: class-specific interface request, master mute or volume.
    // Retry if the previous interrupt transfer is still busy. No notification
    // is echoed for host SET_CUR requests.
    if ((mute_notification_pending || volume_notification_pending) && tud_mounted() && !tud_suspended()) {
      uint16_t control = mute_notification_pending ? AUDIO20_FU_CTRL_MUTE : AUDIO20_FU_CTRL_VOLUME;
      const audio_interrupt_data_t event = {
        .v2 = {
          .bInfo = 0, // class-specific, interface recipient
          .bAttribute = AUDIO20_CS_REQ_CUR,
          .wValue = tu_htole16(control << 8),
          .wIndex = tu_htole16((UAC2_ENTITY_MIC_FEATURE_UNIT << 8) | ITF_NUM_AUDIO_CONTROL)
        }
      };
      if (tud_audio_int_write(&event)) {
          if (control == AUDIO20_FU_CTRL_MUTE) mute_notification_pending = false;
          else volume_notification_pending = false;
      }
    }
}

//----------------------------------------
//----------------------------------------

//----------------------------------------
// Tiny USB functions::
//----------------------------------------

//--------------------------------------------------------------------+
// Device callbacks
//--------------------------------------------------------------------+

// Invoked when device is mounted
void tud_mount_cb(void)
{
  if (usb_microphone_is_muted()) mute_notification_pending = true;
  if(usb_microphone_current_status_set_handler){
    usb_microphone_current_status_set_handler(BLINK_MOUNTED);
  }
}

// Invoked when device is unmounted
void tud_umount_cb(void)
{
  streaming = false;
  if(usb_microphone_current_status_set_handler){
    usb_microphone_current_status_set_handler(BLINK_NOT_MOUNTED);
  }
}

// Invoked when usb bus is suspended
// remote_wakeup_en : if host allow us  to perform remote wakeup
// Within 7ms, device must draw an average of current less than 2.5 mA from bus
void tud_suspend_cb(bool remote_wakeup_en)
{
  (void)remote_wakeup_en;
  if(usb_microphone_current_status_set_handler){
    usb_microphone_current_status_set_handler(BLINK_SUSPENDED);
  }
}

// Invoked when usb bus is resumed
void tud_resume_cb(void)
{
  if(usb_microphone_current_status_set_handler){
    usb_microphone_current_status_set_handler(tud_mounted() ? (streaming ? BLINK_STREAMING : BLINK_MOUNTED) : BLINK_NOT_MOUNTED);
  }
}

//--------------------------------------------------------------------+
// Application Callback API Implementations
//--------------------------------------------------------------------+

// The capture task supplies frames through the shared ring buffer.

bool usb_microphone_streaming(void) { return streaming && tud_audio_mounted() && !tud_suspended(); }

bool tud_audio_set_itf_cb(uint8_t rhport, tusb_control_request_t const *req) {
    (void)rhport;
    if (tu_u16_low(req->wIndex) != ITF_NUM_AUDIO_STREAMING_MIC) return true;
    uint8_t alt = tu_u16_low(req->wValue);
    if (alt > 2) return false;
    streaming = alt != 0;
    if (usb_microphone_current_status_set_handler)
        usb_microphone_current_status_set_handler(streaming ? BLINK_STREAMING : BLINK_MOUNTED);
    if (streaming && usb_microphone_current_resolution_set_handler)
        usb_microphone_current_resolution_set_handler(alt == 1 ? 16 : 24);
    return true;
}

bool tud_audio_set_itf_close_ep_cb(uint8_t rhport, tusb_control_request_t const *req) {
    (void)rhport;
    if (tu_u16_low(req->wIndex) == ITF_NUM_AUDIO_STREAMING_MIC) {
        streaming = false;
        if (usb_microphone_current_status_set_handler) usb_microphone_current_status_set_handler(BLINK_MOUNTED);
    }
    return true;
}

// UAC2 requests address a Clock Source or Feature Unit on the AC interface.
// CUR is request 0x01 in either direction; RANGE is 0x02 (device-to-host).
// All wire values are explicitly little-endian. The capture pipeline is unchanged.
static void put_le16(uint8_t *p, uint16_t value)
{
    p[0] = (uint8_t)value;
    p[1] = (uint8_t)(value >> 8);
}

static void put_le32(uint8_t *p, uint32_t value)
{
    put_le16(p, (uint16_t)value);
    put_le16(p + 2, (uint16_t)(value >> 16));
}

static bool valid_rate(uint32_t rate)
{
    for (unsigned i = 0; i < MIC_UAC2_N_SAMPLE_RATES; ++i)
        if (sample_rates[i] == rate) return true;
    return false;
}

static bool audio_set_entity_request(uint8_t rhport, tusb_control_request_t const *req, uint8_t *buf)
{
    (void)rhport;
    uint8_t entity = tu_u16_high(req->wIndex);
    uint8_t ch = tu_u16_low(req->wValue), ctrl = tu_u16_high(req->wValue);
    if (tu_u16_low(req->wIndex) != ITF_NUM_AUDIO_CONTROL || ch != 0 ||
        req->bRequest != AUDIO20_CS_REQ_CUR || !buf) return false;

    if (entity == UAC2_ENTITY_MIC_CLOCK) {
        if (ctrl != AUDIO20_CS_CTRL_SAM_FREQ || req->wLength != 4) return false;
        uint32_t rate = (uint32_t)buf[0] | ((uint32_t)buf[1] << 8) |
                        ((uint32_t)buf[2] << 16) | ((uint32_t)buf[3] << 24);
        if (!valid_rate(rate)) return false;
        if (rate != current_sample_rate) {
            if (usb_microphone_current_sample_rate_set_handler &&
                !usb_microphone_current_sample_rate_set_handler(rate)) return false;
            current_sample_rate = rate;
        }
        return true;
    }
    if (entity != UAC2_ENTITY_MIC_FEATURE_UNIT) return false;
    if (ctrl == AUDIO20_FU_CTRL_MUTE && req->wLength == 1 && buf[0] <= 1) {
        mute[0] = buf[0];
        if (usb_microphone_mute_set_handler) usb_microphone_mute_set_handler(0, mute[0]);
        // A host-originated change supersedes an unsent local notification.
        mute_notification_pending = false;
        return true;
    }
    if (ctrl == AUDIO20_FU_CTRL_VOLUME && req->wLength == 2) {
        int32_t db = (int16_t)((uint16_t)buf[0] | ((uint16_t)buf[1] << 8));
        set_master_volume(db, false);
        return true;
    }
    return false;
}

static bool audio_get_entity_request(uint8_t rhport, tusb_control_request_t const *req)
{
    uint8_t entity = tu_u16_high(req->wIndex);
    uint8_t ch = tu_u16_low(req->wValue), ctrl = tu_u16_high(req->wValue);
    if (tu_u16_low(req->wIndex) != ITF_NUM_AUDIO_CONTROL || ch != 0) return false;
    if (entity == UAC2_ENTITY_MIC_CLOCK) {
        if (ctrl == AUDIO20_CS_CTRL_SAM_FREQ) {
            if (req->bRequest == AUDIO20_CS_REQ_CUR) {
                uint8_t payload[4];
                put_le32(payload, current_sample_rate);
                return tud_audio_buffer_and_schedule_control_xfer(rhport, req, payload, sizeof(payload));
            }
            if (req->bRequest == AUDIO20_CS_REQ_RANGE) {
                // Discrete, non-overlapping subranges: MIN = MAX, RES = 0.
                // Allow a short wLength (e.g. 2 bytes to query range count).
                uint8_t payload[2 + 12 * MIC_UAC2_N_SAMPLE_RATES];
                put_le16(payload, MIC_UAC2_N_SAMPLE_RATES);
                for (unsigned i = 0; i < MIC_UAC2_N_SAMPLE_RATES; ++i) {
                    put_le32(payload + 2 + 12 * i, sample_rates[i]);
                    put_le32(payload + 6 + 12 * i, sample_rates[i]);
                    put_le32(payload + 10 + 12 * i, 0);
                }
                return tud_audio_buffer_and_schedule_control_xfer(rhport, req, payload, sizeof(payload));
            }
        }
        if (ctrl == AUDIO20_CS_CTRL_CLK_VALID && req->bRequest == AUDIO20_CS_REQ_CUR) {
            uint8_t valid = 1; // Internal programmable clock is available.
            return tud_audio_buffer_and_schedule_control_xfer(rhport, req, &valid, sizeof(valid));
        }
        return false;
    }
    if (entity != UAC2_ENTITY_MIC_FEATURE_UNIT) return false;
    if (ctrl == AUDIO20_FU_CTRL_MUTE && req->bRequest == AUDIO20_CS_REQ_CUR) {
        uint8_t m = mute[0];
        return tud_audio_buffer_and_schedule_control_xfer(rhport, req, &m, sizeof(m));
    }
    if (ctrl == AUDIO20_FU_CTRL_VOLUME) {
        if (req->bRequest == AUDIO20_CS_REQ_CUR) {
            uint8_t payload[2];
            put_le16(payload, volume[0]);
            return tud_audio_buffer_and_schedule_control_xfer(rhport, req, payload, sizeof(payload));
        }
        if (req->bRequest == AUDIO20_CS_REQ_RANGE) {
            // One signed 8.8 dB subrange, -90 to 0 dB in steps of 1 dB.
            uint8_t payload[8];
            put_le16(payload, 1);
            put_le16(payload + 2, (uint16_t)(-90 * 256));
            put_le16(payload + 4, 0);
            put_le16(payload + 6, 256);
            return tud_audio_buffer_and_schedule_control_xfer(rhport, req, payload, sizeof(payload));
        }
    }
    return false;
}

// UAC2 sample frequency is a Clock Source control, not an endpoint control.
// Neither streaming endpoint advertises a class-specific endpoint control.
bool tud_audio_set_req_ep_cb(uint8_t rhport, tusb_control_request_t const *req, uint8_t *buf)
{
    (void)rhport; (void)req; (void)buf;
    return false;
}

bool tud_audio_get_req_ep_cb(uint8_t rhport, tusb_control_request_t const *req)
{
    (void)rhport; (void)req;
    return false;
}

// Debugger-visible diagnostics; no logging on the real-time audio path.
volatile uint32_t usb_mic_entity_get_ok, usb_mic_entity_get_rejected;
volatile uint32_t usb_mic_entity_set_ok, usb_mic_entity_set_rejected;
volatile uint16_t usb_mic_last_wValue, usb_mic_last_wIndex;
volatile uint8_t usb_mic_last_bRequest;

static void record_entity_request(tusb_control_request_t const *req)
{
    usb_mic_last_wValue = req->wValue;
    usb_mic_last_wIndex = req->wIndex;
    usb_mic_last_bRequest = req->bRequest;
}

bool tud_audio_set_req_entity_cb(uint8_t rhport, tusb_control_request_t const *req, uint8_t *buf)
{
    record_entity_request(req);
    bool ok = audio_set_entity_request(rhport, req, buf);
    if (ok) ++usb_mic_entity_set_ok;
    else ++usb_mic_entity_set_rejected;
    return ok;
}

bool tud_audio_get_req_entity_cb(uint8_t rhport, tusb_control_request_t const *req)
{
    record_entity_request(req);
    bool ok = audio_get_entity_request(rhport, req);
    if (ok) ++usb_mic_entity_get_ok;
    else ++usb_mic_entity_get_rejected;
    return ok;
}
