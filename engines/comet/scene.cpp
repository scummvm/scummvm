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

#include "comet/comet.h"
#include "comet/music.h"
#include "comet/scene.h"
#include "comet/screen.h"
#include "comet/dialog.h"

namespace Comet {

// SceneExitItem

void SceneExitItem::sync(Common::Serializer &s) {
	s.syncAsSint16LE(directionIndex);
	s.syncAsSint16LE(moduleNumber);
	s.syncAsSint16LE(sceneNumber);
	s.syncAsSint16LE(x1);
	s.syncAsSint16LE(x2);
}

// SceneItem

void SceneItem::sync(Common::Serializer &s) {
	s.syncAsSint16LE(itemIndex);
	s.syncAsByte(active);
	s.syncAsByte(paramType);
	s.syncAsSint16LE(x);
	s.syncAsSint16LE(y);
}

// Scene

Scene::Scene(CometEngine *vm) : _vm(vm) {
}

Scene::~Scene() {
}

void Scene::initBounds(byte *data) {
	byte count = *data++;
	_bounds.clear();
	while (count--) {
		int x = (*data++) * 2;
		int y = *data++;
		_bounds.push_back(Common::Point(x, y));
	}
	initBoundsMap();
}

void Scene::initExits(byte *data) {
	byte count = *data++;
	_exits.clear();
	while (count--) {
		SceneExitItem sceneExitItem;
		sceneExitItem.directionIndex = data[0];
		sceneExitItem.moduleNumber = data[1];
		sceneExitItem.sceneNumber = data[2];
		sceneExitItem.x1 = data[3] * 2;
		sceneExitItem.x2 = data[4] * 2;
		data += 5;
		_exits.push_back(sceneExitItem);
	}
}

void Scene::getExitLink(int index, int &moduleNumber, int &sceneNumber) {
	moduleNumber = _exits[index].moduleNumber;
	sceneNumber = _exits[index].sceneNumber;
}

void Scene::addBlockingRect(int x1, int y1, int x2, int y2) {
	// The edges are stored as given: the original's overlap test is a plain comparison of the four edges, and a box that starts
	// left of the screen wraps to an inverted rectangle (left past right), which Common::Rect's constructor does not accept.
	Common::Rect rect(0, 0, 0, 0);
	rect.left = x1;
	rect.top = y1;
	rect.right = x2;
	rect.bottom = y2;
	_blockingRects.push_back(rect);
}

void Scene::removeBlockingRect(int x, int y) {
	for (int i = _blockingRects.size() - 1; i >= 0; i--) {
		if (_blockingRects[i].left == x && _blockingRects[i].top == y) {
			_blockingRects.remove_at(i);
			break;
		}
	}
}

uint16 Scene::checkCollisionWithBounds(const Common::Rect &rect, int direction) {
	uint16 result = 0;
	int x1 = CLIP<int>(rect.left, 0, 319);
	int x2 = CLIP<int>(rect.right, 0, 319);
	if (rect.bottom > 199)
		result = COLLISION(kCollisionBoundsOff, 0);
	else if ((direction == 1 && (rect.top <= _boundsMap[x1] || rect.top <= _boundsMap[x2])) ||
		(direction == 2 && (_boundsMap[x2] >= rect.top || x2 == 319)) ||
		(direction == 4 && (_boundsMap[x1] >= rect.top || x1 == 0)))
		result = COLLISION(kCollisionBounds, 0);
	return result;
}

uint16 Scene::checkCollisionWithExits(const Common::Rect &rect, int direction) {
	for (uint index = 0; index < _exits.size(); index++) {
		if (_exits[index].directionIndex == direction) {
			int exitX1, exitY1, exitX2, exitY2;
			getExitRect(index, exitX1, exitY1, exitX2, exitY2);
			if (((direction == 1 || direction == 3) && rect.left >= exitX1 && rect.right <= exitX2) ||
				(direction == 2 && rect.top >= exitY1 && rect.top <= exitY2 && rect.right >= exitX1) ||
				(direction == 4 && rect.top >= exitY1 && rect.top <= exitY2 && rect.left <= exitX2))
				return COLLISION(kCollisionSceneExit, index);
		}
	}
	return 0;
}

uint16 Scene::checkCollisionWithBlockingRects(Common::Rect &rect, Common::Rect &obstacleRect) {
	for (uint index = 0; index < _blockingRects.size(); index++) {
		obstacleRect = _blockingRects[index];
		if (_blockingRects[index].left != _blockingRects[index].right && _vm->rectCompare(obstacleRect, rect))
			return COLLISION(kCollisionBlocking, index);
	}
	return 0;
}

void Scene::getExitRect(int index, int &x1, int &y1, int &x2, int &y2) {

	SceneExitItem *exitItem = &_exits[index];

	x1 = exitItem->x1;
	x2 = exitItem->x2;

	y1 = boundsAt(x1);

	if (x1 == x2) {
		y2 = 199;
	} else if (exitItem->directionIndex == 3) {
		y1 = 199;
		y2 = 199;
	} else {
		y2 = boundsAt(x2);
	}

	if (y1 > y2)
		SWAP(y1, y2);

}

void Scene::findExitRect(int sceneNumber, int moduleNumber, int direction, int &x1, int &y1, int &x2, int &y2, int &outDirection) {

	static const int kInvertedDirections[] = {0, 3, 4, 1, 2};

	outDirection = 1;
	x1 = 160;
	x2 = 160;
	y1 = 190;
	y2 = 190;

	for (uint exitIndex = 0; exitIndex < _exits.size(); exitIndex++) {
		SceneExitItem *exitItem = &_exits[exitIndex];
		if (exitItem->sceneNumber == sceneNumber && exitItem->moduleNumber == moduleNumber &&
			exitItem->directionIndex >= 0 && exitItem->directionIndex < ARRAYSIZE(kInvertedDirections)) {
			outDirection = kInvertedDirections[exitItem->directionIndex];
			if (direction == outDirection) {
				getExitRect(exitIndex, x1, y1, x2, y2);
				break;
			}
		}
	}

}

void Scene::addSceneItem(int itemIndex, int x, int y, int paramType) {
	SceneItem sceneItem;
	sceneItem.itemIndex = itemIndex;
	sceneItem.active = true;
	sceneItem.paramType = paramType;
	sceneItem.x = x;
	sceneItem.y = y;
	_sceneItems.push_back(sceneItem);
}

void Scene::removeSceneItem(int itemIndex) {
	uint index = 0;
	while (index < _sceneItems.size()) {
		if (_sceneItems[index].itemIndex == itemIndex) {
			_sceneItems.remove_at(index);
		} else {
			index++;
		}
	}
}

uint16 Scene::findSceneItemAt(const Common::Rect &rect) {
	for (uint i = 0; i < _sceneItems.size(); i++) {
		if (_sceneItems[i].active) {
			Common::Rect itemRect(_sceneItems[i].x - 8, _sceneItems[i].y - 8, _sceneItems[i].x + 8, _sceneItems[i].y + 8);
			if (_vm->rectCompare(rect, itemRect)) {
				return COLLISION(kCollisionSceneItem, i);
			}
		}
	}
	return 0;
}

SceneItem* Scene::getSceneItem(int itemIndex) {
	return &_sceneItems[itemIndex];
}

SceneItem *Scene::getSceneItemAt(const Common::Rect &rect) {
	int sceneItemIndex = findSceneItemAt(rect);
	if (sceneItemIndex != 0)
		return getSceneItem(sceneItemIndex & 0xFF);
	return 0;
}

int Scene::findBoundsRight(int x, int y) {
	int yp = 0;
	for (uint i = 0; i < _bounds.size(); i++) {
		yp = _bounds[i].y;
		if (_bounds[i].x > x && yp >= y)
			break;
	}
	return (yp >= 199) ? 190 : yp;
}

int Scene::findBoundsLeft(int x, int y) {
	int yp = 0;
	for (int i = _bounds.size() - 1; i >= 0; i--) {
		yp = _bounds[i].y;
		if (_bounds[i].x < x && yp >= y)
			break;
	}
	return (yp >= 199) ? 190 : yp;
}

void Scene::filterWalkDestXY(int &x, int &y, int deltaX, int deltaY) {

	if (x - deltaX < 0)
		x = deltaX + 1;
	if (x + deltaX > 319)
		x = 319 - deltaX - 1;

	Common::Rect tempRect(x - deltaX, y - deltaY, x + deltaX, y);

	if (checkCollisionWithExits(tempRect, 1) ||
		checkCollisionWithExits(tempRect, 2) ||
		checkCollisionWithExits(tempRect, 3) ||
		checkCollisionWithExits(tempRect, 4))
		return;

	if (y - deltaY <= boundsAt(x - deltaX))
		y = boundsAt(x - deltaX) + deltaY + 2;

	if (y - deltaY <= boundsAt(x + deltaX))
		y = boundsAt(x + deltaX) + deltaY + 2;

	if (y > 199)
		y = 199;

}

void Scene::superFilterWalkDestXY(int &x, int &y, int deltaX, int deltaY) {

	if (x - deltaX < 0)
		x = deltaX + 1;
	if (x + deltaX > 319)
		x = 319 - deltaX - 1;

	if (y - deltaY <= boundsAt(x - deltaX))
		y = boundsAt(x - deltaX) + deltaY + 2;

	if (y - deltaY <= boundsAt(x + deltaX))
		y = boundsAt(x + deltaX) + deltaY + 2;

	if (y > 199)
		y = 199;

}

void Scene::clear() {
	_exits.clear();
	_sceneItems.clear();
	_scriptZones.clear();
}

void Scene::initBlockingRectsFromAnimation(AnimationResource *animation) {
	Common::Rect blockingRect;
	_blockingRects.clear();
	AnimationElement *element = animation->getElement(0);
	for (uint i = 0; i < element->getCommandCount(); ++i) {
		AnimationCommand *cmd = element->getCommand(i);
		if (cmd->getBlockingRect(animation, blockingRect)) {
			// The original keeps the four edges in bytes (x in half pixels)
			addBlockingRect((blockingRect.left & 0xFF) * 2, blockingRect.top & 0xFF, (blockingRect.right & 0xFF) * 2, blockingRect.bottom & 0xFF);
		}
	}
}

// Fills the scene tables from the original's save-state layout (for init.sav)
void Scene::loadOriginalTables(const byte *exitRows, int exitCount, const byte *rectRows, int rectCount, const byte *floorTable) {
	_exits.clear();
	for (int i = 0; i < exitCount; i++) {
		const byte *row = exitRows + i * 8;
		SceneExitItem item;
		item.directionIndex = row[0];
		item.moduleNumber = row[1];
		item.sceneNumber = row[2];
		item.x1 = READ_LE_UINT16(row + 4);
		item.x2 = READ_LE_UINT16(row + 6);
		_exits.push_back(item);
	}
	_blockingRects.clear();
	for (int i = 0; i < rectCount; i++) {
		const byte *row = rectRows + i * 4;
		// the bytes are unsigned: a piece that starts left of the screen has x1 = 255 (510), an inverted rectangle the original's overlap test never hits;
		// Common::Rect cannot hold one, so it is stored as a disabled row (left == right)
		if (row[0] > row[2] || row[1] > row[3])
			addBlockingRect(row[0] * 2, row[1], row[0] * 2, row[1]);
		else
			addBlockingRect(row[0] * 2, row[1], row[2] * 2, row[3]);
	}
	_sceneItems.clear();
	memcpy(_boundsMap, floorTable, 320);
}

void Scene::drawExits() {
	for (uint32 i = 0; i < _exits.size(); i++) {
		if (_exits[i].directionIndex == 3) {
			_vm->_screen->fillRect(_exits[i].x1, 198, _exits[i].x2, 199, 120);
			_vm->_screen->hLine(_exits[i].x1 + 1, 199, _exits[i].x2 - 2, 127);
		}
	}
}

// Debug overlay: floor limit (the actors cannot walk above this line), blocking rectangles and exits
void Scene::drawDebugWalkBoxes() {
	const byte colorFloor = 120, colorBlock = 220, colorExit = 100;
	for (int x = 0; x < 319; x++)
		_vm->_screen->drawLine(x, _boundsMap[x], x + 1, _boundsMap[x + 1], colorFloor);
	for (uint i = 0; i < _blockingRects.size(); i++) {
		const Common::Rect &r = _blockingRects[i];
		// An inverted box (left edge past the right edge, as the original's byte wrap makes of a piece that starts left of the screen) has no frame
		if (r.left < r.right && r.top <= r.bottom)
			_vm->_screen->frameRect(r.left, r.top, r.right, r.bottom, colorBlock);
	}
	for (uint i = 0; i < _exits.size(); i++) {
		int x1, y1, x2, y2;
		getExitRect(i, x1, y1, x2, y2);
		_vm->_screen->frameRect(x1, y1, MAX(x2, x1 + 1), MAX(y2, y1 + 1), colorExit);
	}
}

// The four bytes a zone command carries: the x edges are in half pixels
void Scene::noteScriptZone(ScriptZone::Kind kind, const byte *args) {
	ScriptZone zone;
	zone.kind = kind;
	zone.rect.left = args[0] * 2;
	zone.rect.top = args[1];
	zone.rect.right = args[2] * 2;
	zone.rect.bottom = args[3];
	zone.lastSeen = _vm->_gameLoopCounter;
	for (uint i = 0; i < _scriptZones.size(); i++)
		if (_scriptZones[i].kind == kind && _scriptZones[i].rect == zone.rect) {
			_scriptZones[i].lastSeen = zone.lastSeen;
			return;
		}
	_scriptZones.push_back(zone);
}

// Debug overlay: the zones the scripts tested lately (look, talk, other) and the items
void Scene::drawDebugZones() {
	// look: white, talk: orange, other: yellow
	static const byte kColors[] = { 7, 21, 19 };
	// Scripts do not reach every test on every tick
	const int keepTicks = 45;
	for (uint i = 0; i < _scriptZones.size(); i++) {
		const ScriptZone &zone = _scriptZones[i];
		const Common::Rect &r = zone.rect;
		if (_vm->_gameLoopCounter - zone.lastSeen <= keepTicks && r.left < r.right && r.top <= r.bottom)
			_vm->_screen->frameRect(r.left, r.top, MIN<int>(r.right, 319), MIN<int>(r.bottom, 199), kColors[zone.kind]);
	}
	for (uint i = 0; i < _sceneItems.size(); i++)
		if (_sceneItems[i].active)
			_vm->_screen->frameRect(_sceneItems[i].x - 8, _sceneItems[i].y - 8, _sceneItems[i].x + 8, _sceneItems[i].y + 8, 220);
}

void Scene::sync(Common::Serializer &s) {
	syncExits(s);
	syncBounds(s);
	syncSceneItems(s);
	syncBlockingRects(s);
	syncBoundsMap(s);
}

void Scene::syncExits(Common::Serializer &s) {
	uint count = s.isSaving() ? _exits.size() : 0;
	s.syncAsByte(count);
	if (s.isLoading()) {
		_exits.clear();
		_exits.resize(count);
	}
	for (Common::Array<SceneExitItem>::iterator iter = _exits.begin(); iter != _exits.end(); ++iter) {
		SceneExitItem &sceneExit = *iter;
		sceneExit.sync(s);
	}
}

void Scene::syncSceneItems(Common::Serializer &s) {
	uint count = s.isSaving() ? _sceneItems.size() : 0;
	s.syncAsByte(count);
	if (s.isLoading()) {
		_sceneItems.clear();
		_sceneItems.resize(count);
	}
	for (Common::Array<SceneItem>::iterator iter = _sceneItems.begin(); iter != _sceneItems.end(); ++iter) {
		SceneItem &sceneItem = *iter;
		sceneItem.sync(s);
	}
}

void Scene::syncBounds(Common::Serializer &s) {
	uint count = s.isSaving() ? _bounds.size() : 0;
	s.syncAsByte(count);
	if (s.isLoading()) {
		_bounds.clear();
		_bounds.resize(count);
	}
	for (PointArray::iterator iter = _bounds.begin(); iter != _bounds.end(); ++iter) {
		Common::Point &bound = *iter;
		_vm->syncAsPoint(s, bound);
	}
}

void Scene::syncBlockingRects(Common::Serializer &s) {
	uint count = s.isSaving() ? _blockingRects.size() : 0;
	s.syncAsByte(count);
	if (s.isLoading()) {
		_blockingRects.clear();
		_blockingRects.resize(count);
	}
	for (Common::Array<Common::Rect>::iterator iter = _blockingRects.begin(); iter != _blockingRects.end(); ++iter) {
		Common::Rect &blockingRect = *iter;
		_vm->syncAsRect(s, blockingRect);
	}
}

void Scene::syncBoundsMap(Common::Serializer &s) {
	s.syncBytes(_boundsMap, 320);
}

void Scene::initBoundsMap() {

	int x1, y1, x2, y2, errorX, errorY = 0;
	byte *boundsMapPtr = _boundsMap;
	const byte *boundsMapEnd = _boundsMap + ARRAYSIZE(_boundsMap);

	for (uint i = 0; i + 1 < _bounds.size(); i++) {
		x1 = _bounds[i].x;
		y1 = _bounds[i].y;
		x2 = _bounds[i + 1].x;
		y2 = _bounds[i + 1].y;
		x2 -= x1;
		if (x2 != 0) {
			y2 -= y1;
			errorY = y1;
			y1 = 1;
			if (y2 < 0) {
				y2 = -y2;
				y1 = -y1;
			}
			if (x2 > y2) {
				errorX = x2 >> 1;
				for (int j = 0; j < x2; j++) {
					if (boundsMapPtr < boundsMapEnd)
						*boundsMapPtr++ = errorY;
					errorX += y2;
					if (errorX >= x2) {
						errorX -= x2;
						errorY += y1;
					}
				}
			} else {
				errorX = y2 >> 1;
				for (int j = 0; j < y2; j++) {
					errorY += y1;
					errorX += x2;
					if (errorX >= y2) {
						errorX -= y2;
						if (boundsMapPtr < boundsMapEnd)
							*boundsMapPtr++ = errorY;
					}
				}
			}
		} else {
			// a vertical segment writes nothing and leaves the segment's x in the register the final write reads
			errorY = x1;
		}
	}

	if (boundsMapPtr < boundsMapEnd)
		*boundsMapPtr++ = errorY;

}

} // End of namespace Comet
