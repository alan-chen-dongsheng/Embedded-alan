#ifndef UI_H
#define UI_H

#include <stdint.h>

typedef void (*UI_RgbLedCb_t)(uint8_t red, uint8_t green, uint8_t blue);

void UI_Init(void);
void UI_SetLedState(uint8_t on);
void UI_SetRgbLedCallback(UI_RgbLedCb_t cb);

#endif /* UI_H */
