#ifndef GARAGE_LIST_H
#define GARAGE_LIST_H

void gtmenu_format_split_credits(unsigned short *out, unsigned int high, unsigned int low);
void gtmenu_format_value_wide(short *out, int value);
void gtmenu_format_hundredths_wide(short *out, int value);


extern short gtmenu_garage_list_config[26];

extern void gtmenu_format_signed_decimal_wide(short *out, int value);

#endif
