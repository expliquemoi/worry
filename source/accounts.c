#include "accounts.h"
#include "app_paths.h"
#include "json_file.h"

#include <jansson.h>
#include <stdio.h>
#include <string.h>

#define ACCOUNTS_PATH APP_DATA_DIR "/accounts.json"

void accounts_init(AccountStore *store)
{
    if (!store) return;
    memset(store, 0, sizeof(*store));
    store->active_index = -1;
}

bool accounts_load(AccountStore *store)
{
    if (!store) return false;
    accounts_init(store);
    json_t *root = json_file_load(ACCOUNTS_PATH);
    if (!root || !json_is_object(root)) {
        if (root) json_decref(root);
        return true; /* empty store is fine */
    }
    json_t *arr = json_object_get(root, "accounts");
    if (json_is_array(arr)) {
        size_t i;
        json_t *item;
        json_array_foreach(arr, i, item) {
            if (store->count >= ACCOUNTS_MAX) break;
            if (!json_is_object(item)) continue;
            Account *a = &store->accounts[store->count];
            memset(a, 0, sizeof(*a));
            const char *id = json_string_value(json_object_get(item, "id"));
            const char *name = json_string_value(json_object_get(item, "name"));
            json_t *svc = json_object_get(item, "service");
            json_t *act = json_object_get(item, "active");
            if (id) snprintf(a->id, sizeof(a->id), "%s", id);
            if (name) snprintf(a->name, sizeof(a->name), "%s", name);
            a->service = json_is_integer(svc) ? (int)json_integer_value(svc) : 0;
            a->active = json_is_true(act);
            ++store->count;
        }
    }
    json_t *ai = json_object_get(root, "active_index");
    if (json_is_integer(ai)) store->active_index = (int)json_integer_value(ai);
    if (store->active_index >= store->count) store->active_index = -1;
    json_decref(root);
    return true;
}

bool accounts_save(const AccountStore *store)
{
    if (!store) return false;
    json_t *root = json_object();
    if (!root) return false;
    json_t *arr = json_array();
    if (!arr) { json_decref(root); return false; }
    for (int i = 0; i < store->count; ++i) {
        json_t *item = json_object();
        if (!item) continue;
        json_object_set_new(item, "id", json_string(store->accounts[i].id));
        json_object_set_new(item, "name", json_string(store->accounts[i].name));
        json_object_set_new(item, "service", json_integer(store->accounts[i].service));
        json_object_set_new(item, "active", json_boolean(store->accounts[i].active));
        json_array_append_new(arr, item);
    }
    json_object_set_new(root, "accounts", arr);
    json_object_set_new(root, "active_index", json_integer(store->active_index));
    const bool ok = json_file_save(root, ACCOUNTS_PATH, JSON_INDENT(2));
    json_decref(root);
    return ok;
}

int accounts_add(AccountStore *store, const char *name, int service)
{
    if (!store || store->count >= ACCOUNTS_MAX || !name || !name[0]) return -1;
    Account *a = &store->accounts[store->count];
    memset(a, 0, sizeof(*a));
    snprintf(a->id, sizeof(a->id), "acct-%d", store->count);
    snprintf(a->name, sizeof(a->name), "%s", name);
    a->service = service;
    a->active = (store->count == 0);
    ++store->count;
    if (a->active) store->active_index = store->count - 1;
    return store->count - 1;
}

bool accounts_remove(AccountStore *store, int index)
{
    if (!store || index < 0 || index >= store->count) return false;
    for (int i = index; i < store->count - 1; ++i) store->accounts[i] = store->accounts[i + 1];
    --store->count;
    if (store->active_index == index) store->active_index = store->count > 0 ? 0 : -1;
    else if (store->active_index > index) --store->active_index;
    if (store->active_index >= 0 && store->active_index < store->count)
        store->accounts[store->active_index].active = true;
    return true;
}

bool accounts_set_active(AccountStore *store, int index)
{
    if (!store || index < 0 || index >= store->count) return false;
    for (int i = 0; i < store->count; ++i) store->accounts[i].active = (i == index);
    store->active_index = index;
    return true;
}

int accounts_active_for(const AccountStore *store, int service)
{
    if (!store) return -1;
    for (int i = 0; i < store->count; ++i) {
        if (store->accounts[i].service == service && store->accounts[i].active) return i;
    }
    return -1;
}

const char *accounts_active_name(const AccountStore *store, int service)
{
    const int idx = accounts_active_for(store, service);
    if (idx < 0) return "";
    return store->accounts[idx].name;
}