#include "gamepass.h"

static bool g_selected = false;

void gamepass_select(bool on) { g_selected = on; }
bool gamepass_selected(void) { return g_selected; }
bool gamepass_load_login(void *client) { (void)client; return false; }
bool gamepass_begin_login(void *client) { (void)client; return false; }
void gamepass_sign_out(void) { }
bool gamepass_available(void) { return false; }
