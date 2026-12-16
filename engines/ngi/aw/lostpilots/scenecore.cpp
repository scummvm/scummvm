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

#include "common/hash-str.h"

#include "ngi/ngi.h"
#include "ngi/messages.h"
#include "ngi/ngi32.h"
#include "ngi/adv/popovich/framework.h"
#include "ngi/aw/lostpilots/framework.h"

// CScene: construction, serialize, children, the object grid and the sound queues

namespace NGI {

namespace Lostpilots {

// Scene_ctor (448650)
CScene::CScene() : _world(nullptr), _contactGroup(nullptr), _scrollWorld(nullptr), _sceneWidth(800), _sceneHeight(600),
		_cellWidth(80), _cellHeight(60), _cursorObject(nullptr), _gridColumns(0), _idRepo(0), _xml(nullptr), _heroId(0),
		_gridRows(0), _gridCells(0), _limitX(0), _limitY(0), _forceX(-1), _forceY(-1), _hero(nullptr), _frames(0), _fps(0),
		_contactCount(0), _contactAvg(0), _statA(0), _statB(0), _statMs(0), _statMs2(0), _hudX(0), _hudY(0), _hudTimer(0),
		_hudFlags(0), _updateFrames(0), _updateMs(0), _updateFps(0.0), _queueSounds(0), _blinkA(0), _blinkB(0), _blinkC(0),
		_blinkCounter(0), _blinkLimit(0), _blinkD(0), _blinkE(0), _blinkInit(0), _debugFlag(0) {
	const WinPoint size = getProject()->getScreenSize();

	_scroll.left = 0;
	_scroll.top = 0;
	_scroll.right = size.x;
	_scroll.bottom = size.y;

	memset(&_contacts, 0, sizeof(_contacts));

	_scrollPos.x = (double)(size.x / 2);
	_scrollPos.y = (double)(size.y / 2);
	_scrollPos.z = 0.0;
	_prevScrollPos = _scrollPos;

	_camVel.x = 0.0;
	_camVel.y = 0.0;
	_camVel.z = 0.0;
	_camAccX = 0.0;
	_camAccY = 0.0;

	resetHud();
}

// CScene_dtor (448A00)
CScene::~CScene() {
	for (uint i = 0; i < _physObjects.size(); i++)
		_physObjects[i]->releaseBody();

	for (uint i = 0; i < _scrollBinders.size(); i++)
		_scrollBinders[i]->releaseBody();

	for (uint i = 0; i < _queues.size(); i++)
		delete _queues[i];

	_queues.clear();

	Command cmd;

	cmd._cmd = 17;
	cmd._messageNum = 200;
	cmd._excFlags &= ~2;

	for (uint i = 0; i < _children.size(); i++)
		_children[i]->handleMessage(&cmd, 0);

	for (uint i = 0; i < _children.size(); i++) {
		if (_children[i]->_flags >= 0 || (_flags & 0x40000000))
			delete _children[i];
	}

	_children.clear();

	for (uint i = 0; i < _grid.size(); i++)
		delete _grid[i];

	_grid.clear();
	_physObjects.clear();
	_visible.clear();
	_scrollBinders.clear();

	if (_world) {
		odeWorldDestroy(_world);
		_world = nullptr;
	}

	if (_contactGroup) {
		odeJointGroupDestroy(_contactGroup);
		_contactGroup = nullptr;
	}

	if (_scrollWorld) {
		odeWorldDestroy(_scrollWorld);
		_scrollWorld = nullptr;
	}

	delete _xml;
	_xml = nullptr;

	freeEvents();
}

// Scene_serialize (448FC0)
int CScene::serialize(GameVar *node, int save, int flag) {
	// the objects of the project are taken out while the scene is read
	Common::Array<CGameObject *> common;

	if (!(_flags & 0x40000000)) {
		for (uint i = 0; i < _children.size(); i++) {
			if (_children[i]->_flags < 0) {
				common.push_back(_children[i]);
				_children.remove_at(i);
				i--;
			}
		}
	}

	CGameObject::serialize(node, save, flag);

	Serializable_int(node, save, "m_nIdRepo", _idRepo);

	if (flag) {
		if (save) {
			GameVar *size = Popovich::GameVar_createInt("SIZE", 0);

			size->setAttrAsString("sName", Serializable_memberName("m_csSceneSize"));
			size->setAttrAsInt("cx", _sceneWidth);
			size->setAttrAsInt("cy", _sceneHeight);
			node->addSubVar(size);

			size = Popovich::GameVar_createInt("SIZE", 0);

			size->setAttrAsString("sName", Serializable_memberName("m_csBinSize"));
			size->setAttrAsInt("cx", _cellWidth);
			size->setAttrAsInt("cy", _cellHeight);
			node->addSubVar(size);

			GameVar *array;

			Serializable_saveArrayBegin(array, "m_aGameObjs");

			for (uint i = 0; i < _children.size(); i++)
				Serializable_saveArrayItem(array, _children[i], save, flag);

			node->addSubVar(array);
		} else {
			GameVar *size = findSubVar(node, "SIZE", "m_csSceneSize");

			_sceneWidth = size ? size->getAttrAsInt("cx") : 0;
			_sceneHeight = size ? size->getAttrAsInt("cy") : 0;

			size = findSubVar(node, "SIZE", "m_csBinSize");

			_cellWidth = size ? size->getAttrAsInt("cx") : 0;
			_cellHeight = size ? size->getAttrAsInt("cy") : 0;

			GameVar *array = findSubVar(node, "ARRAY", "m_aGameObjs");

			if (array) {
				for (GameVar *child = array->_subVars; child; child = child->_nextVarObj) {
					CSerializable *object = Serializable_createByName(child->_varName.c_str());

					object->serialize(child, 0, flag);
					_children.push_back(static_cast<CGameObject *>(object));
				}
			}
		}

		if (save) {
			GameVar *list = Popovich::GameVar_createInt("BHVRARRAY", 0);

			list->setAttrAsString("sName", Serializable_memberName("m_aBehavior"));

			for (uint i = 0; i < _behaviors.size(); i++) {
				GameVar *group = Popovich::GameVar_createInt("BHVR_LIST", 0);

				Popovich::GameVar_setAttrInt(group, "id", _behaviors[i]._id);
				group->setAttrAsInt("nQueues", _behaviors[i]._items.size());

				for (uint j = 0; j < _behaviors[i]._items.size(); j++) {
					GameVar *item = Popovich::GameVar_createInt("BHVR_QDESC", 0);

					Popovich::GameVar_setAttrInt(item, "id", _behaviors[i]._items[j]._idSound);
					Popovich::GameVar_setAttrInt(item, "dwDelay", _behaviors[i]._items[j]._delay);
					Popovich::GameVar_setAttrInt(item, "dwPercent", _behaviors[i]._items[j]._percent);
					Popovich::GameVar_setAttrInt(item, "flags", _behaviors[i]._items[j]._flags);
					group->addSubVar(item);
				}

				Popovich::GameVar_setAttrInt(group, "flags", _behaviors[i]._flags);
				list->addSubVar(group);
			}

			node->addSubVar(list);
		} else {
			GameVar *behaviors = findSubVar(node, "BHVRARRAY", "m_aBehavior");

			for (GameVar *list = behaviors ? behaviors->_subVars : nullptr; list; list = list->_nextVarObj) {
				Behavior behavior;

				behavior._id = list->getAttrAsInt("id");

				for (GameVar *item = list->_subVars; item; item = item->_nextVarObj) {
					BehaviorItem entry;

					entry._idSound = item->getAttrAsInt("id");
					entry._delay = item->getAttrAsInt("dwDelay");
					entry._percent = item->getAttrAsInt("dwPercent");
					entry._flags = item->getAttrAsInt("flags");
					behavior._items.push_back(entry);
				}

				// the flags of the entry are read from the node of the scene (a2 of the original)
				behavior._flags = node->getAttrAsInt("flags");
				_behaviors.push_back(behavior);
			}
		}
	}

	Serializable_string(node, save, "m_sIntroAviName", _introAvi);

	if (!(_flags & 0x40000000)) {
		for (uint i = 0; i < common.size(); i++)
			_children.push_back(common[i]);
	}

	if (flag && !save) {
		sortChildren();
		buildGrid();
		clear();
	}

	return 0;
}

// Scene_handleMessage (448EF0)
int CScene::handleMessage(Command *msg, int parId) {
	int result = 0;
	const int id = (uint16)msg->_parentId;

	if (id == 0) {
		for (uint i = 0; i < _children.size(); i++) {
			if (_children[i]->handleMessage(msg, parId))
				result = 1;
		}

		return result;
	}

	CGameObject *visible = getVisibleById(id);

	if (visible) {
		visible->handleMessage(msg, parId);

		return 0;
	}

	for (uint i = 0; i < _children.size(); i++) {
		if (id == _children[i]->getId())
			result = _children[i]->handleMessage(msg, parId);
	}

	return result;
}

// AwModalObject_updateChildren (448EB0)
int CScene::onTick(int dt) {
	for (uint i = 0; i < _children.size(); i++)
		_children[i]->onTick(dt);

	return (int)_children.size();
}

// Scene_update (448E00)
int CScene::update(int ms) {
	for (uint i = 0; i < _children.size(); i++)
		_children[i]->update(ms);

	const int total = ms + _updateMs;

	_updateFrames++;
	_updateMs = total;

	if (total > 1000) {
		const unsigned int count = _statMs2;

		_statMs2 = 0;
		_updateMs = 0;
		_updateFps = (double)count / (double)total;
	}

	tickFrames(ms);
	_queueSounds = 0;
	processQueues();

	Popovich::music_tick();

	return 0;
}

// Scene_getScrollPos (4489C0): the scroll offset into the point
void *CScene::getScrollPos(void *out) {
	WinPoint *point = static_cast<WinPoint *>(out);

	point->x = _scroll.left;
	point->y = _scroll.top;

	return out;
}

// CScene_draw (44A1B0)
int CScene::draw(void *screen) {
	sortByDepth();

	for (uint i = 0; i < _visible.size(); i++) {
		if (_visible[i]->_flags & 0x1000000)
			continue;

		WinPoint offset;

		offset.x = -_scroll.left;
		offset.y = -_scroll.top;

		_visible[i]->draw(screen, &offset);
	}

	if (_debugFlag)
		drawText(_name.c_str(), 20, 580);

	return _debugFlag;
}

// Scene_load (44E350): the pictures of the scene load from its repository
int CScene::load() {
	CProject *project = getProject();
	CRepository *previous = project->_currentRepo;

	project->_currentRepo = project->getSceneById(_idRepo);

	for (uint i = 0; i < _visible.size(); i++)
		_visible[i]->load();

	if (previous)
		project->_currentRepo = previous;

	return (int)_visible.size();
}

// Scene_unload (44E3C0)
int CScene::unload() {
	for (uint i = 0; i < _visible.size(); i++)
		_visible[i]->unload();

	return (int)_visible.size();
}

// Scene_leave (44E3F0)
int CScene::postLoad() {
	getProject()->getSceneById(_idRepo)->load();

	for (uint i = 0; i < _children.size(); i++)
		_children[i]->postLoad();

	if (!_introAvi.empty())
		getProject()->showDialog(_introAvi);

	return 1;
}

// AwModalObject_leaveChildren (44F980)
int CScene::restartSound() {
	for (uint i = 0; i < _children.size(); i++)
		_children[i]->restartSound();

	return (int)_children.size();
}

// Scene_drawDebug (44A240): the grid, the debug rectangles of the children and the counters
int CScene::debugDraw(void *screen, WinPoint *offset) {
	const WinPoint size = getProject()->getScreenSize();

	for (int i = 0; i <= _gridColumns; i++) {
		const int x = i * _cellWidth - _scroll.left;

		vrtLine(200, 1431655765, x, 0, x, size.y);
	}

	for (int i = 0; i <= _gridRows; i++) {
		const int y = i * _cellHeight - _scroll.top;

		vrtLine(200, 1431655765, 0, y, size.x, y);
	}

	for (uint i = 0; i < _children.size(); i++) {
		WinPoint shift;

		shift.x = -_scroll.left;
		shift.y = -_scroll.top;

		_children[i]->debugDraw(screen, &shift);
	}

	drawText(Common::String::format("nAvgPhysCycles=%i", _fps).c_str(), size.x / 2, 2);
	drawText(Common::String::format("nAvgCollisions=%i", _contactAvg).c_str(), size.x / 2, 12);
	drawText(Common::String::format("nAvgContactJoints=%i", _statB).c_str(), size.x / 2, 22);
	drawText(Common::String::format("fAvgPhysToLoopTime=%.2f", _updateFps).c_str(), size.x / 2, 32);
	drawText(Common::String::format("nTotalSndBuffers=%i", _queueSounds).c_str(), size.x / 2, 42);

	// the free video memory of the Direct3D device (vrtGet3DDevice) has no software counterpart
	vrtLine(13107200, -1, 400 - _hudX, 300 - _hudY, 400 - _hudX, _hudY + 300);
	vrtLine(13107200, -1, _hudX + 400, 300 - _hudY, _hudX + 400, _hudY + 300);
	vrtLine(13107200, -1, 400 - _hudX, 300 - _hudY, _hudX + 400, 300 - _hudY);
	vrtLine(13107200, -1, 400 - _hudX, _hudY + 300, _hudX + 400, _hudY + 300);
	vrtLine(13107200, 286331153, 0, 300 - _hudY, 800, 300 - _hudY);
	vrtLine(13107200, 286331153, 0, _hudY + 300, 800, _hudY + 300);
	vrtLine(13107200, 286331153, 400 - _hudX, 0, 400 - _hudX, 600);

	vrtLine(13107200, 286331153, _hudX + 400, 0, _hudX + 400, 600);

	return 0;
}

// Scene_saveXmlNode (449880): the scene is written to a tree in memory, Scene_load reads it
int CScene::saveXmlNode() {
	getProject()->beginDraw2();

	delete _xml;
	_xml = Popovich::GameVar_createInt(Serializable_className("CScene"), 0);

	if (!_xml)
		return 0;

	Command cmd;

	cmd._cmd = 17;
	cmd._messageNum = 111;
	cmd._excFlags &= ~2;

	for (uint i = 0; i < _children.size(); i++)
		_children[i]->handleMessage(&cmd, 0);

	GameVar *node = _xml;

	Serializable_setInt(node, "m_nIdRepo", _idRepo);

	GameVar *size = Popovich::GameVar_createInt("SIZE", 0);

	size->setAttrAsString("sName", Serializable_memberName("m_csSceneSize"));
	size->setAttrAsInt("cx", _sceneWidth);
	size->setAttrAsInt("cy", _sceneHeight);
	node->addSubVar(size);

	size = Popovich::GameVar_createInt("SIZE", 0);

	size->setAttrAsString("sName", Serializable_memberName("m_csBinSize"));
	size->setAttrAsInt("cx", _cellWidth);
	size->setAttrAsInt("cy", _cellHeight);
	node->addSubVar(size);

	GameVar *array;

	Serializable_saveArrayBegin(array, "m_aGameObjs");

	for (uint i = 0; i < _children.size(); i++)
		Serializable_saveArrayItem(array, _children[i], 1, 1);

	node->addSubVar(array);

	_heroId = _hero ? _hero->getId() : 0;

	cmd._messageNum = 112;

	for (uint i = 0; i < _children.size(); i++)
		_children[i]->handleMessage(&cmd, 0);

	return 1;
}

// Scene_load (449B30): the scene is made again from its tree (the key 41, Project_changeScene)
int CScene::loadScene() {
	if (!_xml)
		return 0;

	CProject *project = getProject();

	project->beginDraw();

	for (uint i = 0; i < _physObjects.size(); i++)
		_physObjects[i]->releaseBody();

	for (uint i = 0; i < _scrollBinders.size(); i++)
		_scrollBinders[i]->releaseBody();

	Command cmd;

	cmd._cmd = 17;
	cmd._messageNum = 200;
	cmd._excFlags &= ~2;

	for (uint i = 0; i < _children.size(); i++)
		_children[i]->handleMessage(&cmd, 0);

	for (uint i = 0; i < _children.size(); i++) {
		if (_children[i]->_flags >= 0)
			delete _children[i];
	}

	for (uint i = 0; i < _grid.size(); i++)
		delete _grid[i];

	_children.clear();
	_grid.clear();
	_physObjects.clear();
	_visible.clear();
	_scrollBinders.clear();

	if (_world) {
		odeWorldDestroy(_world);
		_world = nullptr;
	}

	if (_contactGroup) {
		odeJointGroupDestroy(_contactGroup);
		_contactGroup = nullptr;
	}

	if (_scrollWorld) {
		odeWorldDestroy(_scrollWorld);
		_scrollWorld = nullptr;
	}

	GameVar *node = _xml;

	_idRepo = Serializable_getInt(node, "m_nIdRepo");

	GameVar *size = findSubVar(node, "SIZE", "m_csSceneSize");

	_sceneWidth = size ? size->getAttrAsInt("cx") : 0;
	_sceneHeight = size ? size->getAttrAsInt("cy") : 0;

	size = findSubVar(node, "SIZE", "m_csBinSize");

	_cellWidth = size ? size->getAttrAsInt("cx") : 0;
	_cellHeight = size ? size->getAttrAsInt("cy") : 0;

	GameVar *array = findSubVar(node, "ARRAY", "m_aGameObjs");

	if (array) {
		for (GameVar *child = array->_subVars; child; child = child->_nextVarObj) {
			CSerializable *object = Serializable_createByName(child->_varName.c_str());

			object->serialize(child, 0, 1);
			_children.push_back(static_cast<CGameObject *>(object));
		}
	}

	// the objects of the project are replaced by those of the current container below
	Common::Array<CGameObject *> common;

	if (!(_flags & 0x40000000)) {
		for (uint i = 0; i < _children.size(); i++) {
			if (_children[i]->_flags < 0) {
				common.push_back(_children[i]);
				_children.remove_at(i);
				i--;
			}
		}
	}

	sortChildren();
	buildGrid();
	clear();

	for (uint i = 0; i < _visible.size(); i++)
		_visible[i]->load();

	CScene *container = project->getCurrentContainer();

	if (container) {
		for (uint i = 0; i < container->_children.size(); i++) {
			CGameObject *child = container->getChild(i);

			if (child->_flags >= 0)
				continue;

			for (uint k = 0; k < common.size(); k++) {
				if (child->getId() != common[k]->getId())
					continue;

				WinPoint pos;

				common[k]->getPosition(&pos);
				child->setPosition(pos.x, pos.y);

				if (isKindOf(child, "CHero") && isKindOf(common[k], "CHero")) {
					static_cast<CHeroBase *>(child)->copyState(static_cast<CHeroBase *>(common[k]));
				} else if (isKindOf(child, "CAwInvDisplay") && isKindOf(common[k], "CAwInvDisplay")) {
					static_cast<CAwInvDisplay *>(child)->_anotherPos = static_cast<CAwInvDisplay *>(common[k])->_anotherPos;
				}

				addChild(child);
			}
		}
	}

	for (uint i = 0; i < common.size(); i++)
		delete common[i];

	sortGridCells();

	for (uint i = 0; i < _children.size(); i++) {
		if (!isKindOf(_children[i], "CSpawner"))
			_children[i]->postLoad();
	}

	_hero = nullptr;

	if (_heroId) {
		CGameObject *hero = getChildById(_heroId);

		if (hero && isKindOf(hero, "CHero"))
			_hero = static_cast<CPhysicalObject *>(hero);
	}

	if (!_hero)
		_hero = static_cast<CPhysicalObject *>(bringToFront(nullptr));

	_cursorObject = _hero;

	setDebug(_debugFlag);

	return 1;
}

// Scene_sortChildren (44A630)
void CScene::sortChildren() {
	_physObjects.clear();
	_visible.clear();
	_scrollBinders.clear();

	for (uint i = 0; i < _children.size(); i++) {
		CGameObject *child = _children[i];

		if (isKindOf(child, "CPhysicalObject"))
			_physObjects.push_back(static_cast<CPhysicalObject *>(child));

		if (isKindOf(child, "CVisibleObject"))
			_visible.push_back(static_cast<CVisibleObject *>(child));

		if (isKindOf(child, "CScrollBinder"))
			_scrollBinders.push_back(static_cast<CScrollBinder *>(child));
	}

	updateStaticList();
}

// Scene_buildGrid (44A8C0)
void CScene::buildGrid() {
	for (uint i = 0; i < _grid.size(); i++)
		delete _grid[i];

	_grid.clear();

	_gridColumns = (_sceneWidth + _cellWidth - 1) / _cellWidth;
	_gridRows = (_sceneHeight + _cellHeight - 1) / _cellHeight;
	_gridCells = _gridColumns * _gridRows - 1;

	for (int i = 0; i < _gridColumns * _gridRows; i++)
		_grid.push_back(new Cell());

	rebuildGrid();
}

// Scene_rebuildGrid (44AAF0)
void CScene::rebuildGrid() {
	for (uint i = 0; i < _grid.size(); i++)
		_grid[i]->_objects.clear();

	for (uint i = 0; i < _physObjects.size(); i++) {
		if (_physObjects[i]->_flags & 8)
			insertInGrid(_physObjects[i]);
	}
}

// Scene_insertInGrid (453480): the rectangle is clipped to the scene, false when it is outside
static bool clipRectToScene(int *rect, int width, int height) {
	if (rect[0] > 0 && rect[2] < width && rect[1] > 0 && rect[3] < height)
		return true;

	if (rect[0] <= 0 && rect[2] <= 0)
		return false;

	if (rect[0] >= width && rect[2] >= width)
		return false;

	if (rect[1] <= 0 && rect[3] <= 0)
		return false;

	if (rect[1] >= height && rect[3] >= height)
		return false;

	if (rect[0] <= 0)
		rect[0] = 1;

	if (rect[2] >= width)
		rect[2] = width - 1;

	if (rect[1] <= 0)
		rect[1] = 1;

	if (rect[3] >= height)
		rect[3] = height - 1;

	return true;
}

// Scene_insertInGrid (44AB70): the object goes into every cell its rectangle covers
bool CScene::insertInGrid(CGameObject *obj) {
	int rect[4];

	static_cast<CPhysicalObject *>(obj)->getGridRect(rect);

	if (g_ngi->_gameVersion >= 200605 && !clipRectToScene(rect, _sceneWidth, _sceneHeight))
		return false;

	const int first = _gridColumns * (rect[1] / _cellHeight) + rect[0] / _cellWidth;

	if (first < 0)
		return false;

	const int bottom = _gridColumns * (rect[3] / _cellHeight);
	const int last = rect[2] / _cellWidth + bottom;

	if (last > _gridCells)
		return false;

	const int bottomLeft = rect[0] / _cellWidth + bottom;
	const int topRight = rect[2] / _cellWidth + _gridColumns * (rect[1] / _cellHeight);

	if (first == topRight && topRight == last) {
		_grid[first]->_objects.push_back(obj);

		return true;
	}

	for (int column = first % _gridColumns; column <= topRight % _gridColumns; column++) {
		for (int row = first / _gridColumns; row <= bottomLeft / _gridColumns; row++) {
			Common::Array<CGameObject *> &cell = _grid[column + row * _gridColumns]->_objects;

			if (cell.empty() || cell.back() != obj)
				cell.push_back(obj);
		}
	}

	return true;
}

// Scene_sortGridCells (44AE90): the cells keep their static objects, the others are inserted again
void CScene::sortGridCells() {
	for (uint c = 0; c < _grid.size(); c++) {
		Common::Array<CGameObject *> &cell = _grid[c]->_objects;

		for (uint i = 0; i < cell.size(); i++) {
			if (!(cell[i]->_flags & 8)) {
				cell.resize(i);

				break;
			}
		}
	}

	if (g_ngi->_gameVersion >= 200605) {
		// CScene_sortGridCells (453800): what does not fit into the grid any more leaves the project
		for (int i = 0; i < (int)_physObjects.size(); i++) {
			CPhysicalObject *object = _physObjects[i];

			if (!(object->_flags & 8) && !insertInGrid(object) && !(object->_flags & 0x2000)) {
				i--;
				object->removeFromProject();
			}
		}

		return;
	}

	for (uint i = 0; i < _physObjects.size(); i++) {
		if (!(_physObjects[i]->_flags & 8))
			insertInGrid(_physObjects[i]);
	}
}

// Scene_sortByDepth (44B270): the pictures by the z of the region, the deepest first
void CScene::sortByDepth() {
	bool swapped;

	do {
		swapped = false;

		for (int i = 0; i < (int)_visible.size() - 1; i++) {
			if (_visible[i]->_region.getZ() < _visible[i + 1]->_region.getZ()) {
				SWAP(_visible[i], _visible[i + 1]);

				swapped = true;
			}
		}
	} while (swapped);
}

// Scene_updateStaticList (44B2F0): the first scroll binder with the common flag goes to the front
void CScene::updateStaticList() {
	for (uint i = 0; i < _scrollBinders.size(); i++) {
		if (_scrollBinders[i]->_flags >= 0)
			continue;

		CScrollBinder *binder = _scrollBinders[i];

		_scrollBinders.remove_at(i);
		_scrollBinders.insert_at(0, binder);

		return;
	}
}

// Scene_addChild (44B4C0)
void CScene::addChild(CGameObject *child) {
	_children.push_back(child);

	if (isKindOf(child, "CPhysicalObject")) {
		CPhysicalObject *object = static_cast<CPhysicalObject *>(child);

		_physObjects.push_back(object);

		if (_world)
			object->attachBody(_world);

		if (child->_flags & 8) {
			buildGrid();
			sortGridCells();
		}
	}

	if (isKindOf(child, "CVisibleObject"))
		_visible.push_back(static_cast<CVisibleObject *>(child));

	if (isKindOf(child, "CScrollBinder")) {
		CScrollBinder *binder = static_cast<CScrollBinder *>(child);

		_scrollBinders.push_back(binder);

		if (_scrollWorld)
			binder->attachBody(_scrollWorld);

		updateStaticList();
	}

	child->postLoad();
}

// Scene_removeChild (44DF30)
void CScene::removeChild(CGameObject *child) {
	for (uint i = 0; i < _children.size(); i++) {
		if (child == _children[i]) {
			_children.remove_at(i);
			i--;
		}
	}

	if (isKindOf(child, "CVisibleObject")) {
		for (uint i = 0; i < _visible.size(); i++) {
			if (child == _visible[i]) {
				_visible.remove_at(i);
				i--;
			}
		}

		if (_cursorObject == child)
			_cursorObject = nullptr;
	}

	if (isKindOf(child, "CPhysicalObject")) {
		for (uint i = 0; i < _physObjects.size(); i++) {
			if (child == _physObjects[i]) {
				_physObjects[i]->releaseBody();
				_physObjects.remove_at(i);
				i--;
			}
		}
	}

	if (isKindOf(child, "CHero") && child == getCurrentHero()) {
		CGameObject *next = bringToFront(child);

		setCursor(next, 0);
		_cursorObject = static_cast<CPhysicalObject *>(getCurrentHero());
	}

	buildGrid();
	sortGridCells();
}

// Scene_removeChildrenByFlags (44E0B0)
void CScene::removeChildrenByFlags(int mask) {
	for (uint i = 0; i < _children.size(); i++) {
		if (_children[i]->_flags & mask) {
			_children.remove_at(i);
			i--;
		}
	}
}

// Scene_getChildById (44D570)
CGameObject *CScene::getChildById(int id) const {
	for (uint i = 0; i < _children.size(); i++) {
		if (_children[i]->getId() == id)
			return _children[i];
	}

	return nullptr;
}

// Scene_getVisibleById (44D5C0)
CGameObject *CScene::getVisibleById(int id) const {
	for (uint i = 0; i < _visible.size(); i++) {
		if (_visible[i]->getIdVis() == id)
			return _visible[i];
	}

	return nullptr;
}

// Scene_getCurrentHero (44E1A0)
CGameObject *CScene::getCurrentHero() const {
	return _hero;
}

// Scene_bringToFront (44E1B0): the next hero of the objects after the given one, else the first
CGameObject *CScene::bringToFront(CGameObject *current) {
	uint start = 0;

	if (current) {
		for (uint i = 0; i < _physObjects.size(); i++) {
			if (_physObjects[i] == current)
				start = i + 1;
		}

		for (uint i = start; i < _physObjects.size(); i++) {
			if (isKindOf(_physObjects[i], "CHero"))
				return _physObjects[i];
		}
	}

	for (uint i = 0; i < _physObjects.size(); i++) {
		if (isKindOf(_physObjects[i], "CHero"))
			return _physObjects[i];
	}

	return nullptr;
}

// Scene_getChild (44B250)
CGameObject *CScene::getChild(int index) const {
	if (index < 0 || index >= (int)_children.size())
		return nullptr;

	return _children[index];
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

// Scene_setCursor (44E130)
void CScene::setCursor(CGameObject *hero, int flag) {
	if (flag) {
		if (_hero)
			static_cast<CHeroBase *>(_hero)->onControlLost();

		setCursorId(hero);
	}

	resetHud();

	if (_hero)
		_hero->_region.setZ(0);

	_hero = static_cast<CPhysicalObject *>(hero);

	if (hero)
		hero->_region.setZ(-20);

	sortByDepth();
}

// Scene_setCursorId (44D560)
void CScene::setCursorId(CGameObject *obj) {
	_cursorObject = static_cast<CPhysicalObject *>(obj);
}

// Scene_setDebug (44FE60): the frames per second counter shows with the flag
void CScene::setDebug(int value) {
	for (uint i = 0; i < _visible.size(); i++) {
		if (isKindOf(_visible[i], "CFpsIndicator"))
			static_cast<CFpsIndicator *>(_visible[i])->_visibleFlag = value;
	}

	_debugFlag = value;
}

// Scene_toggleDebug (44FDF0)
void CScene::toggleDebug() {
	for (uint i = 0; i < _visible.size(); i++) {
		if (isKindOf(_visible[i], "CFpsIndicator"))
			static_cast<CFpsIndicator *>(_visible[i])->_visibleFlag = _visible[i]->_visibleFlag == 0;
	}

	_debugFlag = _debugFlag == 0;
}

// Scene_findObjectAtPoint (44B720): the last picture at the point
CGameObject *CScene::findObjectAtPoint(int x, int y, const char *className, CGameObject *except) {
	CGameObject *result = nullptr;

	for (uint i = 0; i < _visible.size(); i++) {
		if (_visible[i]->hitTest(x, y) && _visible[i] != except && isKindOf(_visible[i], className))
			result = _visible[i];
	}

	return result;
}

// Scene_findObjectAtPoint2 (44B7A0): the last child at the point
CGameObject *CScene::findObjectAtPoint2(int x, int y, const char *className, CGameObject *except) {
	CGameObject *result = nullptr;

	for (uint i = 0; i < _children.size(); i++) {
		if (_children[i]->hitTest(x, y) && _children[i] != except && isKindOf(_children[i], className))
			result = _children[i];
	}

	return result;
}

// Scene_intersectsRect (44E460)
bool CScene::intersectsRect(const WinRect &rect) const {
	WinRect out;

	return intersectRect(_scroll, rect, &out);
}

// ---- the sound queues ----

// Scene_createQueue (44F540)
int CScene::createQueue() {
	int id = 1;

	if (!_queues.empty())
		id = _queues.back()->_id + 1;

	Queue *queue = new Queue();

	queue->_x = 0;
	queue->_y = 0;
	queue->_keep = 1;
	queue->_id = id;
	_queues.push_back(queue);

	return id;
}

// Scene_findQueueById (44F470)
CScene::Queue *CScene::findQueueById(int id) {
	for (uint i = 0; i < _queues.size(); i++) {
		if (_queues[i]->_id == id)
			return _queues[i];
	}

	return nullptr;
}

// Scene_deleteQueue (44F760)
void CScene::deleteQueue(int id) {
	for (uint i = 0; i < _queues.size(); i++) {
		if (_queues[i]->_id == id) {
			delete _queues[i];
			_queues.remove_at(i);

			return;
		}
	}
}

// Scene_queueAddCommand (44F4B0)
void CScene::queueAddCommand(int id, Popovich::SoundSlot *slot) {
	Queue *queue = findQueueById(id);

	if (queue)
		queue->_slots.push_back(slot);
}

// Scene_setQueueParams (44F740)
void CScene::setQueueParams(int id, int x, int y) {
	Queue *queue = findQueueById(id);

	if (queue) {
		queue->_x = x;
		queue->_y = y;
	}
}

// Scene_clampToViewport (44F820): the volume and pan of a sound at the point
void CScene::clampToViewport(int x, int y, int *volume, int *pan) {
	int dx;
	int dy;

	if (x >= _scroll.left)
		dx = x <= _scroll.right ? 0 : x - _scroll.right;
	else
		dx = _scroll.left - x;

	if (y >= _scroll.top)
		dy = y <= _scroll.bottom ? 0 : y - _scroll.bottom;
	else
		dy = _scroll.top - y;

	if (dx > 400 || dy > 400) {
		*volume = -10000;

		return;
	}

	int value;

	if (dx <= dy)
		value = (400 - dy) * (g_ngi->_sfxVolume + 10000);
	else
		value = (400 - dx) * (g_ngi->_sfxVolume + 10000);

	*volume = value / 400 - 10000;

	int offset = x - (_scroll.left + _scroll.right) / 2;

	if (offset < -10000) {
		*pan = -10000;

		return;
	}

	if (offset > 10000)
		offset = 10000;

	*pan = offset;
}

// Scene_runQueueCommands (44F930): the sounds of the queue that play are stopped
void CScene::runQueueCommands(int id) {
	Queue *queue = findQueueById(id);

	if (!queue)
		return;

	for (Common::List<Popovich::SoundSlot *>::iterator it = queue->_slots.begin(); it != queue->_slots.end(); ++it) {
		Popovich::SoundSlot *slot = *it;

		if (slot->_buffer && Popovich::PSound::isPlaying(*slot))
			Popovich::PSound::stopSlot(*slot);
	}
}

// Scene_processQueue (44F2C0): the sounds that ended leave, the others follow the viewport
int CScene::processQueue(Queue *queue) {
	int count = 0;

	if (queue->_slots.empty())
		return 0;

	// the pan of the original is not set when the sound is out of reach
	int volume = 0;
	int pan = 0;

	clampToViewport(queue->_x, queue->_y, &volume, &pan);

	Common::List<Popovich::SoundSlot *>::iterator it = queue->_slots.begin();

	while (it != queue->_slots.end()) {
		Popovich::SoundSlot *slot = *it;

		if (slot->_buffer && (Popovich::PSound::isPlaying(*slot) || slot->_savedPos != 0)) {
			Popovich::PSound::setVolume(*slot, volume);
			Popovich::PSound::setPan(*slot, pan);
			_queueSounds++;
			count++;
			++it;
		} else {
			it = queue->_slots.erase(it);
		}
	}

	return count;
}

// Scene_processQueues (44F220)
void CScene::processQueues() {
	_floaters.clear();

	for (uint i = 0; i < _queues.size(); i++) {
		if (processQueue(_queues[i]) == 0 && _queues[i]->_keep == 0) {
			delete _queues[i];
			_queues.remove_at(i);

			if (_queues.empty())
				return;

			i--;
		}
	}
}

// Scene_freeEvents (44F9B0)
void CScene::freeEvents() {
	_behaviors.clear();
}

// Scene_resetBlinkTimer (44FA80)
void CScene::resetBlinkTimer() {
	_blinkInit = 1;
	_blinkA = 0;
	_blinkB = 0;
	_blinkC = 0;
	_blinkCounter = 0;
	_blinkD = 0;
	_blinkE = -1;
	_blinkLimit = pickNextFrame();
}

// Scene_pickNextFrame (44FAE0): the smallest delay of the sound timer
unsigned int CScene::pickNextFrame() {
	unsigned int result = 0xFFFFFFFF;

	for (uint i = 0; i < _behaviors.size(); i++) {
		for (uint k = 0; k < _behaviors[i]._items.size(); k++) {
			if (result > (unsigned int)_behaviors[i]._items[k]._delay)
				result = _behaviors[i]._items[k]._delay;
		}
	}

	return result;
}

// Scene_tickFrames (44FB30): the timer of the sounds of the first list
void CScene::tickFrames(int ms) {
	if (!_blinkInit)
		resetBlinkTimer();

	if (_behaviors.empty())
		return;

	_blinkCounter++;

	if ((unsigned int)_blinkCounter >= _blinkLimit)
		updateBehaviors(_behaviors[0]);
}

// Scene_updateBehaviors (44FB80)
void CScene::updateBehaviors(const Behavior &behavior) {
	for (uint i = 0; i < behavior._items.size(); i++) {
		BehaviorItem &item = _behaviors[0]._items[i];

		if (item._flags & 1)
			continue;

		if (item._flags & 2) {
			if (item._flags & 8)
				sound_playById(item._idSound, (item._flags & 0x10) ? 1 : 0, 0, -1);

			item._flags &= ~2;
		} else if ((unsigned int)_blinkCounter >= (unsigned int)item._delay && item._percent != 0) {
			// 1000 * rand() / 0x7FFF with the engine generator
			const int chance = 1000 * (int)g_ngi->_rnd.getRandomNumber(32767) / 0x7FFF;

			if (chance <= item._percent) {
				if (item._flags & 8)
					sound_playById(item._idSound, (item._flags & 0x10) ? 1 : 0, 0, -1);

				_blinkCounter = 0;
			}
		}
	}
}

// ---- the scene functions declared in framework.h ----

CGameObject *Scene_getChildById(CScene *scene, int id) {
	return scene->getChildById(id);
}

CGameObject *Scene_getCurrentHero(CScene *scene) {
	return scene->getCurrentHero();
}

void Scene_addChild(CScene *scene, CGameObject *child) {
	scene->addChild(child);
}

void Scene_removeChild(CScene *scene, CGameObject *child) {
	scene->removeChild(child);
}

void Scene_sortChildren(CScene *scene) {
	scene->sortChildren();
}

void Scene_sortByDepth(CScene *scene) {
	scene->sortByDepth();
}

int Scene_createQueue(CScene *scene) {
	return scene->createQueue();
}

void Scene_deleteQueue(CScene *scene, int queueId) {
	scene->deleteQueue(queueId);
}

void Scene_setQueueParams(CScene *scene, int queueId, int x, int y) {
	scene->setQueueParams(queueId, x, y);
}

void Scene_runQueueCommands(CScene *scene, int queueId) {
	scene->runQueueCommands(queueId);
}

void Scene_clampToViewport(CScene *scene, int x, int y, int *volume, int *pan) {
	scene->clampToViewport(x, y, volume, pan);
}

// CBeam_startSound (460BF0) and its relatives: the sound plays and its buffer joins the queue
bool Scene_playSoundInQueue(CScene *scene, int soundId, int flag, int queueId, int volume, int pan) {
	Popovich::PSound *sound = sound_findById(soundId);

	if (!sound)
		return false;

	Popovich::SoundSlot *slot = sound->play(flag, queueId, 0, volume, pan);

	if (!slot || queueId == 0)
		return false;

	scene->queueAddCommand(queueId, slot);

	return true;
}

// Scene_raycast (44BEE0): the number of distinct objects of the class that touch the rectangle
int Scene_raycast(CScene *scene, int x1, int y1, int x2, int y2, const char *className) {
	WinRect rect;

	rect.left = x1;
	rect.top = y1;
	rect.right = x2;
	rect.bottom = y2;

	Common::Array<CGameObject *> found;
	const int first = scene->_gridColumns * (y1 / scene->_cellHeight) + x1 / scene->_cellWidth;
	const int last = scene->_gridColumns * (y1 / scene->_cellHeight) + x2 / scene->_cellWidth;
	const int rows = y2 / scene->_cellHeight - y1 / scene->_cellHeight + 1;

	for (int row = 0; row < rows; row++) {
		for (int cell = first; cell <= last; cell++) {
			Common::Array<CGameObject *> &objects = scene->_grid[cell + scene->_gridColumns * row]->_objects;

			for (uint i = 0; i < objects.size(); i++) {
				if (!objects[i]->_region.intersectsRect(rect) || (className && !isKindOf(objects[i], className)))
					continue;

				bool known = false;

				for (uint k = 0; k < found.size(); k++) {
					if (found[k] == objects[i])
						known = true;
				}

				if (!known)
					found.push_back(objects[i]);
			}
		}
	}

	return (int)found.size();
}

// Scene_moveObjectChecked (44D720): the message 103 to the physical objects in the rectangle
int Scene_moveObjectChecked(CScene *scene, const WinRect &rect, CGameObject *source, int a5, int a6, int mask) {
	int count = 0;
	Command cmd;

	cmd._cmd = 17;
	cmd._messageNum = 103;
	cmd._excFlags = 0;

	if (source) {
		WinPoint pos;

		cmd._param = source->getId();
		source->getPosition(&pos);
		cmd._sceneClickX = (rect.right + rect.left) / 2 - pos.x;
	}

	cmd._auxParam = a5;
	cmd._invId = a6;

	for (uint i = 0; i < scene->_physObjects.size(); i++) {
		CPhysicalObject *object = scene->_physObjects[i];

		if (!object->_region.intersectsRect(rect) || !(object->_flags & 1))
			continue;

		if (!(mask & object->_categoryBits))
			continue;

		cmd._parentId = (uint16)object->getId();

		if ((uint16)cmd._parentId != (uint16)cmd._param) {
			object->handleMessage(&cmd, 0);
			count++;
		}
	}

	return count;
}

CGameObject *Scene_findObjectAtPoint2(CScene *scene, int x, int y, const char *className, CGameObject *except) {
	return scene->findObjectAtPoint2(x, y, className, except);
}

int Scene_raycastCount(CScene *scene, const WinRect &rect, const char *className) {
	return Scene_raycast(scene, rect.left, rect.top, rect.right, rect.bottom, className);
}

// RectInRegion of the elliptic region: a pixel centre of the rectangle is inside
static bool rectInEllipse(const WinRect &ellipse, const WinRect &rect) {
	const double cx = (ellipse.left + ellipse.right) / 2.0;
	const double cy = (ellipse.top + ellipse.bottom) / 2.0;
	const double rx = (ellipse.right - ellipse.left) / 2.0;
	const double ry = (ellipse.bottom - ellipse.top) / 2.0;

	if (rect.right <= rect.left || rect.bottom <= rect.top || rx <= 0.0 || ry <= 0.0)
		return false;

	double px = cx;
	double py = cy;

	px = MAX<double>(rect.left + 0.5, MIN<double>(px, rect.right - 0.5));
	py = MAX<double>(rect.top + 0.5, MIN<double>(py, rect.bottom - 0.5));

	const double dx = (px - cx) / rx;
	const double dy = (py - cy) / ry;

	return dx * dx + dy * dy <= 1.0;
}

// Scene_findObjectInRect (44BCB0): the objects of the rectangle that touch the ellipse
int CScene::findObjectInRect(const WinRect &rect, Common::Array<CGameObject *> *objects, const char *className,
		CGameObject *exclude) {
	if (!findObjectsInRect(rect, objects, className, exclude))
		return 0;

	for (uint i = 0; i < objects->size();) {
		if (rectInEllipse(rect, CVisibleObject_getRect(static_cast<CVisibleObject *>((*objects)[i]))))
			i++;
		else
			objects->remove_at(i);
	}

	return objects->empty() ? 0 : 1;
}

// Scene_moveObject (44DC20): message 103 to the heroes in the ellipse, nearest first, until refused
int Scene_moveObject(CScene *scene, const WinRect &rect, Common::Array<CGameObject *> *objects, CGameObject *source, int hitpoints, int a6, int a7) {
	int count = 0;

	if (!scene->findObjectInRect(rect, objects, "CHero", nullptr))
		return 0;

	Command cmd;

	cmd._cmd = 17;
	cmd._messageNum = 103;
	cmd._excFlags = 0;

	if (source)
		cmd._param = source->getId();

	cmd._auxParam = hitpoints;
	cmd._invId = a6;

	const int centerX = (rect.right + rect.left) / 2;
	const int centerY = (rect.bottom + rect.top) / 2;

	while (!objects->empty()) {
		uint nearest = 0;
		WinRect r = CVisibleObject_getRect(static_cast<CVisibleObject *>((*objects)[0]));
		int best = ((r.top + r.bottom) / 2 - centerY) * ((r.top + r.bottom) / 2 - centerY) +
				((r.left + r.right) / 2 - centerX) * ((r.left + r.right) / 2 - centerX);

		for (uint i = 1; i < objects->size(); i++) {
			r = CVisibleObject_getRect(static_cast<CVisibleObject *>((*objects)[i]));

			const int dist = ((r.top + r.bottom) / 2 - centerY) * ((r.top + r.bottom) / 2 - centerY) +
					((r.left + r.right) / 2 - centerX) * ((r.left + r.right) / 2 - centerX);

			if (best > dist) {
				best = dist;
				nearest = i;
			}
		}

		CGameObject *target = (*objects)[nearest];

		count++;

		r = CVisibleObject_getRect(static_cast<CVisibleObject *>(target));

		const int dy = (r.top + r.bottom) / 2 - centerY;
		const int dx = (r.left + r.right) / 2 - centerX;
		const int absY = ABS(dy);
		const int absX = ABS(dx);

		cmd._sceneClickX = 0;
		cmd._sceneClickY = 0;

		if (absX > absY)
			cmd._sceneClickX = dx / absX;
		else if (absX < absY)
			cmd._sceneClickY = dy / absY;

		if (!target->handleMessage(&cmd, 0))
			break;

		objects->remove_at(nearest);
	}

	return count;
}

// the size of the scene (+528, +532)
void Scene_setSceneSize(CScene *scene, int cx, int cy) {
	scene->_sceneWidth = cx;
	scene->_sceneHeight = cy;
}

// the size of a cell of the object grid (+636, +640)
void Scene_setBinSize(CScene *scene, int cx, int cy) {
	scene->_cellWidth = cx;
	scene->_cellHeight = cy;
}

} // End of namespace Lostpilots

} // End of namespace NGI
