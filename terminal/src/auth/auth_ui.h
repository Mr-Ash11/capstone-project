#ifndef TERMINAL_AUTH_UI_H
#define TERMINAL_AUTH_UI_H

#include "backend/core/common/types.h"

void terminal_first_admin_screen(int dev_trace);
int  terminal_login_screen(const char *auth_secret, int dev_trace, AuthSession *session_out);
void terminal_register_screen(int dev_trace);
void terminal_forgot_password_screen(int dev_trace);
void terminal_accept_invitation_screen(int dev_trace);
int  terminal_change_password_screen(const AuthSession *actor, int dev_trace);

#endif
