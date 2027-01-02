#pragma once

#include <stdbool.h>
#include <stddef.h>

/* Multi-account support: a category (GeForce NOW, Xbox, Steam Link, and
 * later retro consoles) can hold several accounts, each with its own saved
 * login and library. This module stores them; wiring them into the services
 * and the UI is done step by step. */

#define ACCOUNTS_MAX 8
#define ACCOUNT_NAME_MAX 48
#define ACCOUNT_ID_MAX 32

typedef struct {
    char id[ACCOUNT_ID_MAX];     /* stable id, e.g. "gfn-0", "xbox-1" */
    char name[ACCOUNT_NAME_MAX]; /* display name, e.g. the account email */
    int service;                 /* which service/category this belongs to */
    bool active;                 /* currently selected for that service */
} Account;

typedef struct {
    Account accounts[ACCOUNTS_MAX];
    int count;
    int active_index; /* index of the active account, or -1 */
} AccountStore;

/* Load the store from APP_DATA_DIR/accounts.json. Returns true on success
 * (an empty store counts as success). */
bool accounts_load(AccountStore *store);

/* Save the store. Returns true on success. */
bool accounts_save(const AccountStore *store);

/* Reset to an empty store. */
void accounts_init(AccountStore *store);

/* Add an account. Returns its index, or -1 if full or invalid. */
int accounts_add(AccountStore *store, const char *name, int service);

/* Remove the account at index. Returns true on success. */
bool accounts_remove(AccountStore *store, int index);

/* Set the active account for the service of accounts[index]. */
bool accounts_set_active(AccountStore *store, int index);

/* Index of the active account for `service`, or -1 if none. */
int accounts_active_for(const AccountStore *store, int service);

/* Display name of the active account for `service`, or "" if none. */
const char *accounts_active_name(const AccountStore *store, int service);