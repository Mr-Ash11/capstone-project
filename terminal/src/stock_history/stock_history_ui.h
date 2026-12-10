#ifndef TERMINAL_STOCK_HISTORY_UI_H
#define TERMINAL_STOCK_HISTORY_UI_H

#include "backend/core/common/types.h"

void terminal_stock_history_screen(const AuthSession *actor, int dev_trace);
void terminal_edit_movement_note_screen(const AuthSession *actor, int dev_trace);

#endif
