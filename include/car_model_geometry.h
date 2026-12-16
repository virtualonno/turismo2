#ifndef INCLUDE_CAR_MODEL_GEOMETRY_H
#define INCLUDE_CAR_MODEL_GEOMETRY_H

typedef struct CarModelLodGeometry { unsigned short vector_count; unsigned short word_count; unsigned short counts[8]; unsigned char *vectors; unsigned char *words; unsigned char *prims[8]; char pad[20]; } CarModelLodGeometry;

typedef struct CarModelLodList { int count; struct { int pad; struct CarModelLodGeometry *model; } entries[1]; } CarModelLodList;

typedef struct CarLodGeometry { unsigned short vector_count; unsigned short word_count; unsigned short counts[8]; unsigned char *vectors; unsigned char *words; unsigned char *prims[8]; char pad[20]; } CarLodGeometry;

#endif /* INCLUDE_CAR_MODEL_GEOMETRY_H */
