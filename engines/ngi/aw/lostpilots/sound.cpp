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

#include "ngi/ngi.h"
#include "ngi/messages.h"
#include "ngi/aw/lostpilots/framework.h"
#include "ngi/adv/popovich/framework.h"

namespace NGI {

namespace Lostpilots {

// sound_findById (41F680): the sounds of lostpilots are the popovich sounds with 30 duplicates
Popovich::PSound *sound_findById(int id) {
	return Popovich::sound_findById(id);
}

// sound_playById (41F6C0)
int sound_playById(int id, int flags, int aniId, int aniCopyId) {
	return Popovich::sound_playById(id, flags, aniId, aniCopyId);
}

// sound_stopById (41F700)
int sound_stopById(int id) {
	return Popovich::sound_stopById(id);
}

// soundCmd_execute (48B160): the command id is the sound, +20 (z) 1 plays and 2 stops
Popovich::SoundSlot *soundCmd_execute(Command *cmd, int aniId, int volume, int pan) {
	if (!g_ngi->_soundEnabled)
		return nullptr;

	Popovich::PSound *sound = sound_findById(cmd->_messageNum);

	if (!sound)
		return nullptr;

	if (cmd->_z & 1)
		return sound->play(cmd->_param, aniId, 0, volume, pan);

	if (cmd->_z & 2)
		sound->stop();

	return nullptr;
}

} // End of namespace Lostpilots

} // End of namespace NGI
