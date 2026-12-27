#ifndef UI_H
#define UI_H

#include <stdint.h>

typedef void (*UI_LedToggleCb_t)(void);

void UI_Init(void);
void UI_SetLedState(uint8_t on);
void UI_SetLedToggleCallback(UI_LedToggleCb_t cb);

#endif /* UI_H */
