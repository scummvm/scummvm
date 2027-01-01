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

#include "backends/audiocd/audiocd.h"

#include "director/director.h"
#include "director/lingo/lingo.h"
#include "director/deskacc/deskacc.h"

namespace Director {

// StarDate: plays an audio CD
void openKerry() {
	AudioCDManager *cd = g_system->getAudioCDManager();
	int result = 0;
	switch (savedVarVW('y').asInt()) {
	case 1:		// The movies always have the same number for the first (w) and the last track (x)
		cd->open();
		if (!cd->play(savedVarVW('w').asInt(), 1, 0, 0))
			result = -1;
		break;
	case 2:
		cd->stop();
		break;
	case 11:	// Status of the drive: playing or completed
		result = cd->isPlaying() ? 0 : 3;
		break;
	default:
		warning("openKerry(): Unhandled action %d of 'Kerry'", savedVarVW('y').asInt());
		break;
	}

	savedVarVW('z') = result;
}

} // End of namespace Director
