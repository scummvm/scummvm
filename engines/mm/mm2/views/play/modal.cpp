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


#include "mm/mm2/metaengine.h"
#include "mm/mm2/mm2.h"
#include "mm/mm2/views/dialogs.h"
#include "mm/mm2/views/play/modal.h"

namespace MM {
namespace MM2 {
namespace Views {

PlayInput::Focus::Focus(PlayInput &view) : _view(view) {
	_view.addView();
}

PlayInput::Focus::~Focus() {
	if (Graphics::Views::g_events->focusedView() == &_view)
		_view.close();
}

void PlayInput::queueInput(const Common::Event &event) {
	g_engine->_views->_play.bufferEvent(event);
	inputReady();
}

bool PlayInput::msgKeypress(const Graphics::Views::KeypressMessage &msg) {
	Common::Event event;
	event.type = Common::EVENT_KEYDOWN;
	event.kbd = msg;
	queueInput(event);
	return true;
}

bool PlayInput::msgAction(const Graphics::Views::ActionMessage &msg) {
	Common::Event event;
	const Common::KeyState key = MetaEngine::getActionKeyState((KeybindingAction)msg._action);
	if (key.keycode != Common::KEYCODE_INVALID) {
		event.type = Common::EVENT_KEYDOWN;
		event.kbd = key;
	} else {
		event.type = Common::EVENT_CUSTOM_ENGINE_ACTION_START;
		event.customType = msg._action;
	}
	queueInput(event);
	return true;
}

bool PlayInput::msgMouseDown(const Graphics::Views::MouseDownMessage &msg) {
	Common::Event event;
	event.type = msg._button == Graphics::Views::MouseMessage::MB_RIGHT ? Common::EVENT_RBUTTONDOWN :
		msg._button == Graphics::Views::MouseMessage::MB_MIDDLE ? Common::EVENT_MBUTTONDOWN :
		Common::EVENT_LBUTTONDOWN;
	event.mouse = msg._pos;
	g_engine->_views->_play.bufferEvent(event);
	return true;
}

uint16 CommandDialog::pollKey() const {
	return g_engine->pollPlayKeyboard(false);
}

ScriptServices &CommandDialog::scripts() const {
	return *g_engine->_scriptServices;
}

void CommandDialog::returnToPlay() {
	close();
	g_engine->_views->_play.tick();
}

} // namespace Views
} // namespace MM2
} // namespace MM
