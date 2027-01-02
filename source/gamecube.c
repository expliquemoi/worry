#include "gamecube.h"

static bool g_selected = false;

void gamecube_select(bool on) { g_selected = on; }
bool gamecube_selected(void) { return g_selected; }
bool gamecube_load_login(void *client) { (void)client; return false; }
bool gamecube_begin_login(void *client) { (void)client; return false; }
void gamecube_sign_out(void) { }
bool gamecube_available(void) { return false; }
