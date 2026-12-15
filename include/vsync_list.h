#ifndef VSYNC_LIST_H
#define VSYNC_LIST_H

struct VsyncHook;
struct VsyncList;

void vsync_list_remove(struct VsyncList *list, struct VsyncHook *hook);
void vsync_list_dispatch(struct VsyncList *list);

#endif
