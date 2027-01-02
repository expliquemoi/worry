#include "n64.h"

static bool g_selected = false;

void n64_select(bool on) { g_selected = on; }
bool n64_selected(void) { return g_selected; }
bool n64_load_login(void *client) { (void)client; return false; }
bool n64_begin_login(void *client) { (void)client; return false; }
void n64_sign_out(void) { }
bool n64_available(void) { return false; }
