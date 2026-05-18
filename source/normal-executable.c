#include <stdio.h>
#include "metacall.h"

int main() {
    printf("\n");
    printf("================================================================\n");
    printf("  NORMAL EXECUTABLE TEST\n");
    printf("  -----------------------\n");
    printf("  This program is a NORMAL app (not node.exe).\n");
    printf("  MetaCall will load libnode2 fresh and hook node_loader to it.\n");
    printf("================================================================\n");
    return load_normal_executable();
}
