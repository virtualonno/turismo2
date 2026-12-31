#include "gtmenu/license_formats.h"
static const char s_license_format_string[] = "LIS%02d";
static const char s_license_lia_format[] = "LIA%02d";
static const char s_license_lib_format[] = "LIB%02d";
static const char s_license_lic_format[] = "LIC%02d";
static const char s_license_lja_format[] = "LJA%02d";
static const char s_license_ljb_format[] = "LJB%02d";
const char *g_gtmenu_license_format_table[6] = {
    s_license_format_string, s_license_lia_format, s_license_lib_format, s_license_lic_format, s_license_lja_format,
    s_license_ljb_format,
};
