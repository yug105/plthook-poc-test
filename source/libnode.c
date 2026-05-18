#include "libnode.h"

#include <stdio.h>
#include <stdlib.h>

char *string_function(void) {
#ifdef NODE_STATIC
    printf("[LIBNODE] string_function() called -> returning \"node-static\"\n");
    printf("         (This is the version compiled INTO the executable)\n");
    return "node-static";
#else
    printf("[LIBNODE] string_function() called -> returning \"node-dynamic\"\n");
    printf("         (This is the SHARED LIBRARY version, libnode.so)\n");
    return "node-dynamic";
#endif
}

free_ptr random_function_for_compiling_with_libc_as_dependency(void) {
    return &free;
}
