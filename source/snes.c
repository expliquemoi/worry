#include "snes.h"

static bool g_selected = false;

void snes_select(bool on) { g_selected = on; }
bool snes_selected(void) { return g_selected; }
bool snes_load_login(void *client) { (void)client; return false; }
bool snes_begin_login(void *client) { (void)client; return false; }
void snes_sign_out(void) { }
bool snes_available(void) { return false; }
