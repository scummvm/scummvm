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


#include "common/endian.h"
#include "common/system.h"
#include "mm/mm2/metaengine.h"
#include "mm/mm2/mm2.h"
#include "mm/mm2/timing.h"
#include "mm/mm2/views/dialogs.h"
#include "mm/mm2/views/play/modal.h"
#include "mm/mm2/views/play/script_services.h"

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

bool CommandDialog::pollCursorKey(uint32 &nextPoll, uint16 &key) const {
	key = 0;
	const uint32 now = g_system->getMillis();
	if (int32(now - nextPoll) < 0)
		return true;
	ScriptServices &service = scripts();
	byte *resident = g_engine->playResidentState().data();
	uint16 flags = 0; // The animated cursor overwrites the cell without advancing it.
	ScriptServices::WindowInput input(service, flags, service.centeredWindow, service.textColor, 0);
	key = pollKey();
	if (key)
		return input.writeCharacter(' ') && (key != 0x1b || input.mixEscapeTime());
	uint16 frame = READ_LE_UINT16(resident + 0x512);
	if (!drawInputCursorFrame(frame, input))
		return false;
	WRITE_LE_UINT16(resident + 0x512, frame);
	nextPoll += timerTicksToMillis(50);
	if (int32(now - nextPoll) >= 0)
		nextPoll = now + timerTicksToMillis(50);
	return true;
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
