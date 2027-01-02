#include "moonlight.h"

static bool g_selected = false;

void moonlight_select(bool on) { g_selected = on; }
bool moonlight_selected(void) { return g_selected; }
bool moonlight_load_login(void *client) { (void)client; return false; }
bool moonlight_begin_login(void *client) { (void)client; return false; }
void moonlight_sign_out(void) { }
bool moonlight_available(void) { return false; }
