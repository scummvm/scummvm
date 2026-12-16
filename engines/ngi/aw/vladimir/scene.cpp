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

#include "common/textconsole.h"

#include "ngi/ngi.h"
#include "ngi/messages.h"
#include "ngi/ngi32.h"
#include "ngi/aw/vladimir/spawner.h"
#include "ngi/aw/vladimir/ui.h"
#include "ngi/aw/vladimir/framework.h"

// CVladimirScene: a level of vladimir

namespace NGI {

namespace Vladimir {

using Lostpilots::CVisibleObject;
using Lostpilots::WinRect;
using Lostpilots::isKindOf;

// scene_postGeneratorTrigger (4A03F0)
static void scene_postGeneratorTrigger() {
	Command *cmd = new Command();

	cmd->_cmd = 17;
	cmd->_messageNum = 131;
	cmd->_excFlags |= 2;
	cmd->postMessage();
}

// CVladimirScene_ctor (49F8D0)
CVladimirScene::CVladimirScene() : _topLeftX(0), _topLeftY(0), _idHero(0), _enemiesLeft(0), _armed(0) {
	_startDialog = static_cast<CAwDialog *>(Lostpilots::createObject("CDelayDialog"));
	_looseDialog = static_cast<CAwDialog *>(Lostpilots::createObject("CDelayDialog"));
}

CVladimirScene::~CVladimirScene() {
	delete _startDialog;
	delete _looseDialog;

	for (uint i = 0; i < _data.size(); i++)
		delete _data[i];
}

// CVladimirScene_serialize (49FA60)
int CVladimirScene::serialize(GameVar *node, int save, int flag) {
	CScene::serialize(node, save, flag);

	if (save) {
		warning("STUB/untested: CVladimirScene::serialize save, the scene tree is the authoring path");

		return 0;
	}

	if (flag) {
		GameVar *point = Lostpilots::findSubVar(node, "POINT", "m_ptTopLeftVisible");

		if (point) {
			_topLeftX = point->getAttrAsInt("x");
			_topLeftY = point->getAttrAsInt("y");
		}

		GameVar *array = Lostpilots::findSubVar(node, "ARRAY", "m_aData");

		for (GameVar *child = array ? array->_subVars : nullptr; child; child = child->_nextVarObj) {
			CSerializable *object = Lostpilots::Serializable_createByName(child->_varName.c_str());

			// guard: the original calls the slot of a null object
			if (!object) {
				warning("Vladimir: no class for the node %s", child->_varName.c_str());
				continue;
			}

			object->serialize(child, 0, flag);
			_data.push_back(object);
		}

		GameVar *dialog = Lostpilots::findSubVar(node, "DELAYDIALOG", "m_StartDialog");

		if (dialog)
			_startDialog->serialize(dialog, 0, flag);

		dialog = Lostpilots::findSubVar(node, "DELAYDIALOG", "m_LooseDialog");

		if (dialog)
			_looseDialog->serialize(dialog, 0, flag);
	}

	_idHero = node->getAttrAsInt(Lostpilots::Serializable_memberName("m_nIdHero"));

	return _idHero;
}

// CVladimirScene_vf7 (4A0210)
int CVladimirScene::handleMessage(Command *msg, int parId) {
	if (msg->_cmd != 17)
		return CScene::handleMessage(msg, parId);

	switch (msg->_messageNum) {
	case 0x73:
		_enemiesLeft = 0;

		for (uint i = 0; i < _children.size(); i++) {
			if (isKindOf(_children[i], "CCharacter") && !isKindOf(_children[i], "CHero"))
				_enemiesLeft++;
		}

		_armed = 1;
		break;
	case 0x74:
		if (--_enemiesLeft == 0) {
			if (_armed)
				postLevelCleared();
			else
				scene_postGeneratorTrigger();
		}

		break;
	case 0x82:
		_enemiesLeft++;
		break;
	case 0x84:
		respawnHero();
		break;
	default:
		break;
	}

	return CScene::handleMessage(msg, parId);
}

// CVladimirScene_update (4A05F0)
int CVladimirScene::update(int ms) {
	const int result = CScene::update(ms);

	if (static_cast<CVladimirProject *>(getProject())->_levelStart)
		openStartDialog();

	return result;
}

// CVladimirScene_vf14 (4A00F0)
int CVladimirScene::postLoad() {
	if (!CScene::postLoad())
		return 0;

	Lostpilots::offsetRect(&_scroll, _topLeftX, _topLeftY);

	for (int i = 0; i < (int)_children.size(); i++) {
		CGameObject *child = _children[i];

		if (child->_flags < 0 && isKindOf(child, "CHero") && _idHero != child->getId()) {
			--i;
			child->removeFromProject();
		}
	}

	_enemiesLeft = 0;
	_armed = 0;

	for (uint i = 0; i < _visible.size(); i++)
		_visible[i]->load();

	for (uint i = 0; i < _data.size(); i++) {
		if (isKindOf(_data[i], "CAttackDescription"))
			CAttackDescription_vf9(_data[i]);
	}

	return 1;
}

// slot 17 of the scene is nullsub_1, the camera of lostpilots is not used
void CVladimirScene::updateFrame(int ms) {
}

// CVladimirScene_setScroll (49FF60)
void CVladimirScene::setScroll(int x, int y) {
	Lostpilots::offsetRect(&_scroll, x - _scroll.left, y - _scroll.top);
	_limitX = x;
	_limitY = y;
}

// CVladimirScene_draw (49FFB0): the 3D device clears the target to 0xFF000064 before the scene
int CVladimirScene::draw(void *screen) {
	vrtRectangle(0x000064, 0, 0, 799, 599);

	return CScene::draw(screen);
}

// CVladimirScene_load (4A0620)
int CVladimirScene::load() {
	CScene::load();

	for (uint i = 0; i < _visible.size(); i++) {
		if (isKindOf(_visible[i], "CAnimatedObject"))
			static_cast<CAnimatedObject *>(_visible[i])->postLoad();
	}

	for (uint i = 0; i < _data.size(); i++) {
		if (isKindOf(_data[i], "CAttackDescription"))
			CAttackDescription_vf9(_data[i]);
	}

	return (int)_data.size();
}

// CVladimirScene_unload (4A06B0)
int CVladimirScene::unload() {
	const int result = CScene::unload();

	for (uint i = 0; i < _data.size(); i++) {
		if (isKindOf(_data[i], "CAttackDescription"))
			CAttackDescription_vf10(_data[i]);
	}

	return result;
}

// CVladimirScene_postLevelCleared (4A0360)
void CVladimirScene::postLevelCleared() {
	Command *cmd = new Command();

	cmd->_cmd = 17;
	cmd->_messageNum = 200;
	cmd->_param = getId();
	cmd->_parentId = (cmd->_parentId & ~0xFFFF) | (uint16)getId();
	cmd->_z |= 1;
	cmd->_excFlags |= 2;
	cmd->postMessage();
}

// CVladimirScene_findDataById (4A0460)
CSerializable *CVladimirScene::findDataById(int id) {
	for (uint i = 0; i < _data.size(); i++) {
		if (static_cast<Lostpilots::CStaticGameObject *>(_data[i])->getId() == id)
			return _data[i];
	}

	return nullptr;
}

// CVladimirScene_getLayer (4A04B0): 0 below the ground by 420, 1 below it by 245, else 2
int CVladimirScene::getLayer(CVisibleObject *obj) {
	if (!obj)
		return -1;

	WinRect rect;

	obj->getRect(&rect);

	if (rect.bottom > _topLeftY + 420)
		return 0;

	return (rect.bottom <= _topLeftY + 245) + 1;
}

// CVladimirScene_respawnHero (4A0510)
void CVladimirScene::respawnHero() {
	for (uint i = 0; i < _children.size(); i++) {
		if (isKindOf(_children[i], "CSpawner")) {
			static_cast<CSpawner *>(_children[i])->findOrAddSource(0);

			return;
		}
	}
}

// CVladimirScene_openModal (4A0560)
void CVladimirScene::openModal(CAwDialog *dialog) {
	Popovich::soundLists_stopAll();

	getProject()->_currentRepo = getProject()->getSceneById(dialog->_idRepo);

	dialog->open(0, nullptr);
	static_cast<CDelayDialog *>(dialog)->_scene = this;
	getProject()->pushModal(dialog, 1);
}

// CVladimirScene_openStartDialog (4A05C0)
void CVladimirScene::openStartDialog() {
	openModal(_startDialog);
	static_cast<CVladimirProject *>(getProject())->_levelStart = 0;
}

// CVladimirScene_openLooseDialog (4A05E0)
void CVladimirScene::openLooseDialog() {
	openModal(_looseDialog);
}

// CVladimirScene_getLayer (4A04B0)
int CVladimirScene_getLayer(CScene *scene, CGameObject *obj) {
	return static_cast<CVladimirScene *>(scene)->getLayer(static_cast<CVisibleObject *>(obj));
}

} // End of namespace Vladimir

} // End of namespace NGI
