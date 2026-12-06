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

#include "mm/mm2/views/views.h"
#include "mm/mm2/metaengine.h"
#include "mm/mm2/mm2.h"

namespace MM {
namespace MM2 {
namespace Views {

bool ScreenView::msgFocus(const Graphics::Views::FocusMessage &msg) {
	_pending = true;
	return true;
}

bool ScreenView::msgKeypress(const Graphics::Views::KeypressMessage &msg) {
	Common::Event event;
	event.type = Common::EVENT_KEYDOWN;
	event.kbd = msg;
	g_engine->queueEngineEvent(event);
	return true;
}

bool ScreenView::msgAction(const Graphics::Views::ActionMessage &msg) {
	Common::Event event;
	const Common::KeyState key = MetaEngine::getActionKeyState((KeybindingAction)msg._action);
	if (key.keycode != Common::KEYCODE_INVALID) {
		event.type = Common::EVENT_KEYDOWN;
		event.kbd = key;
	} else {
		event.type = Common::EVENT_CUSTOM_ENGINE_ACTION_START;
		event.customType = msg._action;
	}
	g_engine->queueEngineEvent(event);
	return true;
}

bool ScreenView::msgMouseDown(const Graphics::Views::MouseDownMessage &msg) {
	Common::Event event;
	event.type = msg._button == Graphics::Views::MouseMessage::MB_RIGHT ? Common::EVENT_RBUTTONDOWN :
		msg._button == Graphics::Views::MouseMessage::MB_MIDDLE ? Common::EVENT_MBUTTONDOWN :
		Common::EVENT_LBUTTONDOWN;
	event.mouse = msg._pos;
	g_engine->queueEngineEvent(event);
	return true;
}

bool ScreenView::tick() {
	if (!_pending || _running)
		return false;

	_pending = false;
	_running = true;
	runScreen();
	_running = false;
	if (g_engine->startPendingMenuLoad())
		replaceView("Play");
	return true;
}

void Intro::runScreen() {
	g_engine->showIntro();
	if (!g_engine->shouldQuit()) {
		g_engine->loadSpellMetadata();
		replaceView("MainMenu");
	}
}

void MainMenu::runScreen() {
	MetaEngine::setKeybindingMode(KBMODE_MENUS);
	if (g_engine->runMainMenu())
		replaceView("CharacterMenu");
}

void CharacterMenu::runScreen() {
	replaceView(g_engine->runMenu2() ? "Play" : "MainMenu");
}

void Play::runScreen() {
	g_engine->showPlayEntry();
	if (!g_engine->shouldQuit())
		replaceView("MainMenu");
}

} // namespace Views
} // namespace MM2
} // namespace MM
