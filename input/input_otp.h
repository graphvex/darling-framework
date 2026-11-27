#ifndef DARLING_INPUT_INPUT_OTP_H
#define DARLING_INPUT_INPUT_OTP_H

/**
 * darling/input/input_otp.h -- multi-slot one-time passcode InputOTP widget
 * inheriting Panel at offset 0.
 */

#include "vex.h"
#include "panel/panel.h"

;;CLASSNAME("InputOTP")

typedef struct InputOTP InputOTP;

typedef fn (*InputOTPChangeFn)(InputOTP *otp, string code, any userdata);
typedef fn (*InputOTPCompleteFn)(InputOTP *otp, string code, any userdata);

InputOTP *InputOTP_0();
InputOTP *InputOTP_1(u32 slotCount);
InputOTP *InputOTP_3(u32 slotCount, f32 width, f32 height);
#define InputOTP(...) CONSTRUCTOR_DISPATCH(InputOTP, __VA_ARGS__)

fn InputOTP_destroy(InputOTP *otp);
Panel *InputOTP_panel(const InputOTP *otp);

fn InputOTP_setValue(InputOTP *otp, string code);
string InputOTP_value(const InputOTP *otp);
fn InputOTP_clear(InputOTP *otp);
u32 InputOTP_slotCount(const InputOTP *otp);
bool InputOTP_isComplete(const InputOTP *otp);

fn InputOTP_onChange(InputOTP *otp, InputOTPChangeFn cb, any userdata);
fn InputOTP_onComplete(InputOTP *otp, InputOTPCompleteFn cb, any userdata);

#endif
