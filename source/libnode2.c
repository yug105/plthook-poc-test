#include "libnode2.h"

#include <stdio.h>

char *string_function(void) {
    printf("[LIBNODE2] string_function() called -> returning \"libnode2\"\n");
    printf("          (This is the standalone runtime library loaded by MetaCall)\n");
    return "libnode2";
}

char *string_function2(void) {
    printf("[LIBNODE2] string_function2() called -> returning \"libnode2\"\n");
    return "libnode2";
}
