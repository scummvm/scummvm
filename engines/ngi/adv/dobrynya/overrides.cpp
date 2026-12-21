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
#include "ngi/adv/dobrynya/framework.h"
#include "ngi/adv/dobrynya/overrides.h"

namespace NGI {

namespace Dobrynya {

// GameLoader_setScene (442560): the queue of a scene that comes from a save goes first
MessageQueue *Loader::entranceQueue(Scene *scene, const Entrance &entrance, bool fromSave) {
	MessageQueue *queue = nullptr;

	if (fromSave && static_cast<uint16>(entrance._fromSaveQueueId)) {
		queue = scene->findMessageQueue(static_cast<uint16>(entrance._fromSaveQueueId));
		_noEntranceQueue = 1;
	}

	if (!queue) {
		queue = scene->findMessageQueue(static_cast<uint16>(entrance._queueId));
		_noEntranceQueue = queue ? 0 : 1;
	}

	return queue;
}

// GameLoader_setScene (442560): the message 50 tells that the entrance queue is over
void Loader::finishEntranceQueue(MessageQueue *copy) {
	Command *done = new Command();

	done->_cmd = kCmdMessage;
	done->_messageNum = 50;
	done->_excFlags |= 3;
	copy->addCommandToEnd(done);
}

void Loader::createSceneFromXml(GameVar *node) {
	Dobrynya::Scene_loadXmlNode(this, node);
}

void Loader::loadInteractionsXml(GameVar *node) {
	Dobrynya::InteractionController_loadXml(node, _interactionController);
}

void Loader::loadInventoryXml(GameVar *node) {
	Dobrynya::Inventory_loadXml(node, &_inventory);
}

bool Interactions::handleInteraction(AniObject *subj, VisibleObject *obj, int invId) {
	return Dobrynya::InteractionController_handleInteraction(this, subj, obj, invId) != 0;
}

MessageQueue *Motion::startMove(AniObject *subj, float x, float y, int fuzzyMatch, int staticsId, bool mirror) {
	return Dobrynya::MctlCompound_startMove(this, subj, x, y, fuzzyMatch, staticsId);
}

MessageQueue *Motion::makeQueue(AniObject *subj, float x, float y, int fuzzyMatch, int staticsId, bool mirror) {
	return Dobrynya::MctlCompound_makeQueue(this, subj, x, y, fuzzyMatch, staticsId);
}

} // End of namespace Dobrynya

} // End of namespace NGI
