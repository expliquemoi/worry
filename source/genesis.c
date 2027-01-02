#include "genesis.h"

static bool g_selected = false;

void genesis_select(bool on) { g_selected = on; }
bool genesis_selected(void) { return g_selected; }
bool genesis_load_login(void *client) { (void)client; return false; }
bool genesis_begin_login(void *client) { (void)client; return false; }
void genesis_sign_out(void) { }
bool genesis_available(void) { return false; }
