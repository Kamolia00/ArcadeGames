#ifndef LOGIN_SCREEN_H
#define LOGIN_SCREEN_H

#include "auth/local_auth.h"

#include <string>

// Shows the desktop login / create-account screen before the main menu.
// Returns true once the player is logged in, false if the window is closed.
bool ShowLoginScreen(LocalAuth &auth, std::string &loggedInUser);

#endif
