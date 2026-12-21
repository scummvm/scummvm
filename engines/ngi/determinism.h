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

#ifndef NGI_DETERMINISM_H
#define NGI_DETERMINISM_H

#include "common/scummsys.h"

namespace NGI {

/** --debugflags=noRandom: repeatable runs, see docs/windows-regression-baseline.md */
bool determinismActive();

/** Seeds the random generator at the start of run(), so the draws while the game loads repeat too. */
void determinismSeed();

/** Seeds it again and reads freeze=N (once, before the main loop). */
void determinismStart();

/** True when the game may be updated now; counts the updates for freeze=N. */
bool determinismAllowUpdate();

/** Test screenshots: --start-movie=shot=, shotms=, shotquit (docs/test-mode.md). */
void testShotsStart();

/** Takes the screenshots that are due (after the frame was presented). */
void testShotsCheck();

/** The actions shotnow=1 (the frame on the screen) and shotnext=1 (the next frame presented). */
void testShotNow();
void testShotNext();

} // End of namespace NGI

#endif
