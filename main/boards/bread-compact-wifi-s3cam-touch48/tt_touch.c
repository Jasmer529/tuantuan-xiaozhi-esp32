#include "tt_touch.h"

#define TT_TOUCH_DEBOUNCE_MS 50
#define TT_TOUCH_LONG_MS 900
#define TT_TOUCH_DOUBLE_MS 320

TT_TouchEvent tt_touch_update(TT_Touch *touch, bool raw_touched, uint32_t now_ms)
{
    if (touch == 0) {
        return TT_TOUCH_NONE;
    }

    if (raw_touched != touch->last_raw) {
        touch->last_raw = raw_touched;
        touch->changed_ms = now_ms;
    }
    if (raw_touched != touch->stable && (uint32_t)(now_ms - touch->changed_ms) >= TT_TOUCH_DEBOUNCE_MS) {
        touch->stable = raw_touched;
        if (raw_touched) {
            if (touch->phase == TT_TOUCH_WAIT_SECOND &&
                (uint32_t)(touch->changed_ms - touch->released_ms) <= TT_TOUCH_DOUBLE_MS) {
                touch->phase = TT_TOUCH_DOUBLE_HELD;
                return TT_TOUCH_DOUBLE;
            }
            if (touch->phase == TT_TOUCH_IDLE) {
                touch->phase = TT_TOUCH_FIRST_DOWN;
                touch->pressed_ms = now_ms;
            }
        } else if (touch->phase == TT_TOUCH_FIRST_DOWN) {
            touch->phase = TT_TOUCH_WAIT_SECOND;
            touch->released_ms = now_ms;
        } else {
            touch->phase = TT_TOUCH_IDLE;
        }
    }

    if (touch->phase == TT_TOUCH_FIRST_DOWN && (uint32_t)(now_ms - touch->pressed_ms) >= TT_TOUCH_LONG_MS) {
        touch->phase = TT_TOUCH_LONG_HELD;
        return TT_TOUCH_LONG;
    }
    if (touch->phase == TT_TOUCH_WAIT_SECOND && (uint32_t)(now_ms - touch->released_ms) > TT_TOUCH_DOUBLE_MS &&
        !(raw_touched && (uint32_t)(touch->changed_ms - touch->released_ms) <= TT_TOUCH_DOUBLE_MS)) {
        touch->phase = TT_TOUCH_IDLE;
        return TT_TOUCH_SINGLE;
    }
    if (touch->phase == TT_TOUCH_SUPPRESSED && !touch->stable && !raw_touched) {
        touch->phase = TT_TOUCH_IDLE;
    }
    return TT_TOUCH_NONE;
}

void tt_touch_cancel(TT_Touch *touch)
{
    if (touch == 0) {
        return;
    }
    touch->phase = (touch->stable || touch->last_raw) ? TT_TOUCH_SUPPRESSED : TT_TOUCH_IDLE;
}
