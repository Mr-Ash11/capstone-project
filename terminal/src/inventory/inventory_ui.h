#ifndef TERMINAL_INVENTORY_UI_H
#define TERMINAL_INVENTORY_UI_H

#include "backend/core/common/types.h"

void terminal_receive_stock_screen(const AuthSession *actor, int dev_trace);
void terminal_adjust_stock_screen(const AuthSession *actor, int dev_trace);

#endif
