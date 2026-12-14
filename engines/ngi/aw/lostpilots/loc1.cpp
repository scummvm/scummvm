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

namespace NGI {

namespace Lostpilots {

// the message kind, the key down and Enter
enum {
	kMsgObject = 17,
	kMsgKeyDown = 36,
	kKeyEnter = 10
};

// ---- CLoc1Intro ----

// CLoc1Intro_ctor (406B70)
CLoc1Intro::CLoc1Intro() {
	_dialog = new CDialogSequence();
}

// CLoc1Intro_dtorBody (406C00)
CLoc1Intro::~CLoc1Intro() {
	// guard: the project is gone when the last scene is destroyed
	if (getProject())
		getProject()->_lockFlag = 0;

	delete _dialog;
}

// CLoc1Intro_vf5 (406C70)
int CLoc1Intro::serialize(GameVar *node, int save, int flag) {
	CAnimatedObject::serialize(node, save, flag);

	if (save)
		return 0;

	_idBgr = Serializable_getInt(node, "m_nIdBgr");
	_idPart1 = Serializable_getInt(node, "m_nIdPart1");
	_idPart2 = Serializable_getInt(node, "m_nIdPart2");

	if (flag)
		Serializable_loadMember(node, "m_Dialog", _dialog, flag);

	return _idPart2;
}

// CLoc1Intro_vf13 (406DF0)
int CLoc1Intro::postLoad() {
	if (!CAnimatedObject::postLoad())
		return 0;

	CGameObject *child = Scene_getChildById(getCurrentScene(), _idBgr);

	if (!child || !isKindOf(child, "CAwPicture"))
		return 0;

	_bgr = static_cast<CAwPicture *>(child);

	return 1;
}

// CLoc1Intro_vf6 (406E40)
int CLoc1Intro::handleMessage(Command *msg, int flag) {
	if (msg->_cmd != kMsgObject || msg->_messageNum != kMsgKeyDown || msg->_param != kKeyEnter)
		return 0;

	finish();

	return 1;
}

// CLoc1Intro_vf8 (406E80)
int CLoc1Intro::update(int ms) {
	CAnimatedObject::update(ms);

	switch (_state) {
	case 0: {
		CScene *scene = getCurrentScene();
		CHero *hero = static_cast<CHero *>(scene->findActiveObjectById(5022));

		// guard: the original uses the hero without a test
		if (hero) {
			hero->onKeyDown(1);
			hero->onKeyUp(1);
		}

		CAnimatedObject *actor = static_cast<CAnimatedObject *>(scene->findActiveObjectById(5023));

		if (actor)
			actor->setStatics(1127);

		getProject()->_lockFlag = 1;
		_state = 1;

		return playMovement(_idPart1, 0);
	}
	case 1:
		if (hasMovement() != 1) {
			_state = 2;
			CDialogSequence_reset(_dialog);
			CDialogSequence_playNext(_dialog);
		}

		return 0;
	case 2:
		CDialogSequence_update(_dialog);

		if (CDialogSequence_getState(_dialog) == 2) {
			WinPoint pos;

			_state = 3;
			getPosition(&pos);
			const int y = pos.y + 8;
			getPosition(&pos);
			setPosition(pos.x + 17, y);
			playMovement(_idPart2, 0);

			CCharacter *actor = static_cast<CCharacter *>(getCurrentScene()->findActiveObjectById(5023));

			if (actor)
				actor->setStatics(actor->getMoveId(11, 0));
		}

		return 0;
	case 3:
		if (hasMovement() != 1)
			finish();

		return 0;
	default:
		return 0;
	}
}

// CLoc1Intro_vf18 (407010)
int CLoc1Intro::draw(void *screen, const WinPoint *offset) {
	if (_state == 2)
		return 0;

	_bgr->draw(screen, offset);

	return CAnimatedObject::draw(screen, offset);
}

// CLoc1Intro_finish (407050)
void CLoc1Intro::finish() {
	if (_state == 2)
		CDialogSequence_skip(_dialog);

	getProject()->_lockFlag = 0;

	CScene *scene = getCurrentScene();
	CCharacter *actor = nullptr;

	if (scene)
		scene->removeChild(this);

	delete this;

	// guard: the original reads the scene without a test
	if (scene)
		actor = static_cast<CCharacter *>(scene->findActiveObjectById(5023));

	if (actor)
		actor->setStatics(actor->getMoveId(11, 0));
}

} // End of namespace Lostpilots

} // End of namespace NGI
