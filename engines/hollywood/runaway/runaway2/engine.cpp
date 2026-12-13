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
#include "common/debug.h"
#include "common/events.h"
#include "common/fs.h"
#include "common/system.h"
#include "engines/util.h"
#include "graphics/cursorman.h"
#include "hollywood/debug.h"
#include "hollywood/runaway/runaway1/engine.h"
#include "hollywood/runaway/runaway2/engine.h"

namespace Hollywood {
namespace Runaway2 {

RunawayEngine::RunawayEngine(OSystem *system) : Engine(system), _random("runaway2"), _audio(_mixer) {
	give(kPhone);
	give(kWallet);
}

void RunawayEngine::initializePath(const Common::FSNode &path) {
	const Common::FSNode root = path.getName().equalsIgnoreCase("Resource") ? path.getParent() : path;
	Engine::initializePath(root);
	SearchMan.addSubDirectoryMatching(root, "Resource");
	SearchMan.addSubDirectoryMatching(root, "Dataa");
	SearchMan.addSubDirectoryMatching(root, "Datav");
}

bool RunawayEngine::hasFeature(EngineFeature feature) const {
	return feature == kSupportsReturnToLauncher || feature == kSupportsSubtitleOptions ||
		feature == kSupportsSavingDuringRuntime || feature == kSupportsLoadingDuringRuntime;
}

bool RunawayEngine::loadUI() {
	Common::File file;
	Common::Array<byte> pixels, metrics;
	if (!file.open("RESOURCE.000") || !file.seek(20) || file.readUint32LE() != 312 * 4 ||
			!readRunawayIndexedChunk(file, 24, 312, 125, pixels) ||
			!readRunawayIndexedChunk(file, 24, 312, 126, metrics) ||
			!_font.loadTurtleDemo(Common::move(pixels), metrics) ||
			!readRunawayIndexedChunk(file, 24, 312, 114, pixels) || !decodeRunawaySurface(pixels, 904, 540, _cursors) ||
			!readRunawayIndexedChunk(file, 24, 312, 143, pixels) || !decodeRunawaySurface(pixels, 1024, 600, _bag))
		return false;
	if (!readRunawayIndexedChunk(file, 24, 312, 192, metrics) || !readRunawayIndexedChunk(file, 24, 312, 193, pixels) ||
			!_icons.loadAnimation(metrics, Common::move(pixels)))
		return false;
	for (uint i = 0; i < ARRAYSIZE(_buttons); ++i) {
		if (!readRunawayIndexedChunk(file, 24, 312, 120 + i, pixels) || !decodeRunawaySurface(pixels, 672, 336, _buttons[i]))
			return false;
	}
	_cursor.create(60, 60, _screen.format);
	return true;
}

Common::Error RunawayEngine::run() {
	const Graphics::PixelFormat format(2, 5, 6, 5, 0, 11, 5, 0, 0);
	initGraphics(kRunawayScreenWidth, kRunawayScreenHeight, &format);
	if (_system->getScreenFormat() != format)
		return Common::kUnsupportedColorMode;
	_screen.create(kRunawayScreenWidth, kRunawayScreenHeight, format);
	if (!_audio.load() || !loadUI())
		return Common::Error(Common::kReadingFailed, "Cannot load the Runaway 2 interface or dialogue");
	syncSoundSettings();
	const int slot = ConfMan.hasKey("save_slot") ? ConfMan.getInt("save_slot") : -1;
	if (slot >= 0) {
		const Common::Error result = loadGameState(slot);
		if (result.getCode() != Common::kNoError)
			return result;
	} else if (!loadRoom(2061)) {
		return Common::Error(Common::kReadingFailed, "Cannot load the Runaway 2 shelter");
	}
	CursorMan.pushCursor(nullptr, 0, 0, 0, 0, 0);
	_lastTick = _system->getMillis();
	while (!shouldQuit() && !_done && _error.getCode() == Common::kNoError) {
		Common::Event event;
		while (_eventMan->pollEvent(event)) {
			switch (event.type) {
			case Common::EVENT_MOUSEMOVE:
				_mouse = event.mouse;
				break;
			case Common::EVENT_LBUTTONDOWN:
			case Common::EVENT_RBUTTONDOWN:
				_mouse = event.mouse;
				click(_mouse, event.type == Common::EVENT_RBUTTONDOWN);
				break;
			case Common::EVENT_CUSTOM_ENGINE_ACTION_START:
			case Common::EVENT_CUSTOM_ENGINE_ACTION_END:
				if (event.customType == Hollywood::RunawayEngine::kScrollLeft) {
					_scrollLeft = event.type == Common::EVENT_CUSTOM_ENGINE_ACTION_START;
					break;
				}
				if (event.customType == Hollywood::RunawayEngine::kScrollRight) {
					_scrollRight = event.type == Common::EVENT_CUSTOM_ENGINE_ACTION_START;
					break;
				}
				if (event.type == Common::EVENT_CUSTOM_ENGINE_ACTION_END)
					break;
				switch (event.customType) {
				case Hollywood::RunawayEngine::kSkip:
					if (_speechIndex >= 0)
						advanceSpeech();
					break;
				case Hollywood::RunawayEngine::kCycleAction:
					click(_mouse, true);
					break;
				case Hollywood::RunawayEngine::kToggleInventory:
					if (canSaveGameStateCurrently()) {
						_inventory = !_inventory;
						_alternate = false;
					}
					break;
				case Hollywood::RunawayEngine::kPauseMenu:
					openMainMenuDialog();
					break;
				case Hollywood::RunawayEngine::kCancelAction:
					if (_speechIndex >= 0)
						advanceSpeech();
					else if (_inventory || _selected) {
						_inventory = false;
						_selected = 0;
					} else if (!_dialogue)
						openMainMenuDialog();
					break;
				case Hollywood::RunawayEngine::kScrollStart:
				case Hollywood::RunawayEngine::kScrollEnd: {
					if (canSaveGameStateCurrently() && !_inventory)
						_camera.x = event.customType == Hollywood::RunawayEngine::kScrollStart ? _room->cameraLimits.left : _room->cameraLimits.right;
					break;
				}
				}
				break;
			default:
				break;
			}
		}
		update(_system->getMillis());
		if (!_done && _error.getCode() == Common::kNoError) {
			draw();
			_system->delayMillis(10);
		}
	}
	CursorMan.popCursor();
	return _error;
}

void RunawayEngine::say(uint row, uint variant) {
	_commands.push({kSay, _room->id * 10000U + row * 1000 + variant * 10});
}

void RunawayEngine::reply(uint row, uint variant) {
	_commands.push({kReply, _room->id * 10000U + row * 1000 + variant * 10});
}

void RunawayEngine::approach(int x, int y, byte facing) {
	_commands.push({kWalk, facing, x, y});
}

void RunawayEngine::animate(uint chunk, uint first, uint last) {
	_commands.push({kAnimate, chunk, (int)first, (int)last});
}

void RunawayEngine::reach(uint action, uint trim) {
	_commands.push({kReach, action, (int)trim});
}

void RunawayEngine::effect(uint sample) {
	_commands.push({kEffect, sample});
}

void RunawayEngine::changeFlag(Flag flag) {
	_commands.push({kSetFlag, (uint)flag});
}

void RunawayEngine::sayGlobal(uint row, uint variant) {
	_commands.push({kSay, row * 100 + variant * 10});
}

void RunawayEngine::movie(uint number) {
	_commands.push({kMovie, number});
}

void RunawayEngine::goTo(uint entry) {
	_commands.push({entry ? kEnter : kFinish, entry});
}

void RunawayEngine::converse(uint variant) {
	_commands.push({kDialogue, variant});
}

bool RunawayEngine::has(Item item) const {
	for (byte id : _items) {
		if (id == item)
			return true;
	}
	return false;
}

void RunawayEngine::give(Item item) {
	if (!has(item))
		_items.push_back(item);
}

void RunawayEngine::take(Item item) {
	for (uint i = 0; i < _items.size(); ++i) {
		if (_items[i] == item) {
			_items.remove_at(i);
			break;
		}
	}
	if (_selected == item)
		_selected = 0;
}

bool RunawayEngine::startLine() {
	if (_speechIndex < 0 || !_audio.playLine(_speechIndex, _subtitle))
		return false;
	_speechStart = _system->getMillis();
	_speechEnd = _speechStart + (_audio.speaking() ? 0 : MAX<uint32>(1200, _subtitle.size() * 65));
	return true;
}

void RunawayEngine::advanceSpeech() {
	_audio.stopSpeech();
	const uint32 group = _audio.lineId(_speechIndex) / 10;
	++_speechIndex;
	if (_audio.lineId(_speechIndex) / 10 != group || !startLine()) {
		_speechIndex = -1;
		_subtitle.clear();
	}
}

void RunawayEngine::nextCommand() {
	while (!_commands.empty() && _speechIndex < 0 && !_done && !shouldQuit()) {
		const Command cmd = _commands.pop();
		switch (cmd.type) {
		case kSay:
		case kReply:
			_npcSpeaking = cmd.type == kReply;
			_speechIndex = _audio.findLine(cmd.value);
			if (startLine()) {
				debugC(2, kDebugScene, "Runaway 2: speech %u, sample %d", cmd.value, _speechIndex);
			} else {
				_speechIndex = -1;
				warning("Runaway 2: missing dialogue %u", cmd.value);
			}
			break;
		case kRoomSound:
			_audio.roomSound(_room->id);
			break;
		case kEffect:
			_audio.playEffect(cmd.value);
			break;
		case kSetFlag:
			setFlag((Flag)cmd.value);
			break;
		case kWalk:
			_heldAnimation = 0;
			walk(Common::Point(cmd.x, cmd.y), cmd.value, true);
			if (_walk.active())
				return;
			break;
		case kAnimate:
			_heldAnimation = 0;
			if (!_graphics[cmd.value].frameCount() && !_graphics[cmd.value].load(_archive, cmd.value, RoomGraphic::kAnimation)) {
				_error = Common::Error(Common::kReadingFailed, "Cannot load a Runaway 2 room animation");
				return;
			}
			_animation = cmd.value;
			_animationFrame = cmd.x;
			_animationLast = MIN<uint>(cmd.y, _graphics[_animation].frameCount() - 1);
			_animationTick = _system->getMillis();
			return;
		case kReach:
			_heldAnimation = 0;
			if (!_actor.loadTurtleDemoReach(_outfit, _facing, cmd.value)) {
				_error = Common::Error(Common::kReadingFailed, "Cannot load a Runaway 2 actor animation");
				return;
			}
			_animation = kReachAnimation;
			_animationFrame = 0;
			_animationLast = 2 * ((cmd.value == 4 ? 10 : 11) - cmd.x);
			_animationTick = _system->getMillis();
			return;
		case kEnter:
			if (!loadRoom(cmd.value)) {
				_error = Common::Error(Common::kReadingFailed, Common::String::format("Cannot load Runaway 2 scene %u", cmd.value));
				return;
			}
			break;
		case kMovie:
			_inMovie = true;
			if (!playMovie(cmd.value))
				_error = Common::Error(Common::kReadingFailed, "Cannot play a Runaway 2 movie");
			_inMovie = false;
			_lastTick = _system->getMillis();
			return;
		case kDialogue:
			beginDialogue(cmd.value);
			return;
		case kFinish:
			_done = true;
			return;
		}
	}
}

void RunawayEngine::update(uint32 now) {
	const uint elapsed = MIN<uint32>(now - _lastTick, 250);
	_lastTick = now;
	_roomTime += elapsed;
	if (_speechIndex >= 0 && !_audio.speaking() && (int32)(now - _speechEnd) >= 0)
		advanceSpeech();
	if (_walk.active()) {
		_walk.advance(elapsed, _position, _facing);
		updateCamera();
		if (!_walk.active() && _pendingAction) {
			const uint action = _pendingAction;
			_pendingAction = 0;
			perform(action);
		}
	}
	if (_animation && now - _animationTick >= 60) {
		const uint frames = (now - _animationTick) / 60;
		_animationTick += frames * 60;
		_animationFrame += frames;
		if (_animationFrame > _animationLast) {
			_heldAnimation = _animation != kReachAnimation ? _animation : 0;
			_heldFrame = _animationLast;
			_animation = 0;
		}
	}
	if (!_walk.active() && !_animation && _speechIndex < 0 && !_dialogue)
		nextCommand();
	if (_commands.empty() && _speechIndex < 0 && !_animation)
		_heldAnimation = 0;
	if (canSaveGameStateCurrently() && !_inventory) {
		if (_room->id == kLookout && flag(kWazowskiAway) && !flag(kBearGone)) {
			if (elapsed >= _returnWait) {
				setFlag(kWazowskiAway, 0);
				reply(23, 14 + randomVariant(3));
				animate(47, 198, 298);
			} else {
				_returnWait -= elapsed;
			}
		}
		int direction = (int)_scrollRight - (int)_scrollLeft;
		if (!direction && _mouse.y >= kRunawayViewportTop && _mouse.y < kRunawayViewportTop + kRunawayViewportHeight)
			direction = _mouse.x < 24 ? -1 : _mouse.x >= kRunawayScreenWidth - 24 ? 1 : 0;
		_camera.x = CLIP<int>(_camera.x + direction * MAX<int>(1, elapsed / 2), _room->cameraLimits.left, _room->cameraLimits.right);
	}
	const byte hovered = hotspotAt(_mouse);
	if (hovered != _hovered)
		_alternate = false;
	_hovered = hovered;
}

} // End of namespace Runaway2
} // End of namespace Hollywood
