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
#include "ngi/behavior.h"
#include "ngi/gameloader.h"
#include "ngi/gfx.h"
#include "ngi/messages.h"
#include "ngi/objects.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/aw/pilot7/pilot7.h"
#include "ngi/aw/pilot7/framework.h"
#include "ngi/aw/pilot7/ui.h"

namespace NGI {

namespace Pilot7 {

// the ticks left after entering the map before the first open room is entered (0x484130)
static int g_mapCountdown;

static GameVar *scoringChildren() {
	return g_gameVarRoot->_subVars->getSubVarByName("SCORING")->_subVars;
}

// map_ctor (42B7B0)
MapModal::MapModal(int entrance) {
	Scene *scene = g_ngi->findScene(3518);

	_scene = nullptr;

	for (uint i = 0; i < scene->_pictureObjects.size(); i++)
		scene->_pictureObjects[i]->setFlags(0);

	_anis[0] = scene->findAniObjectById(3543, -1);
	_anis[1] = scene->findAniObjectById(3546, -1);
	_anis[2] = scene->findAniObjectById(3549, -1);
	_anis[3] = scene->findAniObjectById(3552, -1);

	addWidget(new UiButton(scene, 3555, 3555));
	addWidget(new UiButton(scene, 3556, 3556));

	_doneMark = scene->findPictureObjectById(3570, 0)->_picture;
	_marker = scene->findAniObjectById(3623, -1);
	_background = scene->findPictureObjectById(3564, 0)->_picture;
	_backgroundWidth = _background->getDimensions().x;

	_startX = 0;
	_scrollX = 0;
	_targetX = 0;
	_startY = 0;
	_scrollY = 0;
	_targetY = 0;
	_current = -1;
	_firstIncomplete = -1;

	memset(_rooms, 0, sizeof(_rooms));

	_lightMode = GameVar_getAttrAsInt(GameVar_getChildByAttrInt(g_gameVarRoot->_subVars, "id", 3518), "nRoomLightMode");
	_entrance = entrance;

	loadRooms(scene, entrance);

	if (_firstIncomplete != -1)
		g_ngi->playSound(_rooms[_firstIncomplete].sound, 0);
}

// map_loadRooms (42C0F0)
void MapModal::loadRooms(Scene *scene, int entrance) {
	GameVar *node = scoringChildren();
	int first = -1;
	int current = -1;
	int count = 0;

	while (node) {
		if (node->_varName == "SCR_ROOM" && count < 7) {
			Room &room = _rooms[count];

			room.id = GameVar_getAttrAsInt(node, "id");
			room.pic = scene->findPictureObjectById((int16)GameVar_getAttrAsInt(node, "idmap"), 0);
			room.sound = GameVar_getAttrAsInt(node, "idsound");
			room.iconOfsX = GameVar_getAttrAsInt(node, "nIconOfsX");
			room.iconOfsY = GameVar_getAttrAsInt(node, "nIconOfsY");
			room.destOfsX = GameVar_getAttrAsInt(node, "nDestOfsX");
			room.destOfsY = GameVar_getAttrAsInt(node, "nDestOfsY");

			if (GameVar_getAttrAsInt(node, "state") == 2) {
				room.done = 1;
			} else {
				room.done = 0;

				if (first == -1)
					first = count;
			}

			if (room.id == entrance)
				current = count;

			count++;
		}

		node = node->_nextVarObj;
	}

	_firstIncomplete = first;

	if (first != -1) {
		Room &room = _rooms[first];

		_marker->setPos(room.iconOfsX + room.pic->getFullSize().x / 2 + (int)room.pic->_x + 55, room.iconOfsY + (int)room.pic->_y + 50);
	}

	if (current <= 0)
		selectRoom(0, 1);
	else
		selectRoom(current, 1);

	if (profile_isFinished(g_profile))
		setMode(4);
}

// map_scrollStep (42BEA0)
void MapModal::scrollStep(int snap) {
	if (snap) {
		_scrollX = _targetX;
		_scrollY = _targetY;
		return;
	}

	if (_scrollX == _targetX)
		return;

	const int total = _targetX - _startX;
	const int totalLen = abs(total);

	if (!totalLen) {
		_scrollX = _targetX;
		return;
	}

	const int left = abs(_targetX - _scrollX);
	int speed;

	if (left <= totalLen / 2)
		speed = 5 * left;
	else
		speed = 5 * abs(_startX - _scrollX);

	const int step = 2 * (10 * speed / totalLen) + 4;

	if (_scrollX < _targetX) {
		_scrollX += step;

		if (_scrollX > _targetX)
			_scrollX = _targetX;
	} else if (_scrollX > _targetX) {
		_scrollX -= step;

		if (_scrollX < _targetX)
			_scrollX = _targetX;
	}

	_scrollY = _startY + (_scrollX - _startX) * (_targetY - _startY) / total;

	if (abs(_scrollY - _targetY) <= 1)
		_scrollY = _targetY;

	if (_scrollX == _targetX)
		setWidgetsEnabled(1);
}

// map_selectRoom (42BFB0)
void MapModal::selectRoom(int index, int snap) {
	if (!snap) {
		const int x = (int)_rooms[index].pic->_x;
		const int currentX = (int)_rooms[_current].pic->_x;

		if (x - currentX <= _backgroundWidth / 2) {
			if (x - currentX < _backgroundWidth / -2)
				_scrollX -= _backgroundWidth;
		} else {
			_scrollX += _backgroundWidth;
		}
	}

	_current = index;

	const Room &room = _rooms[index];

	_startX = _scrollX;
	_targetX = room.destOfsX + room.pic->getFullSize().x / 2 + (int)room.pic->_x - 400;
	_startY = _scrollY;
	_targetY = room.destOfsY + room.pic->getFullSize().y / 2 + (int)room.pic->_y - 300;

	if (snap)
		scrollStep(1);
}

// map_nextRoom (42C440)
int MapModal::nextRoom() {
	int result = -1;
	int best = 10000;
	const int x = (int)_rooms[_current].pic->_x;

	for (int i = 0; i < 7; i++) {
		const int diff = (int)_rooms[i].pic->_x - x;

		if (diff > 0 && diff < best) {
			best = diff;
			result = i;
		}
	}

	if (result < 0) {
		best = 10000;

		for (int i = 0; i < 7; i++) {
			if ((int)_rooms[i].pic->_x < best) {
				best = (int)_rooms[i].pic->_x;
				result = i;
			}
		}
	}

	return result;
}

// map_prevRoom (42C4D0)
int MapModal::prevRoom() {
	int result = -1;
	int best = 10000;
	const int x = (int)_rooms[_current].pic->_x;

	for (int i = 0; i < 7; i++) {
		const int diff = x - (int)_rooms[i].pic->_x;

		if (diff > 0 && diff < best) {
			best = diff;
			result = i;
		}
	}

	if (result < 0) {
		best = 0;

		for (int i = 0; i < 7; i++) {
			if ((int)_rooms[i].pic->_x > best) {
				best = (int)_rooms[i].pic->_x;
				result = i;
			}
		}
	}

	return result;
}

// map_enterRoom (42C610)
void MapModal::enterRoom() {
	if (_current == _firstIncomplete) {
		g_ngi->_gameLoader->preloadScene(3518, _rooms[_firstIncomplete].id);
		_result = _rooms[_firstIncomplete].id;
	} else if (_lightMode == 4) {
		g_ngi->_gameLoader->preloadScene(3518, _rooms[_current].id);
		_result = _rooms[_current].id;
	} else if (_rooms[_current].done) {
		g_ngi->playSound(3565, 0);
		g_ngi->_gameLoader->preloadScene(3518, _rooms[_current].id);
		_result = _rooms[_current].id;
	} else {
		g_ngi->playSound(3566, 0);
	}
}

// map_setMode (42C6E0)
void MapModal::setMode(int mode) {
	_lightMode = mode;
}

// map_handleMessage (42BA30)
bool MapModal::handleMessage(Command *cmd) {
	if (cmd->_cmd == kCmdMessage) {
		switch (cmd->_messageNum) {
		case kMsgKeyDown:
			if (cmd->_param == 27) {
				g_ngi->_gameLoader->preloadScene(3518, _entrance);
				_result = _entrance;
				return true;
			}
			break;
		case 3555:
			g_ngi->playSound(3569, 0);
			setWidgetsEnabled(0);
			selectRoom(prevRoom(), 0);
			return true;
		case 3556:
			g_ngi->playSound(3569, 0);
			setWidgetsEnabled(0);
			selectRoom(nextRoom(), 0);
			return true;
		case kMsgLButtonDown:
			if (_scrollX == _targetX) {
				if (_rooms[_current].pic->isPointInside(_scrollX + g_ngi->_mouseScreenPos.x, g_ngi->_mouseScreenPos.y + _scrollY))
					enterRoom();
			}
			break;
		default:
			break;
		}
	}

	return UiScreen::handleMessage(cmd);
}

// map_init (42C560)
bool MapModal::init(int counterdiff) {
	if (!UiScreen::init(counterdiff))
		return false;

	if (_scrollX == _targetX && _rooms[_current].pic->isPointInside(_scrollX + g_ngi->_mouseScreenPos.x,
			g_ngi->_mouseScreenPos.y + _scrollY))
		g_ngi->_cursorId = 381;

	g_ngi->setCursor(g_ngi->_cursorId);

	_marker->update(counterdiff);

	if (!_marker->currMovement())
		_marker->startMovement(3624, 0, -1);

	g_ngi->_behaviorManager->update();

	return true;
}

// map_update (42BB50)
void MapModal::update() {
	scrollStep(0);

	_background->render(-_scrollX, -_scrollY, 0, 0);

	// the marks of the rooms that are done, over the room pictures
	struct DoneMarks {
		static void draw(MapModal *map) {
			for (int i = 0; i < 7; i++) {
				const Room &room = map->_rooms[i];

				if (room.done) {
					map->_doneMark->render(room.iconOfsX + room.pic->getFullSize().x / 2 + (int)room.pic->_x - 25,
							room.iconOfsY + (int)room.pic->_y + 20, 0, 0);
				}
			}
		}
	};

	if (_scrollX > _backgroundWidth - 800) {
		_background->render(_backgroundWidth - _scrollX, -_scrollY, 0, 0);

		g_ngi->_sceneRect.left = _scrollX - _backgroundWidth;
		g_ngi->_sceneRect.right = g_ngi->_sceneRect.left + 800;
		g_ngi->_sceneRect.top = _scrollY;
		g_ngi->_sceneRect.bottom = g_ngi->_sceneRect.top + 600;

		DoneMarks::draw(this);

		if (_firstIncomplete != -1)
			_marker->render();
	} else if (_scrollX < 0) {
		_background->render(-(_scrollX + _backgroundWidth), -_scrollY, 0, 0);

		g_ngi->_sceneRect.left = _backgroundWidth + _scrollX;
		g_ngi->_sceneRect.right = g_ngi->_sceneRect.left + 800;
		g_ngi->_sceneRect.top = _scrollY;
		g_ngi->_sceneRect.bottom = g_ngi->_sceneRect.top + 600;

		DoneMarks::draw(this);

		if (_firstIncomplete != -1)
			_marker->render();
	}

	g_ngi->_sceneRect.left = _scrollX;
	g_ngi->_sceneRect.right = g_ngi->_sceneRect.left + 800;
	g_ngi->_sceneRect.top = _scrollY;
	g_ngi->_sceneRect.bottom = g_ngi->_sceneRect.top + 600;

	if (_scrollX == _targetX) {
		if (_lightMode == 3 || _lightMode == 4 ||
				(_lightMode == 2 && (_rooms[_current].done || _firstIncomplete == _current)) ||
				(_lightMode == 1 && _current == _firstIncomplete))
			_rooms[_current].pic->render();
	}

	DoneMarks::draw(this);

	if (_firstIncomplete != -1)
		_marker->render();

	g_ngi->_sceneRect.right = 800;
	g_ngi->_sceneRect.left = 0;
	g_ngi->_sceneRect.top = 0;
	g_ngi->_sceneRect.bottom = 600;

	for (int i = 0; i < 4; i++)
		_anis[i]->render();

	UiScreen::update();
}

// scene_noSettings (42C3B0)
void sceneMap_loadSettings(Scene *sc, GameVar *var) {
}

// sceneMap_initScene (42C3C0)
void sceneMap_initScene(Scene *sc, int entrance) {
	profile_setRoomState(g_profile, entrance, 2);

	g_mapCountdown = 36;

	g_ngi->_modalObject = new MapModal(entrance);
}

// map_preloadFirstIncomplete (42C2E0)
void map_preloadFirstIncomplete() {
	GameVar *node = scoringChildren();

	while (node) {
		if (node->_varName == "SCR_ROOM" && GameVar_getAttrAsInt(node, "state") != 2)
			break;

		node = node->_nextVarObj;
	}

	if (!node)
		return;

	const int id = GameVar_getAttrAsInt(node, "id");

	if (id)
		g_ngi->_gameLoader->preloadScene(3518, id);
}

// sceneHandlerMap (42C380)
int sceneHandlerMap(Command *cmd) {
	if (cmd->_cmd == kCmdMessage && cmd->_messageNum == kMsgUpdate) {
		g_ngi->_behaviorManager->update();

		if (g_mapCountdown > 0 && !--g_mapCountdown)
			map_preloadFirstIncomplete();
	}

	return 0;
}

} // End of namespace Pilot7

} // End of namespace NGI
