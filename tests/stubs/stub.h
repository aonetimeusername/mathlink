#ifndef ML_STUB_H
#define ML_STUB_H
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <assert.h>
#include <gint/keycodes.h>
#define DWIDTH 396
#define C_WHITE 0xffff
#define C_BLACK 0
#define C_RGB(r,g,b) 0
#define GINT_CALL_NULL 0
#define KEYEV_DOWN 1
#define KEYEV_NONE 0
 typedef int font_t;
 typedef int usb_interface_t;
 typedef int timeout_t;
 typedef struct {int type,key;} key_event_t;
 typedef struct {uint32_t version,size,transfer;char application[16],type[16];} usb_fxlink_header_t;
static int queue_keys[300],queue_count,queue_pos,sent_questions;
static int restart_enabled,restart_calls;
static void gint_setrestart(int enabled){restart_enabled=enabled;restart_calls++;}
static bool fake_open,fake_message;
static const char *fake_body;
static const char *fake_type;
static usb_fxlink_header_t outgoing;
static int keycode_digit(int key){int keys[]={KEY_0,KEY_1,KEY_2,KEY_3,KEY_4,KEY_5,KEY_6,KEY_7,KEY_8,KEY_9};for(int i=0;i<10;i++)if(key==keys[i])return i;return -1;}
static key_event_t pollevent(void){return (key_event_t){KEYEV_DOWN,queue_pos<queue_count?queue_keys[queue_pos++]:KEY_MENU};}
static void dfont(const font_t *f){(void)f;}
static void dclear(int c){(void)c;}
static void drect(int a,int b,int c,int d,int e){(void)a;(void)b;(void)c;(void)d;(void)e;}
static void dline(int a,int b,int c,int d,int e){(void)a;(void)b;(void)c;(void)d;(void)e;}
static void dtext(int a,int b,int c,const char *s){(void)a;(void)b;(void)c;(void)s;}
static void dprint(int a,int b,int c,const char *s,...){(void)a;(void)b;(void)c;(void)s;}
static void dupdate(void){}
static void sleep_ms(int n){(void)n;}
static int usb_open(const usb_interface_t **i,int c){(void)i;(void)c;return 0;}
static bool usb_is_open(void){return fake_open;}
static void usb_close(void){}
static int timeout_make_ms(int n){return n;}
static int usb_ff_bulk_output(void){return 0;}
static int usb_ff_bulk_input(void){return 0;}
static void usb_fxlink_fill_header(usb_fxlink_header_t *h,const char *a,const char *t,size_t s){memset(h,0,sizeof *h);strncpy(h->application,a,16);strncpy(h->type,t,16);h->size=s;}
static int usb_write_sync_timeout(int p,const void *s,size_t n,bool b,timeout_t *t){(void)p;(void)b;(void)t;if(n==sizeof outgoing){memcpy(&outgoing,s,n);if(!strcmp(outgoing.type,"question"))sent_questions++;}return n;}
static int usb_commit_sync_timeout(int p,timeout_t *t){(void)p;(void)t;return 0;}
static bool usb_fxlink_handle_messages(usb_fxlink_header_t *h){if(!fake_message)return false;fake_message=false;usb_fxlink_fill_header(h,"mathlink",fake_type,strlen(fake_body));return true;}
static int usb_read_sync_timeout(int p,void *out,size_t n,bool b,timeout_t *t){(void)p;(void)b;(void)t;memcpy(out,fake_body,n);return n;}
static void usb_fxlink_drop_transaction(void){}
static void usb_fxlink_screenshot(bool b){(void)b;}
#endif
