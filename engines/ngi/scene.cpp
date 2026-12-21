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

#include "math/utils.h"

#include "ngi/ngi.h"
#include "ngi/dialogcontroller.h"
#include "ngi/adv/fullpipe/mobile/splashscreen.h"
#include "ngi/adv/fullpipe/mobile/waitscreen.h"
#include "ngi/preloadmanager.h"
#include "ngi/scenecontroller.h"
#include "ngi/adv/fullpipe/mobile/controllerhelpers.h"
#include "ngi/adv/fullpipe/mobile/fpcontroller.h"

#include "ngi/objects.h"
#include "ngi/behavior.h"
#include "ngi/ngiarchive.h"
#include "ngi/pathmanager.h"
#include "ngi/input.h"
#include "ngi/statics.h"
#include "ngi/messages.h"
#include "ngi/movieplayer.h"
#include "ngi/physics.h"
#include "ngi/sceneobjects.h"
#include "ngi/zcontroller.h"
#include "ngi/motion.h"
#include "ngi/gameloader.h"
#include "ngi/sound.h"
#include "ngi/guimanager.h"
#include "ngi/debugger.h"
#include "ngi/inventory.h"
#include "ngi/objectbuilder.h"
#include "ngi/xmlnode.h"
#include "ngi/xmlwriter.h"
#include "backends/keymapper/keymapper.h"

#include "ngi/detection.h"

#include "ngi/adv/fullpipe/constants.h"

#include "common/algorithm.h"
#include "common/debug-channels.h"
#include "graphics/surface.h"

namespace NGI {

// from 201501 the ids are unsigned (PIC ids go up to 63314), _id holds their low word
static bool isSameId(int id, int wanted) {
	if (g_ngi->_gameVersion >= 201501)
		return static_cast<uint16>(id) == static_cast<uint16>(wanted);
	return id == wanted;
}

// CGame::FindScene (FD030): the scenes 0, 1 and 2 are the inventory, the wait screen and the splash
Scene *NGIEngine::findScene(int sceneId) {
	if (_gameVersion >= 201501) {
		switch (sceneId) {
		case 0:
			return _inventory;
		case 1:
			return _waitScreen.get();
		case SC_SPLASH:
			return _splashScreen.get();
		default:
			break;
		}
		Scene *scene = _gameProject->findScene(sceneId);
		if (!scene)
			warning("Can't find scene.");
		return scene;
	}
	if (sceneId == 0 && _inventory)
		return _inventory;
	return _game->findScene(sceneId);
}

// findSceneEnsureLoaded (446900)
Scene *NGIEngine::findSceneEnsureLoaded(int sceneId) {
	Sc2 *sc2 = _gameLoader->getSc2BySceneId(sceneId);
	Scene *scene = findScene(sceneId);

	if (sc2 && !sc2->_isLoaded)
		_gameLoader->loadScene(sceneId);

	return scene;
}

Scene *NGIEngine::findLoadedScene(int sceneId) {
	if (sceneId == 0 && _inventory)
		return _inventory;
	return _gameProject->findLoadedScene(sceneId);
}

// CGame::GetCurrentScene (FC530)
Scene *NGIEngine::getCurrentScene() {
	// the Windows path fills the stack only at the first push
	if (_sceneStack.empty())
		return usesXMLProject() ? nullptr : _currentScene;
	return getSceneInStack(_sceneStack.size() - 1);
}

// CGame::GetSceneInStack (FC4D4)
Scene *NGIEngine::getSceneInStack(uint index) {
	if (index < _sceneStack.size())
		return _sceneStack[index];
	// the Windows path fills the stack only at the first push
	if (index == 0 && !usesXMLProject() && _currentScene)
		return _currentScene;
	warning("No current scene.");
	return nullptr;
}

// CGame::IsSceneInStack
bool NGIEngine::isSceneInStack(int sceneId) const {
	for (const Scene *scene : _sceneStack) {
		if (scene->_sceneId == sceneId)
			return true;
	}
	return false;
}

// CGame::RemoveSceneInStack
void NGIEngine::removeSceneInStack(uint index) {
	if (index < _sceneStack.size())
		_sceneStack.remove_at(index);
	else
		warning("No current scene.");
}

// CGame::IsInventoryRendered
bool NGIEngine::isInventoryRendered() {
	return _inventoryScene && !_sceneStack.empty() && getCurrentScene()->isInventoryRendered();
}

// CGame::IsInventoryEnabled
bool NGIEngine::isInventoryEnabled() {
	return _inventoryScene && isInventoryRendered() && !_sceneStack.empty() && getCurrentScene()->isInventoryEnabled();
}

// CGame::PushScene (FE1D0): the scene goes on the stack, the sounds below pause
void NGIEngine::pushScene(int sceneId) {
	// nothing is pushed while a scene is pending (CGame +92)
	if (_gameVersion >= 201501 && _gameLoader && _gameLoader->_preloadSceneId) {
		warning("CGame::PushScene ");
		return;
	}
	Scene *scene = findScene(sceneId);
	if (!scene) {
		warning("Can't find scene");
		return;
	}
	debugC(1, kDebugInfo, "INFO t %u scene %d is pushed", g_system->getMillis(), sceneId);
	if (!usesXMLProject() && _sceneStack.empty() && _currentScene)
		_sceneStack.push_back(_currentScene);
	if (_gameVersion >= 201501 && !scene->_putPrev)
		_sceneSetting = true;
	if (_preloadManager) {
		// CScene::ResetCurrLoadingObj, CPreloadManager::PushScene: the textures load before the push
		scene->resetCurrLoadingObj();
		_preloadManager->pushScene(sceneId);
	}
	_sceneStack.push_back(scene);
	// CGame::PushScene (FE1D0): without putPrev all sounds pause, else those not music and not looped
	if (!getCurrentScene()->_putPrev)
		_soundManager.pauseAll();
	else
		_soundManager.pauseAllSounds(false);
	// the dialogs use another keymap (the back button closes the dialog)
	Common::Keymapper *mapper = _system->getEventManager()->getKeymapper();
	mapper->setGameKeymapState("ngi-default", false);
	mapper->setGameKeymapState("dialog", true);
	if (_gameVersion >= 201501)
		_render.setSrcRect(scene->_dims.x, scene->_dims.y, scene->_align, scene->_drawOffset);
	scene->onShow();
	if (_gameVersion >= 201501)
		_sceneSetting = false;
}

// CScene::OnResetRender (11F784): the controller's slot 24 (the original has no null test)
void Scene::onResetRender() {
	if (_controller)
		_controller->onResetRender();
}

// CScene::OnLostDevice (11F790): the controller's slot 23 (the original has no null test)
void Scene::onLostDevice() {
	if (_controller)
		_controller->onLostDevice();
}

// CScene::Suspend (11FF76)
void Scene::suspend() {
	if (_controller)
		_controller->suspend();
}

// CScene::Resume (120E84): only the music of a scene below the top one
void Scene::resume() {
	if (isSoundPaused())
		return;
	if (this == g_ngi->getCurrentScene())
		g_ngi->_soundManager.resumeInScene(_sceneId);
	else
		g_ngi->_soundManager.resumeMusicInScene(_sceneId);
	if (_controller)
		_controller->resume();
}

// CGame::PopScene (FCBAC)
void NGIEngine::popScene() {
	Scene *scene = getCurrentScene();
	if (!scene || _sceneStack.size() < 2) {
		warning("No scene to pop");
		return;
	}
	debugC(1, kDebugInfo, "INFO t %u scene %d is popped", g_system->getMillis(), scene->_sceneId);
	if (_preloadManager)
		_preloadManager->popScene(); // the textures of the scene that goes
	scene->onHide();
	_soundManager.stopInScene(scene->_sceneId);
	_sceneStack.pop_back();
	// CGame::OnMouseMove (FC920) with the cursor (the scene position goes in as the screen one)
	if (_gameVersion < 201501 || (!moviePlayer().isPlaying() && !_sceneSetting)) {
		getCurrentScene()->onMouseMove(0, _inputController->_hotSceneX, _inputController->_hotSceneY);
		if (isInventoryEnabled())
			_inventory->onMouseMove(0, _inputController->_hotSceneX, _inputController->_hotSceneY);
	}
	getCurrentScene()->resetCurrLoadingObj();
	if (!getCurrentScene()->isSoundPaused())
		_soundManager.resumeInScene(getCurrentScene()->_sceneId);
	if (_gameVersion >= 201501) {
		const Scene *top = getCurrentScene();
		_render.setSrcRect(top->_dims.x, top->_dims.y, top->_align, top->_drawOffset);
	}
	if (_sceneStack.size() < 2) {
		Common::Keymapper *mapper = _system->getEventManager()->getKeymapper();
		mapper->setGameKeymapState("ngi-default", true);
		mapper->setGameKeymapState("dialog", false);
	}
}

// CGame::Render with a scene stack: a scene draws when all above it are putPrev,
// the inventory after the last scene that shows it
void NGIEngine::renderSceneStack() {
	int inventoryAfter = (int)_sceneStack.size() - 1;
	for (uint i = 0; i < _sceneStack.size(); i++) {
		if (!_sceneStack[i]->isInventoryRendered())
			inventoryAfter = (int)i - 1;
	}
	bool first = true;
	for (uint i = 0; i < _sceneStack.size(); i++) {
		bool visible = true;
		for (uint j = i + 1; j < _sceneStack.size(); j++)
			visible = visible && _sceneStack[j]->_putPrev;
		if (visible) {
			_sceneStack[i]->render(first);
			first = false;
		}
		if (inventoryAfter == (int)i && isInventoryRendered() && _inventory)
			_inventory->render();
	}
}

// The AKeyEvent_getKeyCode value of a desktop key (0: a key the game does not use)
uint32 androidKeyCode(Common::KeyCode key) {
	if (key >= Common::KEYCODE_a && key <= Common::KEYCODE_z)
		return 29 + (key - Common::KEYCODE_a);
	if (key >= Common::KEYCODE_0 && key <= Common::KEYCODE_9)
		return 7 + (key - Common::KEYCODE_0);
	if (key >= Common::KEYCODE_F1 && key <= Common::KEYCODE_F12)
		return 131 + (key - Common::KEYCODE_F1);
	switch (key) {
	case Common::KEYCODE_ESCAPE:
	case Common::KEYCODE_AC_BACK:
		return 4; // AKEYCODE_BACK
	case Common::KEYCODE_BACKSPACE:
		return 67; // AKEYCODE_DEL
	case Common::KEYCODE_BACKQUOTE:
		return 68; // AKEYCODE_GRAVE
	case Common::KEYCODE_PLUS:
	case Common::KEYCODE_KP_PLUS:
		return 81; // AKEYCODE_PLUS
	case Common::KEYCODE_AC_SEARCH:
		return 84; // AKEYCODE_SEARCH
	case Common::KEYCODE_AUDIONEXT:
		return 87; // AKEYCODE_MEDIA_NEXT
	case Common::KEYCODE_AUDIOFASTFORWARD:
		return 90; // AKEYCODE_MEDIA_FAST_FORWARD
	case Common::KEYCODE_RETURN:
		return 66; // AKEYCODE_ENTER
	case Common::KEYCODE_SPACE:
		return 62; // AKEYCODE_SPACE
	case Common::KEYCODE_TAB:
		return 61; // AKEYCODE_TAB
	case Common::KEYCODE_UP:
		return 19; // AKEYCODE_DPAD_UP
	case Common::KEYCODE_DOWN:
		return 20; // AKEYCODE_DPAD_DOWN
	case Common::KEYCODE_LEFT:
		return 21; // AKEYCODE_DPAD_LEFT
	case Common::KEYCODE_RIGHT:
		return 22; // AKEYCODE_DPAD_RIGHT
	default:
		return 0;
	}
}

// CGame::OnKeyDown (FC9C8): the movie or the scene and the inventory, then CDebugger; +196 stays 0
void NGIEngine::onKeyDown(uint32 key) {
	if (moviePlayer().isPlaying() || _sceneSetting) {
		moviePlayer().onKeyDown(key);
	} else {
		if (Scene *scene = getCurrentScene())
			scene->onKeyDown(key);
		if (isInventoryEnabled())
			_inventory->onKeyDown(key);
	}
	debugger().onKeyDown(key);
}

// CGame::OnChar (FCA34)
void NGIEngine::onChar(char ch) {
	if (!moviePlayer().isPlaying() && !_sceneSetting) {
		if (Scene *scene = getCurrentScene())
			scene->onChar(ch);
	}
	debugger().onChar(ch);
}

// CGame::OnKeyUp (FCA84)
void NGIEngine::onKeyUp(uint32 key) {
	if (moviePlayer().isPlaying() || _sceneSetting) {
		moviePlayer().onKeyUp(key);
	} else {
		if (Scene *scene = getCurrentScene())
			scene->onKeyUp(key);
		if (isInventoryEnabled())
			_inventory->onKeyUp(key);
	}
	debugger().onKeyUp(key);
}

// CGame::OnMouse*, OnKeyUp: events go to the current scene; dialog back button = key 4 on Android
bool NGIEngine::handleSceneStackEvent(const Common::Event &event) {
	Scene *scene = getCurrentScene();
	if (!scene)
		return false;

	// CGame::OnMouse*: while a scene is set (+28) the movie player gets the events
	// (the final movie sets it; no data of any build plays a movie)
	if (_sceneSetting && event.type != Common::EVENT_KEYDOWN && event.type != Common::EVENT_KEYUP)
		return false;

	// CGame::OnMouse*: a hit inventory gets the event alone (CInventory::Hit), else scene, inventory
	if (inventoryHitByMouseEvent(event)) {
		// CGame::OnMouseRKeyUp (FC88C): the release is not passed on
		if (event.type != Common::EVENT_RBUTTONUP)
			sendInventoryMouseEvent(event);
		return true;
	}
	bool handled = false;
	switch (event.type) {
	case Common::EVENT_LBUTTONDOWN:
		handled = scene->onMouseLKeyDown(0, event.mouse.x, event.mouse.y);
		break;
	case Common::EVENT_LBUTTONUP:
		handled = scene->onMouseLKeyUp(0, event.mouse.x, event.mouse.y);
		break;
	case Common::EVENT_RBUTTONDOWN:
		handled = scene->onMouseRKeyDown(0, event.mouse.x, event.mouse.y);
		break;
	case Common::EVENT_RBUTTONUP:
		handled = scene->onMouseRKeyUp(0, event.mouse.x, event.mouse.y);
		break;
	case Common::EVENT_MOUSEMOVE:
		scene->onMouseMove(0, event.mouse.x, event.mouse.y);
		handled = true; // the original draws every frame: a still scene (SC_DBGMENU) shows the pointer and its selector
		break;
	case Common::EVENT_KEYDOWN:
	case Common::EVENT_KEYUP: {
		const uint32 key = androidKeyCode(event.kbd.keycode);
		if (key) {
			if (event.type == Common::EVENT_KEYUP)
				onKeyUp(key);
			else
				onKeyDown(key);
		}
		if (event.type == Common::EVENT_KEYDOWN && event.kbd.ascii > 0 && event.kbd.ascii < 256)
			onChar(static_cast<char>(event.kbd.ascii));
		return false;
	}
	case Common::EVENT_CUSTOM_ENGINE_ACTION_END:
		if (event.customType == kActionCloseDialog)
			onKeyUp(4); // AKEYCODE_BACK
		return true;
	default:
		return false;
	}
	// CGame::OnMouseRKeyUp (FC88C): the inventory gets the release only when the scene returns true
	if (isInventoryEnabled() && (event.type != Common::EVENT_RBUTTONUP || handled))
		sendInventoryMouseEvent(event);
	return handled;
}

// CGame::OnMouse*: the event goes to the inventory scene, the mouse move too
void NGIEngine::sendInventoryMouseEvent(const Common::Event &event) {
	switch (event.type) {
	case Common::EVENT_LBUTTONDOWN:
		_inventory->onMouseLKeyDown(0, event.mouse.x, event.mouse.y);
		break;
	case Common::EVENT_LBUTTONUP:
		_inventory->onMouseLKeyUp(0, event.mouse.x, event.mouse.y);
		break;
	case Common::EVENT_RBUTTONDOWN:
		_inventory->onMouseRKeyDown(0, event.mouse.x, event.mouse.y);
		break;
	case Common::EVENT_RBUTTONUP:
		_inventory->onMouseRKeyUp(0, event.mouse.x, event.mouse.y);
		break;
	case Common::EVENT_MOUSEMOVE:
		_inventory->onMouseMove(0, event.mouse.x, event.mouse.y);
		break;
	default:
		break;
	}
}

// CGame::OnMouseLKeyDown ...: the button events that CInventory::Hit accepts
bool NGIEngine::inventoryHitByMouseEvent(const Common::Event &event) {
	if (event.type != Common::EVENT_LBUTTONDOWN && event.type != Common::EVENT_LBUTTONUP &&
			event.type != Common::EVENT_RBUTTONDOWN && event.type != Common::EVENT_RBUTTONUP)
		return false;
	const bool enabled = isInventoryEnabled();
	const bool hit = enabled && _inventory->hit(event.mouse.x, event.mouse.y);
	debugC(2, kDebugEvents, "inventory: mouse %d,%d enabled %d hit %d", event.mouse.x, event.mouse.y, enabled, hit);
	return hit;
}

// CGame::FindScene (FD030): the map lookup, the first tag of the id
SceneTag *GameProject::findSceneTag(int sceneId) {
	for (SceneTag &tag : *_sceneTagList) {
		if (tag._sceneId == sceneId)
			return &tag;
	}
	return nullptr;
}

Scene *GameProject::findScene(int sceneId) {
	SceneTag *tag = findSceneTag(sceneId);
	if (!tag)
		return nullptr;
	if (!g_ngi->usesXMLProject() && !tag->_scene)
		tag->loadScene();
	return tag->_scene;
}

Scene *GameProject::findLoadedScene(int sceneId) {
	SceneTag *tag = findSceneTag(sceneId);
	return tag && tag->_initialized ? tag->_scene : nullptr;
}

bool SceneTagList::load(MfcArchive &file) {
	debugC(5, kDebugLoading, "SceneTagList::load()");

	int numEntries = file.readUint16LE();

	for (int i = 0; i < numEntries; i++) {
		push_back(SceneTag());
		back().load(file);
	}

	return true;
}

SceneTag::SceneTag() :
	_scene(nullptr),
	_sceneId(0),
	_initialized(false) {}

SceneTag::~SceneTag() {
	delete _scene;
}

bool SceneTag::load(MfcArchive &file) {
	debugC(5, kDebugLoading, "SceneTag::load()");

	_sceneId = file.readUint16LE();

	_tag = file.readPascalString();

	debugC(6, kDebugLoading, "sceneId: %d  tag: %s", _sceneId, transCyrillic(_tag));

	return true;
}

void SceneTag::loadScene() {
	Common::Path archname = genFileName(0, _sceneId, "nl");

	Common::Archive *arch = g_ngi->_game->createLibrary(archname);

	Common::Path fname = genFileName(0, _sceneId, "sc");

	Common::ScopedPtr<Common::SeekableReadStream> file(arch->createReadStreamForMember(fname));

	delete _scene;

	_scene = g_ngi->_game->createScene(_sceneId);

	MfcArchive archive(file.get());

	_scene->load(archive);

	if (_scene->_shadows)
		_scene->_shadows->init();

	g_ngi->_currArchive = nullptr;
	_initialized = true;
}

Scene::Scene() : Background(this), _sceneId(0), _field_BC(0) {}

// CScene::CScene (12137C)
Scene::Scene(int sceneId, XmlNode *document) : Background(this), _sceneId(sceneId), _field_BC(0) {
	_id = sceneId;
	_xmlDocument.reset(document);
	// +264 is not set here, Init makes it 0
	_queueCounter = 0;
}

// CScene::OnGuiEvent (11F72A)
void Scene::onGuiEvent(const Common::String &id, const Common::String &event) {
	if (_controller)
		_controller->onGuiEvent(id, event);
}

// CScene::~CScene (1217DC): the controller, physics, behavior, GUI and motion8 controllers go first
Scene::~Scene() {
	_destroying = true;
	delete _dialogs;
	_dialogs = nullptr;
	// the pointer is null while the controller dies, the queues it frees look for it
	delete _controller.release();
	// CPhysListener::~CPhysListener: its objects and their pictures go first
	_physListener.reset();
	_behaviorController.reset();
	if (_guiManager)
		_guiManager->unload();
	_guiManager.reset();
	_motion8Controller.reset();
	_objectBuilder.reset();

	for (uint i = 0; i < _faObjects.size(); i++)
		delete _faObjects[i];

	_faObjects.clear();

	for (uint i = 0; i < _messageQueues.size(); i++)
		delete _messageQueues[i];

	_messageQueues.clear();
	for (uint i = 0; i < _madeQueues.size(); i++)
		delete _madeQueues[i];
	_madeQueues.clear();
	for (uint i = 0; i < _unmappedQueues.size(); i++)
		delete _unmappedQueues[i];
	_unmappedQueues.clear();
	_requeued.clear();
	for (uint i = 0; i < _interactionQueues.size(); i++)
		delete _interactionQueues[i];
	_interactionQueues.clear();
	_deleteAfterQueues.clear();

	// an animation of another scene put in here (ANI_REACT, CFPController::OnSceneInit) is not ours
	for (uint i = 0; i < _aniObjects.size(); i++) {
		if (g_ngi->_gameVersion < 201501 || _aniObjects[i]->_sceneId == _sceneId || _aniObjects[i]->_copyId)
			delete _aniObjects[i];
	}

	_aniObjects.clear();

	for (Selection *selection : _selections)
		delete selection;

	for (GridObject *grid : _gridObjects)
		delete grid;

	g_ngi->_globalPalette = &g_ngi->_defaultPalette;

	// delete _field_BC;
}

bool Scene::load(MfcArchive &file) {
	debugC(5, kDebugLoading, "Scene::load()");

	Background::load(file);

	_sceneId = file.readUint16LE();

	_sceneName = file.readPascalString();
	debug(0, "scene: <%s> %d", transCyrillic(_sceneName), _sceneId);

	int count = file.readUint16LE();
	debugC(7, kDebugLoading, "scene.ani: %d", count);

	for (int i = 0; i < count; i++) {
		int aniNum = file.readUint16LE();
		Common::Path aniname = genFileName(0, aniNum, "ani");

		Common::SeekableReadStream *f = g_ngi->_currArchive->createReadStreamForMember(aniname);

		AniObject *ani = new AniObject();

		MfcArchive archive(f);

		ani->load(archive);
		ani->_sceneId = _sceneId;

		_aniObjects.push_back(ani);

		delete f;
	}

	count = file.readUint16LE();
	debugC(7, kDebugLoading, "scene.mq: %d", count);

	for (int i = 0; i < count; i++) {
		int qNum = file.readUint16LE();
		Common::Path qname = genFileName(0, qNum, "qu");

		Common::SeekableReadStream *f = g_ngi->_currArchive->createReadStreamForMember(qname);
		MfcArchive archive(f);

		archive.readUint16LE(); // Skip 2 bytes

		MessageQueue *mq = new MessageQueue();

		mq->load(archive);
		mq->_sceneKey = mq->_id;

		_messageQueues.push_back(mq);

		delete f;
	}

	// the third list of the files of the scene is not in the 1997 builds
	if (!g_ngi->usesEngine1997()) {
		count = file.readUint16LE();
		debugC(7, kDebugLoading, "scene.fa: %d", count);

		for (int i = 0; i < count; i++) {
			const int faNum = file.readUint16LE();
			Common::Path faname = genFileName(0, faNum, "fa");

			Common::SeekableReadStream *f = g_ngi->_currArchive->createReadStreamForMember(faname);

			if (!f) {
				// Scene_ctorFromArchive (468F80): "Can't open file" and the list goes on
				warning("Scene::load: can't open %s", transCyrillic(faname.toString()));

				continue;
			}

			MfcArchive archive(f);
			Fa *fa = new Fa();

			fa->load(archive);
			_faObjects.push_back(fa);

			delete f;
		}
	}

	_libHandle.reset(g_ngi->_currArchive);

	// Scene_ctorFromArchive (1002A560) has no scene palette in the 2002 core
	if (!g_ngi->usesEngine2002() && _pictureObjects.size() > 0 && !_bgname.empty()) {
		char fname[260];

		Common::strlcpy(fname, _bgname.c_str(), 260);
		Common::strlcpy(strrchr(fname, '.') + 1, "col", 260);

		// the members of the library of the 1997 builds have no folder
		const char *base = g_ngi->usesEngine1997() && strrchr(fname, '\\') ? strrchr(fname, '\\') + 1 : fname;

		Common::ScopedPtr<MemoryObject> col(new MemoryObject());
		col->loadFile(base);
		if (col->getDataSize()) {
			assert(col->getDataSize() == 256 * sizeof(uint32));
			const byte *data = col->getData();
			for (int i = 0; i < 256; ++i) {
				_palette.pal[i] = READ_LE_UINT32(data);
				data += sizeof(uint32);
			}
			_palette.size = 256;
		}
	}

	loadShadows();

	Common::Path slsname = genFileName(0, _sceneId, "sls");

	if (g_ngi->_soundEnabled) {
		_soundList.reset(new SoundList());

		if (g_ngi->_flgSoundList) {
			Common::Path nlname = genFileName(17, _sceneId, "nl");

			_soundList->loadFile(slsname, nlname);
		} else {
			_soundList->loadFile(slsname, nullptr);
		}
	}

	initStaticANIObjects();

	if (file.size() - file.pos() > 0)
		error("Scene::load  (%d bytes left)", (int)(file.size() - file.pos()));

	return true;
}

// Fa_ctorFromArchive (47C220): id, title, then the count and the pairs of scene and animation
bool Fa::load(MfcArchive &file) {
	_id = file.readUint16LE();
	_title = file.readPascalString();

	const int count = file.readSint32LE();

	for (int i = 0; i < count; i++) {
		Entry entry;

		entry._sceneId = file.readUint16LE();
		entry._aniId = file.readUint16LE();
		_entries.push_back(entry);
	}

	return true;
}

void Scene::loadShadows() {
	Common::Path shdname = genFileName(0, _sceneId, "shd");

	Shadows *shd = new Shadows();

	if (shd->loadFile(shdname))
		_shadows.reset(shd);
	else
		delete shd;
}

void Scene::initStaticANIObjects() {
	for (uint i = 0; i < _aniObjects.size(); i++)
		_aniObjects[i]->initMovements();
}

void Scene::init() {
	_x = 0;
	_y = 0;

	g_ngi->_sceneRect.moveTo(0, 0);

	for (uint i = 0; i < _pictureObjects.size(); i++) {
		// Scene_init (42DAC0): the slot of a picture is PictureObject_resetHome in the 2005 builds
		if (g_ngi->usesEngine2005())
			_pictureObjects[i]->resetHome();
		else
			_pictureObjects[i]->clearFlags();
	}

	for (uint i = 0; i < _aniObjects.size(); i++)
		_aniObjects[i]->clearFlags();

	if (_renderableAnis.size() != _aniObjects.size()) {
		_renderableAnis.clear();

		for (uint i = 0; i < _aniObjects.size(); i++)
			_renderableAnis.push_back(_aniObjects[i]);
	}
}

AniObject *Scene::getAniMan() {
	AniObject *aniMan = findAniObjectByCopy(ANI_MAN);

	removeAni(aniMan);

	return aniMan;
}

// CScene::FindAniObject (121F54): the own animations, then the roaming map
AniObject *Scene::findAniObjectById(int obj, int copyId) {
	if (copyId == -1 && g_ngi->_gameVersion < 201501)
		return findAniObjectByCopy(obj);
	for (AniObject *ani : _aniObjects) {
		if (isSameId(ani->_id, obj) && ani->_copyId == copyId)
			return ani;
	}
	for (VisibleObject *object : _roamingObjects) {
		if (object->_objtype == kObjTypeStaticANIObject && isSameId(object->_id, obj) && object->_copyId == copyId)
			return static_cast<AniObject *>(object);
	}
	return nullptr;
}

// the Windows lookup of the engine code: copy -1 is the first of any copy
AniObject *Scene::findAniObjectByCopy(int obj, int copyId) {
	for (AniObject *ani : _aniObjects) {
		if (isSameId(ani->_id, obj) && (copyId == -1 || ani->_copyId == copyId))
			return ani;
	}
	for (VisibleObject *object : _roamingObjects) {
		if (object->_objtype == kObjTypeStaticANIObject && isSameId(object->_id, obj) && (copyId == -1 || object->_copyId == copyId))
			return static_cast<AniObject *>(object);
	}
	return nullptr;
}

AniObject *Scene::getStaticANIObject1ByName(const Common::String &name, int a3) {
	for (uint i = 0; i < _aniObjects.size(); i++) {
		if (_aniObjects[i]->_title.equalsIgnoreCase(name) && (a3 == -1 || _aniObjects[i]->_copyId == a3))
			return _aniObjects[i];
	}

	return nullptr;
}

void Scene::removeAni(AniObject *obj) {
	for (uint i = 0; i < _aniObjects.size(); i++)
		if (_aniObjects[i] == obj) {
			_aniObjects.remove_at(i);
			break;
		}

	for (uint i = 0; i < _renderableAnis.size(); i++)
		if (_renderableAnis[i] == obj) {
			_renderableAnis.remove_at(i);
			break;
		}

	for (uint i = 0; i < _renderables.size(); i++)
		if (_renderables[i] == obj) {
			_renderables.remove_at(i);
			break;
		}

	if (_behaviorController)
		_behaviorController->removeAni(obj->getKey());
}

static bool lessByKey(const VisibleObject *a, const VisibleObject *b);

// CScene::RemoveCopies (124344): own pictures, then animations with a copy number, and the first
// roaming entry with their id; the roaming parameters stay (D123)
void Scene::removeCopies() {
	if (g_ngi->_gameVersion >= 201501) {
		Common::Array<VisibleObject *> copies;
		for (PictureObject *picture : _pictureObjects) {
			if (picture->_copyId != 0)
				copies.push_back(picture);
		}
		Common::sort(copies.begin(), copies.end(), lessByKey);
		for (VisibleObject *picture : copies) {
			removeRoamingObjectAnyCopies(static_cast<uint16>(picture->_id));
			picture->removeThis();
		}
		copies.clear();
		for (AniObject *ani : _aniObjects) {
			if (ani->_copyId != 0)
				copies.push_back(ani);
		}
		Common::sort(copies.begin(), copies.end(), lessByKey);
		for (VisibleObject *ani : copies) {
			removeRoamingObjectAnyCopies(static_cast<uint16>(ani->_id));
			removeAni(static_cast<AniObject *>(ani));
			delete ani;
		}
		repopulateRenderables();
		if (_controller)
			_controller->onRemoveCopies();
		return;
	}

	Common::Array<AniObject *> copies;
	for (AniObject *ani : _aniObjects) {
		if (ani->_copyId != 0)
			copies.push_back(ani);
	}
	for (AniObject *ani : copies) {
		removeAni(ani);
		delete ani;
	}
	// no roaming objects before 201501
	if (_controller)
		_controller->onRemoveCopies();
}

// CScene::AddAni (122E60): a3 == 0 numbers the animation, else the number is kept; a number that is
// taken is not entered into the map (the original skips the insert), the object is still listed
void Scene::addAni(AniObject *obj, bool a3) {
	if (!a3)
		obj->_copyId = static_cast<int16>(getObjectsAmount(obj->_id));
	obj->_scene = this;
	// WORKAROUND: the objects with the same priority must not swap during drawing
	obj->_cnum = _renderableAnis.size() + 1;

	bool taken = false;
	for (const AniObject *ani : _aniObjects) {
		if (ani->getKey() == obj->getKey())
			taken = true;
	}
	if (!taken) {
		_aniObjects.push_back(obj);
		_renderableAnis.push_back(obj);
	}
	renderableAdded(obj);
	if (_behaviorController)
		_behaviorController->addAni(obj->getKey());
}

// CScene::AddStaticANIObject of the Windows games: the copy id and the second list
void Scene::addStaticAni(AniObject *obj, bool addList2) {
	// WORKAROUND: This is used for making sure that the objects
	// with same priority do not get swapped during drawing
	obj->_cnum = _renderableAnis.size() + 1;

	if (obj->_copyId)
		obj->assignCopyId(&_aniObjects);

	_aniObjects.push_back(obj);
	renderableAdded(obj);

	if (addList2) {
		if (!obj->_copyId)
			obj->clearFlags();

		_renderableAnis.push_back(obj);
	}
}

// CScene::AddGameObject (123398): the copy id is the number of visible objects with the id
void Scene::addPhysicalObject(PhysicalObject *object) {
	object->_copyId = getObjectsAmount(object->_id);
	_physListener->addObject(object);
}

// CScene::GetObjectsAmount (1224D8)
int Scene::getObjectsAmount(int id) {
	int amount = 0;
	while (findVisibleObject(id, amount))
		amount++;
	return amount;
}

// CScene::AddGameObject (123398) for a CPictureObject (AddPicture 122F5C)
void Scene::addGameObject(PictureObject *picture) {
	picture->_copyId = static_cast<int16>(getObjectsAmount(picture->_id));
	picture->_cnum = _objectOrder++;
	addPicture(picture);
}

// CScene::AddGameObject (123398) for a CAniObject (AddAni 122E60, which does not clear the flags)
void Scene::addGameObject(AniObject *ani) {
	addAni(ani, false);
	ani->_cnum = _objectOrder++;
}

// CScene::AddGameObject (123398) for a CSelection (AddSelection 1232DE)
void Scene::addGameObject(Selection *selection) {
	selection->_copyId = static_cast<int16>(getObjectsAmount(selection->_id));
	selection->_scene = this;
	selection->_cnum = _objectOrder++;
	_selections.push_back(selection);
	renderableAdded(selection);
}

// CScene::AddGameObject (123398) for a CGridObject: the grid map (+188), not the render list
void Scene::addGameObject(GridObject *grid) {
	grid->_copyId = static_cast<int16>(getObjectsAmount(grid->_id));
	grid->_cnum = _objectOrder++;
	_gridObjects.push_back(grid);
}

// CScene::AddGameObject (123398) for a CMessageQueue: the key of the map is id | amount << 16
void Scene::addGameObject(MessageQueue *queue) {
	queue->_sceneKey = static_cast<uint16>(queue->_id) | (static_cast<uint>(getObjectsAmount(queue->_id)) << 16);
	// _M_insert_unique: a key that is taken is not entered, the queue stays owned (unreachable)
	if (findMessageQueue(queue->_sceneKey))
		_unmappedQueues.push_back(queue);
	else
		_messageQueues.push_back(queue);
}

// CScene::AddGameObject (123398) for a CEntrance (map +268); the lookups stay by the plain id
void Scene::addGameObject(Entrance &entrance) {
	entrance._copyId = getObjectsAmount(entrance._id);
	_entrances.push_back(entrance);
}

PhysicalObject *Scene::findPhysicalObject(uint id, int copyId) const {
	if (!_physListener)
		return nullptr;
	return _physListener->findPhysicalObject(id | (static_cast<uint>(copyId) << 16));
}

void Scene::setPictureObjectsFlag4(bool visible) {
	// Scene_setPictureObjectsFlag4 (4063C0): from the second picture, the background keeps its flags
	for (uint i = g_ngi->_gameVersion < 201501 ? 1 : 0; i < _pictureObjects.size(); i++) {
		if (visible)
			_pictureObjects[i]->_flags |= 4;
		else
			_pictureObjects[i]->_flags &= ~4;
	}
}

void Scene::stopAllSounds() {
	for (int i = 0; i < _soundList->getCount(); i++)
		_soundList->getSoundByIndex(i).stop();
}

// The original keeps the pictures in a map by id | copy << 16 (CScene::AddPicture 122F5C)
static uint32 pictureKey(const PictureObject *picture) {
	return static_cast<uint16>(picture->_id) | (static_cast<uint32>(static_cast<uint16>(picture->_copyId)) << 16);
}

// CScene::GetFirstPictureObject (11F79C): the picture with the smallest key
PictureObject *Scene::getFirstPictureObject() const {
	PictureObject *first = nullptr;
	for (PictureObject *picture : _pictureObjects) {
		if (!first || pictureKey(picture) < pictureKey(first))
			first = picture;
	}
	return first;
}

// CScene::GetNextPictureObject (11F7B8): the next key; none after the last or for a foreign picture
PictureObject *Scene::getNextPictureObject(const PictureObject *picture) const {
	if (!picture)
		return nullptr;
	bool found = false;
	PictureObject *next = nullptr;
	for (PictureObject *candidate : _pictureObjects) {
		if (candidate == picture) {
			found = true;
		} else if (pictureKey(candidate) > pictureKey(picture) && (!next || pictureKey(candidate) < pictureKey(next))) {
			next = candidate;
		}
	}
	return found ? next : nullptr;
}

PictureObject *Scene::findPictureObjectById(int objId, int flags) {
	for (uint i = g_ngi->_gameVersion >= 201501 ? 0 : 1; i < _pictureObjects.size(); i++) {
		if (isSameId(_pictureObjects[i]->_id, objId) && _pictureObjects[i]->_copyId == flags)
			return _pictureObjects[i];
	}
	// CScene::FindPictureObject (121FFE): then the roaming map
	for (VisibleObject *object : _roamingObjects) {
		if (object->_objtype == kObjTypePictureObject && isSameId(object->_id, objId) && object->_copyId == flags)
			return static_cast<PictureObject *>(object);
	}

	return nullptr;
}

// CScene::FindVisibleObject (122128): pictures, selections, animations, then the roaming map
VisibleObject *Scene::findVisibleObject(int objectId, int copyId) {
	if (g_ngi->_gameVersion >= 201501) {
		for (PictureObject *picture : _pictureObjects) {
			if (isSameId(picture->_id, objectId) && picture->_copyId == copyId)
				return picture;
		}
		for (Selection *selection : _selections) {
			if (isSameId(selection->_id, objectId) && selection->_copyId == copyId)
				return selection;
		}
		for (AniObject *ani : _aniObjects) {
			if (isSameId(ani->_id, objectId) && ani->_copyId == copyId)
				return ani;
		}
		for (GridObject *grid : _gridObjects) {
			if (isSameId(grid->_id, objectId) && grid->_copyId == copyId)
				return grid;
		}
		for (VisibleObject *object : _roamingObjects) {
			if (isSameId(object->_id, objectId) && object->_copyId == copyId)
				return object;
		}
		return nullptr;
	}
	if (PictureObject *picture = findPictureObjectById(objectId, copyId))
		return picture;
	for (Selection *selection : _selections) {
		if (isSameId(selection->_id, objectId) && selection->_copyId == copyId)
			return selection;
	}
	return findAniObjectById(objectId, copyId);
}

// CScene::FindVisibleObjectAnyCopy (11F7EC): pictures, selections, animations, the other objects
VisibleObject *Scene::findVisibleObjectAnyCopy(int objectId) {
	for (PictureObject *picture : _pictureObjects) {
		if (isSameId(picture->_id, objectId))
			return picture;
	}
	for (Selection *selection : _selections) {
		if (isSameId(selection->_id, objectId))
			return selection;
	}
	for (AniObject *ani : _aniObjects) {
		if (isSameId(ani->_id, objectId))
			return ani;
	}
	for (GridObject *grid : _gridObjects) {
		if (isSameId(grid->_id, objectId))
			return grid;
	}
	for (VisibleObject *object : _roamingObjects) {
		if (isSameId(object->_id, objectId))
			return object;
	}
	return nullptr;
}

// CScene::FindGridObject (1220DC)
VisibleObject *Scene::findGridObject(int objectId, int copyId) {
	for (GridObject *grid : _gridObjects) {
		if (isSameId(grid->_id, objectId) && grid->_copyId == copyId)
			return grid;
	}
	for (VisibleObject *object : _roamingObjects) {
		if (isSameId(object->_id, objectId) && object->_copyId == copyId)
			return object;
	}
	return nullptr;
}

PictureObject *Scene::getPictureObjectByName(const Common::String &objName, int flags) {
	for (uint i = 0; i < _pictureObjects.size(); i++) {
		if (_pictureObjects[i]->_title.equalsIgnoreCase(objName) && (_pictureObjects[i]->_copyId == flags || flags == -1))
			return _pictureObjects[i];
	}

	return nullptr;
}

// CScene::RemovePicture (122D34): out of the map and the render list, the object stays
void Scene::removePicture(PictureObject *obj) {
	for (uint i = 0; i < _pictureObjects.size(); i++) {
		if (_pictureObjects[i] == obj) {
			_pictureObjects.remove_at(i);
			break;
		}
	}
	for (uint i = 0; i < _renderables.size(); i++) {
		if (_renderables[i] == obj) {
			_renderables.remove_at(i);
			break;
		}
	}
}

// CScene::RemoveSelection (122D88)
void Scene::removeSelection(Selection *obj) {
	for (uint i = 0; i < _selections.size(); i++) {
		if (_selections[i] == obj) {
			_selections.remove_at(i);
			break;
		}
	}
	for (uint i = 0; i < _renderables.size(); i++) {
		if (_renderables[i] == obj) {
			_renderables.remove_at(i);
			break;
		}
	}
}

// CScene::AddPicture (122F5C): the copy is renumbered, the list order is D145
void Scene::addPicture(PictureObject *picture) {
	if (g_ngi->_gameVersion >= 201501)
		picture->_copyId = static_cast<int16>(getObjectsAmount(picture->_id));
	picture->_scene = this;
	Background::addPicture(picture);
}

MessageQueue *Scene::findMessageQueue(int messageId) {
	for (uint i = 0; i < _messageQueues.size(); i++)
		if (_messageQueues[i]->_sceneKey == (uint)messageId)
			return _messageQueues[i];
	if (g_ngi->_gameVersion >= 201501) {
		for (uint i = 0; i < _madeQueues.size(); i++)
			if (_madeQueues[i]->_sceneKey == (uint)messageId)
				return _madeQueues[i];
		for (const QueueEntry &entry : _requeued)
			if (entry._key == (uint)messageId)
				return entry._queue;
	}

	// from >= 201501 CFPController::OnSceneInit has copied the queues of SC_COMMON into the scene
	if (g_ngi->_gameVersion >= 201501)
		return nullptr;
	return _commonQueueScene ? _commonQueueScene->findMessageQueue(messageId) : nullptr;
}

// CScene::RunQueue (1225A4)
bool Scene::runQueue(int queueId, int interruptState, bool setHero) {
	if (g_ngi->_gameVersion >= 201501) {
		MessageQueue *queue = findMessageQueue(queueId);
		if (!queue)
			return false;
		queue->run(interruptState);
		if (setHero && _hero)
			_hero->setQueue(queue);
		return true;
	}
	return runQueueWithAni(queueId, nullptr, interruptState);
}

// CScene::RunQueue (12287E)
bool Scene::runQueue(MessageQueue *queue, int interruptState, bool setHero) {
	if (g_ngi->_gameVersion < 201501)
		return runQueueObject(queue, nullptr, interruptState);
	addQueue(queue);
	queue->run(interruptState);
	if (setHero && _hero)
		_hero->setQueue(queue);
	return true;
}

// CScene::AddQueue (12285A): the counter is the key, a queue added again is entered once more
void Scene::addQueue(MessageQueue *queue) {
	queue->_scene = this;
	if (g_ngi->_gameVersion < 201501) {
		if (!isEnteredQueue(queue))
			_madeQueues.push_back(queue);
		return;
	}
	insertQueue(queue, _queueCounter++);
}

// CScene::AddQueue (122934)
void Scene::addQueue(MessageQueue *queue, uint key) {
	queue->_scene = this;
	insertQueue(queue, key);
}

bool Scene::isEnteredQueue(const MessageQueue *queue) const {
	return Common::find(_messageQueues.begin(), _messageQueues.end(), queue) != _messageQueues.end() ||
		Common::find(_madeQueues.begin(), _madeQueues.end(), queue) != _madeQueues.end();
}

// _M_insert_unique into the map +212; a queue that is not taken is only owned
void Scene::insertQueue(MessageQueue *queue, uint key) {
	const bool entered = isEnteredQueue(queue);
	const bool taken = findMessageQueue(key) != nullptr;
	if (entered) {
		if (!taken)
			_requeued.push_back(QueueEntry{ key, queue });
		return;
	}
	for (uint i = 0; i < _unmappedQueues.size(); i++) {
		if (_unmappedQueues[i] == queue) {
			_unmappedQueues.remove_at(i);
			break;
		}
	}
	queue->_sceneKey = key;
	if (taken)
		_unmappedQueues.push_back(queue);
	else
		_madeQueues.push_back(queue);
}

static void takeNextQueue(MessageQueue *queue, uint queueKey, bool first, uint key, MessageQueue *&next, uint &nextKey) {
	if ((first || queueKey > key) && (!next || queueKey < nextKey)) {
		next = queue;
		nextKey = queueKey;
	}
}

// the map +212 in key order: the entry after key (the first one when first), its key goes to key
MessageQueue *Scene::nextQueueByKey(bool first, uint &key) const {
	MessageQueue *next = nullptr;
	uint nextKey = 0;
	for (MessageQueue *queue : _messageQueues)
		takeNextQueue(queue, queue->_sceneKey, first, key, next, nextKey);
	for (MessageQueue *queue : _madeQueues)
		takeNextQueue(queue, queue->_sceneKey, first, key, next, nextKey);
	for (const QueueEntry &entry : _requeued)
		takeNextQueue(entry._queue, entry._key, first, key, next, nextKey);
	if (next)
		key = nextKey;
	return next;
}

// CScene::RunQueue(queue, state, 0) (12287E) / RunQueueWithAni (1228AE): SetQueue, AddQueue, Run
bool Scene::runQueueObject(MessageQueue *queue, AniObject *ani, int interruptState) {
	if (g_ngi->_gameVersion >= 201501) {
		// CScene::RunQueueWithAni (1228AE)
		ani->setQueue(queue);
		return runQueue(queue, interruptState);
	}
	queue->_scene = this;
	if (interruptState != 4)
		queue->_interruptState = interruptState;
	if (!queue->run(ani)) {
		g_ngi->_globalMessageQueueList->deleteQueueById(queue->_listId);
		return false;
	}
	return true;
}

// CScene::ExecCmd (1228CA)
void Scene::execCmd(Command *cmd, int interruptState) {
	MessageQueue *queue = new MessageQueue(this, true, interruptState);
	Command *copy = new Command(cmd);
	copy->_excFlags |= 2; // the queue owns its commands
	queue->addCommandToEnd(copy);
	addQueue(queue);
	queue->run(4);
}

// CScene::StopAllQueues (120C40)
void Scene::stopAllQueues() {
	if (g_ngi->_gameVersion >= 201501) {
		uint key = 0;
		for (bool first = true; MessageQueue *queue = nextQueueByKey(first, key); first = false)
			queue->stop(false);
		for (uint i = 0; i < _interactionQueues.size(); i++)
			_interactionQueues[i]->stop(false);
		getGameLoaderInteractionController()->stoppedAllInteractions(this);
		return;
	}
	Common::Array<MessageQueue *> running;
	for (MessageQueue *queue : *g_ngi->_globalMessageQueueList) {
		if (queue->_scene == this && !queue->_isFinished)
			running.push_back(queue);
	}
	for (MessageQueue *queue : running)
		queue->stop(false);
	// CInteractionController::StoppedAllInteractions: not in the Windows versions
}

// CScene::RunQueueByIdWithAni (12263E) / RunQueueWithAni (1228AE): Run(interruptState) unless 4
bool Scene::runQueueWithAni(int queueId, AniObject *ani, int interruptState) {
	MessageQueue *queue = findMessageQueue(queueId);
	if (!queue)
		return false;
	if (g_ngi->_gameVersion >= 201501) {
		ani->setQueue(queue);
		queue->run(interruptState);
		return true;
	}
	MessageQueue *copy = new MessageQueue(queue, 0, 0);
	copy->_scene = this;
	if (interruptState != 4)
		copy->_interruptState = interruptState;
	if (!copy->run(ani)) {
		g_ngi->_globalMessageQueueList->deleteQueueById(copy->_listId);
		return false;
	}
	return true;
}

// CScene::DeleteObjAfter (122B78): the object is listed once
void Scene::deleteObjAfter(MessageQueue *queue) {
	if (Common::find(_deleteAfterQueues.begin(), _deleteAfterQueues.end(), queue) == _deleteAfterQueues.end())
		_deleteAfterQueues.push_back(queue);
}

// CScene::RemoveObjectSafe (11FF24): RemoveThis of the objects, then the list is empty
void Scene::removeObjectSafe() {
	// the list is read to its live end: what a RemoveThis adds goes in the same pass
	while (!_deleteAfterQueues.empty()) {
		MessageQueue *queue = _deleteAfterQueues.front();
		_deleteAfterQueues.remove_at(0);
		delete queue; // CMessageQueue::RemoveThis: CScene::RemoveQueue, then the destructor
	}
}

// CScene::RemoveQueue (11FDA2): the animations' pointers to the queue are cleared too
// (the original clears them in CAniObject::Update when the queue stops)
void Scene::forgetQueue(MessageQueue *queue) {
	if (_destroying)
		return;
	for (uint i = 0; i < _messageQueues.size(); i++) {
		if (_messageQueues[i] == queue) {
			_messageQueues.remove_at(i);
			break;
		}
	}
	for (uint i = 0; i < _madeQueues.size(); i++) {
		if (_madeQueues[i] == queue) {
			_madeQueues.remove_at(i);
			break;
		}
	}
	for (uint i = 0; i < _unmappedQueues.size(); i++) {
		if (_unmappedQueues[i] == queue) {
			_unmappedQueues.remove_at(i);
			break;
		}
	}
	// D300: the original leaves the other entries of the queue dangling
	for (uint i = _requeued.size(); i > 0; i--) {
		if (_requeued[i - 1]._queue == queue)
			_requeued.remove_at(i - 1);
	}
	for (uint i = 0; i < _interactionQueues.size(); i++) {
		if (_interactionQueues[i] == queue) {
			_interactionQueues.remove_at(i);
			break;
		}
	}
	for (uint i = 0; i < _deleteAfterQueues.size(); i++) {
		if (_deleteAfterQueues[i] == queue) {
			_deleteAfterQueues.remove_at(i);
			break;
		}
	}
	if (g_ngi->_gameProject && g_ngi->_gameProject->_sceneTagList) {
		for (SceneTag &tag : *g_ngi->_gameProject->_sceneTagList) {
			if (!tag._scene || tag._scene->_destroying)
				continue;
			for (AniObject *ani : tag._scene->_aniObjects) {
				if (ani->_queue == queue)
					ani->_queue = nullptr;
			}
			if (tag._scene->_controller)
				tag._scene->_controller->forgetQueue(queue);
		}
	}
}

MessageQueue *Scene::findQueueById(int id) {
	for (uint i = 0; i < _messageQueues.size(); i++) {
		if (_messageQueues[i]->_listId == id)
			return _messageQueues[i];
	}
	for (uint i = 0; i < _madeQueues.size(); i++) {
		if (_madeQueues[i]->_listId == id)
			return _madeQueues[i];
	}
	for (uint i = 0; i < _interactionQueues.size(); i++) {
		if (_interactionQueues[i]->_listId == id)
			return _interactionQueues[i];
	}
	return nullptr;
}

// CScene::AddInteractionQueue(CXmlNode &, CInteract *) (1227AE)
MessageQueue *Scene::addInteractionQueue(const XmlNode &node, Interact *interact) {
	MessageQueue *queue = new MessageQueue(this, false, 1);
	queue->init(node);
	queue->checkId(_interactionQueueCounter);
	queue->_interact = interact;
	_interactionQueues.push_back(queue);
	_interactionQueueCounter++;
	return queue;
}

// CScene::AddInteractionQueue(CMessageQueue *, CInteract *) (12280A)
MessageQueue *Scene::addInteractionQueue(MessageQueue *source, Interact *interact) {
	MessageQueue *queue = new MessageQueue(source, 0, 0);
	queue->checkId(_interactionQueueCounter);
	queue->_scene = this;
	queue->_interact = interact;
	_interactionQueues.push_back(queue);
	_interactionQueueCounter++;
	return queue;
}

MessageQueue *Scene::getMessageQueueByName(const Common::String &name) {
	for (uint i = 0; i < _messageQueues.size(); i++)
		if (_messageQueues[i]->_title.equalsIgnoreCase(name))
			return _messageQueues[i];

	return nullptr;
}

void Scene::preloadMovements(GameVar *var) {
	GameVar *preload = var->getSubVarByName("PRELOAD");

	// scene_preloadAllMovements (406230): without PRELOAD all movements load, with it none
	if (g_ngi->usesEngine2004()) {
		if (!preload) {
			for (uint i = 0; i < _aniObjects.size(); i++)
				_aniObjects[i]->loadMovements();
		}

		return;
	}

	if (!preload)
		return;

	for (GameVar *i = preload->_subVars; i; i = i->_nextVarObj) {
		AniObject *ani = getStaticANIObject1ByName(i->_varName, -1);

		if (ani) {
			GameVar *subVars = i->_subVars;

			if (subVars) {
				for (;subVars; subVars = subVars->_nextVarObj) {
					Movement *mov = ani->getMovementByName(subVars->_varName);

					if (mov)
						mov->load();
				}
			} else {
				ani->loadMovements();
			}
		}
	}
}

// Scene_initObjectCursors (405260): the range is reset first, a scene without CURSORS has none
void Scene::initObjectCursors(const char *varname) {
	g_ngi->_minCursorId = 0xffff;
	g_ngi->_maxCursorId = 0;

	// guard: a scene without a node in the game var
	GameVar *sceneVar = g_ngi->getGameLoaderGameVar()->getSubVarByName(varname);
	GameVar *cursorsVar = sceneVar ? sceneVar->getSubVarByName("CURSORS") : nullptr;

	if (!cursorsVar || !cursorsVar->_subVars)
		return;

	int maxId = 0;
	int minId = 0xffff;

	for (GameVar *sub = cursorsVar->_subVars; sub; sub = sub->_nextVarObj) {
		VisibleObject *obj = getPictureObjectByName(sub->_varName, -1);

		if (obj || (obj = getStaticANIObject1ByName(sub->_varName, -1)) != nullptr) {
			if (obj->_id < minId)
				minId = obj->_id;
			if (obj->_id > maxId)
				maxId = obj->_id;
		}
	}

	g_ngi->_maxCursorId = maxId;

	if (maxId < minId)
		return;

	g_ngi->_minCursorId = minId;

	g_ngi->_objectIdCursors.clear();
	g_ngi->_objectIdCursors.resize(maxId - minId + 1);

	for (GameVar *sub = cursorsVar->_subVars; sub; sub = sub->_nextVarObj) {
		VisibleObject *obj = getPictureObjectByName(sub->_varName, -1);

		if (!obj)
			obj = getStaticANIObject1ByName(sub->_varName, -1);

		PictureObject *pic = getGameLoaderInventory()->getScene()->getPictureObjectByName(sub->_value.stringValue, -1);

		if (obj && pic)
			g_ngi->_objectIdCursors[obj->_id - minId] = pic->_id;
	}
}

// CScene::RepopulateRenderables (123688)
void Scene::repopulateRenderables() {
	struct ByKey {
		static uint key(const VisibleObject *object) {
			return ((uint)(uint16)object->_copyId << 16) | (uint16)object->_id;
		}
		static bool less(const VisibleObject *a, const VisibleObject *b) {
			return key(a) < key(b);
		}
	};

	Common::Array<VisibleObject *> pictures;
	for (PictureObject *picture : _pictureObjects)
		pictures.push_back(picture);
	Common::sort(pictures.begin(), pictures.end(), ByKey::less);

	Common::Array<VisibleObject *> selections;
	for (Selection *selection : _selections)
		selections.push_back(selection);
	Common::sort(selections.begin(), selections.end(), ByKey::less);

	Common::Array<VisibleObject *> anis;
	for (AniObject *ani : _aniObjects)
		anis.push_back(ani);
	Common::sort(anis.begin(), anis.end(), ByKey::less);

	_renderables.clear();
	_renderables.push_back(pictures);
	_renderables.push_back(selections);
	_renderables.push_back(anis);
	Common::Array<VisibleObject *> grids;
	for (GridObject *grid : _gridObjects)
		grids.push_back(grid);
	Common::sort(grids.begin(), grids.end(), ByKey::less);
	_renderables.push_back(grids);
	_renderables.push_back(_roamingObjects);
}

// CScene::SortRenderables (11FA20): bubble sort, highest z first, equal z keeps its place
void Scene::sortRenderablesPersistent() {
	bool swapped;
	do {
		swapped = false;
		for (uint i = 1; i < _renderables.size(); i++) {
			if (_renderables[i - 1]->_z < _renderables[i]->_z) {
				SWAP(_renderables[i - 1], _renderables[i]);
				swapped = true;
			}
		}
	} while (swapped);
}

// CScene::AddPicture (122F5C), CScene::AddAni (122E60): the object goes to the end of the list
void Scene::renderableAdded(VisibleObject *object) {
	if (g_ngi->_gameVersion >= 201501)
		_renderables.push_back(object);
}

template<typename T>
void Scene::sortRenderables(Common::Array<T *> &list, uint startIndex) {
	// The XML loader saves the declaration order across pictures and animations.
	// Binary scenes retain their current list order at equal priority.
	const bool xml = g_ngi->_gameVersion >= 201501;
	for (uint i = startIndex + 1; i < list.size(); ++i) {
		T *object = list[i];
		uint j = i;
		while (j > startIndex) {
			T *previous = list[j - 1];
			if (previous->_z > object->_z || (previous->_z == object->_z && (!xml || previous->_cnum <= object->_cnum)))
				break;
			list[j--] = previous;
		}
		list[j] = object;
	}
}

// Inventory::render uses this one from another file
template void Scene::sortRenderables<VisibleObject>(Common::Array<VisibleObject *> &list, uint startIndex);
// the 1997 scene draws the animations by this order too
template void Scene::sortRenderables<AniObject>(Common::Array<AniObject *> &list, uint startIndex);

// the centre of a pixel decides, as in GL: a camera at 132.99997 is at the pixel 133
Common::Point Scene::getPixelScroll() const {
	return Common::Point(static_cast<int>(floorf(_x + 0.5f)), static_cast<int>(floorf(_y + 0.5f)));
}

// the shown test and CVisibleObject::Render (vfn28) of CScene::Render
void Scene::renderShown(VisibleObject *object) {
	if (!(object->_flags & 4))
		return;
	object->render(getPixelScroll());
}

void Scene::render(bool clear) {
	debugC(6, kDebugDrawing, ">>>>> Scene::render()");
	if (clear)
		g_ngi->_backgroundSurface.clear(0);
	if (g_ngi->_gameVersion >= 201501) {
		static bool warned = false;
		if (!warned && _renderables.size() < _pictureObjects.size() + _aniObjects.size() + _roamingObjects.size()) {
			warned = true;
			warning("STUB/untested: CScene +176: the render list does not hold every object of the scene %d (%u of %u + %u + %u)", _sceneId, _renderables.size(), _pictureObjects.size(),
				_aniObjects.size(), _roamingObjects.size());
		}
		sortRenderablesPersistent();

		// CScene::Render (11FA78): bottom layer, z >= 0, OnRender, GUI, physics, z < 0, top layer
		if (_controller)
			_controller->onRenderBottom(getPixelScroll());
		uint split = 0;
		while (split < _renderables.size() && !(_renderables[split]->_z < 0))
			split++;
		for (uint i = 0; i < split; i++)
			renderShown(_renderables[i]);
		renderMiddleLayer();
		for (uint i = split; i < _renderables.size(); i++)
			renderShown(_renderables[i]);
		if (_controller)
			_controller->onRenderTop(getPixelScroll());
		return;
	}

	updateScrolling();

	drawObjects();
}

// Scene_draw (43D5D0)
void Scene::draw() {
	drawObjects();
}

void Scene::drawObjects() {
	drawContent(60000, 0, true);

	sortRenderables(_renderableAnis);

	for (uint i = 0; i < _renderableAnis.size(); i++) {
		_renderableAnis[i]->draw2();
	}

	int priority = -1;
	for (uint i = 0; i < _renderableAnis.size(); i++) {
		drawContent(_renderableAnis[i]->_z, priority, false);

		_renderableAnis[i]->render();

		priority = _renderableAnis[i]->_z;
		// Scene_draw (426070, 42DA20)
		if (g_ngi->usesEngine2005() && priority == -1)
			priority = -2;
	}

	drawContent(-1, priority, false);
}

// CVisibleObject::RenderDbg (1271A4), CGridObject::RenderDbg (FF6B8)
static void renderObjectDbg(VisibleObject *object, float scrollX, float scrollY) {
	Render &render = g_ngi->_render;
	const Vector2 size = object->getSizeF();
	if (object->isClassId(5)) {
		render.drawQuad(1.0f, 1.0f, 1.0f, 0.3f, object->_x - scrollX, object->_y - scrollY, size.x, size.y, 0.0f, false);
	} else if (object->_hitregion) {
		object->_hitregion->renderDbg(scrollX, scrollY);
	} else {
		render.drawEmptyQuad(1.0f, 0.0f, 0.0f, 1.0f, object->_x - scrollX, object->_y - scrollY, size.x, size.y, 0.0f, 1.0f);
	}
}

// CScene::RenderDbg (11FB4A)
void Scene::renderDebug() {
	for (VisibleObject *object : _renderables) {
		if (object->_flags & 4)
			renderObjectDbg(object, static_cast<float>(_x), static_cast<float>(_y));
	}
	if (_motion8Controller)
		_motion8Controller->renderDbg();
	if (_zController)
		_zController->renderDebug();
}

// CScene::Init (sum at +356): the objects that LoadPictures, LoadAnis and LoadRoamings go through
void Scene::updateLoadingTotal() {
	_loadingTotal = _aniObjects.size() + _pictureObjects.size() + _roamingObjects.size() + _selections.size();
}

// CScene::GetLoadingPercent (11FF90): one more object done, the share of all in thousandths
uint Scene::getLoadingPercent() {
	_loadingCurrent++;
	if (!_loadingTotal)
		return 1000;
	return MIN<uint>(1000, (uint)((float)_loadingCurrent / (float)_loadingTotal * 1000.0f));
}

// CScene::LoadPictures (120ED4)
uint Scene::loadPictures() {
	uint size = 0;
	if (!_picNotLoad) {
		for (PictureObject *picture : _pictureObjects) {
			size += picture->load();
			if (_waitscreen)
				Fullpipe::callWaitScreen(getLoadingPercent());
		}
		for (Selection *selection : _selections) {
			size += selection->load();
			if (_waitscreen)
				Fullpipe::callWaitScreen(getLoadingPercent());
		}
	}
	if (_guiManager)
		size += _guiManager->loadTextures();
	return size;
}

// CScene::UnloadPictures (120F74): the wait screen bar is at its start while textures are freed
uint Scene::unloadPictures() {
	uint size = 0;
	if (_guiManager)
		size += _guiManager->unloadTextures();
	for (PictureObject *picture : _pictureObjects) {
		size += picture->unload();
		if (_waitscreen)
			Fullpipe::callWaitScreen(0);
	}
	for (Selection *selection : _selections) {
		size += selection->unload();
		if (_waitscreen)
			Fullpipe::callWaitScreen(0);
	}
	return size;
}

// CScene::LoadAnis (120FF4)
uint Scene::loadAnis() {
	uint size = 0;
	for (AniObject *ani : _aniObjects) {
		size += ani->load();
		if (_waitscreen)
			Fullpipe::callWaitScreen(getLoadingPercent());
	}
	return size;
}

// CScene::UnloadAnis (12103C)
uint Scene::unloadAnis() {
	uint size = 0;
	for (AniObject *ani : _aniObjects) {
		size += ani->unload();
		if (_waitscreen)
			Fullpipe::callWaitScreen(0);
	}
	return size;
}

// the object is not owned by a scene below the top of the stack (CScene::LoadRoamings, "all" 0)
static bool roamingIsFree(const VisibleObject *object) {
	for (uint i = 0; i + 1 < g_ngi->_sceneStack.size(); i++) {
		if (g_ngi->_sceneStack[i] == object->_scene)
			return false;
	}
	return true;
}

// CScene::LoadRoamings (12107C): every entry of the roaming map, pictures and animations
uint Scene::loadRoamings(bool all) {
	uint size = 0;
	for (VisibleObject *object : _roamingObjects) {
		debugC(4, kDebugLoading, "TryLoadRoamings, id = %s", g_ngi->gameIdToStr(object->_id).c_str());
		if (all || roamingIsFree(object)) {
			size += object->load();
			debugC(4, kDebugLoading, "LoadRoamings, id = %s", g_ngi->gameIdToStr(object->_id).c_str());
			if (_waitscreen && all)
				Fullpipe::callWaitScreen(getLoadingPercent());
		}
	}
	return size;
}

// CScene::UnloadRoamings (1211B4)
uint Scene::unloadRoamings(bool all) {
	uint size = 0;
	for (VisibleObject *object : _roamingObjects) {
		if (all || roamingIsFree(object)) {
			size += object->unload();
			debugC(4, kDebugLoading, "UnloadRoamings, id = %s", g_ngi->gameIdToStr(object->_id).c_str());
			if (_waitscreen)
				Fullpipe::callWaitScreen(0);
		}
	}
	return size;
}

// CScene::AddRoamingObjects (12300C): a copy that the source scene lacks is made there (a copy of
// the last one, numbered by AddAni 0 or AddPicture) until the number exists
void Scene::addRoamingObjects() {
	const ObjectIdList &ids = g_ngi->_gameProject->_objectIds;
	const XmlNode &document = *_xmlDocument->first();
	for (uint i = 0; i < document.childCount(); i++) {
		const XmlNode &node = document[i];
		const bool picture = node.name() == "ADDPIC";
		if (!picture && node.name() != "ADDANI")
			continue;
		Scene *source = g_ngi->findScene(static_cast<int>(ids.find(node.attrStr("scene", ""))));
		if (!source) {
			warning("Scene::addRoamingObjects: the source scene of %s in the scene %d is not found", node.name().c_str(), _sceneId);
			continue;
		}
		const int id = static_cast<int>(ids.find(node.attrStr("id", "")));
		const int copy = node.attrInt("copy", 0);
		VisibleObject *object = nullptr;
		if (picture) {
			PictureObject *found = source->findPictureObjectById(id, copy);
			if (!found) {
				found = source->findPictureObjectById(id, 0);
				if (!found) {
					warning("Scene::addRoamingObjects: a picture of the scene %d is not found", _sceneId);
					continue;
				}
				// no ADDPIC with a copy number in the data of any build
				do {
					found = new PictureObject(found);
					source->addGameObject(found);
				} while (copy >= source->getObjectsAmount(id));
			}
			object = found;
		} else {
			AniObject *found = source->findAniObjectById(id, copy);
			if (!found) {
				found = source->findAniObjectById(id, 0);
				if (found) {
					do {
						found = found->copy();
						source->addAni(found, false);
					} while (copy >= source->getObjectsAmount(id));
				}
			}
			object = found;
		}
		if (object)
			insertRoamingObject(object);
	}
}

// CVisibleObject +8: the visible bit 0 is the visible bit 4 of _flags (D62)
static void setObjectFlags(VisibleObject *object, int flags) {
	object->_objectFlags = flags;
	if (flags & 1)
		object->_flags |= 4;
	else
		object->_flags &= ~4;
}

static int currentObjectFlags(const VisibleObject *object) {
	return (object->_objectFlags & ~1) | ((object->_flags & 4) ? 1 : 0);
}

// CVisibleObject::SetPos (11F648): a z below -1000 keeps the z, then the virtual SetPos
static void setVisiblePos(VisibleObject *object, float x, float y, float z) {
	object->_z = z < -1000.0f ? object->_z : z;
	object->setPositionF(x, y);
}

// CScene::SetupRoamingObjects (1221D0)
void Scene::setupRoamingObjects() {
	if (!_xmlDocument)
		return;
	const ObjectIdList &ids = g_ngi->_gameProject->_objectIds;
	const XmlNode &document = *_xmlDocument->first();
	for (uint i = 0; i < document.childCount(); i++) {
		const XmlNode &node = document[i];
		const bool picture = node.name() == "ADDPIC";
		if (!picture && node.name() != "ADDANI")
			continue;

		const int id = static_cast<int>(ids.find(node.attrStr("id", "")));
		const int copy = node.attrInt("copy", 0);
		VisibleObject *object = findVisibleObject(id, copy);
		if (!object) {
			warning("Scene::setupRoamingObjects: %s %d copy %d of the scene %d is not found", node.name().c_str(), id, copy, _sceneId);
			continue;
		}

		if (picture) {
			setObjectFlags(object, node.attrInt("flags", currentObjectFlags(object)));
			const float x = node.attrFloat("x", object->_x);
			const float y = node.attrFloat("y", object->_y);
			setVisiblePos(object, x, y, node.attrFloat("z", object->_z));
			continue;
		}

		AniObject *ani = static_cast<AniObject *>(object);
		ani->stopMovementToPrev(true);
		const uint key = ani->getKey();
		if (const RoamingObjectParam *param = findRoamingParam(key)) {
			setObjectFlags(ani, param->_flags);
			ani->setCenterF(param->_center.x, param->_center.y);
			ani->_z = param->_z;
			// the original passes false; a ScummVM save can hold the hero mirrored (D6510)
			ani->setStatic(param->_staticId, param->_mirror);
			continue;
		}

		setObjectFlags(ani, node.attrInt("flags", currentObjectFlags(ani)));
		const float x = node.attrFloat("x", ani->topLeftXF());
		const float y = node.attrFloat("y", ani->topLeftYF());
		setVisiblePos(ani, x, y, node.attrFloat("z", ani->_z));
		if (node.checkAttr("static"))
			ani->setStatic(static_cast<int>(ids.find(node.attrStr("static", ""))), node.attrBool("mirror", (ani->_flags & 8) != 0));
	}
}

// the roaming animations in key order that the scene does not own (the self-sourced ones: D163)
Common::Array<AniObject *> Scene::getRoamingAnis() const {
	Common::Array<AniObject *> anis;
	for (VisibleObject *object : _roamingObjects) {
		if (object->_objtype == kObjTypeStaticANIObject && Common::find(_aniObjects.begin(), _aniObjects.end(), static_cast<AniObject *>(object)) == _aniObjects.end())
			anis.push_back(static_cast<AniObject *>(object));
	}
	return anis;
}

VisibleObject *Scene::findRoamingObject(uint key) const {
	for (VisibleObject *object : _roamingObjects) {
		if (object->getKey() == key)
			return object;
	}
	return nullptr;
}

// _Rb_tree::_M_insert_unique into the map +156 (AddRoamingObjects 12300C, AddRoamingObject 123D0C)
void Scene::insertRoamingObject(VisibleObject *object) {
	const uint key = object->getKey();
	uint pos = 0;
	for (; pos < _roamingObjects.size(); pos++) {
		const uint found = _roamingObjects[pos]->getKey();
		if (found == key)
			return;
		if (found > key)
			break;
	}
	_roamingObjects.insert_at(pos, object);
}

// CScene::AddRoamingObject (123DF0, 123D0C)
void Scene::addRoamingObject(VisibleObject *object, bool load) {
	if (findVisibleObject(object->_id, object->_copyId))
		return;
	debugC(4, kDebugLoading, "AddRoamingObject, id = %s", g_ngi->gameIdToStr(object->_id).c_str());
	insertRoamingObject(object);
	if (load)
		g_ngi->_preloadManager->loadRoamings();
	repopulateRenderables();
}

// CScene::RemoveRoamingObject (121E8A): the render list is not rebuilt
void Scene::removeRoamingObject(uint key) {
	for (uint i = 0; i < _roamingObjects.size(); i++) {
		if (_roamingObjects[i]->getKey() == key) {
			_roamingObjects.remove_at(i);
			return;
		}
	}
}

// CScene::RemoveRoamingObjectAnyCopes (121EBC): the first entry with the id, whatever its copy
void Scene::removeRoamingObjectAnyCopies(uint id) {
	for (uint i = 0; i < _roamingObjects.size(); i++) {
		if (static_cast<uint16>(_roamingObjects[i]->_id) == id) {
			_roamingObjects.remove_at(i);
			return;
		}
	}
}

// CScene::LoadMovement (121FA0) and UnloadMovement (121FB6)
uint Scene::loadMovement(int aniId, int movementId) {
	AniObject *ani = findAniObjectById(aniId, 0);
	return ani ? ani->loadMovement(movementId) : 0;
}

uint Scene::unloadMovement(int aniId, int movementId) {
	AniObject *ani = findAniObjectById(aniId, 0);
	return ani ? ani->unloadMovement(movementId) : 0;
}

// CScene::LoadAdditonal (11F484) and UnloadAdditonal (11F496): the controller
uint Scene::loadAdditional() {
	return _controller ? _controller->loadAdditional() : 0;
}

uint Scene::unloadAdditional() {
	return _controller ? _controller->unloadAdditional() : 0;
}

// CScene::OnShow (12129C)
void Scene::onShow() {
	_shown = true;
	if (g_ngi->_gameVersion < 201501) {
		if (_physListener)
			_physListener->onShow();
		if (_controller)
			_controller->onShow();
		if (_behaviorController)
			_behaviorController->onShow(*this);
		return;
	}

	if (_snapshotTaken)
		loadSnapshots();
	if (_physListener)
		_physListener->onShow();
	for (PictureObject *picture : _pictureObjects)
		picture->onShow();
	for (Selection *selection : _selections)
		selection->onShow();
	for (AniObject *ani : _aniObjects)
		ani->onShow();
	for (VisibleObject *object : _roamingObjects)
		object->onShow();
	if (_controller)
		_controller->onShow();
	if (_behaviorController)
		_behaviorController->onShow(*this);
}

// the +5 branch of CScene::OnShow (12129C) and OnHide (121C12)
void Scene::loadSnapshots() {
	loadXml(true);
	if (g_ngi->_gameLoader && g_ngi->_gameLoader->_interactionController)
		g_ngi->_gameLoader->_interactionController->loadXml(true);
	if (g_ngi->_inventory)
		g_ngi->_inventory->loadXml(true);
}

// CScene::OnHide (121C12)
void Scene::onHide() {
	// probe of D14 13f: how often CScene::OnHide takes the rollback branch (+5 set, 121C12)
	uint roamingAnis = 0;
	for (const VisibleObject *object : _roamingObjects)
		roamingAnis += object->_objtype == kObjTypeStaticANIObject;
	debugC(1, kDebugInfo, "INFO ONHIDE scene %d snapshot %d roamingAnis %u roamingPictures %u", _sceneId, _snapshotTaken, roamingAnis, _roamingObjects.size() - roamingAnis);
	if (g_ngi->_gameVersion < 201501) {
		if (_controller)
			_controller->onHide();
		if (_physListener)
			_physListener->onHide();
		if (_guiManager)
			_guiManager->onHide();
		return;
	}

	if (_controller)
		_controller->onHide();
	if (_behaviorController)
		_behaviorController->onHide();
	if (_physListener)
		_physListener->onHide();
	if (_guiManager)
		_guiManager->onHide();
	if (g_ngi->getSceneInStack(0) == this)
		g_ngi->dialogController().stopCurrent();
	uint key = 0;
	for (bool first = true; MessageQueue *queue = nextQueueByKey(first, key); first = false)
		queue->interrupt(true);
	for (uint i = 0; i < _interactionQueues.size(); i++)
		_interactionQueues[i]->interrupt(true);
	for (PictureObject *picture : _pictureObjects)
		picture->onHide();
	for (Selection *selection : _selections)
		selection->onHide();
	for (AniObject *ani : _aniObjects)
		ani->onHide();
	getGameLoaderInteractionController()->stoppedAllInteractions(this);
	clearRoamingParams();
	if (_snapshotTaken) {
		loadSnapshots();
		return;
	}
	for (VisibleObject *object : _roamingObjects) {
		object->onHide();
		if (object->isClassId(4))
			addRoamingObjectParam(static_cast<AniObject *>(object));
	}
}

// CScene::OnMouseLKeyDown: controller (Top), GUI, controller
bool Scene::onMouseLKeyDown(uint32 id, float x, float y) {
	const float sceneX = x + _x;
	const float sceneY = y + _y;
	if (!_controller || !_controller->onMouseLKeyDownTop(id, sceneX, sceneY)) {
		if (!_guiManager || !_guiManager->onMouseLKeyDown(id, sceneX, sceneY, _x, _y)) {
			if (_controller)
				_controller->onMouseLKeyDown(id, sceneX, sceneY);
		}
	}
	g_ngi->dialogController().onMouseLKeyDown(id);
	if (_physListener) {
		Vector2 pos;
		pos.x = sceneX;
		pos.y = sceneY;
		_physListener->onMouseLDown(id, pos);
	}
	return false;
}

// CScene::OnMouseLKeyUp (120980): controller (Top), GUI, controller; if none handles it the
// interaction at the point starts (FindInteraction(x, y), TryStartInteract), then the dialogs.
bool Scene::onMouseLKeyUp(uint32 id, float x, float y) {
	const float sceneX = x + _x;
	const float sceneY = y + _y;
	if (!_controller || !_controller->onMouseLKeyUpTop(id, sceneX, sceneY)) {
		if (!_guiManager || !_guiManager->onMouseLKeyUp(id, sceneX, sceneY, _x, _y)) {
			if (!_controller || !_controller->onMouseLKeyUp(id, sceneX, sceneY)) {
				if (g_ngi->_gameVersion >= 201501) {
					InteractionController *interactions = getGameLoaderInteractionController();
					if (Interact *interact = interactions->findInteraction(sceneX, sceneY)) {
						debugC(1, kDebugInfo, "INFO t %u INTERACTION %s at %d,%d starts (object %d)", g_system->getMillis(), transCyrillic(interact->_actionName), (int)sceneX, (int)sceneY,
							interact->_objectId);
						interactions->tryStartInteract(this, interact);
					}
				}
			}
		}
	}
	g_ngi->dialogController().onMouseLKeyUp(id);
	// the original also needs a non-empty render list
	if (_physListener && !_renderables.empty()) {
		Vector2 pos;
		pos.x = sceneX;
		pos.y = sceneY;
		_physListener->onMouseLUp(pos);
	}
	return false;
}

bool Scene::onMouseRKeyDown(uint32 id, float x, float y) {
	const float sceneX = x + _x;
	const float sceneY = y + _y;
	if (!_controller || !_controller->onMouseRKeyDownTop(id, sceneX, sceneY)) {
		if (!_guiManager || !_guiManager->onMouseRKeyDown(id, sceneX, sceneY, _x, _y)) {
			if (_controller)
				_controller->onMouseRKeyDown(id, sceneX, sceneY);
		}
	}
	g_ngi->dialogController().onMouseRKeyDown(id);
	return false;
}

bool Scene::onMouseRKeyUp(uint32 id, float x, float y) {
	const float sceneX = x + _x;
	const float sceneY = y + _y;
	if (!_controller || !_controller->onMouseRKeyUpTop(id, sceneX, sceneY)) {
		if (!_guiManager || !_guiManager->onMouseRKeyUp(id, sceneX, sceneY, _x, _y)) {
			if (_controller)
				_controller->onMouseRKeyUp(id, sceneX, sceneY);
		}
	}
	g_ngi->dialogController().onMouseRKeyUp(id);
	return false;
}

bool Scene::onMouseMove(uint32 id, float x, float y) {
	const float sceneX = x + _x;
	const float sceneY = y + _y;
	if (!_controller || !_controller->onMouseMoveTop(id, sceneX, sceneY)) {
		if (_guiManager)
			_guiManager->onMouseMove(id, sceneX, sceneY, _x, _y);
	}
	if (_controller)
		_controller->onMouseMove(id, sceneX, sceneY);
	if (_physListener)
		_physListener->onMouseMove(id, sceneX, sceneY);
	return false;
}

// CScene::OnStartQueue (121DB8)
void Scene::onStartQueue(uint32 queueId, uint32 sceneId) {
	if (_controller)
		_controller->onStartQueue(queueId, sceneId);
	if (_sceneId == (int)sceneId) {
		if (_behaviorController)
			_behaviorController->onStartQueue();
		if (_serializable || g_ngi->_gameVersion < 201501)
			_runningQueueId = queueId;
	}
	if (!_snapshotTaken && g_ngi->_gameVersion >= 201501) {
		updateRoamingsParams();
		saveXml(true);
	}
	_snapshotTaken = true;
}

// CScene::OnStopQueue (11FFF8): an entrance queue that started last ends the "just entered" state
void Scene::onStopQueue() {
	if (_controller)
		_controller->onStopQueue();
	if (_runningQueueId != -1 && isEntranceQueue(_runningQueueId))
		_currentEntranceId = 0;
	_runningQueueId = -1;
	_snapshotTaken = false;
}

// CScene::SetCurrentEntranceId (11F6E0)
void Scene::setCurrentEntranceId(uint id) {
	if (id == 0)
		id = _defaultEntranceId;
	_currentEntranceId = id;
}

// CScene::Entrance (1225FA)
void Scene::entrance() {
	if (!_currentEntranceId)
		return;

	for (const Entrance &entry : _entrances) {
		if (entry._id == _currentEntranceId) {
			runQueue(entry._queueId, 2, true);
			return;
		}
	}
}

bool Scene::isEntranceQueue(uint32 queueId) const {
	for (const Entrance &entrance : _entrances) {
		if ((uint32)entrance._queueId == queueId)
			return true;
	}
	return false;
}

// CScene::Message (120BA4): the controller's OnMessage (slot +112), then INTERACT_ENDED clears
// the flag (+104) of the interaction found by FindInteraction(param, 0, 0)
void Scene::message(const Common::String &nameRef, const Common::String &paramRef, MessageQueue *queue) {
	// the handler can free the command that owns these strings
	const Common::String name(nameRef);
	const Common::String param(paramRef);
	if (_controller)
		_controller->onMessage(name, param, queue);
	if (name == "INTERACT_ENDED" && g_ngi->_gameVersion >= 201501) {
		if (Interact *interact = getGameLoaderInteractionController()->findInteractionByName(param))
			interact->_running = false;
	}
}

// CScene::OnKeyDown (12071A): the dialogs, the GUI, the controller
void Scene::onKeyDown(uint32 key) {
	g_ngi->dialogController().onKeyDown(key);
	if (_guiManager)
		_guiManager->onKeyDown(key);
	if (_controller)
		_controller->onKeyDown(key);
}

// CScene::OnChar (11FD5E): the GUI, then the controller
void Scene::onChar(char ch) {
	if (_guiManager)
		_guiManager->onChar(ch);
	if (_controller)
		_controller->onChar(ch);
}

// CScene::OnKeyUp (11FD80): the GUI, then the controller
void Scene::onKeyUp(uint32 key) {
	if (_guiManager)
		_guiManager->onKeyUp(key);
	if (_controller)
		_controller->onKeyUp(key);
}

// CScene::IsInventoryRendered / IsInventoryEnabled: the controller decides
bool Scene::isInventoryRendered() const {
	return _controller && _controller->isInventoryRendered();
}

bool Scene::isInventoryEnabled() const {
	return _controller && _controller->isInventoryEnabled();
}

// CScene::CreateCustomGui (11F6C6)
GuiElement *Scene::createCustomGui(const XmlNode &node) {
	if (_controller)
		return _controller->createCustomGui(node);

	return nullptr;
}

// CScene::DialogStop (1206DE)
void Scene::dialogStop(uint partId) {
	g_ngi->dialogController().stop(partId);
}

// CScene::DialogSay (1206CC)
void Scene::dialogSay(uint partId) {
	g_ngi->dialogController().say(partId, nullptr);
}

// CScene::IsTalked (1206FA)
bool Scene::isTalked(uint partId) const {
	return g_ngi->dialogController().isTalked(partId);
}

// CScene::GetCurTalkId (1206EE)
uint Scene::getCurTalkId() const {
	return g_ngi->dialogController().getCurTalkId();
}

// CScene::FindDialogPart (12070A)
DialogPart *Scene::findDialogPart(uint partId) const {
	return g_ngi->dialogController().getPart(partId);
}

// CScene::SetController: the scene keeps the controller, the controller its scene
void Scene::setController(ISceneController *controller) {
	_controller.reset(controller);
	controller->_scene = this;
}

// CScene::SetObjectBuilder (11F694)
void Scene::setObjectBuilder(ObjectBuilder *builder) {
	_objectBuilder.reset(builder);
}

// IObjectBuilder::CreateBaseObjects PICTURE (112F7C): CPictureObject(scene), Init
PictureObject *Scene::createPicture(const XmlNode &node) {
	Common::ScopedPtr<PictureObject> picture(new PictureObject(this));
	picture->init(node);
	picture->setOXY2();
	return picture.release();
}

// IObjectBuilder::CreateBaseObjects GRIDOBJECT (112F7C): CGridObject(scene), Init
GridObject *Scene::createGrid(const XmlNode &node) {
	Common::ScopedPtr<GridObject> grid(new GridObject(this));
	grid->init(node);
	return grid.release();
}

// IObjectBuilder::CreateBaseObjects SELECTION (112F7C): CSelection(scene), Init
Selection *Scene::createSelection(const XmlNode &node) {
	Common::ScopedPtr<Selection> selection(new Selection(this));
	selection->init(node);
	return selection.release();
}

// CreateBaseObjects ANI, MOVEANI, MOVELINEANI (112F7C), CFPObjectBuilder OLDANI (1495D4)
AniObject *Scene::createAni(const Common::String &tag) {
	if (tag == "MOVEANI")
		return new MoveAniObject(this);
	if (tag == "MOVELINEANI")
		return new MoveLineAniObject(this);
	AniObject *ani = new AniObject(this);
	ani->_oldAni = tag == "OLDANI";
	return ani;
}

// CScene::Init QUEUE (123748): CMessageQueue(scene, 0, 1), Init
MessageQueue *Scene::createQueue(const XmlNode &node) {
	Common::ScopedPtr<MessageQueue> queue(new MessageQueue(this, false, 1));
	queue->init(node);
	return queue.release();
}

// CScene::Init ENTRANCE (123748): CEntrance(scene), Init
Entrance Scene::createEntrance(const XmlNode &node) {
	Entrance entrance(this);
	entrance.init(node);
	return entrance;
}

// CScene::Init SOUND (123748): an unknown id is skipped, CSound(node, scene id) makes the rest
void Scene::createSound(const XmlNode &node) {
	if (g_ngi->_gameProject->_objectIds.find(node.attrStr("id", "")) == 0)
		return;
	if (!_soundList)
		_soundList.reset(new SoundList());
	_soundList->addSound(new Sound(node, _sceneId));
}

// CScene::Init BEHAVIORCONTROLLER (123748): CBehaviorController(scene, node)
void Scene::createBehavior(const XmlNode &node) {
	_behaviorController.reset(new BehaviorController(this, node));
}

// CScene::Init DIALOGCONTROLLER (123748): InitForScene with attributes, then AddDialogParts
void Scene::createDialogController(const XmlNode &node) {
	DialogController &dialogs = g_ngi->dialogController();
	if (node.attrCount())
		dialogs.initForScene(node, _sceneId);
	dialogs.addDialogParts(node);
}

// CScene::Init PRELOAD (123748): CPreloadManager::AddItems (11AB0C)
void Scene::createPreload(const XmlNode &node) {
	if (g_ngi->_preloadManager)
		g_ngi->_preloadManager->addItems(this, node);
}

// CScene::Init GUIMNGR (123748): CGuiManager(scene, node)
void Scene::createGuiManager(const XmlNode &node) {
	_guiManager.reset(new GuiManager(*this, node));
}

// CScene::Init ZCONTROLLER (123748): CZController(scene, node)
void Scene::createZController(const XmlNode &node) {
	_zController.reset(new ZController(this, node));
}

// CScene::Init MOTIONCONTROLLER (123748): CMotion8Controller(scene, node)
void Scene::createMotion8Controller(const XmlNode &node) {
	_motion8Controller.reset(new Motion8Controller(this, node));
}

// CFPController::InitMctl (149570): CMctlCompound(node, scene), the old controller goes first
void Scene::createMctl(const XmlNode &node) {
	_motionController.reset();
	_motionController.reset(new MctlCompound(node, this));
}

// CScene::CreateObjects (11F6AC)
void Scene::createObjects(const XmlNode &node) {
	_objectBuilder->createBaseObjects(node);
	_objectBuilder->createObjects(node);
}

// CScene::Init (123748)
void Scene::initFromDocument() {
	const ObjectIdList &ids = g_ngi->_gameProject->_objectIds;
	const XmlNode &node = *_xmlDocument->first();

	// CGameObject::Init (EF26C): the id of the node is the scene's id (the wait screen is made with 1)
	GameObject::init(node);
	_sceneId = _id;
	_sceneName = node.attrStr("title", "empty");
	if (node.checkAttr("entrance")) {
		if (g_ngi->_gameVersion >= 201501)
			_defaultEntranceId = ids.find(node.attrStr("entrance", ""));
		else
			_currentEntranceId = ids.find(node.attrStr("entrance", ""));
	}
	_x = node.attrFloat("scrollX", 0.0f);
	_y = node.attrFloat("scrollY", 0.0f);
	_putPrev = node.attrBool("putPrev", false);
	_align = node.attrStr("align", "");
	_picNotLoad = node.attrBool("picNotLoad", false);
	_dims = Dims(node.attrInt("width", g_ngi->gameWidth()), node.attrInt("height", g_ngi->_backgroundSurface.h));
	_printTextOnCursor = node.attrInt("PrintTextOnCursor", 0) != 0;
	_cursorFont = g_ngi->getFont(node.attrStr("FontTextOnCursor", "dlg.xml"));
	_textOnCursorOfsX = node.attrFloat("TextOnCursorOfsX", 0.0f);
	_textOnCursorOfsY = node.attrFloat("TextOnCursorOfsY", -20.0f);
	_waitscreen = node.attrBool("waitscreen", true);
	_drawOffset = node.attrInt("drawOffset", _drawOffset);

	if (!_objectBuilder)
		_objectBuilder.reset(new ObjectBuilder(this));
	_objectOrder = 0;
	createObjects(node);

	for (uint i = 0; i < node.childCount(); i++) {
		const XmlNode &child = node[i];
		const Common::String &name = child.name();

		if (name == "SOUND") {
			createSound(child);
		} else if (name == "QUEUE") {
			addGameObject(createQueue(child));
		} else if (name == "ENTRANCE") {
			Entrance entrance = createEntrance(child);
			addGameObject(entrance);
		} else if (name == "DIALOGCONTROLLER") {
			createDialogController(child);
		} else if (name == "BEHAVIORCONTROLLER") {
			createBehavior(child);
		} else if (name == "PHYSICS") {
			if (!_physListener)
				_physListener.reset(new PhysListener(this));
			_physListener->init(child);
			_physListener->createObjects(child);
		} else if (name == "GUIMNGR") {
			createGuiManager(child);
		} else if (name == "MOTIONCONTROLLER") {
			createMotion8Controller(child);
		} else if (name == "ZCONTROLLER") {
			createZController(child);
		} else if (name == "PRELOAD") {
			createPreload(child);
		}
	}

	addRoamingObjects();
	repopulateRenderables();
	_interactionQueueCounter = 0;
	_queueCounter = 0; // +264: the keys of the made queues start at 0, before the ids of the XML queues
	for (uint i = 0; i < node.childCount(); i++) {
		if (node[i].name() == "INTERACTION")
			getGameLoaderInteractionController()->addInteract(node[i], this);
	}
	_soundPaused = false;
	updateLoadingTotal();
	_heroId = static_cast<int>(ids.find(node.attrStr("hero", "")));
	_hero = findAniObjectById(_heroId, 0);
	if (_controller)
		_controller->onSceneInit();
}

// CScene::ClearRoamingParams (12172C)
void Scene::clearRoamingParams() {
	_roamingParams.clear();
}

const RoamingObjectParam *Scene::findRoamingParam(uint key) const {
	for (uint i = 0; i < _roamingParams.size(); i++) {
		if (_roamingParams[i]._key == key)
			return &_roamingParams[i]._param;
	}
	return nullptr;
}

// _M_insert_unique into the map +364
void Scene::insertRoamingParam(uint key, const RoamingObjectParam &param) {
	uint pos = 0;
	for (; pos < _roamingParams.size() && _roamingParams[pos]._key < key; pos++) {
	}
	if (pos < _roamingParams.size() && _roamingParams[pos]._key == key)
		return;

	RoamingParamItem item;
	item._key = key;
	item._param = param;
	_roamingParams.insert_at(pos, item);
}

// CScene::AddRoamingObjectParam (121BB2)
void Scene::addRoamingObjectParam(AniObject *ani) {
	if (!ani || !ani->_serializable)
		return;

	RoamingObjectParam param;
	param._flags = currentObjectFlags(ani);
	param._center = ani->getCenterF();
	param._z = ani->_z;
	param._mirror = (ani->_flags & 8) != 0;
	param._staticId = ani->getStaticsId();
	insertRoamingParam(ani->getKey(), param);
}

// CScene::UpdateRoamingsParams (121D7E)
void Scene::updateRoamingsParams() {
	clearRoamingParams();
	for (VisibleObject *object : _roamingObjects) {
		if (object->isClassId(4))
			addRoamingObjectParam(static_cast<AniObject *>(object));
	}
}

// CScene::GetSavePath (120088)
Common::String Scene::getSavePath(bool temp) {
	return PathManager::savePath(temp) + "/" + g_ngi->_gameProject->_objectIds.findName(_sceneId) + ".sav";
}

// CScene::SaveXml (11F508)
void Scene::saveXml(bool temp) {
	GObject::saveXml(temp);
	if (_controller)
		_controller->saveXml(temp);
}

// CScene::LoadXml (11F522)
void Scene::loadXml(bool temp) {
	GObject::loadXml(temp);
	if (_controller)
		_controller->loadXml(temp);
}

static bool keyLess(const VisibleObject *a, const VisibleObject *b) {
	return a->getKey() < b->getKey();
}

// the std::map order of the scene objects
template<class T>
static Common::Array<T *> inKeyOrder(const Common::Array<T *> &objects) {
	Common::Array<T *> sorted(objects);
	Common::sort(sorted.begin(), sorted.end(), keyLess);
	return sorted;
}

template<class T>
static void getXmlDataOf(Common::String &text, const char *name, const Common::Array<T *> &objects) {
	for (T *object : inKeyOrder(objects)) {
		if (object->_serializable) {
			xmlOpenNodeWithAttr(text, name);
			object->getXmlData(text);
			xmlCloseNodeWithAttr(text);
		}
	}
}

// CScene::GetXmlData (1201A4)
void Scene::getXmlData(Common::String &text) {
	const ObjectIdList &ids = g_ngi->_gameProject->_objectIds;

	xmlOpenNodeWithAttr(text, "SCENE");
	GameObject::getXmlData(text);
	xmlSerializeString(text, "entrance", ids.findName(_currentEntranceId));
	xmlSerializeInt(text, "interruptQueue", _runningQueueId);
	Vector2 scroll;
	scroll.x = _x;
	scroll.y = _y;
	xmlSerializeVector2(text, "scroll", scroll);
	xmlStartChildren(text);

	getXmlDataOf(text, "PICTURE", _pictureObjects);
	getXmlDataOf(text, "SELECTION", _selections);
	getXmlDataOf(text, "ANI", _aniObjects);

	for (VisibleObject *object : _roamingObjects) {
		if (!object->_serializable)
			continue;
		if (object->isClassId(4)) {
			xmlOpenNodeWithAttr(text, "ADDANI");
			object->getXmlData(text);
			xmlSerializeString(text, "scene", ids.findName(static_cast<uint16>(object->_scene->_sceneId)));
			xmlStartChildren(text);
			for (const RoamingParamItem &item : _roamingParams) {
				if (item._key != object->getKey())
					continue;
				xmlOpenNodeWithAttr(text, "ROAMING_PARAMS");
				xmlSerializeInt(text, "id", item._key);
				xmlSerializeInt(text, "flags", item._param._flags);
				xmlSerializeInt(text, "static", item._param._staticId);
				xmlSerializeVector2(text, "center", item._param._center);
				xmlSerializeFloat(text, "z", item._param._z);
				xmlSerializeInt(text, "mirror", item._param._mirror ? 1 : 0);
				xmlCloseNodeWithAttr(text);
			}
			xmlCloseNode(text, "ADDANI");
		} else if (object->isClassId(3)) {
			xmlOpenNodeWithAttr(text, "ADDPIC");
			object->getXmlData(text);
			xmlSerializeString(text, "scene", ids.findName(static_cast<uint16>(object->_scene->_sceneId)));
			xmlCloseNodeWithAttr(text);
		}
	}

	if (_behaviorController) {
		xmlOpenNode(text, "BEHAVIORCONTROLLER");
		_behaviorController->getXmlData(text);
		xmlCloseNode(text, "BEHAVIORCONTROLLER");
	}
	xmlCloseNode(text, "SCENE");
}

// CScene::SetXmlData (123E10)
void Scene::setXmlData(const XmlNode &node) {
	const ObjectIdList &ids = g_ngi->_gameProject->_objectIds;

	_currentEntranceId = ids.find(node.attrStr("entrance", ""));
	_runningQueueId = node.attrInt("interruptQueue", -1);
	const XmlVector2 scroll = node.attrVector2("scroll", 0.0f, 0.0f);
	_x = scroll.x;
	_y = scroll.y;

	for (uint i = 0; i < node.childCount(); i++) {
		const XmlNode &child = node[i];
		const Common::String &name = child.name();
		VisibleObject *object = nullptr;

		if (name == "PICTURE") {
			object = findPictureObjectById(static_cast<int>(ids.find(child.attrStr("id", ""))), child.attrInt("copy", 0));
		} else if (name == "SELECTION") {
			const int id = static_cast<int>(ids.find(child.attrStr("id", "")));
			const int copy = child.attrInt("copy", 0);

			for (Selection *selection : _selections) {
				if (selection->_id == id && selection->_copyId == copy)
					object = selection;
			}
		} else if (name == "ANI") {
			object = findAniObjectById(static_cast<int>(ids.find(child.attrStr("id", ""))), child.attrInt("copy", 0));
		} else if (name == "ADDANI") {
			const int id = static_cast<int>(ids.find(child.attrStr("id", "")));
			const int copy = child.attrInt("copy", 0);
			object = findVisibleObject(id, copy);
			if (object) {
				object->setXmlData(child);
			} else if (Scene *owner = g_ngi->findScene(static_cast<int>(ids.find(child.attrStr("scene", ""))))) {
				// the owner scene makes the copy and this scene takes it into its roaming map
				VisibleObject *roamer = owner->findVisibleObject(id, copy);
				if (!roamer) {
					AniObject *base = owner->findAniObjectById(id, 0);
					if (!base) {
						warning("Scene::setXmlData: the animation %d of the scene %d is not found", id, owner->_sceneId);
						continue;
					}
					AniObject *ani = base->copy();
					owner->addGameObject(ani);
					roamer = ani;
				}
				addRoamingObject(roamer, false);
				roamer->setXmlData(child);
				continue;
			}

			for (uint j = 0; j < child.childCount(); j++) {
				if (child[j].name() != "ROAMING_PARAMS")
					continue;

				RoamingObjectParam param;
				const uint paramId = child[j].attrInt("id", 0);
				param._flags = child[j].attrInt("flags", 0);
				param._staticId = child[j].attrInt("static", 0);
				const XmlVector2 center = child[j].attrVector2("center", 0.0f, 0.0f);
				param._center = Vector2{ center.x, center.y };
				param._z = child[j].attrFloat("z", 0.0f);
				param._mirror = child[j].attrBool("mirror", false);
				insertRoamingParam(paramId, param);
			}
			continue;
		} else if (name == "ADDPIC") {
			const int id = static_cast<int>(ids.find(child.attrStr("id", "")));
			const int copy = child.attrInt("copy", 0);
			object = findPictureObjectById(id, copy);
			if (!object) {
				if (Scene *owner = g_ngi->findScene(static_cast<int>(ids.find(child.attrStr("scene", ""))))) {
					VisibleObject *roamer = owner->findVisibleObject(id, copy);
					if (!roamer) {
						PictureObject *base = owner->findPictureObjectById(id, 0);
						if (!base) {
							warning("Scene::setXmlData: the picture %d of the scene %d is not found", id, owner->_sceneId);
							continue;
						}
						PictureObject *picture = new PictureObject(base);
						owner->addGameObject(picture);
						roamer = picture;
					}
					addRoamingObject(roamer, false);
					roamer->setXmlData(child);
				}
				continue;
			}
		} else if (name == "BEHAVIORCONTROLLER") {
			// no null check in the original
			if (_behaviorController)
				_behaviorController->setXmlData(child);
			continue;
		}

		if (object)
			object->setXmlData(child);
	}
}

// CScene::CleanXml (121770)
void Scene::cleanXml() {
	if (!_xmlDocument) {
		Fullpipe::warnOnce("CScene::CleanXml: the scene has no document");
		return;
	}

	const XmlNode &design = _xmlDocument->child("SCENE");

	clearRoamingParams();
	setXmlData(design);
	if (_objectBuilder)
		_objectBuilder->cleanXml(design);
	_runningQueueId = -1;
	if (_controller)
		_controller->cleanXml();
}

void Scene::renderMiddleLayer() {
	if (_controller)
		_controller->onRender(getPixelScroll());
	if (_guiManager)
		_guiManager->render(g_ngi->_backgroundSurface, Vector2{ _x, _y });
	if (_physListener)
		_physListener->render(); // CPhysListener::Render does nothing, objects draw themselves
}

void Scene::updateScrolling() {
	if (_messageQueueId && !_x && !_y) {
		MessageQueue *mq = g_ngi->_globalMessageQueueList->getMessageQueueById(_messageQueueId);

		if (mq)
			mq->update();

		_messageQueueId = 0;
	}

	// Might happen very early in the game
	if (!_pictureObjects.size())
		return;

	if (_x || _y) {
		int offsetX = 0;
		int offsetY = 0;

		if (_x < 0) {
			if (!g_ngi->_sceneRect.left && !(_pictureObjects[0]->_flags & 2))
				_x = 0;

			if (_x <= -g_ngi->_scrollSpeed) {
				offsetX = -g_ngi->_scrollSpeed;
				_x += g_ngi->_scrollSpeed;
			} else {
				_x = 0;
			}
		} else if (_x >= g_ngi->_scrollSpeed) {
			offsetX = g_ngi->_scrollSpeed;
			_x -= g_ngi->_scrollSpeed;
		} else {
			_x = 0;
		}

		if (_y > 0) {
			offsetY = g_ngi->_scrollSpeed;
			_y -= g_ngi->_scrollSpeed;
		}

		if (_y < 0) {
			offsetY -= g_ngi->_scrollSpeed;
			_y += g_ngi->_scrollSpeed;
		}

		g_ngi->_sceneRect.translate(offsetX, offsetY);
	}

	updateScrolling2();
}

void Scene::updateScrolling2() {
	if (_pictureObjects.size()) {
		int offsetY = 0;
		int offsetX = 0;

		const Dims dims = _pictureObjects[0]->getFullSize();
		const int flags = _pictureObjects[0]->_flags;

		if (g_ngi->_sceneRect.left < 0 && !(flags & 2))
			offsetX = -g_ngi->_sceneRect.left;

		if (g_ngi->_sceneRect.top < 0 && !(flags & 0x20))
			offsetY = -g_ngi->_sceneRect.top;

		if (g_ngi->_sceneRect.right > dims.x - 1 && g_ngi->_sceneRect.left > 0 && !(flags & 2))
			offsetX = dims.x - g_ngi->_sceneRect.right - 1;

		if (g_ngi->_sceneRect.bottom > dims.y - 1 && g_ngi->_sceneRect.top > 0 && !(flags & 0x20))
			offsetY = dims.y - g_ngi->_sceneRect.bottom - 1;

		g_ngi->_sceneRect.translate(offsetX, offsetY);
	}
}

VisibleObject *Scene::findGameObjectAtPos(int x, int y) {
	PictureObject *picture = findPictureObjectAtPos(x, y);
	AniObject *actor = findAniObjectAtPos(x, y);
	if (actor && (!picture || actor->_z < picture->_z))
		return actor;
	return picture;
}

AniObject *Scene::findAniObjectAtPos(int x, int y) {
	AniObject *res = nullptr;

	for (uint i = 0; i < _aniObjects.size(); i++) {
		AniObject *p = _aniObjects[i];

		if ((p->_objectFlags & (g_ngi->usesXMLProject() ? 2 : 0x100)) && (p->_flags & 4) &&
				p->hit(x, y) &&
				(!res || res->_z > p->_z))
			res = p;
	}

	return res;
}

PictureObject *Scene::findPictureObjectAtPos(int x, int y) {
	PictureObject *res = nullptr;

	Common::Array<PictureObject *> pictures(_pictureObjects);
	for (VisibleObject *object : _roamingObjects) {
		if (object->_objtype == kObjTypePictureObject)
			pictures.push_back(static_cast<PictureObject *>(object));
	}
	// Scene_findPictureObjectAtPos (404F50, 4315C0 of 200502): the list starts at the second picture
	for (uint i = (g_ngi->_gameVersion < 200408 || g_ngi->usesEngine2005()) ? 1 : 0; i < pictures.size(); i++) {
		PictureObject *p = pictures[i];
		if ((p->_objectFlags & (g_ngi->usesXMLProject() ? 2 : 0x100)) && (p->_flags & 4) &&
				p->hit(x, y) &&
				(!res || res->_z >= p->_z))
			res = p;
	}

	return res;
}

int Scene::getPictureObjectIdAtPos(int x, int y) {
	PictureObject *resp = nullptr;
	int res = 0;

	Common::Array<PictureObject *> pictures(_pictureObjects);
	for (VisibleObject *object : _roamingObjects) {
		if (object->_objtype == kObjTypePictureObject)
			pictures.push_back(static_cast<PictureObject *>(object));
	}
	for (uint i = 0; i < pictures.size(); i++) {
		PictureObject *p = pictures[i];
		if ((p->_objectFlags & (g_ngi->usesXMLProject() ? 2 : 0x100)) && (p->_flags & 4) &&
				p->hit(x, y) &&
				(!res || resp->_z >= p->_z)) {
			resp = p;
			res = p->_id;
		}
	}

	return res;
}

// CVisibleObject::VHit (11F680) of the shown object, and not flag 8
static bool visObjVHitInteract(VisibleObject *object, float x, float y) {
	return (object->_flags & 4) && object->visibleHit(x, y) && !(object->_objectFlags & 8);
}

// CScene::GetVisObjsVHitInteract (122A9C): the +176 list from its end into a set ordered by z
void Scene::getVisObjsVHitInteract(Common::Array<VisibleObject *> &result, float x, float y) {
	result.clear();
	for (uint i = _renderables.size(); i > 0; i--) {
		VisibleObject *object = _renderables[i - 1];
		if (!visObjVHitInteract(object, x, y))
			continue;
		// std::multiset with zCompare: ascending z, equal ones in insertion order
		uint position = result.size();
		while (position > 0 && result[position - 1]->_z > object->_z)
			position--;
		result.insert_at(position, object);
	}
}

// CScene::GetVisObjVHit (11FDE0): the first visible one from the end of the +176 list
VisibleObject *Scene::getVisObjVHit(int x, int y) {
	for (uint i = _renderables.size(); i > 0; i--) {
		if ((_renderables[i - 1]->_flags & 4) && _renderables[i - 1]->visibleHit(static_cast<float>(x), static_cast<float>(y)))
			return _renderables[i - 1];
	}
	return nullptr;
}

// CScene::GetVisObjVHitInteract (11FE6C): the first from the end of the +176 list
VisibleObject *Scene::getVisObjVHitInteract(int x, int y) {
	for (uint i = _renderables.size(); i > 0; i--) {
		if (visObjVHitInteract(_renderables[i - 1], x, y))
			return _renderables[i - 1];
	}
	return nullptr;
}

// an animation of the own map (+84) is not updated again as a roaming entry (D163)
static bool ownsAni(const Scene &scene, const AniObject *ani) {
	return Common::find(scene._aniObjects.begin(), scene._aniObjects.end(), ani) != scene._aniObjects.end();
}

bool Scene::update(int counterdiff) {
	debugC(6, kDebugDrawing, "Scene::update(%d)", counterdiff);

	bool changed = false;
	if (g_ngi->_gameVersion >= 201501) {
		// CScene::Update (120A3E): behaviors, queues check their current command, then objects move
		if (_shown) {
			if (_behaviorController)
				changed |= _behaviorController->update(counterdiff);
			uint key = 0;
			for (bool first = true; MessageQueue *queue = nextQueueByKey(first, key); first = false)
				queue->update(counterdiff);
			for (uint i = 0; i < _interactionQueues.size(); i++)
				_interactionQueues[i]->update(counterdiff);
			// the Update slot (31) of the pictures, selections and animations that move
			for (uint i = 0; i < _pictureObjects.size(); i++) {
				if (_pictureObjects[i]->_objectFlags & 2)
					changed |= _pictureObjects[i]->update(counterdiff);
			}
			for (uint i = 0; i < _selections.size(); i++) {
				if (_selections[i]->_objectFlags & 2)
					changed |= _selections[i]->update(counterdiff);
			}
			for (uint i = 0; i < _renderableAnis.size(); i++) {
				if (_renderableAnis[i]->_objectFlags & 2)
					changed |= _renderableAnis[i]->update(counterdiff);
			}
			// the roaming map after the animations; an own copy is updated once (D163)
			for (uint i = 0; i < _roamingObjects.size(); i++) {
				VisibleObject *object = _roamingObjects[i];
				if (!(object->_objectFlags & 2))
					continue;
				if (object->_objtype == kObjTypeStaticANIObject && ownsAni(*this, static_cast<AniObject *>(object)))
					continue;
				changed |= object->update(counterdiff);
			}
			if (_controller)
				_controller->onUpdate(counterdiff);
			if (_physListener)
				_physListener->update(counterdiff);
			if (_guiManager)
				changed |= _guiManager->update(counterdiff);
			if (_motion8Controller)
				_motion8Controller->update(counterdiff);
			if (_zController)
				_zController->update();
			if (_controller)
				_controller->onUpdateTop(counterdiff);
		}
		g_ngi->dialogController().update(counterdiff);
		getGameLoaderInteractionController()->onUpdate(counterdiff);
		removeObjectSafe();
		return changed;
	}
	return changed | updateObjects(counterdiff);
}

// CScene::GetCursorType (120C94); the object name next to the cursor is not shown
// CScene::GetCursorType (120C94)
int Scene::getCursorType(float x, float y) {
	if (g_ngi->_gameVersion >= 201501) {
		VisibleObject *object = _printTextOnCursor ? getVisObjVHit((int)x, (int)y) : nullptr;
		if (object)
			g_ngi->_inputController->setText(object->_title, _textOnCursorOfsX, _textOnCursorOfsY, _cursorFont);
		else
			g_ngi->_inputController->setText(Common::String(), 0.0f, -20.0f, g_ngi->getFont("dlg.xml"));
	}

	int type = 0;
	if (_controller && _controller->getCursorType(x, y) > 0)
		type = _controller->getCursorType(x, y);
	const int interactionType = getGameLoaderInteractionController()->getCursorType();
	if (type < interactionType)
		type = interactionType;
	if (_motion8Controller)
		type = _motion8Controller->getCursorType(x, y);
	if (_guiManager) {
		const int guiType = _guiManager->getCursorType(x, y, _x, _y);
		if (guiType != -1)
			type = guiType;
	}
	if (_controller && _controller->getCursorTypeTop(x, y) != -1)
		return _controller->getCursorTypeTop(x, y);
	return type;
}

// CScene::IsCursorObjectRender (11F6F4)
bool Scene::isCursorObjectRender(float x, float y) {
	if (_controller && !_controller->isCursorObjectRender(x, y))
		return false;
	if (_guiManager)
		return _guiManager->isCursorObjectRender(x, y, _x, _y);
	return true;
}

// the original keeps its objects in maps keyed by id | copy << 16
static bool lessByKey(const VisibleObject *a, const VisibleObject *b) {
	return ((uint16)a->_id | ((uint)a->_copyId << 16)) < ((uint16)b->_id | ((uint)b->_copyId << 16));
}

// CScene::RepopulateRenderables (123688): pictures, selections, animations, roaming objects
void Scene::getRenderables(Common::Array<VisibleObject *> &result) const {
	result.clear();
	Common::Array<VisibleObject *> group;
	for (PictureObject *picture : _pictureObjects)
		group.push_back(picture);
	Common::sort(group.begin(), group.end(), lessByKey);
	result.push_back(group);
	group.clear();
	for (Selection *selection : _selections)
		group.push_back(selection);
	Common::sort(group.begin(), group.end(), lessByKey);
	result.push_back(group);
	group.clear();
	for (AniObject *ani : _aniObjects)
		group.push_back(ani);
	Common::sort(group.begin(), group.end(), lessByKey);
	result.push_back(group);
	result.push_back(_roamingObjects);
}

// CScene::FindAniObject (11F8A8): no flag test, only the hit; of equal z the first wins
VisibleObject *Scene::findAniObjectAt(float x, float y) {
	float lowestZ = 1000.0f;
	VisibleObject *found = nullptr;
	Common::Array<VisibleObject *> group;
	for (AniObject *ani : _aniObjects)
		group.push_back(ani);
	Common::sort(group.begin(), group.end(), lessByKey);
	group.push_back(_roamingObjects);
	for (VisibleObject *object : group) {
		if (object->visibleHit(x, y) && lowestZ > object->_z) {
			lowestZ = object->_z;
			found = object;
		}
	}
	return found;
}

// CScene::FindPictureObject (11F94C): as FindAniObject, over the pictures
VisibleObject *Scene::findPictureObjectAt(float x, float y) {
	float lowestZ = 1000.0f;
	VisibleObject *found = nullptr;
	Common::Array<VisibleObject *> group;
	for (PictureObject *picture : _pictureObjects)
		group.push_back(picture);
	Common::sort(group.begin(), group.end(), lessByKey);
	group.push_back(_roamingObjects);
	for (VisibleObject *object : group) {
		if (object->visibleHit(x, y) && lowestZ > object->_z) {
			lowestZ = object->_z;
			found = object;
		}
	}
	return found;
}

// CScene::IsAnyoneMoves (11FD24)
bool Scene::isAnyoneMoves() const {
	for (const AniObject *ani : _aniObjects) {
		if (ani->currMovement())
			return true;
	}
	return false;
}

// CScene::IsQueuesProcessed (11FB98): a queue that is not stopped (interaction queues first)
bool Scene::isQueuesProcessed(bool ignoreInterruptState3) const {
	if (g_ngi->_gameVersion >= 201501) {
		for (uint i = 0; i < _interactionQueues.size(); i++) {
			const MessageQueue *queue = _interactionQueues[i];
			if (queue->_state != 0 && (!ignoreInterruptState3 || queue->_interruptState != 3))
				return true;
		}
		for (uint i = 0; i < _madeQueues.size(); i++) {
			const MessageQueue *queue = _madeQueues[i];
			if (queue->_state != 0 && (!ignoreInterruptState3 || queue->_interruptState != 3))
				return true;
		}
		for (uint i = 0; i < _messageQueues.size(); i++) {
			const MessageQueue *queue = _messageQueues[i];
			if (queue->_state != 0 && (!ignoreInterruptState3 || queue->_interruptState != 3))
				return true;
		}
		for (const QueueEntry &entry : _requeued) {
			if (entry._queue->_state != 0 && (!ignoreInterruptState3 || entry._queue->_interruptState != 3))
				return true;
		}
		return false;
	}
	for (const MessageQueue *queue : *g_ngi->_globalMessageQueueList) {
		if (queue->_scene == this && !queue->_isFinished && (!ignoreInterruptState3 || queue->_interruptState != 3))
			return true;
	}
	return false;
}

bool Scene::isQueueRunning(int queueId) {
	const MessageQueue *queue = findMessageQueue(queueId);
	return queue && queue->_state != 0;
}

bool Scene::isQueueStarted(int queueId) {
	const MessageQueue *queue = findMessageQueue(queueId);
	return queue && queue->_curIndex != -1;
}

void Scene::stopQueue(int queueId) {
	if (MessageQueue *queue = findMessageQueue(queueId))
		queue->stop(false);
}

bool Scene::ownsQueue(const MessageQueue *queue) const {
	return Common::find(_messageQueues.begin(), _messageQueues.end(), queue) != _messageQueues.end() ||
		Common::find(_madeQueues.begin(), _madeQueues.end(), queue) != _madeQueues.end() ||
		Common::find(_interactionQueues.begin(), _interactionQueues.end(), queue) != _interactionQueues.end();
}

// CScene::HowManyQueuesProcessed (11FBFE)
int Scene::howManyQueuesProcessed() const {
	int count = 0;
	for (uint i = 0; i < _interactionQueues.size(); i++)
		count += _interactionQueues[i]->_state != 0;
	for (uint i = 0; i < _madeQueues.size(); i++)
		count += _madeQueues[i]->_state != 0;
	for (uint i = 0; i < _messageQueues.size(); i++)
		count += _messageQueues[i]->_state != 0;
	for (const QueueEntry &entry : _requeued)
		count += entry._queue->_state != 0;
	return count;
}

// CScene::TryInterruptQueues (11FC50): true when no queue is left (interrupt state 3 aside)
bool Scene::tryInterruptQueues() {
	for (uint i = 0; i < _interactionQueues.size(); i++) {
		if (_interactionQueues[i]->_state != 0)
			_interactionQueues[i]->tryInterrupt();
	}
	if (g_ngi->_gameVersion >= 201501) {
		uint key = 0;
		for (bool first = true; MessageQueue *queue = nextQueueByKey(first, key); first = false) {
			if (queue->_state != 0)
				queue->tryInterrupt();
		}
	} else {
		for (uint i = 0; i < _madeQueues.size(); i++) {
			if (_madeQueues[i]->_state != 0)
				_madeQueues[i]->tryInterrupt();
		}
		for (uint i = 0; i < _messageQueues.size(); i++) {
			if (_messageQueues[i]->_state != 0)
				_messageQueues[i]->tryInterrupt();
		}
	}
	return !isQueuesProcessed(true);
}

// CScene::CanInterruptQueues (11FCB2)
bool Scene::canInterruptQueues() const {
	for (uint i = 0; i < _interactionQueues.size(); i++) {
		MessageQueue *queue = _interactionQueues[i];
		if (queue->_state != 0 && !queue->canInterrupt() && queue->_interruptState != 3)
			return false;
	}
	for (uint i = 0; i < _madeQueues.size(); i++) {
		MessageQueue *queue = _madeQueues[i];
		if (queue->_state != 0 && !queue->canInterrupt() && queue->_interruptState != 3)
			return false;
	}
	for (uint i = 0; i < _messageQueues.size(); i++) {
		MessageQueue *queue = _messageQueues[i];
		if (queue->_state != 0 && !queue->canInterrupt() && queue->_interruptState != 3)
			return false;
	}
	for (const QueueEntry &entry : _requeued) {
		if (entry._queue->_state != 0 && !entry._queue->canInterrupt() && entry._queue->_interruptState != 3)
			return false;
	}
	return true;
}

bool Scene::updateObjects(int counterdiff) {
	bool changed = false;
	if (_guiManager)
		changed |= _guiManager->update(counterdiff);
	for (uint i = 0; i < _renderableAnis.size(); i++)
		changed |= _renderableAnis[i]->update(counterdiff);
	for (AniObject *ani : getRoamingAnis())
		changed |= ani->update(counterdiff);
	// CScene::Update: after the objects and the GUI: physics, 8 direction controller, z controller
	if (_physListener)
		_physListener->update(counterdiff);
	if (_zController)
		_zController->update();
	return changed;
}

void Scene::drawContent(int minPri, int maxPri, bool drawBg) {
	if (!_pictureObjects.size() && !_bigPictureXDim)
		return;

	if (_palette.size) {
		g_ngi->_globalPalette = &_palette;
	}

	debugC(1, kDebugDrawing, "Scene::drawContent(>%d, <%d, %d)", minPri, maxPri, drawBg);

	sortRenderables(_pictureObjects, 1);

	if (minPri == -1 && _pictureObjects.size())
		minPri = _pictureObjects.back()->_z - 1;

	if (maxPri == -1)
		maxPri = 60000;

	debugC(1, kDebugDrawing, "-> Scene::drawContent(>%d, <%d, %d)", minPri, maxPri, drawBg);

	Dims dims;

	debugC(1, kDebugDrawing, "_bigPict: %d objlist: %d", _bigPictureXDim, _pictureObjects.size());

	if (drawBg && _bigPictureXDim && _pictureObjects.size()) {

		dims = _bigPictureArray[0]->getDimensions();

		int width = dims.x;
		int height = dims.y;

		debugC(8, kDebugDrawing, "w: %d h:%d", width, height);

		dims = _pictureObjects[0]->getFullSize();

		debugC(8, kDebugDrawing, "w2: %d h2:%d", dims.x, dims.y);

		int bgStX = g_ngi->_sceneRect.left % dims.x;

		if (bgStX < 0)
			bgStX += dims.x;

		int bgNumX = bgStX / width;
		int bgOffsetX = bgStX % width;

		int bgStY = g_ngi->_sceneRect.top % dims.y;

		if (bgStY < 0)
			bgStY += dims.y;

		int bgNumY = bgStY / height;
		int bgOffsetY = bgStY % height;

		int bgPosX = g_ngi->_sceneRect.left - bgOffsetX;

		if (bgPosX < g_ngi->_sceneRect.right - 1) {
			for (;;) {
				uint v25 = bgNumY;
				for (int y = g_ngi->_sceneRect.top - bgOffsetY; y < g_ngi->_sceneRect.bottom - 1;) {
					BigPicture *v27 = getBigPicture(bgNumX, v25);
					v27->render(bgPosX, y, 0, 0);
					y += v27->getDimensions().y;
					v25++;

					if (v25 >= _bigPictureYDim) {
						if (!(_pictureObjects[0]->_flags & 0x20))
							break;
						v25 = 0;
					}
				}
				dims = getBigPicture(bgNumX, 0)->getDimensions();
				int oldx = dims.x + bgPosX;
				bgPosX += dims.x;
				bgNumX++;

				if (bgNumX >= (int)_bigPictureXDim) {
					if (!(_pictureObjects[0]->_flags & 0x2))
						break;
					bgNumX = 0;
				}
				if (oldx >= g_ngi->_sceneRect.right - 1)
					break;
			}
		}
	}


	// Scene_drawContent (42C590): the 2005 build draws from the head of the list
	for (uint i = g_ngi->usesEngine2005() ? 0 : 1; i < _pictureObjects.size(); i++) {
		PictureObject *obj = _pictureObjects[i];

		if (obj->_z < minPri || obj->_z >= maxPri)
			continue;

		int objX = obj->_x;
		int objY = obj->_y;

		debugC(8, kDebugDrawing, "obj: %d %d", objX, objY);

		dims = obj->getFullSize();

		int width = dims.x;
		int height = dims.y;

		if (obj->_flags & 8) {
			while (objX > g_ngi->_sceneRect.right) {
				objX -= width;
				obj->setPos(objX, objY);
			}
			for (int j = width + objX; width + objX < g_ngi->_sceneRect.left; j = width + objX) {
				objX = j;
				obj->setPos(j, objY);
			}
		}

		if (obj->_flags & 0x10) {
			while (objY > g_ngi->_sceneRect.bottom) {
				objY -= height;
				obj->setPos(objX, objY);
			}
			for (int j = objY + height; objY + height < g_ngi->_sceneRect.top; j = objY + height) {
				objY = j;
				obj->setPos(objX, j);
			}
		}
		if (obj->_flags & 4)
			obj->render();

		if (obj->_flags & 2) {
			if (objX > g_ngi->_sceneRect.left) {
				obj->setPos(objX - width, objY);
				obj->render();
				obj->setPos(objX, objY);
			}
			if (width + objX < g_ngi->_sceneRect.right) {
				obj->setPos(width + objX, objY);
				obj->render();
				obj->setPos(objX, objY);
			}
		}

		if (obj->_flags & 0x20) {
			if (objY > g_ngi->_sceneRect.top) {
				obj->setPos(objX, objY - height);
				obj->render();
				obj->setPos(objX, objY);
			}
			if (height + objY < g_ngi->_sceneRect.bottom) {
				obj->setPos(objX, height + objY);
				obj->render();
				obj->setPos(objX, objY);
			}
		}
	}
}

} // End of namespace NGI
