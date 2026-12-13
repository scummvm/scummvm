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
#include "ngi/adv/popovich/framework.h"

namespace NGI {

// MessageQueue_next (430A40): the dialog animations get the flag 0x80 around the say commands
void MessageQueue::wrapDialogRun() {
	if (_commands.front()->_cmd != 11 || (_objectFlags & 8))
		return;

	Popovich::PopScene *scene = static_cast<Popovich::PopScene *>(g_ngi->_currentScene);

	// guard: the original reads the dialog controller of the scene without a test
	if (!scene || !scene->_popovichDialogs)
		return;

	Common::Array<uint16> aniIds;

	for (Common::List<Command *>::iterator it = _commands.begin(); it != _commands.end(); ++it) {
		if ((*it)->_cmd != 11)
			continue;

		const uint16 aniId = scene->_popovichDialogs->getPartAniId(static_cast<uint16>((*it)->_messageNum));
		bool found = false;

		for (uint i = 0; i < aniIds.size(); i++) {
			if (aniIds[i] == aniId) {
				found = true;
				break;
			}
		}

		if (!found)
			aniIds.push_back(aniId);
	}

	Common::List<Command *>::iterator node = _commands.begin();
	Common::List<Command *>::iterator current;
	Command *command;

	do {
		current = node;
		++node;
		command = *current;

		if (command->_cmd == 11) {
			for (uint i = 0; i < aniIds.size(); i++) {
				Command *flagCommand = new Command();

				flagCommand->_cmd = kCmdSetFlags;
				flagCommand->_parentId = aniIds[i];
				flagCommand->_param = -1;
				flagCommand->_messageNum = 128;
				flagCommand->_excFlags = 2;
				flagCommand->_wait = 0;
				_commands.insert(current, flagCommand);
			}
		}
	} while (command->_cmd == 11 && node != _commands.end());

	for (uint i = 0; i < aniIds.size(); i++) {
		Command *flagCommand = new Command();

		flagCommand->_cmd = kCmdSetFlags;
		flagCommand->_parentId = aniIds[i];
		flagCommand->_param = -1;
		flagCommand->_z = 128;
		flagCommand->_excFlags = 2;
		flagCommand->_wait = 0;

		if (node != _commands.end())
			_commands.insert(current, flagCommand);
		else
			_commands.push_back(flagCommand);
	}

	_objectFlags |= 8;
}

} // End of namespace NGI
