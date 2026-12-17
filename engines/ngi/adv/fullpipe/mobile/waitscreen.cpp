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
#include "ngi/adv/fullpipe/constants.h"
#include "ngi/adv/fullpipe/mobile/waitscreen.h"

namespace NGI {

namespace Fullpipe {

WaitScreenController::WaitScreenController(int sceneId) : ISceneController(sceneId) {
}

// CWaitScreenController::OnShow (1A6934)
void WaitScreenController::onShow() {
	_bar = _scene->findAniObjectById(ANI_PBAR, 0);
	_bar->startMovement(MV_PBAR_RUN, 0, -1);
	_bar->setPositionF(337.0f, 456.0f);
	_bar->_flags |= 4;
	const Movement *movement = _bar->getMovement(MV_PBAR_RUN);
	_lastFrame = (int)movement->_phases.size() - 1;
}

// CWaitScreenController::OnUpdate (1A67A4): SetCurFrame(lastFrame * percent / 1000, 0, 0)
void WaitScreenController::onUpdate(uint32 percent) {
	_bar->setCurFrame(_lastFrame * (int)percent / 1000, false, false);
}

// CWaitScreen::CWaitScreen (128510): the scene 1
WaitScreen::WaitScreen(XmlNode *document) : Scene(1, document) {
}

// CWaitScreen::Init (128622)
void WaitScreen::init() {
	initFromDocument(); // CScene::Init
}

// CWaitScreen::Update (128448)
bool WaitScreen::update(int percent) {
	if (_controller)
		_controller->onUpdate(static_cast<uint32>(percent));
	return false;
}

// CWaitScreen::Render (128568): only while the game runs (+100) and outside a render (+101)
void WaitScreen::render(bool clear) {
	if (!g_ngi->_gameRunning || g_ngi->_renderLock)
		return;
	const bool lock = g_ngi->_renderLock;
	g_ngi->_renderLock = true;
	g_ngi->_backgroundSurface.fillRect(Common::Rect(g_ngi->_backgroundSurface.w, g_ngi->_backgroundSurface.h), 0); // CRender::Clear
	Scene::render(clear);
	// CRender::Present
	g_ngi->_render.drawWidescreenOfs();
	g_ngi->_system->copyRectToScreen(g_ngi->_backgroundSurface.getPixels(), g_ngi->_backgroundSurface.pitch, 0, 0, g_ngi->_backgroundSurface.w, g_ngi->_backgroundSurface.h);
	g_ngi->_system->updateScreen();
	// services the event queue, or macOS shows the wait cursor and does not paint
	Common::Event event;
	while (g_ngi->getEventManager()->pollEvent(event)) {
	}
	g_ngi->_renderLock = lock;
}

// CGame::CallWaitScreen (FC1F0)
void callWaitScreen(uint percent) {
	WaitScreen *scene = g_ngi->_waitScreen.get();
	if (!scene)
		return;
	scene->update(percent);
	scene->render();
}

} // End of namespace Fullpipe

} // End of namespace NGI
