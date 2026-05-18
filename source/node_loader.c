#include <stdio.h>
#include <assert.h>

#include "libnode2.h"

char *node_loader() {
    printf("\n");
    printf("========================================================\n");
    printf("[NODE_LOADER] node_loader() function has been called!\n");
    printf("========================================================\n");
    printf("[NODE_LOADER] I need to call string_function(), but I was NOT\n");
    printf("              linked to any library at compile time.\n");
    printf("[NODE_LOADER] So how does string_function have an address?\n");
    printf("              Answer: MetaCall used PLT hooking to patch my\n");
    printf("              PLT/GOT so that string_function points to the\n");
    printf("              correct runtime (libnode2, node-static, or node-dynamic).\n");
    printf("\n");
    printf("[NODE_LOADER] string_function address = %p\n", string_function);
    printf("[NODE_LOADER] If this is NOT null/0x0, the PLT hook worked!\n");
    printf("\n");
    printf("[NODE_LOADER] Now calling string_function()...\n");
    fflush(stdout);

    char *str = string_function();

    printf("[NODE_LOADER] string_function() returned: \"%s\"\n", str);
    printf("[NODE_LOADER] This string tells us WHICH runtime we got connected to.\n");
    printf("========================================================\n\n");
    fflush(stdout);
    return str;
}
