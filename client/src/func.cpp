#include "func.h"



void SetDarkModeForWindow(HWND hwnd, bool dark) {
    BOOL enable = dark ? TRUE : FALSE;
    DwmSetWindowAttribute(hwnd,
                          DWMWA_USE_IMMERSIVE_DARK_MODE,
                          &enable, sizeof(enable));
}
