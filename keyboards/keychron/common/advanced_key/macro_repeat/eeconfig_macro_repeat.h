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

#pragma once

#ifdef DYNAMIC_KEYMAP_MACRO_COUNT
#    define MACRO_REPEAT_COUNT DYNAMIC_KEYMAP_MACRO_COUNT
#else
#    define MACRO_REPEAT_COUNT 16
#endif

#if defined(DYNAMIC_KEYMAP_MACRO_COUNT) && (MACRO_REPEAT_COUNT != DYNAMIC_KEYMAP_MACRO_COUNT)
#    error "MACRO_REPEAT_COUNT must match DYNAMIC_KEYMAP_MACRO_COUNT"
#endif

#define EECONFIG_SIZE_MACRO_REPEAT (MACRO_REPEAT_COUNT)
