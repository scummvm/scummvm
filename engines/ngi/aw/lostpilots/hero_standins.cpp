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
#include "ngi/aw/lostpilots/framework.h"

// Scene and repository functions that the hero code calls: STUBs until ported

namespace NGI {

namespace Lostpilots {

void *Repository_getDialogPart(CRepository *repo, int id) {
	warning("STUB/untested: Repository_getDialogPart (48B810)");
	return nullptr;
}

int CDialogPart_getMovementId(void *part) {
	return *(reinterpret_cast<int *>(static_cast<byte *>(part) + 16));
}

int CDialogPart_getFlags(void *part) {
	return *(reinterpret_cast<int *>(static_cast<byte *>(part) + 8));
}

int CDialogPart_getSpeakerId(void *part) {
	return *(reinterpret_cast<int *>(static_cast<byte *>(part) + 12));
}

void *CDialogPart_getNextItem(void *part) {
	warning("STUB/untested: CDialogPart_getNextItem");
	return nullptr;
}

int CDialogItem_getSoundId(void *item) {
	return *(reinterpret_cast<int *>(static_cast<byte *>(item) + 4));
}

// CCharacter_isTalking (465820): a sound of the queue plays
bool Scene_isQueuePlaying(CScene *scene, int queueId) {
	CScene::Queue *queue = scene->findQueueById(queueId);

	if (!queue)
		return false;

	for (Common::List<Popovich::SoundSlot *>::iterator it = queue->_slots.begin(); it != queue->_slots.end(); ++it) {
		if ((*it)->_buffer && Popovich::PSound::isPlaying(**it))
			return true;
	}

	return false;
}

CGameObject *Scene_findActiveObjectById(CScene *scene, int id) {
	warning("STUB/untested: Scene_findActiveObjectById");
	return nullptr;
}

bool Scene_findObjectsInRect(CScene *scene, const WinRect &rect, Common::Array<CGameObject *> &out, const char *className,
		CGameObject *exclude) {
	warning("STUB/untested: Scene_findObjectsInRect");
	return false;
}

} // End of namespace Lostpilots

} // End of namespace NGI
