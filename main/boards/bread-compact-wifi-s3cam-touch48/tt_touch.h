#ifndef TT_TOUCH_H
#define TT_TOUCH_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    TT_TOUCH_NONE,
    TT_TOUCH_SINGLE,
    TT_TOUCH_LONG,
    TT_TOUCH_DOUBLE,
} TT_TouchEvent;

typedef enum {
    TT_TOUCH_IDLE,
    TT_TOUCH_FIRST_DOWN,
    TT_TOUCH_WAIT_SECOND,
    TT_TOUCH_LONG_HELD,
    TT_TOUCH_DOUBLE_HELD,
    TT_TOUCH_SUPPRESSED,
} TT_TouchPhase;

typedef struct {
    bool stable;
    bool last_raw;
    uint32_t changed_ms;
    uint32_t pressed_ms;
    uint32_t released_ms;
    TT_TouchPhase phase;
} TT_Touch;

/* Poll regularly, including while released, so a pending single can mature. */
TT_TouchEvent tt_touch_update(TT_Touch *touch, bool raw_touched, uint32_t now_ms);

/* Discard a pending gesture after a higher priority input, until release. */
void tt_touch_cancel(TT_Touch *touch);

#ifdef __cplusplus
}
#endif

#endif
