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

/* eeconfig_latching_key.h
 * Defines LATCHING_KEY_CAPACITY and EECONFIG size for latching key area
 */

#pragma once

#ifndef LATCHING_KEY_CAPACITY
#    define LATCHING_KEY_CAPACITY 64
#endif

/* size per record */
#define LATCHING_KEY_RECORD_SIZE 3

/* header size used by key_toggle module (bytes) */
#ifndef LATCHING_KEY_HEADER_SIZE
#    define LATCHING_KEY_HEADER_SIZE 8
#endif

/* total eeconfig size reserved for key toggle area */
#define EECONFIG_SIZE_LATCHING_KEY (LATCHING_KEY_HEADER_SIZE + (LATCHING_KEY_CAPACITY * LATCHING_KEY_RECORD_SIZE))
