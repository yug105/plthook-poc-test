#include <stdio.h>
#include "metacall.h"

int main() {
    printf("\n");
    printf("================================================================\n");
    printf("  NODE DYNAMIC TEST\n");
    printf("  ------------------\n");
    printf("  This simulates node.exe compiled with a SHARED libnode.so.\n");
    printf("  MetaCall will hook node_loader to reuse the existing libnode\n");
    printf("  instead of loading a duplicate (which would crash).\n");
    printf("================================================================\n");
    return load_node_dynamic();
}
