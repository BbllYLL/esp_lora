#ifndef __APP_WIFI_H__
#define __APP_WIFI_H__


#ifdef __cplusplus
extern "C" {
#endif

#include "myconfig.h"

#define JSON_QUEUE_LEN      32

#define JSON_HEAD_ID        "jsonid"
#define JSON_HEAD_ID_QUERY  "query"
#define JSON_HEAD_ID_SET    "set"

void app_wifi_init(void);
#endif