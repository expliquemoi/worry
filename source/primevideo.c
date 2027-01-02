#include "primevideo.h"

static bool g_selected = false;

void primevideo_select(bool on) { g_selected = on; }
bool primevideo_selected(void) { return g_selected; }
bool primevideo_load_login(void *client) { (void)client; return false; }
bool primevideo_begin_login(void *client) { (void)client; return false; }
void primevideo_sign_out(void) { }
bool primevideo_available(void) { return false; }
