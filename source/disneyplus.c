#include "disneyplus.h"

static bool g_selected = false;

void disneyplus_select(bool on) { g_selected = on; }
bool disneyplus_selected(void) { return g_selected; }
bool disneyplus_load_login(void *client) { (void)client; return false; }
bool disneyplus_begin_login(void *client) { (void)client; return false; }
void disneyplus_sign_out(void) { }
bool disneyplus_available(void) { return false; }
