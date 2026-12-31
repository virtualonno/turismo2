#include "gtmenu/gtmenu_credit_format.h"
#include "gt2_units.h"

void gtmenu_format_credits(unsigned short *creditText, unsigned int value)
{
    char digits[64];
    int decimalPlace = 10000000;
    int hasSignificantDigits = 0;
    int digitIndex;
    int nextDigitChar;
    int digit, digitsUntilComma;
    if (!value) {
        creditText[0] = '0';
        creditText[1] = 0;
        return;
    }
    digitIndex = 0;
    for (;;) {
        digit = value / decimalPlace;
        if ((digit != 0) | (hasSignificantDigits != 0)) {
            digits[digitIndex] = '0' + digit;
            hasSignificantDigits = 1;
            digitIndex++;
            value -= digit * decimalPlace;
        }
        if (decimalPlace == 1)
            break;
        decimalPlace /= 10;
    }
    GT2_FINISH_CREDIT_DIGITS(digits, digitIndex);
    digitsUntilComma = digitIndex % 3;
    if (!digitsUntilComma)
        digitsUntilComma = 3;
    digitIndex = 0;
    *creditText = digits[digitIndex];
    nextDigitChar = (unsigned char)digits[digitIndex + 1];
    goto advance;
    do {
        if (--digitsUntilComma == 0) {
            *creditText++ = ',';
            digitsUntilComma = 3;
        }
        ++digitIndex;
        *creditText = digits[digitIndex];
        nextDigitChar = digits[digitIndex + 1];
advance:
        ++creditText;
    } while (nextDigitChar);
    *creditText = 0;
}
