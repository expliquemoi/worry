#include "wiiu.h"

static bool g_selected = false;

void wiiu_select(bool on) { g_selected = on; }
bool wiiu_selected(void) { return g_selected; }
bool wiiu_load_login(void *client) { (void)client; return false; }
bool wiiu_begin_login(void *client) { (void)client; return false; }
void wiiu_sign_out(void) { }
bool wiiu_available(void) { return false; }
