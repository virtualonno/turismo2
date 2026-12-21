#ifndef ARCADE_SELECTION_H
#define ARCADE_SELECTION_H

struct ArcadeSelection;
struct ArcadeSelectionConfig;
typedef struct ArcadeSelectionInput ArcadeSelectionInput;

void arcade_selection_init(struct ArcadeSelection *selection, const struct ArcadeSelectionConfig *config, int value);
void arcade_selection_set_option_counts(struct ArcadeSelection *selection, int count, const int *options);
void arcade_selection_begin_fade_in(struct ArcadeSelection *selection);
void arcade_selection_skip_fade_in(struct ArcadeSelection *selection);
void arcade_selection_begin_fade_out(struct ArcadeSelection *selection);
int arcade_selection_update(struct ArcadeSelection *selection, ArcadeSelectionInput *input);
int arcade_selection_get_alpha(struct ArcadeSelection *selection);
void arcade_selection_draw(struct ArcadeSelection *s, unsigned long *ot);

#endif
