#ifndef TERMINAL_PRODUCTS_UI_H
#define TERMINAL_PRODUCTS_UI_H

#include "backend/core/common/types.h"

void terminal_view_products_screen(const AuthSession *actor, int dev_trace);
void terminal_add_product_screen(const AuthSession *actor, int dev_trace);
void terminal_edit_product_screen(const AuthSession *actor, int dev_trace);
void terminal_delete_product_screen(const AuthSession *actor, int dev_trace);

#endif
