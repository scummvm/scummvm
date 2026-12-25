/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

#ifndef DIRECTOR_DESKACC_DESKACC_H
#define DIRECTOR_DESKACC_DESKACC_H

#include "director/types.h"

#include "common/str.h"

namespace Director {

/*
 * Desk accessories are small programs (DRVR resources) of the player or the System. Tours of VideoWorks
 * bring their own ones for things the action language cannot do. DA opens one, and the saved variables
 * (SAVEVARS, one letter each) are its parameters and take its answer. Since Director 2 openDA opens them.
 */
void openDeskAccessory(const Common::String &name);

/** Runs the opened desk accessory if it has waited for the next frame. */
void runDeskAccessory();

/** The variable of the action language with this letter, as SAVEVARS has left it. */
Datum &savedVarVW(char letter);

/** Shows the Stage for some time, returns true after a click or a key. */
bool waitTicks(int ticks);

/** The pixels which have changed after each of the 20 steps of a dissolve, 1 is the first. One row in each byte. */
uint64 getDissolvePattern(int step);
static const int kDissolveSteps = 20;

void openEagle();
void openEagle2();
void openEagle3();
void openEagle4();
void openGustavo();
void openKerry();

} // End of namespace Director

#endif
