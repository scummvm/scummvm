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
#include "ngi/utils.h"
#include "ngi/gfx.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/fullpipe/constants.h"
#include "ngi/fullpipe/waitscreen.h"

namespace NGI {

WaitScreenController::WaitScreenController(int sceneId) : ISceneController(sceneId) {
}

// CWaitScreenController::OnShow (1A6934)
void WaitScreenController::onShow() {
	_bar = _scene->findAniObjectById(ANI_PBAR, 0);
	_bar->startMovement(MV_PBAR_RUN, 0, -1);
	_bar->setPos(337, 456);
	_bar->_flags |= 4;
	const Movement *movement = _bar->getMovement(MV_PBAR_RUN);
	_lastFrame = (int)movement->_phases.size() - 1;
}

// CWaitScreenController::OnUpdate (1A67A4): SetCurFrame(lastFrame * percent / 1000, 0, 0)
void WaitScreenController::onUpdate(uint32 percent) {
	if (_bar)
		_bar->setCurFrame(_lastFrame * (int)percent / 1000, false, false);
}

// CGame::DoSetScene: CPreloadManager::LoadScene(1) (the PRELOAD item is ANI_PBAR with MV_PBAR_RUN) and the OnShow of the wait screen. The phases are loaded after
// the OnShow here: the StartMovement of a bar that is shown the second time rewinds it, which frees its phases (the original has the preload manager do it).
void showWaitScreen() {
	Scene *scene = g_ngi->_waitScreen;
	if (!scene)
		return;
	scene->onShow();
	for (const AniObject *ani : scene->_aniObjects) {
		for (const Movement *movement : ani->_movements) {
			for (Phase *phase : movement->_phases)
				phase->loadTexture();
		}
	}
}

// CGame::CallWaitScreen (FC1F0), CWaitScreen::Update (128448), CWaitScreen::Render (128568)
void callWaitScreen(uint percent) {
	static bool rendering = false;
	Scene *scene = g_ngi->_waitScreen;
	if (!scene)
		return;
	if (scene->_controller)
		scene->_controller->onUpdate(percent);
	if (rendering)
		return;
	rendering = true;
	g_ngi->_backgroundSurface.fillRect(Common::Rect(g_ngi->_backgroundSurface.w, g_ngi->_backgroundSurface.h), 0);
	scene->render();
	g_ngi->drawWidescreenBars();
	g_ngi->_system->copyRectToScreen(g_ngi->_backgroundSurface.getPixels(), g_ngi->_backgroundSurface.pitch, 0, 0, g_ngi->_backgroundSurface.w, g_ngi->_backgroundSurface.h);
	g_ngi->_system->updateScreen();
	// services the event queue, or macOS shows the wait cursor and does not paint
	Common::Event event;
	while (g_ngi->getEventManager()->pollEvent(event)) {
	}
	rendering = false;
}

} // End of namespace NGI
