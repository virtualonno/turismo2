#ifndef OVL2_ARCADE_CPP_ABI_H
#define OVL2_ARCADE_CPP_ABI_H

/* C translation units enter the two C++ menu objects through the compiler's
 * ordinary complete-object constructor/destructor ABI entries.  Keep these
 * boundary names in one interop header rather than presenting them as game
 * functions in the arcade data model. */
void arcade_construct_racing_menu(void *menu) __asm__("__16ArcadeRacingMenu");
void arcade_delete_menu(void *menu, int flags) __asm__("_._10ArcadeMenu");
void arcade_delete_racing_menu(void *menu, int flags) __asm__("_._16ArcadeRacingMenu");

#endif
