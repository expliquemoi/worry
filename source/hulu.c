#include "hulu.h"

static bool g_selected = false;

void hulu_select(bool on) { g_selected = on; }
bool hulu_selected(void) { return g_selected; }
bool hulu_load_login(void *client) { (void)client; return false; }
bool hulu_begin_login(void *client) { (void)client; return false; }
void hulu_sign_out(void) { }
bool hulu_available(void) { return false; }
