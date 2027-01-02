from pathlib import Path
import tempfile,subprocess
app=Path(__file__).resolve().parents[1]
with tempfile.TemporaryDirectory() as tmp:
 p=Path(tmp); (p/'tusb.h').write_text(r'''
#pragma once
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#define CFG_TUSB_MCU 1
#include "tusb_config.h"
#define AUDIO20_CS_REQ_CUR 1
#define AUDIO20_CS_REQ_RANGE 2
#define AUDIO20_CS_CTRL_SAM_FREQ 1
#define AUDIO20_CS_CTRL_CLK_VALID 2
#define AUDIO20_FU_CTRL_MUTE 1
#define AUDIO20_FU_CTRL_VOLUME 2
#define TUSB_ROLE_DEVICE 1
#define TUSB_SPEED_FULL 1
#define tu_u16_low(v) ((uint8_t)(v))
#define tu_u16_high(v) ((uint8_t)((v)>>8))
#define tu_htole16(v) ((uint16_t)(v))
typedef struct {uint8_t role,speed;} tusb_rhport_init_t;
typedef struct {uint8_t bmRequestType,bRequest; uint16_t wValue,wIndex,wLength;} tusb_control_request_t;
typedef union { struct __attribute__((packed)){uint8_t bInfo,bAttribute;uint16_t wValue,wIndex;} v2; } audio_interrupt_data_t;
void tusb_init(int,const tusb_rhport_init_t*);
void tud_task_ext(int,bool);
bool tud_mounted(void),tud_suspended(void),tud_audio_mounted(void);
bool tud_audio_int_write(const audio_interrupt_data_t*);
bool tud_audio_buffer_and_schedule_control_xfer(uint8_t,const tusb_control_request_t*,void*,uint16_t);
'''); (p/'test.c').write_text(r'''
#include <assert.h>
#include "usb_microphone.c"
static uint8_t response[CFG_TUD_AUDIO_CTRL_BUF_SZ],notification[6]; static unsigned count, attempts, changes, callbacks; static bool busy, suspended; static int16_t last_gain;
void tusb_init(int p,const tusb_rhport_init_t* i){assert(i->speed==TUSB_SPEED_FULL);(void)p;}
void tud_task_ext(int p,bool b){(void)p;(void)b;}
bool tud_mounted(void){return true;}
bool tud_audio_mounted(void){return true;}
bool tud_suspended(void){return suspended;}
bool tud_audio_int_write(const audio_interrupt_data_t* d){attempts++;if(busy)return false;memcpy(notification,d,6);return true;}
bool tud_audio_buffer_and_schedule_control_xfer(uint8_t p,const tusb_control_request_t* r,void* data,uint16_t n){(void)p;assert(n<=sizeof response); count=n<r->wLength?n:r->wLength;memcpy(response,data,count);return true;}
static uint32_t rd32(const uint8_t*p){return p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
static bool lock_ok=true;
static bool rate_cb(uint32_t r){assert(valid_rate(r));changes++;return lock_ok;}
static void mute_cb(int8_t c,int8_t m){assert(c==0);assert(m==usb_microphone_is_muted());callbacks++;}
static void gain_cb(int8_t c,int16_t v){assert(c==0);last_gain=v;}
int main(void){
 usb_microphone_init();usb_microphone_set_current_sample_rate_set_handler(rate_cb);usb_microphone_set_mute_set_handler(mute_cb);usb_microphone_set_volume_set_handler(gain_cb);
 tusb_control_request_t r={.bRequest=2,.wIndex=0x0400,.wValue=0x0100,.wLength=74};
 assert(tud_audio_get_req_entity_cb(0,&r)&&count==74&&response[0]==6&&response[1]==0);
 for(unsigned i=0;i<6;i++){assert(rd32(response+2+12*i)==sample_rates[i]);assert(rd32(response+6+12*i)==sample_rates[i]);assert(rd32(response+10+12*i)==0);}
 r.wLength=64;assert(tud_audio_get_req_entity_cb(0,&r)&&count==64);
 r.wLength=2;assert(tud_audio_get_req_entity_cb(0,&r)&&count==2&&response[0]==6);
 r.bRequest=1;r.wLength=4;uint8_t b[4];
 for(unsigned i=0;i<6;i++){put_le32(b,sample_rates[i]);assert(tud_audio_set_req_entity_cb(0,&r,b));assert(tud_audio_get_req_entity_cb(0,&r)&&rd32(response)==sample_rates[i]);}
 assert(changes==6);
 lock_ok=false;put_le32(b,44100);
 assert(!tud_audio_set_req_entity_cb(0,&r,b)&&current_sample_rate==48000);
 lock_ok=true;put_le32(b,96000);assert(!tud_audio_set_req_entity_cb(0,&r,b));assert(current_sample_rate==48000);r.wLength=3;assert(!tud_audio_set_req_entity_cb(0,&r,b));
 r.wValue=0x0200;r.wLength=1;assert(tud_audio_get_req_entity_cb(0,&r)&&response[0]==1);assert(!tud_audio_set_req_entity_cb(0,&r,b));
 r.wIndex=0x0200;r.wLength=8;r.bRequest=2;assert(tud_audio_get_req_entity_cb(0,&r)&&count==8);assert(!memcmp(response,(uint8_t[]){1,0,0,0xa6,0,0,0,1},8));
 r.bRequest=1;r.wLength=2;put_le16(b,(uint16_t)(-20*256-192));assert(tud_audio_set_req_entity_cb(0,&r,b)&&last_gain==-21*256);assert(tud_audio_get_req_entity_cb(0,&r)&&response[1]==0xeb&&response[0]==0);
 r.wValue=0x0201;assert(!tud_audio_get_req_entity_cb(0,&r));assert(!tud_audio_set_req_entity_cb(0,&r,b));
 usb_microphone_toggle_mute();assert(usb_microphone_is_muted()&&callbacks==1);busy=true;usb_microphone_task();assert(attempts==1&&mute_notification_pending);busy=false;suspended=true;usb_microphone_task();assert(attempts==1);suspended=false;usb_microphone_task();assert(attempts==2&&!mute_notification_pending);assert(!memcmp(notification,(uint8_t[]){0,1,0,1,0,2},6));
 r.wValue=0x0100;r.wLength=1;r.bRequest=1;assert(tud_audio_get_req_entity_cb(0,&r)&&response[0]==1);b[0]=0;assert(tud_audio_set_req_entity_cb(0,&r,b)&&!usb_microphone_is_muted());usb_microphone_task();assert(attempts==2);
 usb_microphone_set_mute(true);assert(mute_notification_pending);assert(tud_audio_set_req_entity_cb(0,&r,b)&&!mute_notification_pending);usb_microphone_task();assert(attempts==2);
 usb_microphone_adjust_volume(1);
 assert(last_gain == -20*256 && volume_notification_pending);
 usb_microphone_task();
 assert(!volume_notification_pending && !memcmp(notification,(uint8_t[]){0,1,0,2,0,2},6));
 usb_microphone_adjust_volume(-1);
 assert(last_gain == -21*256);
 r.wValue=0x0200; r.wLength=2; put_le16(b,0);
 assert(tud_audio_set_req_entity_cb(0,&r,b) && !volume_notification_pending);
 usb_microphone_adjust_volume(1);
 assert(last_gain==0 && !volume_notification_pending);
 usb_microphone_adjust_volume(-100);
 assert(last_gain==-90*256 && volume_notification_pending);
 usb_microphone_toggle_mute();
 usb_microphone_task();
 assert(notification[3]==1 && volume_notification_pending);
 usb_microphone_task();
 assert(notification[3]==2 && !volume_notification_pending);
 puts("PASS: UAC2 clock, volume, mute, malformed requests, notification/retry/suspend and host override");
}
'''); subprocess.run(['gcc','-std=c11','-Wall','-Wextra','-Werror','-I'+str(p),'-I'+str(app/'inc'),'-I'+str(app/'src'),str(p/'test.c'),'-o',str(p/'test')],check=True);subprocess.run([str(p/'test')],check=True)
