#include <stdio.h>
#include <string.h>
#include <assert.h>

#include <plthook.h>
#include "dynlib.h"

typedef char *(*string_function_ptr)(void);

string_function_ptr node_loader_fp = NULL;
string_function_ptr string_fp = NULL;
string_function_ptr string_fp2 = NULL;

int load_normal_executable() {
    plthook_t *plthook_node_loader;
    dyn_handle_t libnode2, node_loader;

    printf("\n");
    printf("############################################################\n");
    printf("# SCENARIO: Normal Executable (not running inside Node.js) #\n");
    printf("############################################################\n");
    printf("\n");
    printf("[STEP 1] We are a normal program, NOT node.exe.\n");
    printf("         MetaCall needs to use Node.js, so it must load libnode2\n");
    printf("         (which simulates the real libnode / Node.js library).\n\n");

    printf("[STEP 2] Loading libnode2 (the runtime library) dynamically...\n");
    if (dyn_open(DYN_LIBRARY_PATH("./", "libnode2"), RTLD_GLOBAL | RTLD_LAZY, &libnode2) != 0) {
        return 1;
    }
    printf("         SUCCESS: libnode2 loaded.\n\n");

    printf("[STEP 3] Loading node_loader (the MetaCall plugin that uses libnode2)...\n");
    printf("         IMPORTANT: node_loader was compiled WITHOUT linking to libnode2!\n");
    printf("         So right now, node_loader's string_function() points to NOTHING.\n");
    if (dyn_open(DYN_LIBRARY_PATH("./", "node_loader"), RTLD_GLOBAL | RTLD_LAZY, &node_loader) != 0) {
        return 2;
    }
    printf("         SUCCESS: node_loader loaded (but its symbols are unresolved).\n\n");

    if (dyn_sym(node_loader, "node_loader", (void (**)(void))&node_loader_fp) != 0) {
        return 3;
    }

    printf("[STEP 4] Getting function pointers from libnode2 to use for hooking...\n");
    assert(dyn_sym(libnode2, "string_function", (void (**)(void))&string_fp) == 0);
    printf("         Found string_function at address: %p\n", (void*)string_fp);
    assert(strcmp("libnode2", string_fp()) == 0);
    assert(dyn_sym(libnode2, "string_function2", (void (**)(void))&string_fp2) == 0);
    printf("         Found string_function2 at address: %p\n", (void*)string_fp2);
    assert(strcmp("libnode2", string_fp2()) == 0);
    printf("         Both functions confirmed working.\n\n");

    printf("[STEP 5] NOW THE KEY PART: PLT Hooking!\n");
    printf("         We open node_loader's PLT (Procedure Linkage Table).\n");
    printf("         We're going to MANUALLY fill the entries to point to libnode2.\n\n");
    {
        if (plthook_open_by_handle(&plthook_node_loader, node_loader) != 0) {
            printf("plthook_open error: %s\n", plthook_error());
            return -1;
        }

        unsigned int pos = 0;
        const char *name;
        void **addr;

        printf("         Walking through node_loader's PLT entries:\n");
        printf("         ------------------------------------------\n");
        while (plthook_enum(plthook_node_loader, &pos, &name, &addr) == 0) {
            printf("         PLT[%2d]: %-25s -> GOT addr: %p\n", pos, name, addr);
            if (strcmp("string_function", name) == 0) {
                printf("                  ^^^ MATCH! Replacing with libnode2's version (%p)\n", (void*)string_fp);
                if (plthook_replace(plthook_node_loader, "string_function", (void*)string_fp, (void**)NULL) != 0) {
                    printf("plthook_replace error: %s\n", plthook_error());
                    plthook_close(plthook_node_loader);
                    return -1;
                }
                printf("                  HOOKED SUCCESSFULLY!\n");
            }
            if (strcmp("string_function2", name) == 0) {
                printf("                  ^^^ MATCH! Replacing with libnode2's version (%p)\n", (void*)string_fp2);
                if (plthook_replace(plthook_node_loader, "string_function2", (void*)string_fp2, (void**)NULL) != 0) {
                    printf("plthook_replace error: %s\n", plthook_error());
                    plthook_close(plthook_node_loader);
                    return -1;
                }
                printf("                  HOOKED SUCCESSFULLY!\n");
            }
        }
        printf("         ------------------------------------------\n\n");
    }

    printf("[STEP 6] Now let's TEST it! Calling node_loader()...\n");
    printf("         node_loader will internally call string_function().\n");
    printf("         Thanks to our PLT hook, it will call libnode2's version.\n");
    char *str = node_loader_fp();
    printf("[STEP 7] RESULT: node_loader returned: \"%s\"\n", str);
    assert(strcmp(str, "libnode2") == 0);
    printf("         ASSERTION PASSED: Got \"libnode2\" as expected!\n\n");

    printf("[STEP 8] Cleaning up.\n");
    plthook_close(plthook_node_loader);
    dyn_close(node_loader);
    dyn_close(libnode2);
    printf("         Done!\n");
    printf("############################################################\n\n");

    return 0;
}

int load_node_dynamic(void) {
    plthook_t *plthook_node_loader;
    dyn_handle_t libnode, node_loader;

    printf("\n");
    printf("############################################################\n");
    printf("# SCENARIO: Node.js compiled DYNAMICALLY (with libnode.so) #\n");
    printf("############################################################\n");
    printf("\n");
    printf("[STEP 1] We are running INSIDE node.exe, built with a SHARED libnode.\n");
    printf("         The Node.js runtime is ALREADY running.\n");
    printf("         PROBLEM: Loading another libnode = TWO runtimes = CRASH!\n");
    printf("         SOLUTION: Reuse the EXISTING libnode.\n\n");

    printf("[STEP 2] Getting handle to the ALREADY LOADED libnode...\n");
    if (dyn_open(DYN_LIBRARY_PATH("./", "libnode"), RTLD_GLOBAL | RTLD_LAZY, &libnode) != 0) {
        return 1;
    }
    printf("         Got libnode handle.\n\n");

    printf("[STEP 3] Loading node_loader plugin (NOT linked to any libnode)...\n");
    if (dyn_open(DYN_LIBRARY_PATH("./", "node_loader"), RTLD_GLOBAL | RTLD_LAZY, &node_loader) != 0) {
        return 2;
    }
    printf("         node_loader loaded with unresolved symbols.\n\n");

    if (dyn_sym(node_loader, "node_loader", (void (**)(void))&node_loader_fp) != 0) {
        return 3;
    }

    printf("[STEP 4] Getting string_function from node.exe's libnode...\n");
    assert(dyn_sym(libnode, "string_function", (void (**)(void))&string_fp) == 0);
    printf("         Found at: %p, returns: \"%s\"\n", (void*)string_fp, string_fp());
    assert(strcmp("node-dynamic", string_fp()) == 0);
    printf("         (Note: this libnode does NOT have string_function2 --\n");
    printf("          different API version, showing hooking is flexible.)\n\n");

    printf("[STEP 5] PLT Hooking: Redirecting node_loader to node.exe's libnode...\n\n");
    {
        if (plthook_open_by_handle(&plthook_node_loader, node_loader) != 0) {
            printf("plthook_open error: %s\n", plthook_error());
            return -1;
        }

        unsigned int pos = 0;
        const char *name;
        void **addr;

        printf("         Walking node_loader's PLT entries:\n");
        printf("         ------------------------------------------\n");
        while (plthook_enum(plthook_node_loader, &pos, &name, &addr) == 0) {
            printf("         PLT[%2d]: %-25s -> GOT addr: %p\n", pos, name, addr);
            if (strcmp("string_function", name) == 0) {
                printf("                  ^^^ MATCH! Hooking to node.exe's libnode (%p)\n", (void*)string_fp);
                if (plthook_replace(plthook_node_loader, "string_function", (void*)string_fp, (void**)NULL) != 0) {
                    printf("plthook_replace error: %s\n", plthook_error());
                    plthook_close(plthook_node_loader);
                    return -1;
                }
                printf("                  HOOKED!\n");
            }
        }
        printf("         ------------------------------------------\n\n");
    }

    printf("[STEP 6] Testing: calling node_loader()...\n");
    char *str = node_loader_fp();
    printf("[STEP 7] RESULT: \"%s\"\n", str);
    assert(strcmp(str, "node-dynamic") == 0);
    printf("         ASSERTION PASSED! Reused existing runtime, no crash!\n\n");

    printf("[STEP 8] Cleaning up.\n");
    plthook_close(plthook_node_loader);
    dyn_close(node_loader);
    dyn_close(libnode);
    printf("         Done!\n");
    printf("############################################################\n\n");

    return 0;
}

int load_node_static(char *(*string_function_static)(void)) {
    plthook_t *plthook_node_loader;
    dyn_handle_t current_process, node_loader;

    printf("\n");
    printf("############################################################\n");
    printf("# SCENARIO: Node.js compiled STATICALLY (libnode baked in) #\n");
    printf("############################################################\n");
    printf("\n");
    printf("[STEP 1] We are running INSIDE node.exe, but libnode is compiled\n");
    printf("         STATICALLY into the executable. No separate libnode.so.\n");
    printf("         PROBLEM: node_loader needs string_function() but there's\n");
    printf("         no library to load — it lives inside node.exe itself!\n");
    printf("         SOLUTION: Hook node_loader to point at the CURRENT PROCESS.\n\n");

    dyn_symbol_info(string_function_static);

    printf("[STEP 2] Getting handle to the CURRENT PROCESS (node.exe itself)...\n");
    printf("         dlopen(NULL) gives us a handle to our own executable.\n");
    current_process = dyn_current_process_handle();
    printf("         Got process handle.\n\n");

    printf("[STEP 3] Loading node_loader plugin...\n");
    if (dyn_open(DYN_LIBRARY_PATH("./", "node_loader"), RTLD_GLOBAL | RTLD_LAZY, &node_loader) != 0) {
        return 2;
    }
    printf("         node_loader loaded (symbols still unresolved).\n\n");

    if (dyn_sym(node_loader, "node_loader", (void (**)(void))&node_loader_fp) != 0) {
        return 3;
    }

    printf("[STEP 4] Looking up string_function in the CURRENT PROCESS...\n");
    assert(dyn_sym(current_process, "string_function", (void (**)(void))&string_fp) == 0);
    printf("         Found at: %p\n", (void*)string_fp);
    printf("         Direct pointer from main: %p\n", (void*)string_function_static);
    assert(string_function_static == string_fp);
    printf("         They match! Same function, found via dlsym(NULL, ...).\n");
    assert(strcmp("node-static", string_fp()) == 0);
    printf("         Returns \"node-static\" as expected.\n\n");

    printf("[STEP 5] PLT Hooking: Redirecting node_loader to process symbols...\n\n");
    {
        if (plthook_open_by_handle(&plthook_node_loader, node_loader) != 0) {
            printf("plthook_open error: %s\n", plthook_error());
            return -1;
        }

        unsigned int pos = 0;
        const char *name;
        void **addr;

        printf("         Walking node_loader's PLT entries:\n");
        printf("         ------------------------------------------\n");
        while (plthook_enum(plthook_node_loader, &pos, &name, &addr) == 0) {
            printf("         PLT[%2d]: %-25s -> GOT addr: %p\n", pos, name, addr);
            if (strcmp("string_function", name) == 0) {
                printf("                  ^^^ MATCH! Hooking to current process (%p)\n", (void*)string_fp);
                if (plthook_replace(plthook_node_loader, "string_function", (void*)string_fp, (void**)NULL) != 0) {
                    printf("plthook_replace error: %s\n", plthook_error());
                    plthook_close(plthook_node_loader);
                    return -1;
                }
                printf("                  HOOKED!\n");
            }
        }
        printf("         ------------------------------------------\n\n");
    }

    printf("[STEP 6] Testing: calling node_loader()...\n");
    char *str = node_loader_fp();
    printf("[STEP 7] RESULT: \"%s\"\n", str);
    assert(strcmp(str, "node-static") == 0);
    printf("         ASSERTION PASSED! Used function baked into node.exe!\n\n");

    printf("[STEP 8] Cleaning up.\n");
    plthook_close(plthook_node_loader);
    dyn_close(node_loader);
    printf("         Done!\n");
    printf("############################################################\n\n");

    return 0;
}
