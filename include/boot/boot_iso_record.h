#ifndef BOOT_ISO_RECORD_H
#define BOOT_ISO_RECORD_H

/* ISO 9660 directory-record prefix used by the boot-time path resolver. */
struct BootIsoDirRecord {
    unsigned char length;
    unsigned char attrLength;
    unsigned int extent;
    unsigned int extent_be;
    unsigned int size;
    unsigned int size_be;
    unsigned char recording_date[7];
    unsigned char flags;
    unsigned char file_unit_size;
    unsigned char interleave_gap_size;
    unsigned short volume_sequence_number;
    unsigned short volume_sequence_number_be;
    unsigned char name_length;
    unsigned char name[1];
} __attribute__((packed));

#endif
