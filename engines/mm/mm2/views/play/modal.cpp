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
#include "mm/mm2/data/resident.h"
#include "mm/mm2/gfx/windows.h"
#include "mm/mm2/metaengine.h"
#include "mm/mm2/mm2.h"
#include "mm/mm2/sound.h"
#include "mm/mm2/timing.h"
#include "mm/mm2/views/play/modal.h"
#include "mm/mm2/views/play/monster_animation.h"
#include "mm/mm2/views/play/panels.h"
#include "mm/mm2/views/play/script_services.h"
#include "mm/mm2/views/views.h"

namespace MM {
namespace MM2 {
namespace Views {

bool EffectPlayback::advance(uint32 now) {
	if ((int32)(now - deadline()) < 0)
		return false;
	if (_playing) {
		_playing = false;
		if (g_engine->playView().hasPendingKey()) {
			if (g_engine->playResidentState()[Data::kPanelMode] == Data::kCombatPanel)
				g_engine->playView().pollKey();
			return true;
		}
	}
	if (!_ready && !_cursor.next(_note))
		return true;
	if (g_engine->_sound->isEffectPlaying() && now - _noteEnd < 500) {
		_ready = true;
		_drainPoll = now + 1;
		return false;
	}
	_ready = false;
	g_engine->_sound->queueEffectTone(_note.frequency, _note.ticks);
	_noteEnd = now + timerTicksToMillis(_note.ticks);
	_playing = true;
	return false;
}

void EffectPlayback::start(const SoundEffectCursor &cursor, uint32 now) {
	_cursor = cursor;
	_noteEnd = now;
	_playing = _ready = false;
}

bool PlayInput::advanceEffect(uint32 now) {
	if (!_afterEffect || !_effect.advance(now))
		return true;
	std::function<bool()> resume;
	resume.swap(_afterEffect);
	return resume();
}

bool PlayInput::playEffect(int16 effect, std::function<bool()> resume) {
	assert(!effectPending());
	const auto &state = g_engine->playResidentState();
	SoundEffectCursor cursor;
	if (!cursor.start(effect, state[Data::kSoundEnabled], state[Data::kWalkBeepEnabled]))
		return false;
	const uint32 now = g_system->getMillis();
	_effect.start(cursor, now);
	if (_effect.advance(now))
		return resume();
	_afterEffect = resume;
	return true;
}

void PlayInput::queueInput(const Common::Event &event) {
	g_engine->_views->_play.bufferEvent(event);
	inputReady();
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

bool PlayInput::msgKeypress(const Graphics::Views::KeypressMessage &msg) {
	Common::Event event;
	event.type = Common::EVENT_KEYDOWN;
	event.kbd = msg;
	queueInput(event);
	return true;
}

uint16 CommandDialog::pollKey() const {
	return g_engine->playView().pollKey();
}

bool CommandDialog::SceneKeyWait::poll(bool monster, uint16 &key, uint32 now, bool pollBacklog) {
	key = 0;
	const uint32 pollTicks = 5, indoorPolls = 17, monsterPolls = 3;
	if ((int32)(now - nextPoll) < 0)
		return true;
	if (now - nextPoll >= timerTicksToMillis(indoorPolls * pollTicks))
		nextPoll = now;
	while ((int32)(now - nextPoll) >= 0) {
		if (!pollsLeft) {
			if (monster) {
				const Gfx::AnimationResult result = g_engine->playView().monsterAnimation().advance(animation, key);
				if (result != Gfx::kAnimationWait) {
					completed = result == Gfx::kAnimationDone;
					return completed;
				}
			} else {
				g_engine->mapView().advanceSprites();
			}
			pollsLeft = monster ? monsterPolls : indoorPolls;
		}
		const uint32 poll = nextPoll;
		nextPoll = g_engine->_timerOrigin + timerWaitEnd(poll - g_engine->_timerOrigin, pollTicks);
		--pollsLeft;
		if (pollBacklog || (int32)(now - nextPoll) < 0) {
			key = g_engine->playView().pollKey();
			if (key) {
				if (pollBacklog)
					nextPoll = poll;
				if (!monster)
					return true;
				return g_engine->playView().monsterAnimation().advance(animation, key) == Gfx::kAnimationDone;
			}
		}
	}
	return true;
}

void CommandDialog::SceneKeyWait::start(uint32 now) {
	animation = Gfx::AnimationPlayback();
	nextPoll = now;
	pollsLeft = 0;
	completed = false;
}

bool CommandDialog::pollCursorKey(uint32 &nextPoll, uint16 &key) const {
	key = 0;
	const uint32 now = g_system->getMillis();
	if ((int32)(now - nextPoll) < 0)
		return true;
	ScriptServices &service = scripts();
	byte *resident = g_engine->playResidentState().data();
	uint16 flags = 0;
	ScriptServices::WindowInput input(service, flags, service.centeredWindow, service.textColor, 0);
	key = pollKey();
	if (key)
		return input.writeCharacter(' ') && (key != 0x1b || input.mixEscapeTime());
	uint16 frame = READ_LE_UINT16(resident + Data::kPromptFrameIndex);
	if (!drawInputCursorFrame(frame, input))
		return false;
	WRITE_LE_UINT16(resident + Data::kPromptFrameIndex, frame);
	nextPoll += timerTicksToMillis(50);
	if ((int32)(now - nextPoll) >= 0)
		nextPoll = now + timerTicksToMillis(50);
	return true;
}

void CommandDialog::returnToPlay() {
	close();
	if (g_engine->focusedView())
		g_engine->focusedView()->tick();
}

ScriptServices &CommandDialog::scripts() const {
	return *g_engine->playView()._scriptServices;
}

bool ServiceDialog::beginDialog() {
	assert(_input == kNone && !_opening);
	_opening = true;
	addView();
	if (!_started && g_engine->focusedView() == this)
		endDialog();
	return _started;
}

bool ServiceDialog::msgFocus(const Graphics::Views::FocusMessage &msg) {
	if (!_opening)
		return true;

	_opening = false;
	_time = g_system->getMillis();
	_started = startDialog();
	return _started;
}

void ServiceDialog::drawNumberPrompt(const char *prompt) {
	ScriptServices &service = scripts();
	if (_input != kNumber) {
		service.drawCenteredMessage(prompt);
		return;
	}

	g_engine->panelsView().drawCenteredPlayMessage(prompt);
	Gfx::Windows &windows = g_engine->getScreen()->windows();
	for (uint i = 0; i < _length; ++i)
		windows.writeCharacter(_digits[i]);
}

bool ServiceDialog::endDialog() {
	assert(g_engine->focusedView() == this);
	_input = kNone;
	close();
	return true;
}

bool ServiceDialog::playSound(int16 effect, std::function<bool()> resume) {
	const uint32 before = g_system->getMillis();
	return playEffect(effect, [this, before, resume]() {
		const uint32 now = g_system->getMillis();
		if (now != before)
			_time = now;
		return resume();
	});
}

void ServiceDialog::present() {
	redraw();
	g_engine->drawElements();
}

bool ServiceDialog::waitChild() {
	_input = kChild;
	return true;
}

bool ServiceDialog::waitCursor(byte column, byte row) {
	_input = kCursor;
	_column = column;
	_row = row;
	_deadline = _time;
	return true;
}

bool ServiceDialog::waitIndoor() {
	_input = kIndoor;
	_scene.start(_time);
	return true;
}

bool ServiceDialog::waitKey() {
	_input = kRaw;
	return true;
}

bool ServiceDialog::waitKeyboard(uint16 count) {
	_input = kTimer;
	_polls = (uint16)(count * 2) + 1U;
	_deadline = _time;
	return true;
}

bool ServiceDialog::waitMonster() {
	_input = kMonster;
	_scene.start(_time);
	return true;
}

bool ServiceDialog::waitNumber(Gfx::TextWindowState &window, byte maxDigits) {
	_numberWindow = &window;
	_maxDigits = maxDigits;
	_length = 0;
	_input = kNumber;
	_deadline = _time;
	return true;
}

bool ServiceDialog::waitTicks(uint16 ticks) {
	_input = kDelay;
	_deadline = g_engine->_timerOrigin + timerWaitEnd(_time - g_engine->_timerOrigin, ticks);
	return true;
}

bool ServiceDialog::waitWindowCursor() {
	_input = kWindowCursor;
	_deadline = _time;
	return true;
}

bool ServiceDialog::advance(uint32 now) {
	while (!g_engine->shouldQuit() && g_engine->focusedView() == this && (_input != kNone || effectPending())) {
		if (effectPending())
			return advanceEffect(now);
		uint16 key = 0;
		switch (_input) {
		case kMonster:
		case kIndoor: {
			g_engine->_serviceAnimationPoll = _input == kMonster;
			const bool ok = _scene.poll(_input == kMonster, key, now, true);
			g_engine->_serviceAnimationPoll = false;
			if (!ok)
				return false;
			if (!key && !_scene.completed)
				return true;
			_time = _scene.nextPoll;
			break;
		}
		case kRaw:
			key = pollKey();
			if (!key)
				return true;
			_time = now;
			break;
		case kWindowCursor: {
			if ((int32)(now - _deadline) < 0) return true;
			_time = _deadline;
			Gfx::Windows &window = g_engine->getScreen()->windows();
			const uint16 saved = window.cursorAdvance();
			window.setCursorAdvance(0);
			byte *state = g_engine->playResidentState().data();
			key = pollKey();
			if (key) {
				window.writeCharacter(' ');
			} else {
				const uint16 frame = READ_LE_UINT16(state + Data::kPromptFrameIndex);
				window.writeCharacter(state[(uint16)(Data::kPromptFrames + frame)]);
				WRITE_LE_UINT16(state + Data::kPromptFrameIndex, frame == 7 ? 0 : frame + 1);
				_deadline = g_engine->_timerOrigin + timerWaitEnd(_time - g_engine->_timerOrigin, 50);
			}
			window.setCursorAdvance(saved);
			g_engine->updateScreen();
			if (!key) return true;
			if (key == 0x1b && !scripts().mixDosClock()) return false;
			break;
		}
		case kCursor:
		case kNumber: {
			if ((int32)(now - _deadline) < 0)
				return true;
			ScriptServices &service = scripts();
			Gfx::TextWindowState window{0, 0, 39, 24, _column, _row, false};
			uint16 flags = 0;
			Gfx::TextWindowState &target = _input == kNumber ? *_numberWindow : window;
			ScriptServices::WindowInput input(service, flags, target, service.textColor, 0);
			_time = _deadline;
			key = pollKey();
			if (!key) {
				byte *state = g_engine->playResidentState().data();
				uint16 frame = READ_LE_UINT16(state + Data::kPromptFrameIndex);
				if (!drawInputCursorFrame(frame, input))
					return false;
				WRITE_LE_UINT16(state + Data::kPromptFrameIndex, frame);
				_deadline = g_engine->_timerOrigin + timerWaitEnd(_time - g_engine->_timerOrigin, 50);
				if ((int32)(now - _deadline) >= 0)
					_deadline = g_engine->_timerOrigin + timerWaitEnd(now - g_engine->_timerOrigin, 50);
				return true;
			}
			if (!input.writeCharacter(' ') || (key == 0x1b && !input.mixEscapeTime()))
				return false;
			if (_input == kNumber) {
				uint16 number = 0;
				flags = READ_LE_UINT16(&g_engine->playResidentState()[Data::kTextCursorAdvanceEnabled]);
				const TextInputAction action = processNumericInput(key, _digits, _maxDigits, _length, number);
				if (action == kTextAppend && !input.writeCharacter((byte)key))
					return false;
				if (action == kTextErase && !target.eraseCharacters(1, input))
					return false;
				if (action != kTextComplete && action != kTextCancel)
					continue;
				key = number;
			}
			break;
		}
		case kTimer:
			if ((int32)(now - _deadline) < 0)
				return true;
			_time = _deadline;
			if (_polls) {
				key = pollKey();
				if (!key) {
					--_polls;
					_deadline = g_engine->_timerOrigin + timerWaitEnd(_time - g_engine->_timerOrigin, 5);
					continue;
				}
			}
			break;
		case kDelay:
			if ((int32)(now - _deadline) < 0)
				return true;
			_time = _deadline;
			break;
		case kChild:
			_time = now;
			break;
		default:
			return false;
		}
		_input = kNone;
		if (!handleInput(key))
			return false;
	}
	return true;
}

void ServiceDialog::queueInput(const Common::Event &event) {
	if (!_dispatching && _input != kNone && _input != kChild) {
		_dispatching = true;
		const bool ok = advance(g_system->getMillis() - 1);
		_dispatching = false;
		if (!ok && !g_engine->shouldQuit())
			error("MM2: Failed to advance %s", getName().c_str());
	}
	PlayInput::queueInput(event);
}

bool ServiceDialog::nextInputPoll(uint32 &deadline) const {
	if (_input == kMonster || _input == kIndoor)
		deadline = _scene.nextPoll;
	else if (_input == kTimer)
		deadline = _deadline;
	else
		return false;
	return true;
}

bool ServiceDialog::tick() {
	if (_dispatching || g_engine->focusedView() != this)
		return true;
	_dispatching = true;
	const bool ok = advance(g_system->getMillis());
	_dispatching = false;
	if (!ok && !g_engine->shouldQuit())
		error("MM2: Failed to advance %s", getName().c_str());
	if (!g_engine->shouldQuit() && _input == kNone && g_engine->focusedView() && g_engine->focusedView() != this)
		g_engine->focusedView()->tick();
	return true;
}

} // namespace Views
} // namespace MM2
} // namespace MM
