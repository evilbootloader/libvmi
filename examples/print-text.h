/*
 * This file is part of LibVMI.
 *
 * LibVMI is free software: you can redistribute it and/or modify it under
 * the terms of the GNU Lesser General Public License as published by the
 * Free Software Foundation, either version 3 of the License, or (at your
 * option) any later version.
 *
 * LibVMI is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE.  See the GNU Lesser General Public
 * License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public License
 * along with LibVMI.  If not, see <http://www.gnu.org/licenses/>.
 */

#ifndef PRINT_TEXT_H
#define PRINT_TEXT_H

#include <stdio.h>

/*
 * Prints at most max bytes of a text that comes from the guest. Whatever is not printable ASCII is
 * escaped: the guest chooses it, and an ESC or CR would be an instruction to the terminal of root.
 */
static inline void print_text(const char *text, size_t max)
{
    for (size_t i = 0; i < max && text[i]; i++) {
        const unsigned char c = text[i];

        if (c >= 0x20 && c < 0x7f)
            putchar(c);
        else
            printf("\\x%02x", c);
    }
}

#endif
