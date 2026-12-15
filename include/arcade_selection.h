#ifndef ARCADE_SELECTION_H
#define ARCADE_SELECTION_H

struct ArcadeSelection;
struct ArcadeSelectionConfig;

void arcade_selection_init(struct ArcadeSelection *selection, const struct ArcadeSelectionConfig *config, int value);
void arcade_selection_set_option_counts(struct ArcadeSelection *selection, int count, const int *options);
void arcade_selection_begin_fade_out(struct ArcadeSelection *selection);
void arcade_selection_draw(struct ArcadeSelection *s, unsigned long *ot);

#endif
