#ifndef BOOT_VOLUME_KEY_H
#define BOOT_VOLUME_KEY_H

struct VolumeKey {
    unsigned int key;
    unsigned short index;
    unsigned short logo;
};

void boot_build_car_object_index(void);


void boot_assign_car_logo_indices(void);
void boot_build_engine_id_table(void);
void boot_init_vehicle_resource_indices(void);
#endif
