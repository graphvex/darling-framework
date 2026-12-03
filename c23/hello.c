#include "vex.h"
#include "re/type/re_type.h"
#include <stdio.h>
#include <stdlib.h>
#include "drawable/object_3d.h"

;;DEFINITION
/** Minimal C23 smoke entry point verifying darling header inclusion. */

;;OVERVIEW
/**
 * MODULE: Hello (c23/hello.c)
 * Entry: main() prints a greeting after including drawable/object_3d.h.
 */

i32 main() {
    print("hello world!");
}
