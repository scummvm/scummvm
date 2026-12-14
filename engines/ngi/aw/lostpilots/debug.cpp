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

// ---- CJumpDebugger ----

// CJumpDebugger_ctor (414150)
CJumpDebugger::CJumpDebugger() {
}

// CJumpDebugger_vf5 (414240)
int CJumpDebugger::serialize(GameVar *node, int save, int flag) {
	CGameObject::serialize(node, save, flag);

	if (save)
		return 0;

	_idControlledHero = Serializable_getInt(node, "m_nIdControlledHero");

	return _idControlledHero;
}

// CJumpDebugger_vf13 (4142B0)
int CJumpDebugger::postLoad() {
	CGameObject *child = Scene_getChildById(getCurrentScene(), _idControlledHero);

	// guard: the original tests the class of a null object
	if (child && isKindOf(child, "CHero"))
		_hero = static_cast<CHero *>(child);

	return 1;
}

// CJumpDebugger_vf8 (414300): the position of the hero is added to the trail
int CJumpDebugger::update(int ms) {
	// guard: the original reads the hero without a test
	if (!_hero)
		return 0;

	if (!(_hero->_flags & 0x10)) {
		WinPoint pos;

		_hero->getPosition(&pos);
		_trail.push_back(pos);
	}

	return 0;
}

// CJumpDebugger_vf6 (4144C0): the key 5 clears the trail, every message of kind 17 is taken
int CJumpDebugger::handleMessage(Command *msg, int flag) {
	if (msg->_cmd != 17)
		return 0;

	if (msg->_messageNum == 36 && msg->_param == 5)
		_trail.clear();

	return 1;
}

// CJumpDebugger_vf18 (414520)
int CJumpDebugger::draw(void *screen, const WinPoint *offset) {
	// guard: the original reads the hero without a test
	const WinRect rect = _hero ? _hero->_region._data.toRect() : WinRect();

	for (uint i = 0; i < _trail.size(); i++) {
		const int x = offset->x + _trail[i].x;
		const int y = offset->y + _trail[i].y;

		vrtLine(16711680, 0xFFFFFFFF, x - 1, y, x + 1, y);
		vrtLine(16711680, 0xFFFFFFFF, x, y - 1, x, y + 1);

		const int top = rect.top + y;

		vrtLine(65280, 0xFFFFFFFF, x - 1, top, x + 1, top);
		vrtLine(65280, 0xFFFFFFFF, x, top - 1, x, top + 1);

		const int bottom = rect.bottom + y;

		vrtLine(255, 0xFFFFFFFF, x - 1, bottom, x + 1, bottom);
		vrtLine(255, 0xFFFFFFFF, x, bottom - 1, x, bottom + 1);
	}

	return 0;
}

// ---- CLoc4MovingBlockDebugger ----

// CLoc4MovingBlockDebugger_ctor (414780)
CLoc4MovingBlockDebugger::CLoc4MovingBlockDebugger() {
}

// CLoc4MovingBlockDebugger_vf6 (4147E0)
int CLoc4MovingBlockDebugger::handleMessage(Command *msg, int flag) {
	if (msg->_cmd != 17)
		return 0;

	if (msg->_messageNum == 29) {
		if (_picked) {
			_picked->resume();
			_picked = nullptr;
		}

		CScene *scene = getCurrentScene();
		CGameObject *hero = scene->getCurrentHero();
		CGameObject *block = scene->findObjectInCell(msg->_sceneClickX, msg->_sceneClickY, "CMovingBlock", hero, -1);

		if (block) {
			_picked = static_cast<CMovingBlock *>(block);
			_picked->pause();
		}

		return 1;
	}

	if (msg->_messageNum == 30) {
		if (_picked) {
			_picked->resume();
			_picked = nullptr;
		}

		return 1;
	}

	return 0;
}

// ---- CLoopsDebugger ----

// CLoopsDebugger_ctor (4149A0)
CLoopsDebugger::CLoopsDebugger() {
}

// CLoopsDebugger_vf8 (414B00): the records are closed, the next one is filled
int CLoopsDebugger::update(int ms) {
	CPhysicalObject::update(ms);

	Record &record = _records[_cur];

	record._totalPhys = 0;

	for (uint i = 0; i < record._counts.size(); i++)
		record._totalPhys += record._counts[i];

	record._totalLoops = ms;

	_cur++;

	if (_cur == 20)
		_cur = 0;

	_count = 0;

	return _cur;
}

// CLoopsDebugger_formatRecord (414D70): the text of the 20 records at the top
void CLoopsDebugger::formatRecord(void *screen) {
	int y = 60;

	for (int r = 0; r < 20; r++) {
		const Record &record = _records[r];
		Common::String text = "CntPhys: ";

		for (uint i = 0; i < record._counts.size(); i++)
			text += Common::String::format("%d: %d ", (int)i, record._counts[i]);

		text += Common::String::format("CntPhysTot: %d", record._totalPhys);
		text += Common::String::format("CntLoopTot: %d", record._totalLoops);
		text += Common::String::format("PutsBefore: %d ", record._putsBefore);

		for (uint j = 0; j < record._points.size(); j++)
			text += Common::String::format("%d: x:%d ", (int)j, record._points[j].x);

		drawText(text.c_str(), 0, y);
		y += 10;
	}
}

// CLoopsDebugger_vf9 (414BC0): the offset joins the points, the records are written
int CLoopsDebugger::debugDraw(void *screen, WinPoint *offset) {
	CPhysicalObject::debugDraw(screen, offset);

	Record &record = _records[_cur];

	record._points.push_back(*offset);
	formatRecord(screen);
	_records[_cur]._putsBefore++;

	return _records[_cur]._putsBefore;
}

// CLoopsDebugger_vf23 (414F10): the counts of the loops of the physics steps
int CLoopsDebugger::afterMove(int ms) {
	CPhysicalObject::afterMove(ms);

	if (!_count) {
		_records[_cur]._counts.clear();
		_records[_cur]._putsBefore = 0;
		_records[_cur]._points.clear();
	}

	_records[_cur]._counts.push_back(ms);
	_count++;

	return _count;
}

int g_debugDraw = 0;

} // End of namespace Lostpilots

} // End of namespace NGI
