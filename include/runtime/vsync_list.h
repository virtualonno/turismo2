#ifndef VSYNC_LIST_H
#define VSYNC_LIST_H

struct VsyncHook {
    struct VsyncHook *prev;
    struct VsyncHook *next;
    void (*callback)(void);
    unsigned int priority;
#ifdef __cplusplus
    void set(void (*cb)(void), unsigned int prio)
    {
        callback = cb;
        priority = prio;
    }
#endif
};

struct VsyncList;

#ifdef __cplusplus
extern "C" {
#endif

void vsync_list_add(struct VsyncList *list, struct VsyncHook *hook);
void vsync_list_remove(struct VsyncList *list, struct VsyncHook *hook);
void vsync_list_dispatch(struct VsyncList *list);

#ifdef __cplusplus
}
#endif

#endif
