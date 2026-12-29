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
#include "engines/util.h"
#include "graphics/cursorman.h"
#include "hollywood/runaway/runaway3/engine.h"

namespace Hollywood {
namespace Runaway3 {

RunawayEngine::RunawayEngine(OSystem *system, bool demo) : RunawayMenuEngine(system, "runaway3", 0),
		_demo(demo), _restoredContent(!demo && ConfMan.getBool("restored_content")),
		_random("runaway3"), _audio(_mixer, _random), _menu(_mixer, _strings, _audio) {
}

bool RunawayEngine::hasFeature(EngineFeature feature) const {
	return feature == kSupportsReturnToLauncher || feature == kSupportsSubtitleOptions ||
		feature == kSupportsSavingDuringRuntime || feature == kSupportsLoadingDuringRuntime;
}

bool RunawayEngine::running() const {
	return !_done && !shouldQuit() && _error.getCode() == Common::kNoError;
}

void RunawayEngine::fail(const char *message) {
	if (_error.getCode() == Common::kNoError)
		_error = Common::Error(Common::kReadingFailed, message);
}

Common::Error RunawayEngine::run() {
	const Graphics::PixelFormat format(2, 5, 6, 5, 0, 11, 5, 0, 0);
	initGraphics(kWidth, kHeight, &format);
	if (_system->getScreenFormat() != format)
		return Common::kUnsupportedColorMode;
	_screen.create(kWidth, kHeight, format);
	_actor.create(720, 720, Graphics::PixelFormat::createFormatRGBA32());
	if (!_audio.load(8) || !loadInterface())
		return Common::Error(Common::kReadingFailed, "Cannot load the Runaway 3 interface or dialogue");
	syncSoundSettings();
	CursorMan.pushCursor(nullptr, 0, 0, 0, 0, 0);
	_mouse = _eventMan->getMousePos();
	const int slot = ConfMan.hasKey("save_slot") ? ConfMan.getInt("save_slot") : -1;
	if (slot >= 0) {
		_error = loadGameState(slot);
	} else {
		_busy = true;
		const int boot = ConfMan.hasKey("boot_param") ? ConfMan.getInt("boot_param") : 0;
		if (_demo)
			startDemo();
		else if (boot == 9990)
			playEnding();
		else if (boot == 4)
			startChapter4();
		else if (boot == 6 || boot == 7013 || (boot >= 6010 && boot <= 6110 && findRoom(boot)))
			startChapter6(boot);
		else if (boot == 5)
			startChapter5();
		else if (boot == 3 || (boot >= 3010 && boot <= 3014) || (boot >= 3020 && boot <= 3025) ||
				boot == 3030 || (boot >= 3060 && boot <= 3063) || (boot >= 3070 && boot <= 3072) ||
				boot == 3080 || (boot >= 3090 && boot <= 3092) || (boot >= 3100 && boot <= 3103) ||
				boot == 3110 || boot == 3111 || boot == 3120 || boot == 3121 || (boot >= 3150 && boot <= 3158))
			startChapter3(boot);
		else if (boot == 2)
			startChapter2();
		else
			startChapter1(boot);
		_busy = false;
	}
	while (running()) {
		poll(true);
		if (running())
			tick();
	}
	CursorMan.popCursor();
	return _error;
}

bool RunawayEngine::hasItem(byte item) const {
	for (byte id : _state.items)
		if (id == item)
			return true;
	return false;
}

void RunawayEngine::clearChapterState() {
	// Mr Pendulo remembers earlier calls across the chapter transitions.
	const byte greeting = _state.flags[kHintGreeting];
	const byte next = _state.flags[kNextHintGreeting];
	_state = State();
	_state.flags[kHintGreeting] = greeting;
	_state.flags[kNextHintGreeting] = next;
}

void RunawayEngine::take(byte item, uint32 speech) {
	if (!hasItem(item))
		_state.items.push_back(item);
	const bool wasOpen = _inventory;
	_inventory = true;
	_spot = item;
	_audio.play("RESOURCE.S00", 1, Audio::Mixer::kSFXSoundType, _effect, 190);
	if (speech)
		speak(speech);
	_inventory = wasOpen;
	_spot = 0;
}

void RunawayEngine::removeItem(byte item) {
	for (uint i = 0; i < _state.items.size(); ++i) {
		if (_state.items[i] == item) {
			_state.items.remove_at(i);
			return;
		}
	}
}

bool RunawayEngine::poll(bool interactive) {
	Common::Event event;
	bool advance = false;
	while (_eventMan->pollEvent(event)) {
		switch (event.type) {
		case Common::EVENT_MOUSEMOVE:
			_mouse = event.mouse;
			break;
		case Common::EVENT_LBUTTONDOWN:
		case Common::EVENT_RBUTTONDOWN:
			_mouse = event.mouse;
			if (!interactive)
				advance = true;
			else
				click(event.type == Common::EVENT_RBUTTONDOWN);
			break;
		case Common::EVENT_CUSTOM_ENGINE_ACTION_START:
		case Common::EVENT_CUSTOM_ENGINE_ACTION_END:
			if (event.customType == kScrollLeft || event.customType == kScrollRight) {
				bool &scroll = event.customType == kScrollLeft ? _scrollLeft : _scrollRight;
				scroll = event.type == Common::EVENT_CUSTOM_ENGINE_ACTION_START;
				break;
			}
			if (event.type == Common::EVENT_CUSTOM_ENGINE_ACTION_END)
				break;
			switch (event.customType) {
			case kCancelAction:
			case kSkip:
				if (!interactive) {
					advance = true;
				} else if (_walk.active()) {
					_walk.finish(_state.position, _state.facing);
					updateCamera();
				} else if (event.customType == kCancelAction) {
					if (_inventory)
						toggleMenuInventory();
					else if (_held)
						_held = 0;
					else if (_state.room == kPhotos)
						enter(kCorridor, Common::Point(1081, 546), 1);
					else if (_state.room == kEnd)
						_done = true;
					else
						showMenu();
				}
				break;
			case kPauseMenu:
				if (interactive)
					showMenu();
				break;
			case kShowHints:
			case kShowAlmanac:
				if (interactive)
					openGuide(event.customType == kShowHints);
				break;
			case kToggleHotspots:
				if (interactive)
					showHotspotMarkers();
				break;
			case kToggleInventory:
				if (interactive)
					toggleMenuInventory();
				break;
			case kCycleAction:
				if (interactive)
					click(true);
				break;
			case kScrollStart:
			case kScrollEnd:
				if (interactive && _background.w > kWidth)
					setCameraX(event.customType == kScrollStart ? 0 : _background.w - kWidth);
				break;
			}
			break;
		default:
			break;
		}
		if (!running())
			break;
	}
	return advance;
}

void RunawayEngine::tick() {
	const uint32 now = _system->getMillis();
	const uint elapsed = MIN<uint32>(now - _time, 100);
	_time = now;
	if (_state.room != kHelpRoom)
		advanceScene(elapsed);
	updatePointer();
	draw();
	present(_screen);
	_system->delayMillis(10);
}

void RunawayEngine::advanceScene(uint elapsed) {
	if (_ambientLine >= 0)
		advanceAmbientSpeech(elapsed);
	if (_walk.active()) {
		if (_walk.advance(elapsed, _state.position, _state.facing))
			playFootstep();
		updateCamera();
	} else if (!_busy && !_inventory && _background.w > kWidth) {
		const int dx = (_scrollRight || _mouse.x >= kWidth - 8) - (_scrollLeft || _mouse.x < 8);
		setCameraX(_camera.x + dx * (int)(elapsed + 1));
	}
	if (_busy || _inventory || (_demo && _state.room != kBedroom && _state.room != kCorridor)) {
		_toolbarTime = 0;
	} else if (_mouse.x >= 386 && _mouse.x < 894 && _mouse.y < (_toolbarTime ? 132 : 24)) {
		_toolbarTime = MIN<uint>(200, _toolbarTime + elapsed);
	} else {
		_toolbarTime -= MIN(_toolbarTime, elapsed);
	}
	if (!_inventory) {
		updateTimedCommands();
		const bool idle = !_walk.active() && (!_busy || !_choices.empty());
		if (!idle) {
			_idleFrame = _idleWait = 0;
			_idleReverse = false;
		}
		_actorTime += elapsed;
		const uint frameTime = animationFrameTime();
		while (_actorTime >= frameTime) {
			_actorTime -= frameTime;
			if (_state.room == kSheriff)
				advanceSheriff();
			else if (_state.room == kPalmer)
				advancePalmerDialogue();
			else if (idle && (_state.room == kCorridor || _state.room == kBedroom || (!_demo && _state.room != kSession)))
				advancePlayerIdle();
			if (_state.room == kSession)
				advanceSession();
			else if (_state.room == kCamp)
				advanceOConnor();
			else if (_state.room == kAwning)
				advanceBull();
			else if (_state.room == kScaffold && _camera.y && _animation < 0)
				advanceJonah();
			else if (_state.room == kLadder && _animation == 8 && !_choices.empty()) {
				if (_frame >= 51)
					_frame = _frame == 95 ? 0 : _frame + 1;
				else if (!_frame && !_random.getRandomNumber(399))
					_frame = 51;
			} else if (_state.room == kGoldenChicken) {
				_npcFrame = (_npcFrame + 1) % 55;
				if (_state.flags[kTestedRubble] != 2 && (_animation != 4 || _frame < 55 || _frame > 172)) {
					if (_npcFrame == 0 || _npcFrame == 27)
						playEffect((_npcFrame ? 107 : 105) + _random.getRandomBit());
				}
			} else if (_state.room == kGrave && (!_busy || _animation == 14))
				advanceRaven();
			else if (!_busy && (_state.room == kCrypt || _state.room == kCryptExterior))
				advanceAgatha();
			else if (_state.room == kCemeteryPath && _state.flags[kRavenFrame])
				advanceCemeteryPath();
			else if (_state.room == kAngel && _animation < 0 && !_speaking)
				advanceAngel();
			else if (_state.room == kWorkshop)
				advanceWorkshop();
			else if (_state.room == kCemeteryEntrance && !_state.flags[kLuanneLeft])
				advanceBiker();
			else if (_state.room == kCabinExterior && _npcFrame)
				advanceBridge();
			else if (_state.room == kCorridor)
				advanceCorridor();
			else if (_state.room == kCasino && _animation == 15 && _speaking && _npc && !_blackout)
				advanceRepairs();
			else if (_state.room == kBedroom)
				advanceMarcelo();
			else if (_state.room == kOffice)
				advanceOffice();
			else if (_state.room == kGabbo)
				advanceGabbo();
			else if (_state.room == kRecreation) {
				if (_state.flags[kHospitalPhase] == kMedicated) {
					advanceGuard();
				} else {
					advancePalmer();
					advanceNice();
					advanceHollister();
				}
			}
		}
	}
	updateMusic();
}

} // End of namespace Runaway3
} // End of namespace Hollywood
