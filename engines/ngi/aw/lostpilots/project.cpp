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

#include "common/config-manager.h"
#include "common/events.h"
#include "common/system.h"
#include "graphics/cursorman.h"

#include "ngi/ngi.h"
#include "ngi/messages.h"
#include "ngi/objects.h"
#include "ngi/adv/popovich/framework.h"
#include "ngi/aw/lostpilots/framework.h"

namespace NGI {

namespace Lostpilots {

// dword_5161C4
static CProject *g_project = nullptr;
// dword_5161C8: the number of projects, the message handler 16727 lives as long as one exists
static int g_projectCount = 0;
// dword_5152C4: the id table of the project
Popovich::CSymbolTable *g_symbols = nullptr;

// ---- CPlayerData ----

// PlayerData_serialize (456D00)
int CPlayerData::serialize(GameVar *node, int save, int flag) {
	CSerializable::serialize(node, save, flag);

	_idFirstLevel = Serializable_getInt(node, "m_nIdFirstLevel");
	_idLastLevel = Serializable_getInt(node, "m_nIdLastLevel");
	_idLastSavedLevel = Serializable_getInt(node, "m_nIdLastSavedLevel");

	return 0;
}

// PlayerData_registryIO (456DD0), read: the value LastLevel of the key Game Settings
void CPlayerData::loadSettings() {
	if (!ConfMan.hasKey("LastLevel"))
		return;

	const int value = ConfMan.getInt("LastLevel");

	if (value < _idFirstLevel || value > _idLastLevel)
		_idLastSavedLevel = _idFirstLevel;
	else
		_idLastSavedLevel = value;
}

// PlayerData_registryIO (456DD0), write
void CPlayerData::saveSettings() const {
	ConfMan.setInt("LastLevel", _idLastSavedLevel);
}

// ---- CHelperGraphicIds ----

// HelperGraphicIds_ctorDefault (457000)
CHelperGraphicIds::CHelperGraphicIds() : _idRestartBgr(0), _idLdrBgr(0), _idRestartBtnInactive(0), _idRestartBtnYes(0), _idRestartBtnNo(0), _idSaveBgr(0), _idCsr(0) {
}

// HelperGraphicIds_serialize (457060)
int CHelperGraphicIds::serialize(GameVar *node, int save, int flag) {
	CSerializable::serialize(node, save, flag);

	_idLdrBgr = Serializable_getInt(node, "m_nIdLdrBgr");
	_idRestartBgr = Serializable_getInt(node, "m_nIdRestartBgr");
	_idRestartBtnInactive = Serializable_getInt(node, "m_nIdRestartBtnInactive");
	_idRestartBtnNo = Serializable_getInt(node, "m_nIdRestartBtnNo");
	_idRestartBtnYes = Serializable_getInt(node, "m_nIdRestartBtnYes");
	_idSaveBgr = Serializable_getInt(node, "m_nIdSaveBgr");
	_idCsr = Serializable_getInt(node, "m_nIdCsr");

	return 0;
}

// ---- CSceneContainer ----

// SceneContainer_ctorDefault (4571F0)
CSceneContainer::CSceneContainer() : _scene(nullptr), _xml(nullptr), _idRepo(0) {
}

CSceneContainer::~CSceneContainer() {
}

// SceneContainer_serialize (457300)
int CSceneContainer::serialize(GameVar *node, int save, int flag) {
	CStaticGameObject::serialize(node, save, flag);

	_idRepo = Serializable_getInt(node, "m_nIdRepo");
	_fileName = Serializable_getString(node, "m_sFilename");

	return 0;
}

// SceneContainer_load (4573A0)
int CSceneContainer::load() {
	if (_scene)
		return 0;

	if (_xml)
		return 0;

	CProject *project = getProject();

	_xml = Popovich::var_loadXml(Common::Path(_fileName), Common::Path(project->_headerFilename));

	if (!_xml)
		return 0;

	CSerializable *object = Serializable_createByName(_xml->_varName.c_str());

	if (!isKindOf(object, "CScene"))
		return 0;

	_scene = static_cast<CScene *>(object);
	_scene->serialize(_xml, 0, 1);

	return 1;
}

// SceneContainer_unload (457410)
int CSceneContainer::unload() {
	delete _scene;
	_scene = nullptr;

	// the parse tree of the original is a GameVar owned by the container
	delete _xml;
	_xml = nullptr;

	return 1;
}

// SceneContainer_getXml (457450)
CScene *CSceneContainer::getXml() {
	if (!_scene)
		load();

	return _scene;
}

// ---- CRepository ----

// Repository_ctorDefault (48B350)
CRepository::CRepository() : _scene(nullptr), _var(nullptr) {
}

CRepository::~CRepository() {
}

// Repository_serialize (48B2E0)
int CRepository::serialize(GameVar *node, int save, int flag) {
	CStaticGameObject::serialize(node, save, flag);

	_fileName = Serializable_getString(node, "m_sFilename");

	return 0;
}

// Repository_load (48B460)
int CRepository::load() {
	warning("STUB/untested: CRepository::load (48B460): Scene_ctorFromXml (4256F0) is not ported yet");
	return 0;
}

// Repository_clear (48B5B0)
void CRepository::clear() {
	delete _scene;
	_scene = nullptr;

	delete _var;
	_var = nullptr;

	for (uint i = 0; i < _movements.size(); i++)
		delete _movements[i];

	_movements.clear();
}

// ---- the project ----

// getProject (456B20)
CProject *getProject() {
	return g_project;
}

// setProject (456B40)
void setProject(CProject *project) {
	g_project = project;
}

// getCurrentSceneEntry (456B30)
CAwModalObject *getCurrentSceneEntry() {
	return g_project->getCurrentSceneEntry();
}

// getProjectFlags (456B50)
int getProjectFlags() {
	if (g_project)
		return g_project->_screenBlock;

	return 0;
}

// getCursorPos (456B70)
WinPoint getCursorPos() {
	return g_project->getCursorPos();
}

// project_sendKey (456C00)
int project_sendKey(Command *message) {
	return getProject()->handleMessage(message, message->_parId);
}

// Project_ctor (457480)
CProject::CProject() : _invStock(nullptr), _screenCx(0), _screenCy(0), _fps(0), _currentRepo(nullptr), _screenBlock(0),
		_idCommonScene(0), _idInvScene(0), _idEnterMenuSnd(0), _frameMs(0), _timeAccum(0), _debugFlag(0), _physicsFlag(1),
		_sceneDebugFlag(0), _draggedHero(nullptr), _music(nullptr), _pendingSceneA(0), _pendingSceneB(0), _enterMenuValue(0), _updateAverage(0),
		_updateSum(0), _updateCount(0), _xml(nullptr), _lockFlag(0), _cursorTexture(nullptr), _fontData(nullptr), _fontData2(nullptr) {
	_cursorPos.x = 0;
	_cursorPos.y = 0;

	_invStock = new CAwInvStock();

	setProject(this);
	g_projectCount++;

	if (!getMessageHandlerByIndex(16727))
		addMessageHandler(project_sendKey, 16727);

	static const char *const channels[] = { "physics", "logic", "scroll", "output", "flush", "classdefinition", "difffunction" };

	for (uint i = 0; i < ARRAYSIZE(channels); i++)
		_debugChannels.push_back(channels[i]);
}

// Project_dtor (457A90)
CProject::~CProject() {
	for (uint i = 0; i < _scenes.size(); i++)
		delete _scenes[i];

	_scenes.clear();

	for (uint i = 0; i < _repos.size(); i++)
		delete _repos[i];

	_repos.clear();

	for (uint i = 0; i < _passages.size(); i++)
		delete _passages[i];

	_passages.clear();

	free(_fontData);
	free(_fontData2);

	delete _xml;
	delete _invStock;

	if (--g_projectCount == 0)
		removeMessageHandler(16727, -1);

	if (g_project == this)
		g_project = nullptr;
}

// Project_serialize (457DB0)
int CProject::serialize(GameVar *node, int save, int flag) {
	CSerializable::serialize(node, save, flag);

	_name = Serializable_getString(node, "m_sName");
	_headerFilename = Serializable_getString(node, "m_sHeaderFilename");
	_debugFontFilename = Serializable_getString(node, "m_sDebugFontFilename");
	_gameFontFilename = Serializable_getString(node, "m_sGameFontFilename");
	_screenCx = Serializable_getInt(node, "m_nScreenCx");
	_screenCy = Serializable_getInt(node, "m_nScreenCy");
	_fps = Serializable_getInt(node, "m_nFps");
	_idCommonScene = Serializable_getInt(node, "m_nIdCommonScene");
	_idInvScene = Serializable_getInt(node, "m_nIdInvScene");

	if (flag) {
		Serializable_loadMember(node, "m_InpCtl", &_inpCtl, flag);

		Common::Array<CSerializable *> objects;

		Serializable_loadArray(node, "m_aScenes", objects, flag);

		for (uint i = 0; i < objects.size(); i++)
			_scenes.push_back(static_cast<CSceneContainer *>(objects[i]));

		objects.clear();
		Serializable_loadArray(node, "m_aRepos", objects, flag);

		for (uint i = 0; i < objects.size(); i++)
			_repos.push_back(static_cast<CRepository *>(objects[i]));

		Serializable_loadArray(node, "m_aPassages", _passages, flag);
		Serializable_loadMember(node, "m_InvStock", _invStock, flag);

		_music = node ? node->getSubVarByName("MUSIC") : nullptr;

		Serializable_loadMember(node, "m_PlayerData", &_playerData, flag);
		Serializable_loadMember(node, "m_GraphicIds", &_graphicIds, flag);
	}

	_idEnterMenuSnd = Serializable_getInt(node, "m_nIdEnterMenuSnd");

	if (!save) {
		if (!_fps)
			_fps = 24;

		_frameMs = 1000 / _fps;
	}

	return 0;
}

// nullsub_1 (401A30)
void CProject::saveProgress() {
}

// Project_drawNoScene (459220)
int CProject::drawNoScene() {
	vrtRectangle(0, 0, 0, 799, 599);
	drawText("No current scene", 350, 300);

	return 0;
}

// Project_loadFile (4589C0)
bool CProject::loadFile(const Common::String &fileName) {
	delete _xml;
	_xml = nullptr;

	// PathRemoveExtensionA, then "_ids.h"
	Common::String header = fileName;
	const int dot = (int)header.findLastOf('.');

	if (dot != -1 && (int)header.findLastOf('/') < dot)
		header = header.substr(0, dot);

	header += "_ids.h";

	GameVar *root = Popovich::var_loadXml(Common::Path(fileName), Common::Path(header));

	if (!root)
		return false;

	serialize(root, 0, 1);
	_xml = root;

	_symbols.loadHeader(Common::Path(header));
	g_symbols = &_symbols;

	return true;
}

// Project_getSceneContainerById (458950)
CScene *CProject::getSceneContainerById(int id) {
	for (uint i = 0; i < _scenes.size(); i++) {
		if (_scenes[i]->getId() == id)
			return _scenes[i]->getXml();
	}

	return nullptr;
}

// Project_getScreenSize (4589A0)
WinPoint CProject::getScreenSize() const {
	WinPoint p;

	p.x = _screenCx;
	p.y = _screenCy;

	return p;
}

// Project_getSceneByRepoId (4598F0)
CSceneContainer *CProject::getSceneByRepoId(int id) {
	for (uint i = 0; i < _scenes.size(); i++) {
		if (_scenes[i]->getId() == id)
			return _scenes[i];
	}

	return nullptr;
}

// Project_getScene (4598E0)
CRepository *CProject::getScene(int index) {
	return _repos[index];
}

// Project_getSceneById (459980)
CRepository *CProject::getSceneById(int id) {
	for (uint i = 0; i < _repos.size(); i++) {
		if (_repos[i]->getId() == id)
			return _repos[i];
	}

	return nullptr;
}

// Project_getSceneContainerById2 (459000)
int CProject::unloadSceneContainer(int id) {
	Popovich::stopAllSoundStreams();

	for (uint i = 0; i < _scenes.size(); i++) {
		if (_scenes[i]->getId() == id)
			return _scenes[i]->unload();
	}

	return 0;
}

// Project_getCurrentSceneEntry (459940)
CAwModalObject *CProject::getCurrentSceneEntry() {
	for (Common::List<ModalEntry>::iterator it = _modals.begin(); it != _modals.end(); ++it) {
		if (it->_flags & 0x100)
			return it->_object;
	}

	return nullptr;
}

// Project_getCurrentScene (459960)
int CProject::getCurrentScene() {
	CAwModalObject *entry = getCurrentSceneEntry();

	if (entry)
		return entry->getId();

	return 0;
}

// Project_getCurrentContainer (459D40)
CScene *CProject::getCurrentContainer() {
	if (_idCommonScene)
		return getSceneContainerById(_idCommonScene);

	return nullptr;
}

// Project_pushModal (459ED0)
void CProject::pushModal(CAwModalObject *object, int flags) {
	ModalEntry entry;

	entry._flags = flags;
	entry._object = object;

	_modals.push_front(entry);
}

// Project_removeModal (459FA0)
void CProject::removeModal(CAwModalObject *object, int doDelete) {
	for (Common::List<ModalEntry>::iterator it = _modals.begin(); it != _modals.end(); ++it) {
		if (it->_object != object)
			continue;

		if (doDelete && object)
			delete object;

		_modals.erase(it);

		if (!_modals.empty() && (_modals.front()._flags & 0x100))
			_modals.front()._object->restartSound();

		return;
	}
}

// Project_getModalAt (45A0A0)
CAwModalObject *CProject::getModalAt(int depth) {
	int i = 0;

	for (Common::List<ModalEntry>::iterator it = _modals.begin(); it != _modals.end(); ++it, i++) {
		if (i == depth)
			return it->_object;
	}

	return nullptr;
}

// Project_getFontInfo (459830)
FontInfo *CProject::getFontInfo() {
	if (_fontInfo._file)
		return &_fontInfo;

	_fontData = Popovich::loadFileRaw(Common::Path(_debugFontFilename));

	if (_fontData) {
		ngiGetFntInfo(_fontData, &_fontInfo);
		_fontInfo._color = 65280;
	}

	if (_fontInfo._file)
		return &_fontInfo;

	return nullptr;
}

// Project_getFontInfo2 (459880)
FontInfo *CProject::getFontInfo2() {
	if (_fontInfo2._file)
		return &_fontInfo2;

	_fontData2 = Popovich::loadFileRaw(Common::Path(_gameFontFilename));

	if (_fontData2) {
		ngiGetFntInfo(_fontData2, &_fontInfo2);
		_fontInfo2._color = 0xFFFFFF;
	}

	if (_fontInfo2._file)
		return &_fontInfo2;

	return nullptr;
}

// drawText (456BA0)
void drawText(const char *text, int x, int y) {
	FontInfo *info = getProject()->getFontInfo();

	if (info)
		vrtPutText(info, text, x, y);
}

// drawText2 (456BD0)
void drawText2(const char *text, int x, int y) {
	FontInfo *info = getProject()->getFontInfo2();

	if (info)
		vrtPutText(info, text, x, y);
}

// Project_isMenuScene (458D40)
bool CProject::isMenuScene() {
	CAwModalObject *top = getModalAt(0);

	if (!top)
		return true;

	if (isKindOf(top, "CAwDialog") || isKindOf(top, "CAwInvCtrl") || isKindOf(top, "CHintScreen") || isKindOf(top, "CMoviePlayer") || isKindOf(top, "CLogo"))
		return false;

	return _lockFlag == 0;
}

// Project_canOpenMenu (458DF0)
bool CProject::canOpenMenu() {
	if (getModalAt(0))
		return isMenuScene();

	return false;
}

// Project_handleMessage (458AB0)
int CProject::handleMessage(Command *msg, int arg) {
	if (msg->_cmd == 17) {
		switch (msg->_messageNum) {
		case 0x24:
			if (onKey(msg->_param) != 0)
				return 1;

			break;

		case 0xC8: {
			if (msg->_z != 0)
				_enterMenuValue = 1;

			if (msg->_auxParam != 0)
				return changeScene((uint16)msg->_parentId);

			if (msg->_param != 0)
				return changeSceneTo((uint16)msg->_parentId, msg->_param);

			const bool noScene = (uint16)msg->_parentId == 0;

			_enterMenuValue = 0;

			if (noScene)
				break;

			CScene *container = getSceneContainerById((uint16)msg->_parentId);

			removeModal(container, 0);
			unloadSceneContainer((uint16)msg->_parentId);

			CSceneContainer *sceneContainer = getSceneByRepoId((uint16)msg->_parentId);
			CRepository *repo = getSceneById(sceneContainer->getRepoId());

			repo->clear();

			return 1;
		}

		case 0xC9:
			enterScene((uint16)msg->_parentId);
			break;

		case 0xCA:
			// PostMessageA(hWnd, WM_CLOSE): the window closes
			g_ngi->quitGame();
			break;

		case 0xCB:
			Popovich::setMusicVolume(255 * msg->_param / 1000);
			break;

		case 0xCC:
			g_ngi->_sfxVolume = 3000 * msg->_param / 1000 - 3000;

			if (g_ngi->_sfxVolume <= -3000)
				g_ngi->_sfxVolume = -10000;

			break;

		case 0xCD:
			warning("STUB/untested: Scene_saveXmlNode (449880) of the message 205, the authoring path");
			return 1;

		default:
			break;
		}
	}

	if (!_modals.empty())
		return _modals.front()._object->handleMessage(msg, arg);

	return 0;
}

// the functions below need the CScene (Scene_load, getRepoId, the children, the hero)

// Project_changeScene (459510)
int CProject::changeScene(int sceneId) {
	warning("STUB/untested: CProject::changeScene (459510): waits for CScene");
	return 0;
}

// Project_changeSceneTo (459D60)
int CProject::changeSceneTo(int sceneA, int sceneB) {
	warning("STUB/untested: CProject::changeSceneTo (459D60): waits for CScene");
	return 0;
}

// Project_enterScene (458E10)
int CProject::enterScene(int sceneId) {
	warning("STUB/untested: CProject::enterScene (458E10): waits for CScene");
	return 0;
}

// Project_onKey (4599E0)
int CProject::onKey(int key) {
	warning("STUB/untested: CProject::onKey (4599E0): waits for CScene");
	return 0;
}

// Project_hideCursor (4594C0)
void CProject::hideCursor() {
	CursorMan.showMouse(false);

	warning("STUB/untested: CProject::hideCursor: findTextureById (48BA70) needs CRepository::load");
}

// Project_update (459060)
void CProject::update(uint ms) {
	Common::Point mouse = g_system->getEventManager()->getMousePos();

	_cursorPos.x = mouse.x;
	_cursorPos.y = mouse.y;

	if (_modals.empty())
		return;

	CAwModalObject *top = _modals.front()._object;
	uint dt = ms;

	if (dt == 0 || dt > (uint)_frameMs)
		dt = _frameMs;

	const int physics = _physicsFlag;

	_timeAccum += dt;

	if (physics) {
		const int sum = dt + _updateSum;
		const int count = _updateCount + 1;

		_updateSum = sum;
		_updateCount = count;

		if (dt > 1000) {
			_updateCount = 0;
			_updateSum = 0;
			_updateAverage = sum / count;
		}

		// Scene_sortAndCollide (44CBB0) and Scene_update2 (44C150)
		top->stepPhysics(dt);
		top->updateFrame(dt);
	}

	if (_draggedHero) {
		WinPoint scroll;

		top->getScrollPos(&scroll);

		const WinPoint cursor = getCursorPos();

		_draggedHero->setPosition(scroll.x + cursor.x, scroll.y + cursor.y);
	}

	if (_timeAccum >= _frameMs) {
		top->update(_timeAccum);
		processMessages();
		_timeAccum = 0;
	}

	if (_pendingSceneA) {
		processMessages();
		changeSceneTo(_pendingSceneA, _pendingSceneB);
	}
}

// Project_runModalChain (459190)
void CProject::runModalChain() {
	if (_modals.empty()) {
		drawNoScene();
		return;
	}

	ModalEntry &top = _modals.front();

	if (top._flags & 1)
		runModalRecursive(top._object);
	else
		top._object->draw(nullptr);

	if (_debugFlag) {
		WinPoint origin;

		origin.x = 0;
		origin.y = 0;

		_modals.front()._object->debugDraw(nullptr, &origin);
	}
}

// Project_runModalRecursive (459270) with Project_findModalOwner (4592D0)
void CProject::runModalRecursive(CAwModalObject *object) {
	Common::List<ModalEntry>::iterator it;

	for (it = _modals.begin(); it != _modals.end(); ++it) {
		if (it->_object == object)
			break;
	}

	if (it != _modals.end()) {
		++it;

		if (it != _modals.end()) {
			if (it->_flags & 1) {
				runModalRecursive(it->_object);
				object->draw(nullptr);

				return;
			}

			it->_object->draw(nullptr);
		}
	}

	object->draw(nullptr);
}

// getMessageHandlerByIndex (41E590)
MessageHandler *getMessageHandlerByIndex(int index) {
	MessageHandler *handler = g_ngi->_messageHandlers;
	int i = 0;

	if (index > 0) {
		while (handler) {
			handler = handler->nextItem;

			if (++i >= index)
				return handler;
		}

		return nullptr;
	}

	return handler;
}

} // End of namespace Lostpilots

} // End of namespace NGI
