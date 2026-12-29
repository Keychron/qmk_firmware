/* Copyright 2026 @ Keychron (https://www.keychron.com)
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General PublicLicense for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <http://www.gnu.org/licenses/>.
 */

/* Mutual exclusion between the repeat-style features (macro repeat, turbo key, DKR).
 * Only one of them may be active at a time, so that two features never emit
 * conflicting reports for the same keycode. */

#include <stdbool.h>

typedef enum {
    REPEAT_LOCK_OWNER_NONE = 0,
    REPEAT_LOCK_OWNER_MACRO,
    REPEAT_LOCK_OWNER_TURBO,
    REPEAT_LOCK_OWNER_DKR,
} repeat_lock_owner_t;

static repeat_lock_owner_t repeat_lock_owner;

static bool repeat_lock_acquire_owner(repeat_lock_owner_t owner) {
    if (owner == REPEAT_LOCK_OWNER_NONE || repeat_lock_owner == owner) {
        return owner != REPEAT_LOCK_OWNER_NONE;
    }

    if (repeat_lock_owner != REPEAT_LOCK_OWNER_NONE) {
        return false;
    }

    repeat_lock_owner = owner;
    return true;
}

static void repeat_lock_release_owner(repeat_lock_owner_t owner) {
    if (repeat_lock_owner == owner) {
        repeat_lock_owner = REPEAT_LOCK_OWNER_NONE;
    }
}

bool macro_lock_acquire(void) {
    return repeat_lock_acquire_owner(REPEAT_LOCK_OWNER_MACRO);
}

void macro_lock_release(void) {
    repeat_lock_release_owner(REPEAT_LOCK_OWNER_MACRO);
}

bool latching_turbo_lock_acquire(void) {
    return repeat_lock_acquire_owner(REPEAT_LOCK_OWNER_TURBO);
}

void latching_turbo_lock_release(void) {
    repeat_lock_release_owner(REPEAT_LOCK_OWNER_TURBO);
}

bool turbo_lock_acquire(void) {
    return repeat_lock_acquire_owner(REPEAT_LOCK_OWNER_TURBO);
}

void turbo_lock_release(void) {
    repeat_lock_release_owner(REPEAT_LOCK_OWNER_TURBO);
}

bool dkr_lock_acquire(void) {
    return repeat_lock_acquire_owner(REPEAT_LOCK_OWNER_DKR);
}

void dkr_lock_release(void) {
    repeat_lock_release_owner(REPEAT_LOCK_OWNER_DKR);
}
