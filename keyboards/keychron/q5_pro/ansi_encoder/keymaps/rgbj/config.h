#pragma once

/* One tap was coming out as two of the same character, sometimes right
 * away ("Thiss") and sometimes after later letters ("a acat", "cat a").
 *
 * Eager debounce reports the press on the first sample, then ignores that
 * key only until the window ends. A later scan that sees the key again is
 * a new character. A longer eager window just moves that hole.
 *
 * Defer waits until the contact has stayed in the new state for this whole
 * window. A one-scan glitch never becomes a letter. 46ms still lets a
 * normal tap through, including holding a key for OS repeat. */
#define DEFAULT_DEBOUNCE_TYPE DEBOUNCE_SYM_DEFER_PER_KEY
#define DEBOUNCE 46

/* After this long with no host colour frames, leave host mode and restore
 * the onboard effect from EEPROM. Long enough that a slow render tick does
 * not bounce back to hardware mid-effect. */
#define HOST_LIGHTING_TIMEOUT_MS 3000
