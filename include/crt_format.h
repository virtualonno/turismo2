#ifndef CRT_FORMAT_H
#define CRT_FORMAT_H

extern unsigned heapTotalBytes;

unsigned int formatToCallback(int (*emit)(int), const char *fmt, int *args);


extern unsigned long long decimalDivisors64[19];
#endif
