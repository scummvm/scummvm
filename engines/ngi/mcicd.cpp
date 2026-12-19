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
#include "common/system.h"

#include "ngi/mcicd.h"

namespace NGI {

bool mciCdPlayTrack(int mciTrack) {
	// MCI track 1 is the data track
	if (mciTrack < 2)
		return false;

	g_system->getAudioCDManager()->play(mciTrack - 1, 1, 0, 0);

	return g_system->getAudioCDManager()->isPlaying();
}

void mciCdStop() {
	g_system->getAudioCDManager()->stop();
}

bool mciCdIsPlaying() {
	return g_system->getAudioCDManager()->isPlaying();
}

void mciCdUpdate() {
	g_system->getAudioCDManager()->update();
}

void mciCdSetVolume(int volume) {
	g_system->getAudioCDManager()->setVolume(volume);
}

} // End of namespace NGI
