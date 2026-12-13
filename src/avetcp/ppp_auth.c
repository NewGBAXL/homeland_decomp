/* AVE-TCP: a name-to-value lookup over a null-terminated table, plus two
 * stubs. */
#include "types.h"

typedef struct NamedEntry {
    const char* name;
    void* value;
} NamedEntry;

extern NamedEntry lbl_80175F38[];
int AT_strcmp(const char* a, const char* b); /* compares two names (0: equal) */

void AT_PPP_AUTH_Term(void) {
}



int AT_PPP_AUTH_Init(void) {
    return 0;
}



void* AT_PPP_AUTH_GetPassword(const char* key) {
    NamedEntry* p = lbl_80175F38;
    while (p->name) {
        if (AT_strcmp(key, p->name) == 0) {
            return p->value;
        }
        p++;
    }
    return 0;
}
