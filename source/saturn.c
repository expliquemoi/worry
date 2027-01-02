#include "saturn.h"

static bool g_selected = false;

void saturn_select(bool on) { g_selected = on; }
bool saturn_selected(void) { return g_selected; }
bool saturn_load_login(void *client) { (void)client; return false; }
bool saturn_begin_login(void *client) { (void)client; return false; }
void saturn_sign_out(void) { }
bool saturn_available(void) { return false; }
