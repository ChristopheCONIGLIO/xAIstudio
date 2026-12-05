#include "../vendor/duktape/duktape.h"
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <setjmp.h>
#include <time.h>

typedef union Block Block;
union Block {
#if defined(_MSC_VER)
#if defined(_WIN64)
    __declspec(align(16)) unsigned char align;
#else
    __declspec(align(8)) unsigned char align;
#endif
#else
    max_align_t align;
#endif
    struct { size_t size; Block *prev, *next; } h;
};
typedef struct {
    Block *head;
    size_t bytes;
    clock_t start;
    unsigned interrupts;
    int timed_out;
    jmp_buf fatal;
    const char *source, *args, *expected;
    char *error;
    size_t error_cap;
} Sandbox;

#define LAB_JS_HEAP_LIMIT (8u * 1024u * 1024u)

static void set_error(Sandbox *s, const char *message) {
    if (s->error_cap) snprintf(s->error, s->error_cap, "%s", message ? message : "JavaScript error");
}
static void *lab_alloc(void *udata, duk_size_t size) {
    Sandbox *s = (Sandbox *)udata;
    Block *p;
    if (!size || size > LAB_JS_HEAP_LIMIT || s->bytes > LAB_JS_HEAP_LIMIT - size) return NULL;
    p = (Block *)malloc(sizeof(Block) + size);
    if (!p) return NULL;
    p->h.size = size; p->h.prev = NULL; p->h.next = s->head;
    if (s->head) s->head->h.prev = p;
    s->head = p; s->bytes += size;
    return p + 1;
}
static void lab_free(void *udata, void *ptr) {
    Sandbox *s = (Sandbox *)udata;
    Block *p;
    if (!ptr) return;
    p = ((Block *)ptr) - 1;
    if (p->h.prev) p->h.prev->h.next = p->h.next;
    else s->head = p->h.next;
    if (p->h.next) p->h.next->h.prev = p->h.prev;
    s->bytes -= p->h.size;
    free(p);
}
static void *lab_realloc(void *udata, void *ptr, duk_size_t size) {
    Block *p; void *replacement;
    if (!ptr) return lab_alloc(udata, size);
    if (!size) { lab_free(udata, ptr); return NULL; }
    p = ((Block *)ptr) - 1;
    if (size <= p->h.size) return ptr;
    replacement = lab_alloc(udata, size);
    if (!replacement) return NULL;
    memcpy(replacement, ptr, p->h.size);
    lab_free(udata, ptr);
    return replacement;
}
int core117_js_timeout(void *udata) {
    Sandbox *s = (Sandbox *)udata;
    clock_t now = clock();
    if (s->timed_out || ++s->interrupts > 1000 ||
        (now != (clock_t)-1 && s->start != (clock_t)-1 &&
         (double)(now - s->start) / CLOCKS_PER_SEC >= 1.0)) {
        s->timed_out = 1; return 1;
    }
    return 0;
}
static void lab_fatal(void *udata, const char *message) {
    Sandbox *s = (Sandbox *)udata;
    set_error(s, message);
    longjmp(s->fatal, 1);
}
static duk_ret_t execute_case(duk_context *ctx, void *udata) {
    Sandbox *s = (Sandbox *)udata;
    duk_uarridx_t i, n;
    const char *result;
    duk_eval_string(ctx, s->source);
    if (!duk_is_function(ctx, -1)) return duk_error(ctx, DUK_ERR_TYPE_ERROR, "Expected one function");
    duk_push_string(ctx, s->args);
    duk_json_decode(ctx, -1);
    n = (duk_uarridx_t)duk_get_length(ctx, -1);
    for (i = 0; i < n; ++i) duk_get_prop_index(ctx, 1, i);
    duk_remove(ctx, 1);
    duk_call(ctx, (duk_idx_t)n);
    duk_json_encode(ctx, -1);
    result = duk_get_string(ctx, -1);
    if (!result || strcmp(result, s->expected) != 0) {
        set_error(s, "Unexpected return value");
        duk_push_false(ctx);
    } else duk_push_true(ctx);
    return 1;
}

int core117_js_case(const char *source, const char *args, const char *expected, char *error, size_t error_cap) {
    Sandbox *s = (Sandbox *)calloc(1, sizeof(Sandbox));
    int passed = 0;
    if (!s) { if (error_cap) snprintf(error, error_cap, "Sandbox allocation failed"); return 0; }
    s->source = source; s->args = args; s->expected = expected;
    s->error = error; s->error_cap = error_cap; s->start = clock();
    if (error_cap) error[0] = 0;
    if (setjmp(s->fatal) == 0) {
        duk_context *ctx = duk_create_heap(lab_alloc, lab_realloc, lab_free, s, lab_fatal);
        if (!ctx) set_error(s, "Sandbox heap unavailable");
        else {
            duk_int_t rc;
            duk_push_global_object(ctx);
            duk_del_prop_string(ctx, -1, "Duktape");
            duk_pop(ctx);
            rc = duk_safe_call(ctx, execute_case, s, 0, 1);
            if (rc == DUK_EXEC_SUCCESS) passed = duk_get_boolean(ctx, -1);
            else set_error(s, duk_safe_to_string(ctx, -1));
            duk_destroy_heap(ctx);
        }
    } else passed = 0;
    if (s->timed_out) { set_error(s, "JavaScript execution timeout"); passed = 0; }
    while (s->head) lab_free(s, s->head + 1);
    free(s);
    return passed;
}
