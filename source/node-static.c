#include <stdio.h>
#include "metacall.h"

// #if defined(WIN32) || defined(_WIN32)
// 	#define EXPORT __declspec(dllexport)
// #else
// 	#define EXPORT __attribute__((visibility("default")))
// #endif

// EXPORT char *string_function(void) {
//     return "node-static";
// }

#include "libnode.h"

int main() {
    printf("\n");
    printf("================================================================\n");
    printf("  NODE STATIC TEST\n");
    printf("  -----------------\n");
    printf("  This simulates node.exe with libnode compiled STATICALLY\n");
    printf("  (baked into the executable). There is no separate libnode.so.\n");
    printf("  MetaCall will hook node_loader to use functions from THIS\n");
    printf("  process itself.\n");
    printf("================================================================\n");
    printf("  string_function() from this executable returns: \"%s\"\n", string_function());
    return load_node_static(&string_function);
}
