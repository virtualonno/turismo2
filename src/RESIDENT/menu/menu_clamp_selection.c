void menu_clamp_selection(short *menu, int low, int high)
{
    int selected = menu[3];

    if (selected < low) {
        selected = low;
        menu[16] = 0;
    }
    if (selected > high) {
        selected = high;
        menu[16] = 0;
    }
    if (selected >= menu[0])
        selected = menu[0] - 1;
    if (selected < 0)
        selected = 0;
    menu[3] = selected;
}
