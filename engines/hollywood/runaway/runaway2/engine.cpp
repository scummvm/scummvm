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
#include "common/system.h"
#include "engines/util.h"
#include "graphics/cursorman.h"
#include "hollywood/debug.h"
#include "hollywood/runaway/runaway2/engine.h"

namespace Hollywood {
namespace Runaway2 {

static const int kAnimationFrameTime = 60;

RunawayEngine::RunawayEngine(OSystem *system, Common::Language language, bool demo) : RunawayMenuEngine(system, "runaway2", demo ? 0 : kEpilogue),
		_demo(demo), _restoredContent(!demo && ConfMan.getBool("restored_content")),
		_strings(language), _random("runaway2"), _audio(_mixer, _random, _strings.windowsCodePage()),
		_menu(_mixer, _strings, _audio, _buttons, _random) {
}

bool RunawayEngine::hasFeature(EngineFeature feature) const {
	return feature == kSupportsReturnToLauncher || feature == kSupportsSubtitleOptions ||
		feature == kSupportsSavingDuringRuntime || feature == kSupportsLoadingDuringRuntime;
}

byte RunawayEngine::chapterNumber() const {
	return chapterTwo() ? 2 : chapterThree() ? 3 : chapterFour() ? 4 : chapterFive() ? 5 : chapterSix() ? 6 : 1;
}

const RunawayEngine::ChapterData &RunawayEngine::chapterData() const {
	// The archive letters and the interface banks in RESOURCE.000 use different chapter orders.
	static const ChapterData chapters[] = {
		{'A', 112, 140, 168, 176, 180},
		{'C', 113, 141, 168, 204, 200},
		{'G', 115, 142, 208, 216, 220},
		{'B', 114, 143, 184, 192, 196},
		{'D', 116, 144, 232, 240, 244},
		{'E', 117, 145, 248, 256, 260}
	};
	return chapters[chapterNumber() - 1];
}

bool RunawayEngine::loadUI() {
	const ChapterData &data = chapterData();
	Common::File file;
	Common::Array<byte> pixels, metrics;
	if (!file.open("RESOURCE.000") || !file.seek(20) || file.readUint32LE() != 312 * 4 ||
			!readRunawayIndexedChunk(file, 24, 312, 125, pixels) ||
			!readRunawayIndexedChunk(file, 24, 312, 126, metrics) ||
			!_font.loadTurtleDemo(Common::move(pixels), metrics, _strings.windowsCodePage()) ||
			!readRunawayIndexedChunk(file, 24, 312, data.cursors, pixels) || !decodeRunawaySurface(pixels, 904, 540, _cursors) ||
			!readRunawayIndexedChunk(file, 24, 312, data.bag, pixels) || !decodeRunawaySurface(pixels, 1024, 600, _bag))
		return false;
	if (!_icons.loadInterface(file, data.icons) || !_portrait.loadInterface(file, data.portrait) || !_buttons.load(file))
		return false;
	_cursor.invalidate();
	return true;
}

Common::Error RunawayEngine::run() {
	const Graphics::PixelFormat format(2, 5, 6, 5, 0, 11, 5, 0, 0);
	initGraphics(kRunawayScreenWidth, kRunawayScreenHeight, &format);
	if (_system->getScreenFormat() != format)
		return Common::kUnsupportedColorMode;
	_screen.create(kRunawayScreenWidth, kRunawayScreenHeight, format);
	if (!_strings.loadTurtleDemo())
		return Common::Error(Common::kReadingFailed, "Cannot load Runaway 2 text. Please use the matching hollywood.dat file.");
	if (!_audio.load() || !loadUI())
		return Common::Error(Common::kReadingFailed, "Cannot load the Runaway 2 interface or dialogue");
	_antialias = ConfMan.getBool("runaway_antialias");
	syncSoundSettings();
	const int slot = ConfMan.hasKey("save_slot") ? ConfMan.getInt("save_slot") : -1;
	if (slot >= 0) {
		const Common::Error result = loadGameState(slot);
		if (result.getCode() != Common::kNoError)
			return result;
	} else {
		const int entry = ConfMan.hasKey("boot_param") ? ConfMan.getInt("boot_param") : 0;
		if (!enterScene(_demo ? 2061 : entry))
			return Common::Error(Common::kReadingFailed, "Cannot load the Runaway 2 starting scene");
	}
	CursorMan.pushCursor(nullptr, 0, 0, 0, 0, 0);
	_lastTick = _system->getMillis();
	while (!shouldQuit() && _error.getCode() == Common::kNoError) {
		if (_done) {
			if (_demo)
				break;
			// Choosing the chapter we just finished must start it from scratch.
			_room = nullptr;
			_commands.clear();
			const int chapter = selectChapter();
			if (shouldQuit() || _error.getCode() != Common::kNoError)
				break;
			_done = false;
			if (chapter >= 0) {
				static const uint16 entries[kEpilogue + 1] = {9000, 1000, 3000, 7000, 2000, 4000, 5000, 5841};
				if (!enterScene(entries[chapter]))
					_error = Common::Error(Common::kReadingFailed, "Cannot start the selected Runaway 2 chapter");
			}
			_mouse = _eventMan->getMousePos();
			_lastTick = _system->getMillis();
			continue;
		}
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
				if (event.customType == kScrollLeft) {
					_scrollLeft = event.type == Common::EVENT_CUSTOM_ENGINE_ACTION_START;
					break;
				}
				if (event.customType == kScrollRight) {
					_scrollRight = event.type == Common::EVENT_CUSTOM_ENGINE_ACTION_START;
					break;
				}
				if (event.type == Common::EVENT_CUSTOM_ENGINE_ACTION_END)
					break;
				switch (event.customType) {
				case kSkip:
					if (_speechIndex >= 0)
						skipSpeech();
					else
						skipWalk();
					break;
				case kCycleAction:
					click(_mouse, true);
					break;
				case kToggleInventory:
					if (canSaveGameStateCurrently() && _room->id != kGlobe && _room->id != kIslandMap) {
						_inventory = !_inventory;
						_alternate = false;
					}
					break;
				case kPauseMenu:
					_menuRequested = true;
					break;
				case kCancelAction:
					if (_entry == 3020 || (_entry == 3190 && !flag(kVisitedCamp) && !_dialogue)) {
						_commands.clear();
						if (!loadRoom(3191))
							_error = Common::Error(Common::kReadingFailed, "Cannot load the military camp");
						break;
					}
					if (chapterNumber() == 1 && !flag(kEnteredPlane)) {
						skipChapterOneIntro();
						break;
					}
					if (_speechIndex >= 0)
						skipSpeech();
					else if (_commandDelay)
						_commandDelay = 0;
					else if (skipWalk())
						break;
					else if (_inventory && !_commands.empty())
						break;
					else if ((_inventory || _selected) && !_shownItem) {
						_inventory = false;
						_selected = 0;
					} else if (_dialogue) {
						cancelDialogue();
					} else {
						_menuRequested = true;
					}
					break;
				case kScrollStart:
				case kScrollEnd: {
					if (canSaveGameStateCurrently() && !_inventory && (_room->id != kCabin || flag(kFree)))
						_camera.x = event.customType == kScrollStart ? _room->cameraLimits.left : _room->cameraLimits.right;
					break;
				}
				}
				break;
			default:
				break;
			}
		}
		if (_menuRequested)
			showPauseMenu();
		update(_system->getMillis());
		if (!_done && _error.getCode() == Common::kNoError) {
			draw();
			_system->delayMillis(10);
		}
	}
	CursorMan.popCursor();
	return _error;
}

uint RunawayEngine::speechRoom() const {
	if (_room->id == kKnifeTalk || _room->id == kKaiTalk)
		return kSurferCove;
	if (_room->id == kOConnor)
		return kHummers;
	if (_room->id == kEscape)
		return kStatueHead;
	if (_entry == 7011)
		return kOpening;
	if (_room->id == kTowerRoof)
		return kTower;
	if (_room->id == kGlobe)
		return kCabin;
	return _room->id == kLaunch ? kTank : _room->id;
}

void RunawayEngine::say(uint row, uint variant) {
	_commands.push({kSay, speechRoom() * 10000U + row * 1000 + variant * 10});
}

void RunawayEngine::reply(uint row, uint variant, byte color) {
	if (!color) {
		switch (_room->id) {
		case kOConnor: case kHummers: color = 18; break;
		case kCove: color = 29; break;
		case kSeaLock: color = 46; break;
		case kDeck: color = 35; break;
		case kWheelhouse: color = 30; break;
		case kWorkshop: color = 48; break;
		case kStairwell: color = kCamilleColor; break;
		case kCabin: color = row == 95 ? 22 : kCamilleColor; break;
		case kPassage: color = row == 4 ? kHoundColor : kGuardColor; break;
		case kOffice: color = kHoundColor; break;
		case kShelter: case kLake: color = 29; break;
		case kTower: color = 20; break;
		case kSimonsHouse: color = 13; break;
		default: color = 21; break;
		}
	}
	_commands.push({kReply, speechRoom() * 10000U + row * 1000 + variant * 10, color});
}

void RunawayEngine::approach(int x, int y, byte facing, bool stop) {
	if (!_skippingExit)
		_commands.push({stop ? kWalk : kWalkThrough, facing, x, y});
}

void RunawayEngine::animate(uint chunk, uint first, uint last, bool withSpeech) {
	if (!_skippingExit)
		_commands.push({withSpeech ? kAnimateWithSpeech : kAnimate, chunk, (int)first, (int)last});
}

void RunawayEngine::lookAround() {
	moveHead(RunawayHeadMovement::kLeft, 1);
	moveHead(RunawayHeadMovement::kRight, 1);
}

void RunawayEngine::reach(uint action, uint trim, uint hold) {
	_commands.push({kReach, action, (int)trim, (int)hold});
}

void RunawayEngine::effect(uint sample, bool waitForEnd) {
	if (!_skippingExit)
		_commands.push({kEffect, sample, waitForEnd});
}

void RunawayEngine::moveDoor(uint bank, bool opening) {
	if (!_skippingExit)
		_commands.push({kMoveDoor, bank, opening});
}

void RunawayEngine::waitForDoor() {
	if (!_skippingExit)
		_commands.push({kWaitForDoor, 0});
}

void RunawayEngine::changeFlag(Flag flag, byte value) {
	_commands.push({kSetFlag, (uint)flag, value});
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

void RunawayEngine::beginInventoryAction(uint sample, byte volume, uint ticks) {
	if (_demo) {
		effect(sample);
		return;
	}
	// Brian looks down at the items for a fixed number of quarter seconds.
	animate(kPortraitAnimation, 44, 49);
	if (sample)
		_commands.push({kInventoryEffect, sample, volume});
	delay(ticks * 250);
}

void RunawayEngine::endInventoryAction() {
	if (_demo)
		return;
	animate(kPortraitAnimation, 50, 54);
	animate(kPortraitAnimation, 0, 0);
}

void RunawayEngine::showItem(Item item, uint pose, byte closeup) {
	_commands.push({kShowItem, (uint)item, (int)pose, closeup ? closeup : (int)item});
}

void RunawayEngine::hideItem(bool closeInventory) {
	_commands.push({kHideItem, (uint)closeInventory});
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

void RunawayEngine::skipSpeech() {
	// Advance in update() so multiple inputs in one frame skip only the
	// current fragment, even when the next one is part of the same line.
	_audio.stopSpeech();
	_speechEnd = _lastTick;
}

void RunawayEngine::advanceSpeech() {
	_audio.stopSpeech();
	const uint32 group = _audio.lineId(_speechIndex) / 10;
	++_speechIndex;
	if (_audio.lineId(_speechIndex) / 10 != group || !startLine()) {
		_speechIndex = -1;
		_subtitle.clear();
		if (_room && _room->id == kHummers && !_inventory && _npcSpeaking)
			_npcFrame = 11;
	}
}

void RunawayEngine::animationCues(uint first, uint last) {
	if (_animation == kPortraitAnimation)
		return;
	if (_animation == kReachAnimation) {
		if (_reachAction == kIdeaBank && first <= 9 && last >= 9)
			_audio.playInventorySound(2);
		return;
	}
	if (_room->id == kCockpit)
		cockpitCues(first, last);
	else if (_room->id == kLookout)
		wazowskiCues(first, last);
	else if (chapterTwo())
		chapterTwoCues(first, last);
	else if (chapterThree() && !_reverseAnimation)
		chapterThreeCues(first, last);
	else if (chapterFour() && !_reverseAnimation)
		chapterFourCues(first, last);
	else if (chapterFive())
		chapterFiveCues(first, last);
	else if (chapterSix() && !_reverseAnimation)
		chapterSixCues(first, last);
	else if (_room->id < kSimonsHouse && !_reverseAnimation)
		chapterOneCues(first, last);
}

void RunawayEngine::animationFootstep(byte surface, uint bank, uint frame) {
	// The actor stays at the start of a scripted walk until it finishes.
	if (bank >= _graphics.size() || frame >= _graphics[bank].frameCount())
		return;
	const Common::Rect bounds = _graphics[bank].bounds(frame);
	_audio.playFootstep(surface, bounds.isEmpty() ? _position.x : bounds.left + bounds.width() / 2);
}

void RunawayEngine::playFootstepCues(const FootstepCue *cues, uint count, uint first, uint last) {
	for (uint i = 0; i < count; ++i) {
		const FootstepCue &cue = cues[i];
		if (_room->id != cue.room || _animation != cue.bank)
			continue;

		for (uint j = 0; j < ARRAYSIZE(cue.frames); ++j) {
			const uint frame = cue.frames[j];
			if ((j && !frame) || frame > last)
				break;
			if (frame < first)
				continue;
			if (cue.x < 0)
				animationFootstep(cue.surface, cue.bank, frame);
			else
				_audio.playFootstep(cue.surface, cue.x, cue.y);
		}
	}
}

void RunawayEngine::playAnimationCues(const AnimationCue *cues, uint count, uint first, uint last) {
	// Check the whole interval so an animation can run through speech or a slow frame.
	for (uint i = 0; i < count; ++i) {
		const AnimationCue &cue = cues[i];
		if (_room->id == cue.room && _animation == cue.bank && first <= cue.frame && cue.frame <= last)
			_audio.playEffect(cue.sample + (cue.variants > 1 ? randomVariant(cue.variants) : 0));
	}
}

void RunawayEngine::startRoomFade(uint duration, bool fadeIn) {
	_roomFadeIn = fadeIn;
	_roomFadeDuration = _commandDelay = duration;
}

void RunawayEngine::nextCommand() {
	while (!_commands.empty() && !_done && !shouldQuit()) {
		const Command &next = _commands.front();
		// Follow the preceding gesture even when the line runs longer.
		const bool duringSpeech = next.type == kContinueAnimation || next.duringSpeech;
		if (duringSpeech ? _animation != 0 : _speechIndex >= 0)
			return;
		if (_doorDirection && (next.type == kWaitForDoor || next.type == kMoveDoor))
			return;
		// Inventory dialogue (the envelope) runs with the room actors paused.
		if (next.type == kReply && !_inventory && !turnToSpeak())
			return;
		if (next.type == kAnimate) {
			if (chapterTwo() && !readyForChapterTwoAnimation())
				return;
			if (chapterFour() && !readyForChapterFourAnimation())
				return;
			if (_room->id == kWorkshop && next.value == 23 && !turnToSpeakOnYacht())
				return;
			// Finish the current sword swing before Brian tries the door or jams the trap.
			if (_room->id == kPassage && (next.value == 19 || next.value == 27) && !next.x && _npcHold) {
				_npcHold = 1;
				return;
			}
		}
		const Command cmd = _commands.pop();
		switch (cmd.type) {
		case kSay:
		case kReply:
			_npcSpeaking = cmd.type == kReply;
			_speechColor = cmd.x;
			_speechIndex = _audio.findLine(cmd.value);
			if (startLine()) {
				debugC(2, kDebugScene, "Runaway 2: speech %u, sample %d", cmd.value, _speechIndex);
			} else {
				_speechIndex = -1;
				warning("Runaway 2: missing dialogue %u", cmd.value);
			}
			break;
		case kMusic:
			_audio.crossfadeMusic(cmd.value, cmd.x, cmd.y);
			break;
		case kRoomSound:
			_audio.roomSound();
			break;
		case kFootstep:
			_audio.playFootstep(cmd.value, cmd.x, cmd.y);
			break;
		case kEffect: {
			const uint32 duration = _audio.playEffect(cmd.value);
			if (cmd.x && duration) {
				_commandDelay = duration;
				return;
			}
			break;
		}
		case kFadeRoom:
			startRoomFade(cmd.value, cmd.x);
			if (!cmd.value)
				break;
			return;
		case kDelay:
			_commandDelay = cmd.value;
			return;
		case kSetFlag:
			setFlag((Flag)cmd.value, cmd.x);
			if (cmd.value == kTrap && cmd.x == 1)
				startSwordTrap();
			if (cmd.value == kBehindPanel && !loadWalkMap(_archive, cmd.x ? 12 : 1)) {
				_error = Common::Error(Common::kReadingFailed, "Cannot load the Runaway 2 photo stand");
				return;
			}
			if (cmd.value == kUpperPlatform)
				setTempleLevel(cmd.x != 0);
			if (cmd.value == kCameraLoop)
				_roomTimer = 0;
			if (cmd.value == kTookLeaf)
				_graphics[18].draw(_background, Common::Point());
			if (cmd.value == kCutHead)
				_graphics[39].draw(_background, Common::Point());
			if (_room->id == kTowerRoof && (cmd.value == kTriedLamp || cmd.value == kTookTube || cmd.value == kTookBleach))
				updateTowerRoofBackground();
			if ((cmd.value == kCubeOpen || cmd.value == kPlacedMarbles) && _room->id == kBallRoom) {
				if (!loadBackground(backgroundChunk()) || (cmd.value == kCubeOpen && !loadWalkMap(_archive, flag(kCubeOpen) ? 5 : 1))) {
					_error = Common::Error(Common::kReadingFailed, "Cannot load the Runaway 2 ball room");
					return;
				}
			}
			if (cmd.value == kUpperLevel)
				setQuicksandLevel(cmd.x != 0);
			if (cmd.value == kGlobeAngle && !loadGlobeFrames()) {
				_error = Common::Error(Common::kReadingFailed, "Cannot load a Runaway 2 globe animation");
				return;
			}
			break;
		case kWalk:
		case kWalkThrough:
		case kStartWalk:
			_heldAnimation = 0;
			walk(Common::Point(cmd.x, cmd.y), cmd.value, true, cmd.type != kWalkThrough);
			_walkInBackground = cmd.type == kStartWalk;
			if (!_walkInBackground && _walk.active())
				return;
			break;
		case kWaitForWalk:
			_walkInBackground = false;
			if (_walk.active())
				return;
			break;
		case kMoveDoor:
			_overlay = cmd.value;
			_doorDirection = cmd.x ? 1 : -1;
			_overlayFrame = cmd.x ? 0 : openDoorFrame();
			break;
		case kWaitForDoor:
			break;
		case kBackground:
			_heldAnimation = 0;
			if (!loadBackground(cmd.value))
				_error = Common::Error(Common::kReadingFailed, "Cannot load a Runaway 2 background");
			break;
		case kPosition:
			_heldAnimation = 0;
			_position = Common::Point(cmd.x, cmd.y);
			_facing = cmd.value;
			_walk.reset(_position);
			if (_commands.empty() || _commands.front().type != kPan)
				updateCamera();
			break;
		case kLockCamera:
			_cameraLocked = cmd.value;
			break;
		case kPan:
			if (_room->id == kQuicksand)
				_camera.x = 250;
			_panStart = _camera;
			_panEnd = Common::Point(cmd.x, cmd.y);
			_panDuration = _commandDelay = cmd.value;
			return;
		case kRemoveItem:
			take((Item)cmd.value);
			break;
		case kPortraitPose:
			_portraitPose = cmd.value;
			break;
		case kInventoryEffect:
			_audio.playInventoryEffect(cmd.value, cmd.x);
			break;
		case kShowItem: {
			Common::File file;
			if (!_itemZoom.frameCount() && (!file.open("RESOURCE.000") || !_itemZoom.loadInterface(file, chapterData().closeUp))) {
				_error = Common::Error(Common::kReadingFailed, "Cannot load a Runaway 2 inventory close-up");
				return;
			}
			give((Item)cmd.value);
			_shownItem = cmd.y;
			_inventory = true;
			_portraitFrame = _portraitDirection = 0;
			_portraitIdleStart = _portraitBlink = 0;
			_portraitPose = cmd.x;
			_zoomTick = _roomTime;
			_zoomDirection = 1;
			_zoomStep = 0;
			_audio.playInventorySound(2);
			return;
		}
		case kHideItem:
			_closeAfterZoom = cmd.value != 0;
			_zoomTick = _roomTime;
			_zoomDirection = -1;
			return;
		case kContinueAnimation:
		case kAnimateWithSpeech:
		case kAnimate: {
			_heldAnimation = 0;
			RoomGraphic &graphic = cmd.value == kPortraitAnimation ? _portrait : _graphics[cmd.value];
			if (!graphic.frameCount() && !graphic.load(_archive, cmd.value, RoomGraphic::kAnimation)) {
				_error = Common::Error(Common::kReadingFailed, "Cannot load a Runaway 2 room animation");
				return;
			}
			_animation = cmd.value;
			_reverseAnimation = cmd.x > cmd.y;
			_animationFrame = MIN<uint>(cmd.x, graphic.frameCount() - 1);
			_animationLast = MIN<uint>(cmd.y, graphic.frameCount() - 1);
			if (chapterFour())
				startChapterFourAnimation();
			animationCues(_animationFrame, _animationFrame);
			_animationTick = _system->getMillis();
			if (cmd.type == kAnimateWithSpeech)
				break;
			return;
		}
		case kMoveHead:
			_headMovement.start((RunawayHeadMovement::Direction)cmd.value, cmd.x, _roomTime);
			if (cmd.y)
				break;
			return;
		case kReach:
			_heldAnimation = 0;
			_reachAction = cmd.value;
			if (!_actor.loadTurtleReach(_facing, _reachAction)) {
				_error = Common::Error(Common::kReadingFailed, "Cannot load a Runaway 2 actor animation");
				return;
			}
			_reverseAnimation = false;
			_animation = kReachAnimation;
			_animationFrame = 0;
			_actor.buildTurtleActionFrames(_reachAction, cmd.x, _random, _reachFrames);
			// Normal pickups go straight to the close-up. The basement boards
			// and demo pickups also play the reach backwards.
			if (cmd.y || (_demo && _reachAction >= 4 && _reachAction <= 6)) {
				const byte last = _reachFrames.back();
				for (int i = 0; i < cmd.y / kAnimationFrameTime; ++i)
					_reachFrames.push_back(last);
				for (uint i = last; i > 0; --i)
					_reachFrames.push_back(i - 1);
			}
			_animationLast = _reachFrames.size() - 1;
			_animationTick = _system->getMillis();
			return;
		case kEnter:
			if (!enterScene(cmd.value)) {
				_error = Common::Error(Common::kReadingFailed, Common::String::format("Cannot load Runaway 2 scene %u", cmd.value));
				return;
			}
			if (_walk.active()) {
				// Don't count the room load against the first steps of an entrance.
				_lastTick = _system->getMillis();
				return;
			}
			break;
		case kMovie:
			stopBackgroundDialogue();
			_inMovie = true;
			if (!(chapterTwo() ? playChapterTwoMovie(cmd.value) : chapterThree() ? playChapterThreeMovie(cmd.value) :
					chapterSix() ? playPirateMovie(cmd.value) : chapterFive() ? playYachtMovie(cmd.value) :
					chapterFour() && !_demo ? playChapterFourMovie(cmd.value) : playMovie(cmd.value)))
				_error = Common::Error(Common::kReadingFailed, "Cannot play a Runaway 2 movie");
			_inMovie = false;
			_lastTick = _system->getMillis();
			// Apply the scene change or pose following a cutscene before drawing again.
			if ((chapterNumber() <= 3 || chapterFive() || chapterSix()) && _error.getCode() == Common::kNoError)
				break;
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

bool RunawayEngine::turnToSpeak() {
	if (chapterTwo())
		return turnToSpeakInChapterTwo();
	if (chapterFive())
		return turnToSpeakOnYacht();
	if (_room->id == kHummers) {
		if (_npcFrame > 10)
			return false;
		if (_backgroundLine >= 0)
			stopBackgroundDialogue();
		_radioLine = _npcHold = _npcFrame = 0;
		return true;
	}
	if (_room->id == kOConnor) {
		_npcHold = 0;
		return _npcFrame == 22;
	}
	if (_room->id == kCabin && _entry != 5014 && _commands.front().x == kCamilleColor) {
		_npcTalking = true;
		return _npcFrame == (flag(kFree) ? 113U : 129U);
	}
	if (_room->id == kOffice) {
		_npcTalking = true;
		return _npcFrame == 66;
	}
	if (_room->id == kLake) {
		_npcTalking = true;
		return _npcFrame == 421;
	}
	if (_room->id == kTower)
		return _npcFrame < 322;
	if (_entry == 2062 || (_room->id == kShelter && flag(kAteSushi)) || (_room->id != kShelter && _room->id != kLookout) ||
			(_room->id == kLookout && (flag(kWazowskiAway) || _animation == 47 || _heldAnimation == 47)))
		return true;
	// Joshua and Wazowski finish their current activity before turning to Brian.
	_npcTalking = true;
	if (_room->id == kShelter)
		return _npcFrame == 63;
	if (_npcFrame < 151)
		_npcHold = 0;
	return _npcFrame == 170;
}

void RunawayEngine::startBackgroundDialogue(uint32 id, byte color, uint count, byte replyColor) {
	_backgroundLine = _audio.findLine(id);
	_backgroundLines = count;
	_backgroundColor = color;
	_backgroundReplyColor = replyColor ? replyColor : color;
	playBackgroundLine();
}

void RunawayEngine::playBackgroundLine() {
	if (_backgroundLine < 0 || !_audio.readLine(_backgroundLine, _backgroundText)) {
		_backgroundLine = -1;
		_backgroundText.clear();
		return;
	}
	_backgroundStart = _roomTime;
	_audio.playBackgroundSpeech(_backgroundLine);
}

void RunawayEngine::stopBackgroundDialogue() {
	_audio.stopBackgroundSpeech();
	_backgroundLine = -1;
	_backgroundText.clear();
}

void RunawayEngine::updateBackgroundDialogue() {
	if (_backgroundLine >= 0) {
		if (_audio.backgroundSpeaking())
			return;
		const uint32 group = _audio.lineId(_backgroundLine) / 10;
		_backgroundText.clear();
		if (_speechIndex >= 0 && _room->id != kHummers)
			return;
		if (_audio.lineId(_backgroundLine + 1) / 10 == group) {
			++_backgroundLine;
		} else if (--_backgroundLines) {
			_backgroundLine = _audio.findLine((group + 1) * 10);
			SWAP(_backgroundColor, _backgroundReplyColor);
		} else {
			_backgroundLine = -1;
			return;
		}
		playBackgroundLine();
	}
}

void RunawayEngine::updateRoomAnimations(uint elapsed) {
	if (_room->id == kCockpit)
		updateCockpit(elapsed);
	else if (_room->id == kHighway)
		advanceHighway(elapsed);
	else if (_room->id == kLake && _roomTime % 60 < elapsed)
		advanceLakeIdle();
	else if (chapterFive() && _doorDirection)
		updateYachtDoor(elapsed);
	_roomAnimTick += elapsed;
	const bool slow = _room->id == kPlane || _room->id == kBridge || _room->id == kHighway ||
			_room->id == kBeachBar || _room->id == kSurferCove || _room->id == kKnifeTalk || _room->id == kKaiTalk ||
			_room->id == kBeachHummer || _room->id == kBeach || _room->id == kRitualHut ||
			_room->id == kMonkShack || _room->id == kKoala || _room->id == kBronco;
	// In the two shots through the door the guard blinks on the lip-sync timer.
	const uint interval = _room->id == kBalcony ? 40 : (_entry == 5031 || _entry == 5034) ? 50 :
			chapterThree() || chapterFour() || chapterFive() || chapterSix() || slow ? 80 : 60;
	while (_roomAnimTick >= interval) {
		_roomAnimTick -= interval;
		if (_commands.empty() && _speechIndex < 0 && !_dialogue)
			_npcTalking = false;
		if (chapterTwo()) {
			advanceChapterTwo();
			// A slow update can include several ticks. Don't step past a
			// pose that a queued animation is waiting for.
			if (_roomAnimTick >= interval && !_animation && _speechIndex < 0 && !_commands.empty() &&
					_commands.front().type == kAnimate && (_room->id == kMonkShack || _room->id == kKoala) &&
					readyForChapterTwoAnimation())
				_roomAnimTick %= interval;
			continue;
		}
		if (chapterThree()) {
			advanceChapterThree();
			continue;
		}
		if (chapterFive()) {
			advanceChapterFive();
			continue;
		}
		switch (_room->id) {
		case kBridge: advanceBridge(false); break;
		case kPlane:
			if (_doorDirection && ++_overlayFrame == 38)
				_doorDirection = 0;
			break;
		case kCabin: advanceCabin(); break;
		case kBalcony: advanceBalcony(); break;
		case kOffice:
			advanceOfficeCabinet();
			advanceHound();
			break;
		case kShelter: advanceJoshua(); break;
		case kRiver: advanceRiver(); break;
		case kLake: advanceLake(); break;
		case kTower: advanceArchibald(); break;
		case kTowerRoof: case kTowerCabin:
			if (_room->id == kTowerRoof)
				advanceTowerRoof();
			// The door closes on the room timer while Brian finishes his stride.
			if (_overlayFrame)
				_overlayFrame = (_overlayFrame + 1) % (_room->id == kTowerRoof ? 30 : 27);
			break;
		case kSimonsHouse: advanceHouseCamera(); break;
		case kOutside:
			if (_overlayFrame && ++_overlayFrame >= 40)
				_overlayFrame = 33;
			break;
		case kPassage: advancePassage(); break;
		case kLookout:
			if (!flag(kWazowskiAway) && _animation != 45 && _animation != 47 && _heldAnimation != 47 &&
					!(_heldAnimation == 45 && _heldFrame == 220))
				advanceWazowski();
			break;
		default: break;
		}
	}
}

void RunawayEngine::updateListener() {
	if (_room)
		_audio.setListenerPosition(Common::Point(_camera.x + kRunawayScreenWidth / 2, _room->cameraLimits.bottom - _camera.y));
}

uint RunawayEngine::animationFrameTime() const {
	switch (_room->id) {
	case kJungle:
		if (_animation == 28)
			return 40;
		break;
	case kCockpit:
		if (_animation == 20)
			return 40;
		// The switches move faster once Brian's hand reaches them.
		if (_animation == 18 && (_animationLast == 11 || _animationLast == 16))
			return 40;
		break;
	case kHighway:
		if (_animation == 4)
			return 80;
		break;
	case kMilitaryCamp:
		if (_animation == 6)
			return 80;
		break;
	case kKnifeTalk: case kKaiTalk:
		return 80;
	case kSurferCove:
		if (_animation == 11 || _animation == 13)
			return 80;
		break;
	case kBeachBar:
		if (_animation == 18 || _animation == 26)
			return 80;
		break;
	case kMonkShack:
		if (_animation == 9 || _animation == 11 || _animation == 22 || _animation == 24)
			return 80;
		break;
	case kKoala:
		if (_animation == 6 && _animationLast < 132)
			return 80;
		break;
	case kBeachHummer:
		if (_animation == 7 || _animation == 9 || _animation == 23 || _animation == 25 || _animation == 27)
			return 80;
		break;
	case kRitualHut:
		if (_animation == 15 || _animation == 17)
			return 80;
		break;
	case kArrival: case kMonitor:
		return 80;
	case kEscape:
		if (_animation == 4)
			return 40;
		break;
	case kColiseum:
		if (_animation == 35 || _animation == 37)
			return 80;
		break;
	case kTemple:
		if (_animation == 36)
			return 80;
		break;
	case kOConnor:
		if (_animation == 3)
			return 80;
		break;
	case kSimonsHouse:
		if (_animation == 24)
			return 80;
		break;
	case kTower:
		if (_animation == 21 || _animation == 25 || (_animation == 23 && (_animationFrame < 51 || _animationFrame >= 94)))
			return 80;
		break;
	case kTowerCabin:
		if (_animation == 6 || _animation == 20)
			return 40;
		if (_animation == 27)
			return 80;
		break;
	case kShelter:
		if (_entry == 2062 && _animation >= 16 && _animation <= 24)
			return 80;
		break;
	case kLookout:
		if (_animation == 45 || _animation == 47)
			return 80;
		break;
	case kFlashback:
		return 80;
	case kSeaLock:
		if (_animation == 21 || _animation == 23)
			return 80;
		break;
	case kWheelhouse:
		if (_animation == 18 || _animation == 20 || _animation == 22 || _animation == 24)
			return 80;
		break;
	case kWorkshop:
		if (_animation == 7)
			return 80;
		break;
	case kHallway:
		if (_animation == 24 || _animation == 28 || _animation == 30)
			return 80;
		break;
	case kTank:
		if (_animation == 49)
			return 80;
		break;
	case kLaunch:
		if (_animation == 7 || _animation == 13 || _animation == 14 || _animation == 16 || _animation == 18)
			return 80;
		break;
	case kBalcony:
		if (_animation == 8)
			return _animationLast >= 81 ? 10 : 80;
		break;
	case kPassage:
		if (_animation == 5 || _animation == 9 || _animation == 19 || _animation == 27)
			return 80;
		break;
	case kOffice:
		if (_animation == 4)
			return 80;
		break;
	default:
		break;
	}
	return kAnimationFrameTime;
}

bool RunawayEngine::skipWalk() {
	if (!atBeach() || _inventory || _walkInBackground)
		return false;
	if (_exitHotspot) {
		useHotspot(_exitHotspot, true);
		return true;
	}
	if (!_walk.active())
		return false;
	_walk.finish(_position, _facing);
	updateCamera();
	return true;
}

void RunawayEngine::update(uint32 now) {
	const uint elapsed = MIN<uint32>(now - _lastTick, 250);
	_lastTick = now;
	// The original waits two quarter-second ticks with the room paused.
	if (_exitHotspot) {
		if (now - _exitClickTime < kDoubleClickDelay)
			return;
		useHotspot(_exitHotspot, false);
	}
	_roomTime += elapsed;
	if (chapterThree())
		updateChapterThree(elapsed);
	else if (_room->id == kBalcony)
		updateBalconyDialogue(elapsed);
	else if (_entry == 4080)
		updateFilmCrewDialogue(elapsed);
	updateBackgroundDialogue();
	if (chapterFive() && !_inventory)
		updateYachtVerbs(elapsed);
	if (chapterSix() && !_inventory)
		updatePirateVerbs(elapsed);
	if (_room->id == kSimonsHouse && _roomTime % 250 < elapsed && !_inventory)
		_audio.playHouseSound(_position.x);
	if (_room->id == kTower && _dialogue)
		updateTowerDialogue(elapsed);
	if (!_inventory)
		updateRoomAnimations(elapsed);
	updateInventory();
	if (_speechIndex >= 0 && !_audio.speaking() && (int32)(now - _speechEnd) >= 0)
		advanceSpeech();
	if (_walk.active()) {
		uint remaining = elapsed;
		while (remaining && _walk.active()) {
			const uint step = MIN(remaining, _walk.timeToNextFrame());
			const uint contacts = _walk.advance(step, _position, _facing);
			remaining -= step;
			updateCamera();
			if (contacts && _position.x >= 0 && _position.x < (int)_room->width && _position.y >= 0 && _position.y < (int)_room->height) {
				// The sixth mask table gives the surface under Brian's feet.
				const byte mask = _mask[_position.y * _room->width + _position.x];
				updateListener();
				_audio.playFootstep(_maps[5 * 256 + mask], _position.x);
			}
		}
	}
	if (!_walk.active() && _pendingAction) {
		const uint action = _pendingAction;
		_pendingAction = 0;
		perform(action);
	}
	const uint frameTime = animationFrameTime();
	if (_animation && now - _animationTick >= frameTime) {
		const uint frames = (now - _animationTick) / frameTime;
		_animationTick += frames * frameTime;
		const uint remaining = _reverseAnimation ? _animationFrame - _animationLast : _animationLast - _animationFrame;
		if (_reverseAnimation && remaining)
			animationCues(_animationFrame - MIN(remaining, frames), _animationFrame - 1);
		else if (!_reverseAnimation)
			animationCues(_animationFrame + 1, MIN(_animationLast, _animationFrame + frames));
		if (frames <= remaining) {
			if (_reverseAnimation)
				_animationFrame -= frames;
			else
				_animationFrame += frames;
		} else if (_entry == 2010 && _animation == 24 && _animationLast == 166 && _speechIndex >= 0) {
			_animationFrame = 130 + (frames - remaining - 1) % 37;
		} else if (_room->id == kBallRoom && _animation == 25 && _animationLast == 170 && _speechIndex >= 0) {
			// Brian keeps reaching into point A until the end of the spoken line.
			_animationFrame = 134 + (frames - remaining - 1) % 37;
		} else if (_room->id == kTreasure && _animation == 25 && _animationLast == 24 && _speechIndex >= 0) {
			_animationFrame = 10 + (frames - remaining - 1) % 15;
		} else {
			_heldAnimation = _animation;
			if (_animation == kReachAnimation || (_animation == kPortraitAnimation && !_animationLast))
				_heldAnimation = 0;
			_heldFrame = _animationLast;
			if (chapterTwo())
				finishChapterTwoAnimation();
			if (chapterThree())
				finishChapterThreeAnimation();
			if (_room->id == kStairwell && _animation == 17)
				_seatedFrame = _animationLast == 38 ? 38 : 21;
			if (_room->id == kStairwell && _animation == 19)
				_seatedFrame = 0;
			if (_room->id == kWorkshop && _animation == 7 && _animationLast == 217)
				_npcFrame = 23;
			if (_room->id == kBalcony && _animation == 8)
				_npcFrame = _animationLast == 54 ? 0 : _animationLast == 136 ? 56 : _animationLast;
			_animation = 0;
		}
	}
	// Brian keeps checking on Otto until he finishes speaking.
	if (_room->id == kCockpit && _animation == 32 && _speechIndex >= 0 && _animationFrame > 50)
		_animationFrame = 10 + (_animationFrame - 51);
	if (_room->id == kPlane && _animation == 22 && _animationFrame >= 10) {
		const uint elapsedPan = (_animationFrame - 10) * frameTime + now - _animationTick;
		_camera.x = 564 - MIN<uint>(29, elapsedPan / 10);
	}
	if (_room->id == kTower && _animation == 9)
		_camera.y = 310 - MAX<int>(0, (int)_animationFrame - 20) * 3;
	if (_room->id == kTower && _animation == 11)
		_camera.y = 10 + CLIP<int>((int)_animationFrame - 73, 0, 10) * 30;
	_commandDelay -= MIN<uint32>(_commandDelay, elapsed);
	if (!_commandDelay)
		_roomFadeDuration = 0;
	if (_panDuration) {
		const int left = _commandDelay;
		const int oldX = _camera.x;
		_camera.x = _panEnd.x + (_panStart.x - _panEnd.x) * left / (int)_panDuration;
		_camera.y = _panEnd.y + (_panStart.y - _panEnd.y) * left / (int)_panDuration;
		if (_room->id == kStatueMouth && left) {
			// Brian continues walking in the dark while the camera pans.
			static const int steps[] = {570, 610, 660, 750, 800, 850};
			for (int x : steps) {
				if (oldX < x && x <= _camera.x)
					_audio.playFootstep(1, 1250, 200);
			}
		}
		if (!left)
			_panDuration = 0;
	}
	if (_headMovement.active())
		_headMovement.update(_roomTime, _random, RunawayIdleHead::kTurtle);
	// Kordsmeier answers Chapman during the walk, once Chapman has finished.
	const bool arrivalReply = _room->id == kArrival && _animation == 12 && _animationFrame >= 76 &&
			!_commands.empty() && _commands.front().type == kReply;
	if ((!_walk.active() || _walkInBackground) && (!_animation || arrivalReply) && !_headMovement.blocking() &&
			!_zoomDirection && !_dialogue && !_commandDelay)
		nextCommand();
	if (_commands.empty() && _speechIndex < 0 && !_animation)
		_heldAnimation = 0;
	if (_room->id == kTemple) {
		updateTempleCamera();
		checkTempleTimer(elapsed);
	}
	// Keep the balcony camera raised through the spoken parts of the bottle sequence.
	if (_room->id == kBalcony) {
		const uint anim = _animation ? _animation : _heldAnimation;
		const int frame = _animation ? _animationFrame : _heldFrame;
		if (anim == 8 && frame >= 81 && frame <= 109)
			_camera.y = MAX(10, 260 - 9 * (frame - 81));
		else if (anim == 8 && frame > 109 && frame <= 136)
			_camera.y = 10 + 9 * (frame - 109);
		else
			_camera.y = anim == 40 ? 10 : 260;
	}
	if (canSaveGameStateCurrently() && !_inventory) {
		if (_room->id == kLookout && flag(kWazowskiAway) && !flag(kBearGone)) {
			if (elapsed >= _roomTimer) {
				_npcFrame = 0;
				_npcTalking = false;
				animate(47, 198, 297, true);
				reply(23, 14 + randomVariant(3));
				setFlag(kWazowskiAway, 0);
			} else {
				_roomTimer -= elapsed;
			}
		}
		if ((_room->id == kColiseum || _room->id == kBronco) &&
			_mouse.y >= kRunawayViewportTop && _mouse.y < kRunawayViewportTop + kRunawayViewportHeight) {
			const int dy = _mouse.y < kRunawayViewportTop + 40 ? -1 : _mouse.y >= kRunawayViewportTop + kRunawayViewportHeight - 40 ? 1 : 0;
			_camera.y = CLIP<int>(_camera.y + dy * MAX<int>(1, elapsed / 2), _room->cameraLimits.top, _room->cameraLimits.bottom);
		}
		int direction = (int)_scrollRight - (int)_scrollLeft;
		if (!direction && _mouse.y >= kRunawayViewportTop && _mouse.y < kRunawayViewportTop + kRunawayViewportHeight)
			direction = _mouse.x < 24 ? -1 : _mouse.x >= kRunawayScreenWidth - 24 ? 1 : 0;
		if (_room->id != kCabin || flag(kFree))
			_camera.x = CLIP<int>(_camera.x + direction * MAX<int>(1, elapsed / 2), _room->cameraLimits.left, _room->cameraLimits.right);
	}
	updateListener();
	if (!_done)
		_audio.update(elapsed);
	const bool idle = canSaveGameStateCurrently() && !_inventory && canWalkInRoom();
	_idleHead.update(_roomTime, idle && !_idleBody.active(), _random, RunawayIdleHead::kTurtle);
	_bodyIdle = _idleBody.update(_roomTime, idle, _idleHead.centered(), _facing, _actor, _random);
	const byte hovered = hotspotAt(_mouse);
	if (hovered != _hovered)
		_alternate = false;
	_hovered = hovered;
}

} // End of namespace Runaway2
} // End of namespace Hollywood
