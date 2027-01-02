#include "playstation.h"

static bool g_selected = false;

void playstation_select(bool on) { g_selected = on; }
bool playstation_selected(void) { return g_selected; }
bool playstation_load_login(void *client) { (void)client; return false; }
bool playstation_begin_login(void *client) { (void)client; return false; }
void playstation_sign_out(void) { }
bool playstation_available(void) { return false; }
