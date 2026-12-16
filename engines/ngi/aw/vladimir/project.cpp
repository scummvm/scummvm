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
#include "ngi/aw/vladimir/framework.h"

// CVladimirProject: the project of vladimir.axml on top of the lostpilots project

namespace NGI {

namespace Vladimir {

using Lostpilots::CAwDynamicDxPicture;
using Lostpilots::CAwModalObject;
using Lostpilots::CAwPicture;
using Lostpilots::CHeroBase;
using Lostpilots::CRepository;
using Lostpilots::WinPoint;
using Lostpilots::isKindOf;

// CVladimirProject_ctor (41D2B0): the loading bar, the level start flag, the step of 20 ms
CVladimirProject::CVladimirProject() : _loadingBar(nullptr), _levelStart(1), _savedSfxVolume(0), _savedMusicVolume(0),
		_volumeSaved(0), _gameFontData(nullptr) {
	_updateAverage = 20;
	_loadingBar = static_cast<CAnimatedObject *>(Lostpilots::createObject("CCounter"));
}

// CVladimirProject_dtorBody (41D320)
CVladimirProject::~CVladimirProject() {
	for (uint i = 0; i < _owned.size(); i++)
		delete _owned[i];

	delete _loadingBar;
	free(_gameFontData);
}

// CVladimirProject_vf6 (41D570): the project handler, then the volume of the music dialog
int CVladimirProject::handleMessage(Command *msg, int parId) {
	if (CProject::handleMessage(msg, parId))
		return 1;

	if (msg->_cmd != 17)
		return 0;

	if (msg->_messageNum != 201) {
		if (msg->_messageNum == 641) {
			_volumeSaved = 0;

			return 1;
		}

		if (msg->_messageNum == 642) {
			Popovich::setMusicVolume(_savedMusicVolume);
			g_ngi->_sfxVolume = _savedSfxVolume;
			_volumeSaved = 0;

			return 1;
		}

		return 0;
	}

	// 427 is the id of the settings dialog
	if ((uint16)msg->_parentId == 427) {
		_savedMusicVolume = Popovich::getMusicVolume();
		_savedSfxVolume = g_ngi->_sfxVolume;
		_volumeSaved = 1;
	}

	return 1;
}

// Project_serialize (461930): m_LoadingBar follows the project members
int CVladimirProject::serialize(GameVar *node, int save, int flag) {
	CProject::serialize(node, save, flag);

	if (save || !flag)
		return 0;

	GameVar *bar = Lostpilots::findSubVar(node, "COUNTER", "m_LoadingBar");

	// guard: the loading bar is made by the constructor
	if (bar && _loadingBar)
		_loadingBar->serialize(bar, 0, flag);

	return 0;
}

// CVladimirProject_vf8 (41D3C0): the hero of the scene that is left goes from the repository
void CVladimirProject::beforeSceneChange(int sceneId, int targetId) {
	CScene *from = sceneId ? getSceneContainerById(sceneId) : static_cast<CScene *>(getCurrentSceneEntry());
	CScene *to = getSceneContainerById(targetId);

	if (!from)
		return;

	CGameObject *hero = from->getCurrentHero();

	if (!hero)
		return;

	if (!to || !isKindOf(to, "CVladimirScene") || static_cast<CVladimirScene *>(to)->_idHero != hero->getId())
		static_cast<CAnimatedObject *>(hero)->releaseFromRepo();
}

// CVladimirProject_vf10 (41D440): the heroes and pictures of the common scene load for the scene
void CVladimirProject::loadCommonObjects(CScene *scene, int sceneId) {
	if (!scene)
		return;

	CScene *target = getSceneContainerById(sceneId);
	CRepository *saved = _currentRepo;

	_currentRepo = getSceneById(scene->getId());

	for (int i = 0; i < (int)scene->_children.size(); i++) {
		CGameObject *child = scene->getChild(i);

		if (isKindOf(child, "CHeroKnyazVladimir")) {
			if (target && isKindOf(target, "CVladimirScene")) {
				if (child->getId() == static_cast<CVladimirScene *>(target)->_idHero)
					static_cast<CVisibleObject *>(child)->load();
			}
		} else if (isKindOf(child, "CVisibleObject")) {
			static_cast<CVisibleObject *>(child)->load();
		}
	}

	if (saved)
		_currentRepo = saved;
}

// Project_changeScene (463230): the scene of the id becomes the scene on the modal stack
int CVladimirProject::changeScene(int sceneId) {
	if (!sceneId) {
		CScene *entry = static_cast<CScene *>(getCurrentSceneEntry());

		if (entry && entry->loadScene())
			return 1;

		sceneId = getCurrentScene();
	}

	if (sceneId != getCurrentScene())
		_levelStart = 1;

	if (!sceneId)
		return 0;

	ModalEntry *slot = nullptr;

	for (Common::List<ModalEntry>::iterator it = _modals.begin(); it != _modals.end(); ++it) {
		if (it->_flags & 0x100) {
			slot = &*it;

			break;
		}
	}

	if (slot) {
		// guard: the entry has no scene when the change before did not finish
		if (slot->_object) {
			CScene *old = static_cast<CScene *>(slot->_object);
			const int repoId = old->_idRepo;

			unloadSceneContainer(old->getId());
			getSceneById(repoId)->clear();
		}

		slot->_object = nullptr;
	} else {
		ModalEntry entry;

		entry._flags = 0x100;
		entry._object = nullptr;
		_modals.push_back(entry);
		slot = &_modals.back();
	}

	if (_idCommonScene) {
		CScene *common = getSceneContainerById(_idCommonScene);

		slot->_object = common;
		_currentRepo = getSceneById(common->_idRepo);
		loadCommonObjects(common, sceneId);
		beginDraw(0.1f);
	}

	beginDraw(0.3f);

	CScene *scene = getSceneContainerById(sceneId);

	slot->_object = scene;
	_currentRepo = getSceneById(scene->_idRepo);

	if (_currentRepo)
		_currentRepo->resetDialogParts();

	beginDraw(0.7f);

	if (sceneId != _idCommonScene && _idCommonScene && !isKindOf(scene, "CAwDialog")) {
		CScene *common = getSceneContainerById(_idCommonScene);

		if (common) {
			scene->removeChildrenByFlags(0x80000000);

			for (uint i = 0; i < common->_children.size(); i++) {
				CGameObject *child = common->getChild(i);

				if (child->_flags < 0) {
					const bool hero = isKindOf(child, "CHero");

					if (hero)
						static_cast<CHeroBase *>(child)->resetState();

					if (isKindOf(scene, "CVladimirScene") && hero) {
						if (static_cast<CVladimirScene *>(scene)->_idHero == child->getId())
							scene->addChild(child);
					} else {
						scene->addChild(child);
					}
				}
			}
		}
	}

	if (_currentRepo && !_currentRepo->isLoaded())
		_currentRepo->load();

	beginDraw(0.92f);

	debug(1, "Vladimir: scene %d entered", sceneId);

	scene->load();
	scene->postLoad();
	loadSceneMusic(scene->getId());
	scene->setDebug(_sceneDebugFlag);

	// CVladimirProject_vf7 (41D380) with 0 does nothing, with 1 it saves the player data
	if (sceneId > _playerData._idLastSavedLevel && sceneId <= _playerData._idLastLevel) {
		_playerData._idLastSavedLevel = sceneId;
		_playerData.saveSettings();
	}

	_enterMenuValue = 0;

	return 1;
}

// Project_drawModalChain (463000): the loading picture and the loading bar
void CVladimirProject::drawModalChain(int idPicture, int x, int y, int mode, float progress) {
	if (!_screenBlock)
		return;

	WinPoint origin;

	origin.x = 0;
	origin.y = 0;

	CAwDynamicDxPicture *black = nullptr;

	if (mode == 1) {
		if (!_modals.empty() && _modals.front()._object)
			_modals.front()._object->draw(&_screenBlock);
	} else {
		black = new CAwDynamicDxPicture(800, 600, 0xFF000000);
		black->draw(&_screenBlock, &origin);
	}

	CAwPicture *picture = new CAwPicture();

	picture->setIdVis(idPicture);
	picture->setPosition(x, y);
	picture->draw(&_screenBlock, &origin);

	if (picture->_texture && _loadingBar) {
		_loadingBar->_disableDirec = 1;
		_loadingBar->postLoad();
		_loadingBar->load();
		CCounter_setProgress(_loadingBar, progress);

		origin.x = 0;
		origin.y = 0;
		_loadingBar->draw(&_screenBlock, &origin);

		g_ngi->presentRect(0, 0, g_ngi->_backgroundSurface.w, g_ngi->_backgroundSurface.h);
	}

	delete black;
	delete picture;
}

// Project_getGameFontInfo (4636B0): the game font with the colour 0
FontInfo *CVladimirProject::getGameFontInfo() {
	if (_gameFontInfo._file)
		return &_gameFontInfo;

	_gameFontData = Popovich::loadFileRaw(Common::Path(_gameFontFilename));

	if (_gameFontData) {
		ngiGetFntInfo(_gameFontData, &_gameFontInfo);
		_gameFontInfo._color = 0;
	}

	if (_gameFontInfo._file)
		return &_gameFontInfo;

	return nullptr;
}

// project_enterScene (462A70)
void project_enterScene(int id, int flag) {
	getProject()->enterScene(id, flag);
}

} // End of namespace Vladimir

} // End of namespace NGI
