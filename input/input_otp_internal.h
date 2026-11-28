#ifndef DARLING_INPUT_INPUT_OTP_INTERNAL_H
#define DARLING_INPUT_INPUT_OTP_INTERNAL_H

/**
 * darling/input/input_otp_internal.h -- internal storage layout for InputOTP
 * inheriting Panel at offset 0.
 */

#include "vex.h"
#include "input/input_otp.h"
#include "panel/panel_element.h"

#define INPUT_OTP_MIN_SLOTS     1u
#define INPUT_OTP_DEFAULT_SLOTS 6u
#define INPUT_OTP_MAX_SLOTS     12u

/**
 * InputOTP storage inheriting Panel at offset 0.
 *
 * Panel base                   - embedded host Panel at offset 0
 * u32 slotCount                - active digit slot count clamped [1, 12]
 * u32 activeSlot               - currently targeted slot index
 * Panel **slotPanels           - owned array of child digit box Panels
 * Label **slotLabels           - owned array of digit Labels (one per box)
 * utf8 digits[]                - per-slot ASCII digit or '\0'
 * utf8 digitStrings[][2]       - NUL-terminated 1-char text backing each Label
 * utf8 valueBuf[]              - contiguous NUL-terminated entered digits
 * InputOTPChangeFn onChangeCb  - digit change callback
 * any onChangeUd               - change callback userdata
 * InputOTPCompleteFn onCompleteCb - completion callback when all slots filled
 * any onCompleteUd             - completion callback userdata
 */
struct InputOTP {
    ContentPanel base;
    u32 slotCount;
    u32 activeSlot;
    Panel **slotPanels;
    Label **slotLabels;
    utf8 digits[INPUT_OTP_MAX_SLOTS];
    utf8 digitStrings[INPUT_OTP_MAX_SLOTS][2];
    utf8 valueBuf[INPUT_OTP_MAX_SLOTS + 1u];
    InputOTPChangeFn onChangeCb;
    any onChangeUd;
    InputOTPCompleteFn onCompleteCb;
    any onCompleteUd;
};

#endif
