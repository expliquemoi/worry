#include "ps2.h"

static bool g_selected = false;

void ps2_select(bool on) { g_selected = on; }
bool ps2_selected(void) { return g_selected; }
bool ps2_load_login(void *client) { (void)client; return false; }
bool ps2_begin_login(void *client) { (void)client; return false; }
void ps2_sign_out(void) { }
bool ps2_available(void) { return false; }
