#include "ps3.h"

static bool g_selected = false;

void ps3_select(bool on) { g_selected = on; }
bool ps3_selected(void) { return g_selected; }
bool ps3_load_login(void *client) { (void)client; return false; }
bool ps3_begin_login(void *client) { (void)client; return false; }
void ps3_sign_out(void) { }
bool ps3_available(void) { return false; }
