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

 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.

 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

#include "common/serializer.h"
#include "common/config-manager.h"
#include "common/func.h"
#include "common/random.h"

#include "engines/nancy/nancy.h"
#include "engines/nancy/cheatsheet.h"
#include "engines/nancy/resource/iff.h"
#include "engines/nancy/input.h"
#include "engines/nancy/sound.h"
#include "engines/nancy/graphics.h"
#include "engines/nancy/cursor.h"
#include "engines/nancy/util.h"
#include "engines/nancy/resource/resource.h"

#include "engines/nancy/state/scene.h"
#include "engines/nancy/state/map.h"

#include "engines/nancy/action/conversation.h"
#include "engines/nancy/action/secondarymovie.h"

#include "engines/nancy/ui/button.h"
#include "engines/nancy/ui/ornaments.h"
#include "engines/nancy/ui/taskbar/camera.h"
#include "engines/nancy/ui/clock.h"
#include "engines/nancy/ui/taskbar/taskbar.h"

#include "engines/nancy/misc/lightning.h"
#include "engines/nancy/misc/specialeffect.h"
#include "engines/nancy/misc/viewportfader.h"
#include "engines/nancy/ui/ndui/manager.h"
#ifdef ENABLE_NANCY_V4
#include "engines/nancy/script/api.h"
#include "engines/nancy/script/records.h"
#include "engines/nancy/script/scenecontext.h"
#endif
#ifdef ENABLE_NANCY_V5
#include "engines/nancy/script/v5/gamefunctions.h"
#endif

namespace Common {
DECLARE_SINGLETON(Nancy::State::Scene);
}

namespace Nancy {
namespace State {

void Scene::SceneSummary::read(Common::SeekableReadStream &stream) {
	char *buf = new char[0x32];
	int32 x = 0;
	int32 y = 0;
	int32 z = 0;

	stream.seek(0);
	Common::Serializer ser(&stream, nullptr);
	ser.setVersion(g_nancy->getGameType());

	ser.syncBytes((byte *)buf, 0x32);
	description = Common::String(buf);

	readFilename(stream, videoFile);

	// skip 2 unknown bytes
	ser.skip(2);
	videoFormat = stream.readUint16LE();

	// Load the palette data in The Vampire Diaries
	ser.skip(4, kGameTypeVampire, kGameTypeVampire);
	readFilenameArray(ser, palettes, 3, kGameTypeVampire, kGameTypeVampire);

	sound.readScene(stream);

	ser.syncAsUint16LE(panningType);
	ser.syncAsUint16LE(numberOfVideoFrames, kGameTypeVampire, kGameTypeNancy2);
	ser.syncAsUint16LE(degreesPerRotation);
	ser.syncAsUint16LE(totalViewAngle, kGameTypeVampire, kGameTypeNancy2);
	ser.syncAsUint32LE(x, kGameTypeNancy3);
	ser.syncAsUint32LE(y, kGameTypeNancy3);
	ser.syncAsUint32LE(z, kGameTypeNancy3);
	listenerPosition.set(x, y, z);
	ser.syncAsUint16LE(horizontalScrollDelta);
	ser.syncAsUint16LE(verticalScrollDelta);
	ser.syncAsUint16LE(horizontalEdgeSize);
	ser.syncAsUint16LE(verticalEdgeSize);
	slowMoveTimeDelta.syncAsUint16LE(ser);
	fastMoveTimeDelta.syncAsUint16LE(ser);
	ser.skip(1); // CD required for scene

	auto *bootSummary = GetEngineData(BSUM);
	assert(bootSummary);

	if (bootSummary->overrideMovementTimeDeltas) {
		slowMoveTimeDelta = bootSummary->slowMovementTimeDelta;
		fastMoveTimeDelta = bootSummary->fastMovementTimeDelta;
	}

	delete[] buf;
}

void Scene::SceneSummary::readTerse(Common::SeekableReadStream &stream) {
	char buf[0x32];
	stream.read(buf, 0x32);
	description = buf;
	readFilename(stream, videoFile);
	sound.readTerse(stream);
}

Scene::Scene() :
		_state (kInit),
		_lastHintCharacter(-1),
		_lastHintID(-1),
		_gameStateRequested(NancyState::kNone),
		_frame(),
		_viewport(),
		_textbox(),
		_inventoryBox(),
		_menuButton(nullptr),
		_helpButton(nullptr),
		_taskbar(nullptr),
		_pendingTaskbarButton(-1),
		_viewportOrnaments(nullptr),
		_textboxOrnaments(nullptr),
		_inventoryBoxOrnaments(nullptr),
		_clock(nullptr),
		_camera(nullptr),
		_actionManager(),
		_difficulty(0),
		_activeMovie(nullptr),
		_activeConversation(nullptr),
		_lightning(nullptr),
		_viewportFader(nullptr),
		_ndui(nullptr),
		_destroyOnExit(false),
		_isRunningAd(false),
		_hotspotDebug(50) {}

Scene::~Scene() {
	delete _helpButton;
	delete _menuButton;
	delete _taskbar;
	delete _viewportOrnaments;
	delete _textboxOrnaments;
	delete _inventoryBoxOrnaments;
	delete _clock;
	delete _camera;
	delete _lightning;
	delete _viewportFader;

	// The records, which go away after this, can't reach the UI anymore
	delete _ndui;
	_ndui = nullptr;

#ifdef ENABLE_NANCY_V4
	delete _scriptScene;
	_scriptScene = nullptr;
#endif

	_streams.clear();
	clearPuzzleData();
}

void Scene::process() {
	switch (_state) {
	case kInit:
		init();

		if (_state != kLoad) {
			break;
		}

		// fall through
	case kLoad:
		// The current scene keeps running under the fade that covers the change
		if (_viewportFader && _viewportFader->holdsSceneChange()) {
			run();
			break;
		}

		load();
		// fall through
	case kStartSound:
		_state = kRun;
		// From Nancy16 on, scene changes have no say about the sounds: they keep playing
		// into the new scene (e.g. Nancy's closing monologue, Nancy16 scenes 6514-6532).
		// Only loading a game stops them.
		if (_sceneState.currentScene.continueSceneSound == kLoadSceneSound && g_nancy->getGameType() <= kGameTypeNancy15) {
			g_nancy->_sound->stopAndUnloadSceneSpecificSounds();

			if (g_nancy->getGameType() <= kGameTypeNancy12) {
				g_nancy->_sound->loadSound(_sceneState.summary.sound);
				g_nancy->_sound->playSound(_sceneState.summary.sound);
			}
		}

		// From Nancy13 on, the sound of a scene can name the music mix of its area (its
		// environment, from Nancy17 on). A track of it, picked at random, starts whenever
		// a scene finds the channel of its sound silent, so the tracks follow one another
		// with no regard to scene changes.
		if (g_nancy->getGameType() >= kGameTypeNancy13 && g_nancy->getGameType() <= kGameTypeNancy18 &&
				!g_nancy->_sound->isSoundPlaying(_sceneState.summary.sound)) {
			g_nancy->_sound->loadSound(_sceneState.summary.sound, nullptr, true);
			g_nancy->_sound->playSound(_sceneState.summary.sound);
		}
		// fall through
	case kRun:
		run();
		break;
	}
}

void Scene::onStateEnter(const NancyState::NancyState prevState) {
	if (_state != kInit) {
		// Picks up a look chosen on the Design Select screen while we were away
		applyPlayerCharacter(g_nancy->getPlayerCharacter());

		registerGraphics();

		if (prevState != NancyState::kPause) {
			g_nancy->setTotalPlayTime(_timers.pushedPlayTime.getTotalMilliseconds());
		}

		_actionManager.onPause(false);

		g_nancy->_graphics->redrawAll();

		if (getHeldItem() != -1) {
			g_nancy->_cursor->setCursorItemID(getHeldItem());
		}

		if (prevState == NancyState::kPause) {
			g_nancy->_sound->pauseAllSounds(false);
		} else {
			g_nancy->_sound->pauseSceneSpecificSounds(false);
		}

		g_nancy->_sound->stopSound("MSND");
	}

	g_nancy->_hasJustSaved = false;
}

bool Scene::onStateExit(const NancyState::NancyState nextState) {
	if (_state == kRun) {
		// Exiting the state outside the kRun state means we've encountered an error
		g_nancy->_graphics->screenshotScreen(_lastScreenshot);
	}

	if (nextState != NancyState::kPause) {
		_timers.pushedPlayTime = g_nancy->getTotalPlayTime();
	}

	_actionManager.onPause(true);

	if (nextState == NancyState::kPause) {
		g_nancy->_sound->pauseAllSounds(true);
	} else {
		g_nancy->_sound->pauseSceneSpecificSounds(true);
	}

	_gameStateRequested = NancyState::kNone;

	// Re-register the clock so the open/close animation can continue playing inside Map
	if (nextState == NancyState::kMap && g_nancy->getGameType() == kGameTypeVampire) {
		_clock->registerGraphics();
	}

	return _destroyOnExit;
}

void Scene::changeScene(const SceneChangeDescription &sceneDescription) {
	if (sceneDescription.sceneID == kNoScene ||
			(sceneDescription.sceneID == kNoSceneNancy17 && g_nancy->getGameType() >= kGameTypeNancy17)) {
		return;
	}

	// A stream's records change the scene of their own stream
	SceneStream *runningStream = _streams.getRunning();
	if (runningStream) {
		runningStream->changeScene(Common::String::format("s%u", sceneDescription.sceneID), sceneDescription.frameID);
		return;
	}

	if (_state == kLoad) {
		return;
	}

	_sceneState.nextScene = sceneDescription;
	_state = kLoad;

#ifdef ENABLE_NANCY_V4
	// A numbered scene, which no name of an earlier change may stand in for
	_nextScriptSceneName.clear();
#endif

	if (_viewportFader) {
		_viewportFader->onSceneChange();
	}
}

#ifdef ENABLE_NANCY_V4
void Scene::changeScene(const Common::String &sceneName, uint16 frameID) {
	SceneChangeDescription scene;
	scene.frameID = frameID;
	scene.continueSceneSound = kContinueSceneSound;

	if (parseSceneName(sceneName, scene.sceneID)) {
		changeScene(scene);
		return;
	}

	if (_state == kLoad) {
		return;
	}

	// The name stands for the scene; its number stays kNoScene
	_sceneState.nextScene = scene;
	_nextScriptSceneName = sceneName;
	_state = kLoad;

	if (_viewportFader) {
		_viewportFader->onSceneChange();
	}
}
#endif

Common::String Scene::getMainSceneName() const {
#ifdef ENABLE_NANCY_V4
	if (!_scriptSceneName.empty()) {
		return _scriptSceneName;
	}
#endif

	return Common::String::format("s%u", _sceneState.currentScene.sceneID);
}

void Scene::pushScene(int16 itemID) {
	if (itemID == -1) {
		_sceneState.pushedScene = _sceneState.currentScene;
		_sceneState.isScenePushed = true;
	} else {
		if (_sceneState.isInvScenePushed) {
			// Re-add current pushed item
			addItemToInventory(_sceneState.pushedInvItemID);
		} else {
			// Only set this when another item hasn't been pushed, otherwise
			// the player will never be able to exit
			_sceneState.pushedInvScene = _sceneState.currentScene;
		}

		_sceneState.isInvScenePushed = true;
		_sceneState.pushedInvItemID = itemID;
	}
}

void Scene::popScene(bool inventory) {
	if (!inventory || _sceneState.pushedInvItemID == -1) {
		_sceneState.pushedScene.continueSceneSound = kContinueSceneSound;
		changeScene(_sceneState.pushedScene);
		_sceneState.isScenePushed = false;
	} else {
		_sceneState.pushedInvScene.continueSceneSound = kContinueSceneSound;
		changeScene(_sceneState.pushedInvScene);
		_sceneState.isInvScenePushed = false;
		addItemToInventory(_sceneState.pushedInvItemID);
		// Returning from a close-up view restores an item the player already
		// owned, so it must not raise the "new item" taskbar badge that
		// addItemToInventory sets for a genuine pickup.
		if (_taskbar) {
			_taskbar->clearNotification(kTaskButtonInventory, 0);
		}
		_sceneState.pushedInvItemID = kEvNoEvent;
		_sceneState.pushedInvScene.sceneID = kNoScene;
	}
}

void Scene::startUIPrepScene(int16 uiType, int16 prepSceneID) {
	if (_uiPrep.active || (uint16)prepSceneID == kNoScene) {
		return;
	}

	_uiPrep.active = true;
	_uiPrep.uiType = uiType;
	_uiPrep.returnScene = _sceneState.currentScene;
	_uiPrep.startMillis = g_system->getMillis();

	SceneChangeDescription desc;
	desc.sceneID = (uint16)prepSceneID;
	desc.frameID = 0;
	desc.verticalOffset = 0;
	changeScene(desc);
}

void Scene::finishUIPrepScene() {
	if (!_uiPrep.active) {
		return;
	}

	_uiPrep.active = false;

	// Restore the scene we were in when the popup was opened, keeping its sound.
	SceneChangeDescription ret = _uiPrep.returnScene;
	ret.continueSceneSound = kContinueSceneSound;
	changeScene(ret);

	// Open the popup whose prep scene just populated its content.
	switch (_uiPrep.uiType) {
	case kUITypeInventory:
		_inventoryPopup.open();
		break;
	case kUITypeNotebook:
		_notebookPopup.open();
		break;
	case kUITypeCellphone:
		_cellPhonePopup.open();
		break;
	default:
		break;
	}
}

void Scene::setPlayerTime(Time time, byte relative) {
	auto *bootSummary = GetEngineData(BSUM);
	assert(bootSummary);

	if (relative == kRelativeClockBump) {
		// Relative, add the specified time to current playerTime. The originals wrap
		// a negative time around to the previous day, which no game script needs.
		if ((int64)_timers.playerTime.getTotalMilliseconds() + (int32)time.getTotalMilliseconds() < 0) {
			warning("Moving the player time back past 00:00 is not supported");
			return;
		}

		uint16 day = _timers.playerTime.getDays();
		_timers.playerTime += time;

		// Moving the clock past midnight starts the next day, like the clock getting
		// there on its own, e.g. when the alarm clock wakes Nancy up in the morning
		if (g_nancy->getGameType() >= kGameTypeNancy16 && _timers.playerTime.getDays() != day) {
			advanceDayValue();
		}
	} else if (bootSummary->endOfDayFlag != kEvNoEvent) {
		// Absolute, the clock only holds the time of the current day
		_timers.playerTime = time;
	} else {
		// Absolute, maintain days but replace hours and minutes
		_timers.playerTime = _timers.playerTime.getDays() * 86400000 + time;
	}

	_timers.playerTimeNextMinute = g_nancy->getTotalPlayTime() + bootSummary->playerTimeMinuteLength;

	if (_ndui) {
		_ndui->updatePlayerTime();
	}
}

void Scene::setPlayerClock(Time time) {
	_timers.playerTime = time;

	if (_ndui) {
		_ndui->updatePlayerTime();
	}
}

uint Scene::getPlayerTimeMinutes() const {
	auto *bootSummary = GetEngineData(BSUM);
	assert(bootSummary);

	if (bootSummary->endOfDayFlag != kEvNoEvent) {
		// Games with an end of day don't wrap the clock at midnight, so
		// staying up late keeps counting past 24:00
		return _timers.playerTime.getTotalHours() * 60 + _timers.playerTime.getMinutes();
	}

	return _timers.playerTime.getHours() * 60 + _timers.playerTime.getMinutes();
}

byte Scene::getPlayerTOD() const {
	if (g_nancy->getGameType() <= kGameTypeNancy1) {
		if (_timers.playerTime.getHours() >= 7 && _timers.playerTime.getHours() < 18) {
			return kPlayerDay;
		} else if (_timers.playerTime.getHours() >= 19 || _timers.playerTime.getHours() < 6) {
			return kPlayerNight;
		} else {
			return kPlayerDuskDawn;
		}
	} else if (g_nancy->getGameType() <= kGameTypeNancy5) {
		// nancy2 and up removed dusk/dawn
		if (_timers.playerTime.getHours() >= 6 && _timers.playerTime.getHours() < 18) {
			return kPlayerDay;
		} else {
			return kPlayerNight;
		}
	} else {
		// nancy6 added the day start/end times (in minutes) to BSUM
		auto *bootSummary = GetEngineData(BSUM);
		assert(bootSummary);

		uint minutes = getPlayerTimeMinutes();

		if (minutes >= bootSummary->dayStartMinutes && minutes <= bootSummary->dayEndMinutes) {
			return kPlayerDay;
		} else {
			return kPlayerNight;
		}
	}
}

void Scene::addItemToInventory(int16 id, bool isAddedToFront) {
	if (id == -1) {
		return;
	}

	if (_flags.items[id] == g_nancy->_false) {
		_flags.items[id] = g_nancy->_true;
		++_inventoryChangeCount;
		if (_flags.heldItem == id) {
			setHeldItem(-1);
		}

		// Nancy26's scripts play their own sounds and show the items themselves
		if (g_nancy->getGameType() < kGameTypeNancy26) {
			g_nancy->_sound->playSound("BUOK");

			if (_ndui) {
				_ndui->showInventoryItem(id, true);
			}
		}

		if (g_nancy->getGameType() <= kGameTypeNancy9) {
			_inventoryBox.addItem(id);
		} else {
			// Nancy 10+ has no always-visible inventory box; the popup renders
			// from the shared, save-persisted order list instead. Items are
			// inserted at the front, except that when the UIIV chunk opts in
			// (appendItemsWhileOpen) an item added while the popup is open goes
			// to the end. That's how the most recently dropped item ends up last.
			bool addToBack = g_nancy->getGameType() >= kGameTypeNancy26;
			const ScriptBootData *scriptBoot = (const ScriptBootData *)g_nancy->getEngineData("ScriptBootData");
			if (scriptBoot && !scriptBoot->isInventoryAddedToFront) {
				addToBack = true;
			}

			if (_inventoryPopup.isOpen()) {
				const UIIV *uiivData = GetEngineData(UIIV);
				addToBack = uiivData && uiivData->appendItemsWhileOpen;
			}

			Common::Array<int16> &order = _inventoryBox.getOrder();
			for (uint i = 0; i < order.size(); ++i) {
				if (order[i] == id) {
					order.remove_at(i);
					break;
				}
			}
			if (addToBack && !isAddedToFront) {
				order.push_back(id);
			} else {
				order.insert_at(0, id);
			}

			if (_inventoryPopup.isOpen()) {
				_inventoryPopup.refreshGrid();
			} else if (_taskbar) {
				_taskbar->setNotification(kTaskButtonInventory, 0);
			}
		}
	}
}

void Scene::removeItemFromInventory(int16 id, bool pickUp) {
	if (id == -1) {
		return;
	}

	if (_flags.items[id] == g_nancy->_true || getHeldItem() == id) {
		_flags.items[id] = g_nancy->_false;
		++_inventoryChangeCount;

		// Unlike adding an item, this is silent: the inventory UI plays the
		// click itself when the player takes an item out
		if (pickUp) {
			setHeldItem(id);
		} else if (getHeldItem() == id) {
			setHeldItem(-1);
		}

		if (_ndui && g_nancy->getGameType() < kGameTypeNancy26) {
			_ndui->showInventoryItem(id, false);
		}

		if (g_nancy->getGameType() <= kGameTypeNancy9) {
			_inventoryBox.removeItem(id);
		} else {
			Common::Array<int16> &order = _inventoryBox.getOrder();
			for (uint i = 0; i < order.size(); ++i) {
				if (order[i] == id) {
					order.remove_at(i);
					break;
				}
			}

			if (_inventoryPopup.isOpen()) {
				_inventoryPopup.refreshGrid();
			}
		}
	}
}

void Scene::addItemToCharacterInventory(uint characterIndex, int16 id) {
	if (id == -1) {
		return;
	}

	if (characterIndex == g_nancy->getPlayerCharacter()) {
		if (hasItem(id) == g_nancy->_false) {
			addItemToInventory(id);
		}

		return;
	}

	auto *playerChar = (PlayerCharacterData *)getPuzzleData(PlayerCharacterData::getTag());
	if (!playerChar) {
		return;
	}

	PlayerCharacterData::Inventory &inventory = playerChar->getInventory(characterIndex);

	const uint numItems = g_nancy->getStaticData().numItems;
	inventory.items.resize(numItems, g_nancy->_false);
	inventory.disabledItems.resize(numItems, 0);

	if ((uint)id >= inventory.items.size() || inventory.items[id] == g_nancy->_true ||
			inventory.heldItem == id) {
		return;
	}

	inventory.items[id] = g_nancy->_true;

	// Handing an item to a character who hasn't been played yet makes their
	// inventory real; it would be thrown away on the next switch otherwise
	inventory.isValid = true;

	for (uint i = 0; i < inventory.order.size(); ++i) {
		if (inventory.order[i] == id) {
			inventory.order.remove_at(i);
			break;
		}
	}

	inventory.order.insert_at(0, id);
}

void Scene::removeItemFromCharacterInventory(uint characterIndex, int16 id, bool pickUp) {
	if (characterIndex == g_nancy->getPlayerCharacter()) {
		if (hasItem(id) == g_nancy->_true) {
			removeItemFromInventory(id, pickUp);
		}

		return;
	}

	auto *playerChar = (PlayerCharacterData *)getPuzzleData(PlayerCharacterData::getTag());
	if (!playerChar) {
		return;
	}

	// A character who hasn't been played yet owns nothing to take away
	PlayerCharacterData::Inventory &inventory = playerChar->getInventory(characterIndex);
	if (!inventory.isValid) {
		return;
	}

	if ((uint)id < inventory.items.size()) {
		inventory.items[id] = g_nancy->_false;
	}

	for (uint i = 0; i < inventory.order.size(); ++i) {
		if (inventory.order[i] == id) {
			inventory.order.remove_at(i);
			break;
		}
	}

	if (pickUp) {
		inventory.heldItem = id;
	} else if (inventory.heldItem == id) {
		inventory.heldItem = -1;
	}
}

int16 Scene::getCharacterHeldItem(uint characterIndex) {
	if (characterIndex == g_nancy->getPlayerCharacter()) {
		return getHeldItem();
	}

	auto *playerChar = (PlayerCharacterData *)getPuzzleData(PlayerCharacterData::getTag());
	return playerChar ? playerChar->getInventory(characterIndex).heldItem : -1;
}

void Scene::setCharacterHeldItem(uint characterIndex, int16 id) {
	if (characterIndex == g_nancy->getPlayerCharacter()) {
		setHeldItem(id);
		return;
	}

	auto *playerChar = (PlayerCharacterData *)getPuzzleData(PlayerCharacterData::getTag());
	if (!playerChar) {
		return;
	}

	PlayerCharacterData::Inventory &inventory = playerChar->getInventory(characterIndex);
	inventory.heldItem = id;

	if (id != -1) {
		// An item waiting in a character's hand makes their inventory real
		inventory.isValid = true;
	}
}

void Scene::returnCharacterHeldItem(uint characterIndex) {
	const int16 heldItem = getCharacterHeldItem(characterIndex);
	if (heldItem == -1) {
		return;
	}

	if (characterIndex == g_nancy->getPlayerCharacter()) {
		addItemToInventory(heldItem);
		return;
	}

	setCharacterHeldItem(characterIndex, -1);
	addItemToCharacterInventory(characterIndex, heldItem);
}

void Scene::giveItemToCharacter(uint characterIndex, int16 id, bool intoHand, bool forceIntoHand) {
	if (id == -1) {
		return;
	}

	if (!intoHand) {
		addItemToCharacterInventory(characterIndex, id);
		return;
	}

	const int16 heldItem = getCharacterHeldItem(characterIndex);
	if (heldItem == id) {
		// Already holding the item, e.g. when the scene reloads itself
		return;
	}

	if (heldItem != -1) {
		if (!forceIntoHand) {
			// Their hand is full and the record doesn't insist
			addItemToCharacterInventory(characterIndex, id);
			return;
		}

		returnCharacterHeldItem(characterIndex);
	}

	// Into the hand, out of the inventory if that is where the item was
	if (hasCharacterItem(characterIndex, id) == g_nancy->_true) {
		removeItemFromCharacterInventory(characterIndex, id, true);
	} else {
		setCharacterHeldItem(characterIndex, id);
	}
}

void Scene::setCharacterItemDisabledState(uint characterIndex, int16 id, byte state) {
	if (characterIndex == g_nancy->getPlayerCharacter()) {
		setItemDisabledState(id, state);
		return;
	}

	auto *playerChar = (PlayerCharacterData *)getPuzzleData(PlayerCharacterData::getTag());
	if (!playerChar || id < 0) {
		return;
	}

	// Unlike an item, a disabled state doesn't make a character's inventory
	// real: one who has never been played is set up from scratch when they are
	PlayerCharacterData::Inventory &inventory = playerChar->getInventory(characterIndex);
	inventory.disabledItems.resize(g_nancy->getStaticData().numItems, 0);

	if ((uint)id < inventory.disabledItems.size()) {
		inventory.disabledItems[id] = state;
	}
}

void Scene::setHeldItem(int16 id) {
	if (id != _flags.heldItem) {
		++_heldItemChangeCount;
	}

	_flags.heldItem = id; g_nancy->_cursor->setCursorItemID(id);
}

void Scene::setNoHeldItem() {
	if (getHeldItem() != -1) {
		addItemToInventory(getHeldItem());
	}
}

byte Scene::hasItem(int16 id) const {
	if (getHeldItem() == id) {
		return g_nancy->_true;
	} else if (id >= 0 && (uint)id < _flags.items.size()) {
		return _flags.items[id];
	} else {
		// Some scripts check for item IDs past the end of the inventory. The
		// original reads those out of bounds and gets a zero, so reporting the
		// item as missing matches it.
		debug(2, "Scene::hasItem: out-of-range id %d (items.size=%u)", id,
			  (uint)_flags.items.size());
		return g_nancy->_false;
	}
}

byte Scene::hasCharacterItem(uint characterIndex, int16 id) {
	if (characterIndex == g_nancy->getPlayerCharacter()) {
		return hasItem(id);
	}

	auto *playerChar = (PlayerCharacterData *)getPuzzleData(PlayerCharacterData::getTag());
	if (!playerChar) {
		return g_nancy->_false;
	}

	const PlayerCharacterData::Inventory &inventory = playerChar->getInventory(characterIndex);
	if (inventory.heldItem == id) {
		return g_nancy->_true;
	}

	if (id >= 0 && (uint)id < inventory.items.size()) {
		return inventory.items[id];
	}

	return g_nancy->_false;
}

int32 Scene::getCharacterUIResource(uint characterIndex, uint index) {
	if (characterIndex == g_nancy->getPlayerCharacter()) {
		return getUIResource(index);
	}

	auto *resourceData = (UIResourceData *)getPuzzleData(UIResourceData::getTag());
	if (!resourceData) {
		return 0;
	}

	// A character who hasn't been played yet has no resources of their own yet
	const Common::Array<int32> &characterSet = resourceData->getCharacterValues(characterIndex);
	return index < characterSet.size() ? characterSet[index] : 0;
}

void Scene::installInventorySoundOverride(byte command, const SoundDescription &sound,
		const Common::String &caption, uint16 itemID, byte characterIndex) {
	InventorySoundOverrideData::Override newOverride;

	// An override can be installed on a character who isn't being played, so it
	// waits in their own set until they are
	uint targetCharacter = characterIndex < kMaxPlayerCharacters ?
		characterIndex : MIN<uint>(g_nancy->getPlayerCharacter(), kMaxPlayerCharacters - 1);
	auto *overrideData = (InventorySoundOverrideData *)getPuzzleData(InventorySoundOverrideData::getTag());
	Common::HashMap<uint16, InventorySoundOverrideData::Override> &overrides = overrideData->overrides[targetCharacter];

	switch (command) {
	case kInvSoundOverrideCommandNoSound :
		// Make the sound silent
		newOverride.sound = sound;
		newOverride.sound.name = "NO SOUND";
		newOverride.caption = caption; // Assumes the caption will be empty
		overrides.setVal(itemID, newOverride);
		break;
	case kInvSoundOverrideCommandNewSound :
		newOverride.sound = sound;
		newOverride.caption = caption;
		overrides.setVal(itemID, newOverride);
		break;
	case kInvSoundOverrideCommandICant :
		// Make the sound the default "I can't use that here"
		newOverride.isDefault = true;
		overrides.setVal(itemID, newOverride);
		break;
	case kInvSoundOverrideCommandTurnOff :
		// Remove any previous override
		overrides.erase(itemID);
		break;
	default :
		return;
	}
}

// Nancy9 and newer no longer store the "can't" caption alongside the sound.
// Instead, the caption is looked up in the CVTX text chunks by the played
// sound's name: the narration/observations (AUTOTEXT) chunk is searched first,
// then the conversation (CONVO) chunk. Games that predate the change have no
// text chunks, so they always end up with the caption stored in the data.
static Common::String getSoundSubtitle(const Common::String &soundName, const Common::String &fallback) {
	if (!soundName.empty() && !soundName.equalsIgnoreCase("NO SOUND")) {
		const CVTX *autotext = (const CVTX *)g_nancy->getEngineData("AUTOTEXT");
		if (autotext) {
			Common::String text = autotext->texts.getValOrDefault(soundName, "");
			if (!text.empty()) {
				return text;
			}
		}

		const CVTX *convo = (const CVTX *)g_nancy->getEngineData("CONVO");
		if (convo) {
			Common::String text = convo->texts.getValOrDefault(soundName, "");
			if (!text.empty()) {
				return text;
			}
		}
	}

	return fallback;
}

Common::HashMap<uint16, InventorySoundOverrideData::Override> &Scene::activeSoundOverrides() {
	auto *overrideData = (InventorySoundOverrideData *)getPuzzleData(InventorySoundOverrideData::getTag());
	return overrideData->overrides[MIN<uint>(g_nancy->getPlayerCharacter(), kMaxPlayerCharacters - 1)];
}

// Nancy15 moved the "can't" responses out of the inventory data and into the
// active player character's PUIV bank: one group of interchangeable sounds per
// item, keyed by item ID, plus the character's generic response, which is the
// one the InventorySoundOverride record installs for its default command. They
// all share the bank's channel and volume.
bool Scene::getPlayerCantSound(int16 itemID, SoundDescription &sound) const {
	auto *puivData = GetEngineData(PUIV);
	if (!puivData) {
		return false;
	}

	Common::String name;

	if (itemID < 0) {
		name = puivData->name;
	} else {
		for (uint i = 0; i < puivData->soundGroups.size(); ++i) {
			const PUIV::SoundGroup &group = puivData->soundGroups[i];
			if (group.tag == itemID && group.variants.size()) {
				// The variants are interchangeable, so one is picked at random
				name = group.variants[g_nancy->_randomSource->getRandomNumber(group.variants.size() - 1)];
				break;
			}
		}
	}

	if (name.empty() || name.equalsIgnoreCase("NO SOUND")) {
		return false;
	}

	sound.name = name;
	sound.channelID = puivData->channelID;
	sound.volume = puivData->volume;

	return true;
}

void Scene::playPlayerCantSound(int16 itemID) {
	auto *inventoryData = GetEngineData(INV);
	assert(inventoryData);

	SoundDescription sound;
	Common::String caption;

	if (itemID >= 0 && activeSoundOverrides().contains(itemID)) {
		InventorySoundOverrideData::Override &override = activeSoundOverrides()[itemID];

		if (override.isDefault) {
			// Back to the character's generic response
			if (!getPlayerCantSound(-1, sound)) {
				return;
			}
		} else {
			sound = override.sound;
			caption = override.caption;
		}
	} else if (!getPlayerCantSound(itemID, sound)) {
		// An item with no response of its own stays silent
		return;
	}

	if (sound.name.empty() || sound.name.equalsIgnoreCase("NO SOUND")) {
		// Silenced by an override
		return;
	}

	// One response at a time: if the bank's channel is busy, the sound (and its
	// caption) are left alone instead of being restarted or overlapped
	if (g_nancy->_sound->isSoundPlaying(sound.channelID)) {
		return;
	}

	if (ConfMan.getBool("subtitles")) {
		_textbox.clear();
	}

	g_nancy->_sound->loadSound(sound);
	g_nancy->_sound->playSound(sound);

	if (ConfMan.getBool("subtitles")) {
		_textbox.addTextLine(getSoundSubtitle(sound.name, caption), inventoryData->captionAutoClearTime);
	}
}

void Scene::playItemCantSound(int16 itemID, bool notHoldingSound) {
	// Improvement: nancy2 never shows the caption text, even though it exists in the data; we show it
	auto *inventoryData = GetEngineData(INV);
	assert(inventoryData);

	// Nancy15 keeps no "can't" sounds in the inventory data; they come from the
	// player character's own bank instead
	if (g_nancy->getGameType() >= kGameTypeNancy15) {
		playPlayerCantSound(itemID);
		return;
	}

	// Nancy9 and newer play every "can't" sound on the same dedicated sound-effects
	// channel as the default "can't" sound. If one is already playing, leave it (and
	// the current caption) alone instead of restarting it or overlapping a new one.
	if (g_nancy->getGameType() >= kGameTypeNancy9 &&
			g_nancy->_sound->isSoundPlaying(inventoryData->cantSound.channelID)) {
		return;
	}

	if (ConfMan.getBool("subtitles") && g_nancy->getGameType() >= kGameTypeNancy2) {
		_textbox.clear();
	}

	if (itemID < 0) {
		if (inventoryData->cantSound.name.size()) {
			// Play default "can't" inside inventory data (if present)
			g_nancy->_sound->loadSound(inventoryData->cantSound);
			g_nancy->_sound->playSound(inventoryData->cantSound);

			if (ConfMan.getBool("subtitles")) {
				_textbox.addTextLine(getSoundSubtitle(inventoryData->cantSound.name, inventoryData->cantText),
					inventoryData->captionAutoClearTime);
			}
		} else {
			// TVD and nancy1 contain no sound data in INV, and have no captions
			g_nancy->_sound->playSound("CANT");
		}
	} else if ((uint)itemID < _flags.items.size()) {
		if (activeSoundOverrides().contains(itemID)) {
			// We have an override installed
			InventorySoundOverrideData::Override &override = activeSoundOverrides()[itemID];
			if (!override.isDefault) {
				// Not set to the default sound, play the override
				g_nancy->_sound->loadSound(override.sound);
				g_nancy->_sound->playSound(override.sound);

				if (ConfMan.getBool("subtitles")) {
					// The caption is looked up in the CVTX text chunks by the
					// override's sound name; the stored caption is the fallback
					_textbox.addTextLine(getSoundSubtitle(override.sound.name, override.caption),
						inventoryData->captionAutoClearTime);
				}
				return;
			} else {
				// Play the default "I can't" sound
				const INV::ItemDescription item = inventoryData->itemDescriptions[itemID];

				if (notHoldingSound && item.cantSoundNotHolding.name.size()) {
					// This field only exists in nancy2
					g_nancy->_sound->loadSound(item.cantSoundNotHolding);
					g_nancy->_sound->playSound(item.cantSoundNotHolding);

					if (ConfMan.getBool("subtitles")) {
						_textbox.addTextLine(item.cantTextNotHolding, inventoryData->captionAutoClearTime);
					}
				} else if (inventoryData->cantSound.name.size()) {
					g_nancy->_sound->loadSound(inventoryData->cantSound);
					g_nancy->_sound->playSound(inventoryData->cantSound);

					if (ConfMan.getBool("subtitles")) {
						_textbox.addTextLine(getSoundSubtitle(inventoryData->cantSound.name, inventoryData->cantText),
							inventoryData->captionAutoClearTime);
					}
				} else {
					// Should be unreachable
					g_nancy->_sound->playSound("CANT");
				}

				return;
			}
		}

		// No override installed
		const INV::ItemDescription item = inventoryData->itemDescriptions[itemID];

		if (item.cantSound.name.size()) {
			// The inventory data contains a custom "can't" sound for this item
			SoundDescription cantSound = item.cantSound;
			Common::String cantText = item.cantText;

			// Nancy9 and newer store up to three "can't" sound variants per item
			// (the default in slot 0, plus two optional alternatives), but no longer
			// store the playback settings or caption alongside them.
			if (g_nancy->getGameType() >= kGameTypeNancy9) {
				// Count the valid alternatives and pick one at random, including
				// the default in slot 0
				uint numChoices = 1;
				while (numChoices < 3 && item.cantSounds[numChoices].name.size() &&
						!item.cantSounds[numChoices].name.equalsIgnoreCase("NO SOUND")) {
					++numChoices;
				}

				uint soundIndex = g_nancy->_randomSource->getRandomNumber(numChoices - 1);

				// These sounds share the playback settings (channel, volume, ...) of
				// the default "can't" sound, so they play on a sound-effects channel
				// without cutting off the background music
				cantSound = inventoryData->cantSound;
				cantSound.name = item.cantSounds[soundIndex].name;

				// The caption is looked up in the CVTX text chunks by the sound's
				// name; the item's own caption field is only a fallback
				cantText = getSoundSubtitle(cantSound.name, item.cantTexts[soundIndex]);
			}

			g_nancy->_sound->loadSound(cantSound);
			g_nancy->_sound->playSound(cantSound);

			if (ConfMan.getBool("subtitles")) {
				_textbox.addTextLine(cantText, inventoryData->captionAutoClearTime);
			}
		} else if (inventoryData->cantSound.name.size()) {
			// No custom sound, play default "can't" inside inventory data. Should (?) be unreachable
			g_nancy->_sound->loadSound(inventoryData->cantSound);
			g_nancy->_sound->playSound(inventoryData->cantSound);

			if (ConfMan.getBool("subtitles")) {
				_textbox.addTextLine(getSoundSubtitle(inventoryData->cantSound.name, inventoryData->cantText),
					inventoryData->captionAutoClearTime);
			}
		} else {
			// TVD and nancy1 contain no sound data in INV, and have no captions
			g_nancy->_sound->playSound("CANT");
		}
	}
}

// The generic flags are the ones that get cleared with every scene
static bool isGenericEventFlag(int16 index) {
	for (uint16 id : g_nancy->getStaticData().genericEventFlags) {
		if (id == index) {
			return true;
		}
	}

	return false;
}

int16 Scene::eventFlagToIndex(int16 label) const {
	// Nancy3+ number their event flags from 1000. Nancy12 then split the flags
	// into two ranges: the generic engine flags kept the 1xxx numbering, while
	// the game-specific flags were renumbered from 2000. Subtracting a flat 1000
	// from any 1xxx/2xxx label keeps the two ranges in separate, non-overlapping
	// regions of the flags array (generic flags in [0, 1000), game-specific flags
	// in [1000, ...)).
	if (label >= 1000) {
		label -= 1000;
	}

	return label;
}

void Scene::setEventFlag(int16 label, byte flag) {
	label = eventFlagToIndex(label);

	SceneStream *runningStream = _streams.getRunning();
	if (runningStream && isGenericEventFlag(label)) {
		runningStream->setEventFlag(label, flag);
		return;
	}

	if (label > kEvNoEvent && (uint)label < g_nancy->getStaticData().numEventFlags) {
		_flags.eventFlags[label] = flag;
	}
}

void Scene::setEventFlag(FlagDescription eventFlag) {
	setEventFlag(eventFlag.label, eventFlag.flag);
}

bool Scene::getEventFlag(int16 label, byte flag) const {
	label = eventFlagToIndex(label);

	SceneStream *runningStream = _streams.getRunning();
	if (runningStream && isGenericEventFlag(label)) {
		return runningStream->getEventFlag(label) == flag;
	}

	if (label > kEvNoEvent && (uint)label < g_nancy->getStaticData().numEventFlags) {
		return _flags.eventFlags[label] == flag;
	} else {
		return false;
	}
}

bool Scene::getEventFlag(FlagDescription eventFlag) const {
	return getEventFlag(eventFlag.label, eventFlag.flag);
}

// On first use, seed each resource value from the UIRC boot chunk. After a save
// is loaded `seeded` is already true, so the restored values are kept.
static void seedUIResourceData(UIResourceData *data) {
	if (!data || data->seeded) {
		return;
	}

	const UIRC *uirc = GetEngineData(UIRC)

	data->seeded = true;
	if (uirc) {
		data->values.resize(uirc->items.size());
		for (uint i = 0; i < uirc->items.size(); ++i) {
			data->values[i] = uirc->items[i].startingValue;
		}
	}
}

// The character being played keeps their resources in `values`; the other
// protagonists' sets are parked in `characterValues` until they are played.
// A character who has never been played starts from the UIRC starting values.
static Common::Array<int32> *characterResourceValues(UIResourceData *data, byte characterIndex) {
	if (!data) {
		return nullptr;
	}

	if (characterIndex == kPlayerCharacterActive || characterIndex == g_nancy->getPlayerCharacter()) {
		return &data->values;
	}

	if (characterIndex >= kMaxPlayerCharacters) {
		warning("UI resource change for unknown player character %u, using the active one", characterIndex);
		return &data->values;
	}

	Common::Array<int32> &stored = data->getCharacterValues(characterIndex);
	if (stored.empty()) {
		stored.resize(data->values.size(), 0);

		const UIRC *uirc = GetEngineData(UIRC)
		if (uirc) {
			for (uint i = 0; i < stored.size() && i < uirc->items.size(); ++i) {
				stored[i] = uirc->items[i].startingValue;
			}
		}
	}

	return &stored;
}

int32 Scene::getUIResource(uint index, byte characterIndex) {
	UIResourceData *data = (UIResourceData *)getPuzzleData(UIResourceData::getTag());
	seedUIResourceData(data);
	Common::Array<int32> *values = characterResourceValues(data, characterIndex);
	if (!values || index >= values->size()) {
		return 0;
	}
	return (*values)[index];
}

void Scene::setUIResource(uint index, int32 value, byte characterIndex) {
	UIResourceData *data = (UIResourceData *)getPuzzleData(UIResourceData::getTag());
	seedUIResourceData(data);
	Common::Array<int32> *values = characterResourceValues(data, characterIndex);
	if (!values || index >= values->size()) {
		return;
	}

	// Nancy 14 added a per-resource maximum. It guards the fixed-width display
	// rather than capping the resource: a value above it empties the resource
	// outright instead of being clamped to it.
	if (g_nancy->getGameType() >= kGameTypeNancy14) {
		const UIRC *uirc = GetEngineData(UIRC)
		if (uirc && index < uirc->items.size() && value > (int32)uirc->items[index].maxValue) {
			value = 0;
		}
	}

	(*values)[index] = MAX<int32>(value, 0);
}

// Nancy 11+ AR 30/31 store the "player scrolling disabled" state in an event
// flag (eventData[0x21] in the original). It persists across scenes and is
// saved/restored together with the rest of the event flags. Nancy12 shifted the
// engine's generic flag numbering up by 10, moving this flag from 1033 to 1043.
// Nancy15 widened the scene-cleared generic block over 1043 and moved the flag
// to 1002.
static int16 playerScrollingDisabledFlag() {
	if (g_nancy->getGameType() >= kGameTypeNancy15) {
		return 1002;
	}

	return g_nancy->getGameType() >= kGameTypeNancy12 ? 1043 : 1033;
}

void Scene::setPlayerScrolling(bool enabled) {
	setEventFlag(playerScrollingDisabledFlag(), enabled ? g_nancy->_false : g_nancy->_true);
}

bool Scene::getPlayerScrolling() const {
	// Player-scrolling control only exists from Nancy 11; older games must not
	// consult this flag, since they may use that event-flag index for something else
	if (g_nancy->getGameType() < kGameTypeNancy11) {
		return true;
	}

	return !getEventFlag(playerScrollingDisabledFlag(), g_nancy->_true);
}

void Scene::setLogicCondition(int16 label, byte flag) {
	if (label > kEvNoEvent) {
		if (label >= 2000) {
			// In nancy3 and onwards logic conditions begin from 2000
			label -= 2000;
		}

		if ((uint)label < 30) {
			_flags.logicConditions[label].flag = flag;
			_flags.logicConditions[label].timestamp = g_nancy->getTotalPlayTime();
		}
	}
}

bool Scene::getLogicCondition(int16 label, byte flag) const {
	if (label > kEvNoEvent) {
		return _flags.logicConditions[label].flag == flag;
	} else {
		return false;
	}
}

void Scene::clearLogicConditions() {
	for (auto &cond : _flags.logicConditions) {
		cond.flag = g_nancy->_false;
		cond.timestamp = 0;
	}
}

void Scene::useHint(uint16 characterID, uint16 hintID) {
	if (_lastHintID != hintID || _lastHintCharacter != characterID) {
		_hintsRemaining[_difficulty] += g_nancy->getStaticData().hints[characterID][hintID].hintWeight;
		_lastHintCharacter = characterID;
		_lastHintID = hintID;
	}
}

void Scene::registerGraphics() {
	_frame.registerGraphics();
	_viewport.registerGraphics();

	// The scenes of the streams, and from Nancy19 on the scripts of the main
	// scene, have their own graphics
	_streams.registerGraphics();

#ifdef ENABLE_NANCY_V4
	if (_scriptScene) {
		_scriptScene->registerGraphics();
	}
#endif

	// Pre-Nancy 10: inventory box is always-on-screen.
	// Nancy 10+: a separate popup widget driven by UIIV (initially hidden).
	// Nancy 16+: all of the UI is made of NDUI panels.
	if (_ndui) {
		_ndui->registerGraphics();
	} else if (g_nancy->getGameType() <= kGameTypeNancy9) {
		_textbox.registerGraphics();
		_inventoryBox.registerGraphics();
	} else if (g_nancy->getGameType() <= kGameTypeNancy15) {
		_textbox.registerGraphics();
		_inventoryPopup.registerGraphics();
		_notebookPopup.registerGraphics();
		_cellPhonePopup.registerGraphics();
		_conversationPopup.registerGraphics();
	}

	_hotspotDebug.registerGraphics();

	if (_menuButton) {
		_menuButton->registerGraphics();
		_menuButton->setVisible(false);
	}

	if (_helpButton) {
		_helpButton->registerGraphics();
		_helpButton->setVisible(false);
	}

	if (_taskbar) {
		_taskbar->registerGraphics();
	}

	if (_viewportOrnaments) {
		_viewportOrnaments->registerGraphics();
		_viewportOrnaments->setVisible(true);
	}

	if (_textboxOrnaments) {
		_textboxOrnaments->registerGraphics();
		_textboxOrnaments->setVisible(true);
	}

	if (_inventoryBoxOrnaments) {
		_inventoryBoxOrnaments->registerGraphics();
		_inventoryBoxOrnaments->setVisible(true);
	}

	if (_viewportFader) {
		_viewportFader->registerGraphics();
	}

	if (_clock) {
		_clock->registerGraphics();
	}

	if (_camera) {
		_camera->registerGraphics();
	}
}

bool Scene::changePlayerCharacter(uint characterIndex) {
	uint previousCharacter = g_nancy->getPlayerCharacter();

	if (!applyPlayerCharacter(characterIndex)) {
		return false;
	}

	// Each protagonist carries their own items and resources, so the outgoing
	// character's are parked and the incoming character's are made live
	storeCharacterInventory(previousCharacter);
	storeCharacterResources(previousCharacter);
	inheritBrotherProgress(characterIndex);
	loadCharacterInventory(characterIndex);
	loadCharacterResources(characterIndex);

	// The inventory panel was filled in before the swap, with the items of the
	// outgoing character
	auto *playerChar = (PlayerCharacterData *)getPuzzleData(PlayerCharacterData::getTag());
	if (_ndui && playerChar) {
		const Common::Array<byte> &previousItems = playerChar->getInventory(previousCharacter).items;
		for (uint i = 0; i < previousItems.size(); ++i) {
			if (previousItems[i] == g_nancy->_true) {
				_ndui->showInventoryItem(i, false);
			}
		}

		showInventoryButtons();
	}

	return true;
}

void Scene::showInventoryButtons() {
	// Each item shown goes first, or last in the games that put new items last,
	// so the buttons come out in the order of the list
	const Common::Array<int16> &order = _inventoryBox.getOrder();
	const ScriptBootData *scriptBoot = (const ScriptBootData *)g_nancy->getEngineData("ScriptBootData");
	const bool isAddedLast = scriptBoot && !scriptBoot->isInventoryAddedToFront;
	for (uint i = 0; i < order.size(); ++i) {
		const int16 id = isAddedLast ? order[i] : order[order.size() - 1 - i];
		if (id != -1 && _flags.items[id] == g_nancy->_true) {
			_ndui->showInventoryItem(id, true);
		}
	}
}

void Scene::inheritBrotherProgress(uint characterIndex) {
	if (g_nancy->getGameType() != kGameTypeNancy15 ||
			(characterIndex != kPlayerCharacterFrank && characterIndex != kPlayerCharacterJoe)) {
		return;
	}

	auto *playerChar = (PlayerCharacterData *)getPuzzleData(PlayerCharacterData::getTag());
	auto *journalData = (JournalData *)getPuzzleData(JournalData::getTag());
	if (!playerChar || !journalData) {
		return;
	}

	// The Hardy boys work the case as a team, so whichever brother is played
	// second takes over the notes the other has already made instead of
	// starting a fresh journal. Nancy always keeps her own. Their resources
	// (the money they carry) and their shared phone pass over the same way;
	// their items don't.
	const uint brother = characterIndex == kPlayerCharacterFrank ? kPlayerCharacterJoe : kPlayerCharacterFrank;
	if (!playerChar->getInventory(characterIndex).isValid && playerChar->getInventory(brother).isValid) {
		journalData->inheritEntries(brother, characterIndex);

		auto *resourceData = (UIResourceData *)getPuzzleData(UIResourceData::getTag());
		if (resourceData) {
			resourceData->getCharacterValues(characterIndex) = resourceData->getCharacterValues(brother);
		}

		auto *cellData = (CellPhoneData *)getPuzzleData(CellPhoneData::getTag());
		if (cellData) {
			cellData->phones[characterIndex] = cellData->phones[brother];
		}
	}
}

void Scene::storeCharacterInventory(uint characterIndex) {
	auto *playerChar = (PlayerCharacterData *)getPuzzleData(PlayerCharacterData::getTag());
	if (!playerChar) {
		return;
	}

	PlayerCharacterData::Inventory &inventory = playerChar->getInventory(characterIndex);
	inventory.isValid = true;
	inventory.heldItem = _flags.heldItem;
	inventory.items = _flags.items;
	inventory.disabledItems = _flags.disabledItems;
	inventory.order = _inventoryBox.getOrder();
}

void Scene::loadCharacterInventory(uint characterIndex) {
	auto *playerChar = (PlayerCharacterData *)getPuzzleData(PlayerCharacterData::getTag());
	if (!playerChar) {
		return;
	}

	const uint numItems = g_nancy->getStaticData().numItems;
	PlayerCharacterData::Inventory &inventory = playerChar->getInventory(characterIndex);

	if (inventory.isValid) {
		_flags.items = inventory.items;
		_flags.disabledItems = inventory.disabledItems;
		_inventoryBox.getOrder() = inventory.order;
		setHeldItem(inventory.heldItem);
	} else {
		// A character that hasn't been played yet starts out empty-handed
		_flags.items.clear();
		_flags.disabledItems.clear();
		_inventoryBox.getOrder().clear();
		setHeldItem(-1);
	}

	_flags.items.resize(numItems, g_nancy->_false);
	_flags.disabledItems.resize(numItems, 0);

	if (_inventoryPopup.isOpen()) {
		_inventoryPopup.refreshGrid();
	}
}

void Scene::storeCharacterResources(uint characterIndex) {
	auto *resourceData = (UIResourceData *)getPuzzleData(UIResourceData::getTag());
	if (!resourceData || !resourceData->seeded) {
		return;
	}

	resourceData->getCharacterValues(characterIndex) = resourceData->values;
}

void Scene::loadCharacterResources(uint characterIndex) {
	auto *resourceData = (UIResourceData *)getPuzzleData(UIResourceData::getTag());
	if (!resourceData) {
		return;
	}

	Common::Array<int32> &characterSet = resourceData->getCharacterValues(characterIndex);
	resourceData->values = characterSet;

	// A character who hasn't been played yet starts from the resource values in
	// their own UIRC, which the switch has just loaded
	resourceData->seeded = !characterSet.empty();
}

void Scene::setPlayerCharacterDesign(uint characterIndex, const Common::String &designName) {
	g_nancy->setPlayerCharacterDesign(characterIndex, designName);

	auto *playerChar = (PlayerCharacterData *)getPuzzleData(PlayerCharacterData::getTag());
	if (playerChar && characterIndex < kMaxPlayerCharacters) {
		playerChar->designs[characterIndex] = designName;
	}

	// The rebuild is left to onStateEnter(). The Design Select screen is a
	// different state, and tearing the scene's widgets down from underneath it
	// would draw them over that screen for a frame.
}

bool Scene::applyPlayerCharacter(uint characterIndex) {
	if (g_nancy->getGameType() < kGameTypeNancy15 || !g_nancy->playerCharacterNeedsReload(characterIndex)) {
		return false;
	}

#ifdef ENABLE_NANCY_V4
	// Nancy19 keeps the UI its scripts made. The script the outgoing character
	// took over with ends, the one they leave with runs, and so does the one the
	// new character takes over with. A UI that isn't there yet starts the last
	// one itself when it is.
	if (g_nancy->getGameType() >= kGameTypeNancy19) {
		const ScriptBootData *boot = (const ScriptBootData *)g_nancy->getEngineData("ScriptBootData");
		assert(boot);

		const uint outgoingIndex = g_nancy->getPlayerCharacter();
		ScriptBootData::Player outgoing;
		if (outgoingIndex < boot->players.size()) {
			outgoing = boot->players[outgoingIndex];
		}

		if (!g_nancy->setPlayerCharacter(characterIndex)) {
			return false;
		}

		if (_isScriptedUIReady) {
			if (!outgoing.becomeSceneName.empty()) {
				_streams.end(outgoing.becomeSceneName.toString() + "_Stream");
			}

			beginPlayerScript(outgoing.leaveSceneName);

			// The new character gets a UI of their own, without the journal
			// entries and the tasks of the outgoing one, e.g. the task of the
			// tutorial in Nancy21
			Script::hidePlayerEntries(outgoingIndex);
			Script::showPlayerEntries();

			if (characterIndex < boot->players.size()) {
				beginPlayerScript(boot->players[characterIndex].becomeSceneName);
			}
		}

		return true;
	}
#endif

	// The open popups describe the outgoing character, so get them off the
	// screen while the data they were built from is still around
	closeActivePopups();

	if (_ndui) {
		// Nancy17 has a script for a character to take over with, and one to leave
		// with. The first runs for as long as the character is played.
		const PUIH *puih = GetEngineData(PUIH);
		const Common::String becomeScriptName = puih->becomeScriptName.toString();
		const Common::String leaveScriptName = puih->leaveScriptName.toString();

		if (!g_nancy->setPlayerCharacter(characterIndex)) {
			return false;
		}

		initUI();

		if (!becomeScriptName.empty()) {
			_streams.end(becomeScriptName + "_Stream");
		}

		if (!leaveScriptName.empty()) {
			StreamFlags flags;
			flags.runsFirst = true;
			_streams.begin(leaveScriptName + "_Stream", leaveScriptName, 0, flags);
		}

		g_nancy->_graphics->redrawAll();
		return true;
	}

	if (!g_nancy->setPlayerCharacter(characterIndex)) {
		return false;
	}

	auto *taskData = GetEngineData(TASK);
	assert(taskData);
	_frame.init(taskData->imageName);

	_textbox.init();
	_inventoryPopup.init();
	_notebookPopup.init();
	_cellPhonePopup.init();
	_conversationPopup.init();

	delete _taskbar;
	_taskbar = new UI::Taskbar();
	_taskbar->init();
	_taskbar->syncFromPuzzleData();
	_taskbar->updateNotificationStates(_sceneState.currentScene.sceneID);

	if (_camera) {
		_camera->init();
	}

	registerGraphics();
	g_nancy->_graphics->redrawAll();

	return true;
}

void Scene::changeSceneVideo(const Common::Path &videoFile) {
	_sceneState.summary.videoFile = videoFile;

	const Common::Path palettePath = !_sceneState.summary.palettes.empty() ?
		_sceneState.summary.palettes[(byte)_sceneState.currentScene.paletteID] :
		Common::Path();

	// The replacement covers the same location, so the vertical scroll carries
	// over, but panning restarts from the video's first frame
	_sceneState.currentScene.frameID = 0;
	_viewport.loadVideo(videoFile,
						0,
						_viewport.getCurVerticalScroll(),
						_sceneState.summary.panningType,
						_sceneState.summary.videoFormat,
						palettePath);

	// loadVideo() re-enables every edge, so the scene's own restrictions
	// have to be reapplied on top of the new video
	if (_viewport.getFrameCount() <= 1) {
		_viewport.disableEdges(kLeft | kRight);
	}

	if (_viewport.getMaxScroll() == 0) {
		_viewport.disableEdges(kUp | kDown);
	}
}

void Scene::synchronize(Common::Serializer &ser) {
	if (_flags.eventFlags.empty())
		init();

#ifdef ENABLE_NANCY_V4
	if (ser.isSaving() && _scriptScene) {
		_scriptScene->onSave(g_nancy->getSaveName());
	}
#endif

	if (ser.isSaving() && !_streams.isEmpty()) {
		_streams.store();
	}

	ser.syncAsUint16LE(_sceneState.currentScene.sceneID);
	ser.syncAsUint16LE(_sceneState.currentScene.frameID);
	ser.syncAsUint16LE(_sceneState.currentScene.verticalOffset);

	if (g_nancy->getGameType() >= kGameTypeNancy3) {
		ser.syncAsUint16LE(_sceneState.currentScene.frontVectorFrameID);

		for (uint i = 0; i < 3; ++i) {
			ser.syncAsFloatLE(_sceneState.currentScene.listenerFrontVector.getData()[i]);
		}
	}

#ifdef ENABLE_NANCY_V4
	// Scenes can go by name from Lights, Camera, Curses on; no saved game of
	// the earlier games can be in one
	if (g_nancy->getGameType() >= kGameTypeNancyDossier1) {
		ser.syncString(_scriptSceneName);

		// The scene gets loaded again below, from nextScene and this name. A save
		// made as the scene changes leaves the name of the next scene alone.
		if (ser.isLoading()) {
			_nextScriptSceneName = _scriptSceneName;
		}
	}
#endif

	if (ser.isLoading()) {
		_sceneState.currentScene.continueSceneSound = kLoadSceneSound;
		_sceneState.nextScene = _sceneState.currentScene;

		g_nancy->_sound->stopAllSounds();

		_streams.clear();

		// The scripts of a scene read the flags and what the scripts saved
		// while the scene loads, so it waits until those are back
		if (g_nancy->getGameType() < kGameTypeNancy19) {
			load(true);
		}
#ifdef ENABLE_NANCY_V4
		else if (_scriptScene) {
			// Until then the main stream has no scene, which the managers
			// that run before it check for
			_scriptScene->end();
			delete _scriptScene;
			_scriptScene = nullptr;
		}
#endif
	}

	ser.syncAsUint16LE(_sceneState.pushedScene.sceneID);
	ser.syncAsUint16LE(_sceneState.pushedScene.frameID);
	ser.syncAsUint16LE(_sceneState.pushedScene.verticalOffset);
	ser.syncAsByte(_sceneState.isScenePushed);

	// Inventory scene "stack" was introduced in nancy7
	if (g_nancy->getGameType() >= kGameTypeNancy7) {
		ser.syncAsUint16LE(_sceneState.pushedInvScene.sceneID);
		ser.syncAsUint16LE(_sceneState.pushedInvScene.frameID);
		ser.syncAsUint16LE(_sceneState.pushedInvScene.verticalOffset);
		ser.syncAsByte(_sceneState.isInvScenePushed);
		ser.syncAsUint16LE(_sceneState.pushedInvItemID);
	}

	// hardcoded number of logic conditions, check if there can ever be more/less
	for (uint i = 0; i < 30; ++i) {
		ser.syncAsUint32LE(_flags.logicConditions[i].flag);
	}

	for (uint i = 0; i < 30; ++i) {
		_flags.logicConditions[i].timestamp.syncAsUint32LE(ser);
	}

	const uint numItems = g_nancy->getStaticData().numItems;
	uint numSavedItems = numItems;
	if (ser.getVersion() < 10 && (g_nancy->getGameType() == kGameTypeNancy14 || g_nancy->getGameType() == kGameTypeNancy15)) {
		// Nancy14/15 saves made before version 10 were written with an item
		// count of 50, before the correct count of 49 was established.
		numSavedItems = 50;
	}

	auto &order = getInventoryBox().getOrder();
	uint prevSize = order.size();
	order.resize(numSavedItems);

	if (ser.isSaving()) {
		for (uint i = prevSize; i < order.size(); ++i) {
			order[i] = -1;
		}
	}

	ser.syncArray(order.data(), numSavedItems, Common::Serializer::Sint16LE);

	while (order.size() && order.back() == -1) {
		order.pop_back();
	}

	if (ser.isLoading() && g_nancy->getGameType() <= kGameTypeNancy9) {
		// Make sure the shades are open if we have items
		getInventoryBox().onReorder();
	}

	_flags.items.resize(numSavedItems, g_nancy->_false);
	ser.syncArray(_flags.items.data(), numSavedItems, Common::Serializer::Byte);
	_flags.items.resize(numItems);
	ser.syncAsSint16LE(_flags.heldItem);
	g_nancy->_cursor->setCursorItemID(_flags.heldItem);

	if (g_nancy->getGameType() >= kGameTypeNancy7) {
		_flags.disabledItems.resize(numSavedItems, 0);
		ser.syncArray(_flags.disabledItems.data(), numSavedItems, Common::Serializer::Byte);
		_flags.disabledItems.resize(numItems);
	}

	_timers.lastTotalTime.syncAsUint32LE(ser);
	_timers.sceneTime.syncAsUint32LE(ser);
	_timers.playerTime.syncAsUint32LE(ser);
	ser.syncAsSint16LE(_timers.playerDay, 11);

	if (ser.isLoading() && ser.getVersion() < 11) {
		auto *bootSummary = GetEngineData(BSUM);
		if (bootSummary && bootSummary->endOfDayFlag != kEvNoEvent) {
			// Older saves kept counting days into the clock. The day itself is
			// restored from the day value once the puzzle data has been loaded.
			_timers.playerTime = _timers.playerTime.getHours() * 3600000 + _timers.playerTime.getMinutes() * 60000;
		}
	}
	_timers.pushedPlayTime.syncAsUint32LE(ser);
	_timers.timerTime.syncAsUint32LE(ser);
	ser.syncAsByte(_timers.timerIsActive);
	ser.skip(1, 0, 2);

	g_nancy->setTotalPlayTime(_timers.lastTotalTime.getTotalMilliseconds());

	uint numSavedEventFlags = g_nancy->getStaticData().numEventFlags;
	if (ser.getVersion() < 7 && g_nancy->getGameType() == kGameTypeNancy10) {
		// Nancy10 saves made before version 7 were written with an event flag
		// count of 816, before the correct count of 888 was established.
		numSavedEventFlags = 816;
	}

	ser.syncArray(_flags.eventFlags.data(), numSavedEventFlags, Common::Serializer::Byte);

	if (!ser.isSaving()) {
		// Clear generic flags
		for (uint16 id : g_nancy->getStaticData().genericEventFlags) {
			_flags.eventFlags[id] = g_nancy->_false;
		}
	}

	// Skip empty sceneCount array
	ser.skip(2001 * 2, 0, 2);

	uint numSceneCounts = _flags.sceneCounts.size();
	ser.syncAsUint16LE(numSceneCounts);

	if (ser.isSaving()) {
		uint16 key;
		for (auto &entry : _flags.sceneCounts) {
			key = entry._key;
			ser.syncAsUint16LE(key);
			ser.syncAsUint16LE(entry._value);
		}
	} else {
		uint16 key = 0;
		uint16 val = 0;
		for (uint i = 0; i < numSceneCounts; ++i) {
			ser.syncAsUint16LE(key);
			ser.syncAsUint16LE(val);
			_flags.sceneCounts.setVal(key, val);
		}
	}

	ser.syncAsUint16LE(_difficulty);
	ser.syncArray<uint16>(_hintsRemaining.data(), _hintsRemaining.size(), Common::Serializer::Uint16LE);

	// NOTE: These two variables are only used by the hint system in
	// Nancy 1, so they can be freely repurposed by newer games to
	// store new data, if needed, to avoid bumping the save version.
	ser.syncAsSint16LE(_lastHintCharacter);
	ser.syncAsSint16LE(_lastHintID);

	// Sync game-specific puzzle data

	// Support for older savefiles
	if (ser.getVersion() < 3 && g_nancy->getGameType() <= kGameTypeNancy1) {
		PuzzleData *pd = getPuzzleData(SliderPuzzleData::getTag());
		if (pd) {
			pd->synchronize(ser);
		}

		return;
	}

	if (_ndui && ser.isSaving()) {
		_ndui->saveState(((UIStateData *)getPuzzleData(UIStateData::getTag()))->changes);
	}

	// Nancy19 and up switch characters from their scripts, which don't keep
	// track of who is being played, so a saved game gets told here
	if (ser.isSaving() && g_nancy->getGameType() >= kGameTypeNancy19) {
		((PlayerCharacterData *)getPuzzleData(PlayerCharacterData::getTag()))->characterIndex = g_nancy->getPlayerCharacter();
	}

	byte numPuzzleData = _puzzleData.size();
	ser.syncAsByte(numPuzzleData);

	if (ser.isSaving()) {
		for (auto &pd : _puzzleData) {
			uint32 tag = pd._key;
			ser.syncAsUint32LE(tag);
			pd._value->synchronize(ser);
		}
	} else {
		clearPuzzleData();

		uint32 tag = 0;
		for (uint i = 0; i < numPuzzleData; ++i) {
			ser.syncAsUint32LE(tag);
			PuzzleData *pd = getPuzzleData(tag);
			if (pd) {
				pd->synchronize(ser);
			}
		}

		if (g_nancy->getGameType() == kGameTypeNancyDossier1) {
			restoreSharedProfileValues(*(ScriptSavedData *)getPuzzleData(ScriptSavedData::getTag()));
		}

		auto *bootSummary = GetEngineData(BSUM);
		if (ser.getVersion() < 11 && bootSummary && bootSummary->endOfDayFlag != kEvNoEvent) {
			// Older saves only have the day in the day value
			TableData *table = (TableData *)getPuzzleData(TableData::getTag());
			assert(table);
			int16 day = table->getValue(bootSummary->dayValueIndex);
			_timers.playerDay = day == kNoTableValue ? 0 : day;
		}

		// Restore the taskbar disable overrides now that the persisted
		// TaskbarData is available. A disable can be set from an earlier
		// scene's AR that won't re-run here, so it has to come from the save.
		if (_taskbar && g_nancy->getGameType() >= kGameTypeNancy10) {
			_taskbar->syncFromPuzzleData();
			_taskbar->updateNotificationStates(_sceneState.currentScene.sceneID);
		}

		// Nancy15+ builds its popup UI out of the active player character's own
		// data files, so bring that data back before the widgets are used again.
		// Only the UI is swapped: the inventory restored above already is the
		// saved character's own, while the other characters' stay parked in the
		// PlayerCharacterData.
		if (g_nancy->getGameType() >= kGameTypeNancy15) {
			auto *playerChar = (PlayerCharacterData *)getPuzzleData(PlayerCharacterData::getTag());
			if (playerChar) {
				for (uint i = 0; i < kMaxPlayerCharacters; ++i) {
					g_nancy->setPlayerCharacterDesign(i, playerChar->designs[i]);
				}

				applyPlayerCharacter(playerChar->characterIndex);
			}
		}

		if (_ndui) {
			initUI();
			_ndui->restoreState(((UIStateData *)getPuzzleData(UIStateData::getTag()))->changes);
		}

		if (g_nancy->getGameType() >= kGameTypeNancy19) {
			// Nancy22's managers answer the scripts of every scene, the one that
			// loads now included
			if (g_nancy->getGameType() >= kGameTypeNancy22) {
				beginManagers();
			}

			load(true);
		}

		if (!_streams.isEmpty()) {
			_streams.restore();
		}
	}

	_isRunningAd = false;
	ConfMan.removeKey("restore_after_ad", Common::ConfigManager::kTransientDomain);

	g_nancy->_graphics->suppressNextDraw();
}

UI::Clock *Scene::getClock() {
	auto *clok = GetEngineData(CLOK);
	if (!clok || clok->clockIsDisabled || clok->clockIsDay) {
		return nullptr;
	} else {
		return (UI::Clock *)_clock;
	}
}

void Scene::init() {
	// A new game starts with the starting character, even after the last one
	// ended with another. A loaded game switches to its own after this. A design
	// may have been picked before the game itself started, so this also refreshes
	// the engine data the widgets below are built from.
	// Nancy26 has no player characters to pick from
	const PCUI *pcui = GetEngineData(PCUI);
	if (g_nancy->getGameType() >= kGameTypeNancy15 && (!pcui || !pcui->characters.empty())) {
		g_nancy->setPlayerCharacter(g_nancy->getStartPlayerCharacter());
	}

	auto *bootSummary = GetEngineData(BSUM)
	auto *hintData = GetEngineData(HINT)
	assert(bootSummary);

	_flags.eventFlags.resize(g_nancy->getStaticData().numEventFlags, g_nancy->_false);

	_flags.sceneCounts.clear();

	_flags.items.resize(g_nancy->getStaticData().numItems, g_nancy->_false);
	_flags.disabledItems.resize(_flags.items.size(), 0);

	// The CursorManager is owned by the engine and survives a New Game (which
	// destroys and recreates the Scene). Clear any held-item cursor left over
	// from a previous playthrough so a fresh game starts with the normal cursor.
	g_nancy->_cursor->setCursorItemID(-1);

	_timers.lastTotalTime = 0;
	_timers.playerTime = bootSummary->startTimeHours * 3600000 + bootSummary->startTimeMinutes * 60000;
	_timers.sceneTime = 0;
	_timers.timerTime = 0;
	_timers.timerIsActive = false;
	_timers.playerTimeNextMinute = 0;
	_timers.pushedPlayTime = 0;
	_timers.sleepRequested = false;
	_timers.playerDay = 0;

	if (bootSummary->endOfDayFlag != kEvNoEvent) {
		setPlayerDay(0);
	}

	if (ConfMan.hasKey("load_ad", Common::ConfigManager::kTransientDomain)) {
		changeScene(bootSummary->adScene);
		ConfMan.removeKey("load_ad", Common::ConfigManager::kTransientDomain);
		_isRunningAd = true;
	} else if (!startNewProfileGame()) {
		changeScene(bootSummary->firstScene);
	}

	if (hintData) {
		_hintsRemaining.clear();
		_hintsRemaining = hintData->numHints;
		_lastHintCharacter = _lastHintID = -1;
	}

	initStaticData();

	if (!_isRunningAd && ConfMan.hasKey("save_slot", Common::ConfigManager::kTransientDomain)) {
		// Load savefile directly from the launcher
		int saveSlot = ConfMan.getInt("save_slot", Common::ConfigManager::kTransientDomain);
		if (saveSlot >= 0 && saveSlot <= g_nancy->getMetaEngine()->getMaximumSaveSlot()) {
			g_nancy->loadGameState(saveSlot);
		}

		// Remove key so clicking on "New Game" in start menu doesn't just reload the save
		ConfMan.removeKey("save_slot", Common::ConfigManager::kTransientDomain);
		// Retain the last slot used so the nancy8+ save menu shows its name on top
		ConfMan.setInt("display_slot", saveSlot, Common::ConfigManager::kTransientDomain);
	} else {
		// Normal boot, load default first scene
		_state = kLoad;

		if (g_nancy->getGameType() >= kGameTypeNancy22) {
			beginManagers();
		}
		// Make sure the nancy8+ save menu doesn't display a save name on new game
		ConfMan.removeKey("display_slot", Common::ConfigManager::kTransientDomain);
	}

	// Set relevant event flag when player has won the game at least once
	if (ConfMan.get("PlayerWonTheGame", ConfMan.getActiveDomainName()) == "AcedTheGame") {
		setEventFlag(g_nancy->getStaticData().wonGameFlagID, g_nancy->_true);
	}

	if (g_nancy->getGameType() == kGameTypeVampire) {
		_lightning = new Misc::Lightning();
	}

	if (g_nancy->getGameType() >= kGameTypeNancy16 && !_viewportFader) {
		_viewportFader = new Misc::ViewportFader();
		_viewportFader->init();
	}

	Common::Rect vpPos = _viewport.getScreenPosition();
	_hotspotDebug._drawSurface.create(vpPos.width(), vpPos.height(), g_nancy->_graphics->getScreenPixelFormat());
	_hotspotDebug.moveTo(vpPos);
	_hotspotDebug.setTransparent(true);

	registerGraphics();
	g_nancy->_graphics->redrawAll();
}

void Scene::setActiveMovie(Action::PlaySecondaryMovie *activeMovie) {
	_activeMovie = activeMovie;
}

Action::PlaySecondaryMovie *Scene::getActiveMovie() {
	return _activeMovie;
}

void Scene::setActiveConversation(Action::ConversationSound *activeConversation) {
	_activeConversation = activeConversation;
}

Action::ConversationSound *Scene::getActiveConversation() {
	return _activeConversation;
}

void Scene::beginLightning(int16 distance, uint16 pulseTime, int16 rgbPercent) {
	if (_lightning) {
		_lightning->beginLightning(distance, pulseTime, rgbPercent);
	}
}

void Scene::specialEffect(byte type, uint16 fadeToBlackTime, uint16 frameTime) {
	_specialEffects.push(Misc::SpecialEffect(type, fadeToBlackTime, frameTime));
	_specialEffects.back().init();
}

void Scene::specialEffect(byte type, uint16 totalTime, uint16 fadeToBlackTime, Common::Rect rect) {
	_specialEffects.push(Misc::SpecialEffect(type, totalTime, fadeToBlackTime, rect));
	_specialEffects.back().init();
}

PuzzleData *Scene::getPuzzleData(const uint32 tag) {
	// Lazy initialization ensures both init() and synchronize() will not need
	// to care about which puzzles a specific game has

	if (_puzzleData.contains(tag)) {
		return _puzzleData[tag];
	} else {
		PuzzleData *newData = makePuzzleData(tag);
		if (newData) {
			_puzzleData.setVal(tag, newData);
		}

		if (tag == ScriptSavedData::getTag() && newData) {
			restoreSharedProfileValues(*(ScriptSavedData *)newData);
		}

		return newData;
	}
}

void Scene::load(bool fromSaveFile) {
	if (_specialEffects.size()) {
		_specialEffects.front().onSceneChange();
	}

#ifdef ENABLE_NANCY_V4
	if (g_nancy->getGameType() >= kGameTypeNancy19) {
		loadScriptedScene(fromSaveFile);
		return;
	}
#endif

	// Scene IDs are prefixed with S inside the cif tree; e.g 100 -> S100
	Common::Path sceneName(Common::String::format("S%u", _sceneState.nextScene.sceneID));
	IFF *sceneIFF = g_nancy->_resource->loadIFF(sceneName);

	if (!sceneIFF) {
		error("Faled to load IFF %s", sceneName.toString().c_str());
	}

	Common::SeekableReadStream *sceneSummaryChunk = sceneIFF->getChunkStream("SSUM");
	if (sceneSummaryChunk) {
		_sceneState.summary.read(*sceneSummaryChunk);
	} else {
		// Reset panning type set from previous scenes, since terse summary
		// chunks don't contain panning type information
		_sceneState.summary.panningType = kPan360;

		sceneSummaryChunk = sceneIFF->getChunkStream("TSUM");
		if (sceneSummaryChunk) {
			_sceneState.summary.readTerse(*sceneSummaryChunk);
		}
	}

	if (!sceneSummaryChunk) {
		error("Invalid IFF Chunk SSUM");
	}

	delete sceneSummaryChunk;

	// A "NO_ART_SCENE" carries no viewport art: it keeps the previous scene's
	// frame on screen and only overlays new logic (used, for example, by
	// phone-call conversations). Clearing it must preserve the previous scene's
	// ambient character videos, so the scene type has to be known before the
	// scene data is wiped.
	const bool nextIsNoArt = _sceneState.summary.videoFile == "NO_ART_SCENE";

	clearSceneData(nextIsNoArt);

	_streams.onMainSceneChange();
	g_nancy->_graphics->suppressNextDraw();

	debugC(0, kDebugScene, "Loading new scene %i: description \"%s\", frame %i, vertical scroll %i, %s",
				_sceneState.nextScene.sceneID,
				_sceneState.summary.description.c_str(),
				_sceneState.nextScene.frameID,
				_sceneState.nextScene.verticalOffset,
				_sceneState.currentScene.continueSceneSound == kContinueSceneSound ? "kContinueSceneSound" : "kLoadSceneSound");

	SceneChangeDescription lastScene = _sceneState.currentScene;
	_sceneState.currentScene = _sceneState.nextScene;

	// Make sure to discard invalid front vectors and reuse the last one
	if (_sceneState.currentScene.listenerFrontVector.isZero()) {
		_sceneState.currentScene.listenerFrontVector = lastScene.listenerFrontVector;
	}

	// Search for Action Records, maximum for a scene is 30
	Common::SeekableReadStream *actionRecordChunk = nullptr;

	uint numRecords = 0;
	while (actionRecordChunk = sceneIFF->getChunkStream("ACT", numRecords), actionRecordChunk != nullptr) {
		_actionManager.addNewActionRecord(*actionRecordChunk, sceneIFF->getChunkSource("ACT", numRecords));
		delete actionRecordChunk;
		++numRecords;
	}

	if (_sceneState.currentScene.paletteID == -1) {
		_sceneState.currentScene.paletteID = 0;
	}

	// "NO_ART_SCENE" and (Nancy 11+) "POPUP_PREP_SCENE" are videoless sentinel
	// scenes that carry only logic ARs; they have no viewport art to load.
	// Nancy17 scenes with no background leave the viewport empty
	const bool hasNoBackground = _sceneState.summary.videoFile.equalsIgnoreCase("NO_BG");
	if (g_nancy->getGameType() >= kGameTypeNancy17) {
		_viewport.setVisible(!hasNoBackground);
	}

	if (_sceneState.summary.videoFile != "NO_ART_SCENE" &&
			_sceneState.summary.videoFile != "POPUP_PREP_SCENE" &&
			!hasNoBackground) {
		const Common::Path palettePath = !_sceneState.summary.palettes.empty() ?
			_sceneState.summary.palettes[(byte)_sceneState.currentScene.paletteID] :
			Common::Path();

		_viewport.loadVideo(_sceneState.summary.videoFile,
							_sceneState.currentScene.frameID,
							_sceneState.currentScene.verticalOffset,
							_sceneState.summary.panningType,
							_sceneState.summary.videoFormat,
							palettePath);
	}

	if (_viewport.getFrameCount() <= 1) {
		_viewport.disableEdges(kLeft | kRight);
	}

	if (_sceneState.summary.videoFormat == kSmallVideoFormat) {
		// TODO
	} else if (_sceneState.summary.videoFormat == kLargeVideoFormat) {
		// always start from the bottom
		_sceneState.currentScene.verticalOffset = _viewport.getMaxScroll();
	} else {
		error("Unrecognized Scene summary chunk video file format");
	}

	if (_sceneState.summary.videoFormat == kSmallVideoFormat) {
		// TODO
	} else if (_sceneState.summary.videoFormat == kLargeVideoFormat) {
		if (_viewport.getMaxScroll() == 0) {
			_viewport.disableEdges(kUp | kDown);
		}
	}

	_timers.sceneTime = 0;
	_skippedMovieFlags.clear();
	g_nancy->_sound->clearListenerPositionOverride();
	g_nancy->_sound->recalculateSoundEffects();

	// Increment the number of times we've visited this scene, unless we're
	// loading from a save
	if (!fromSaveFile) {
		_flags.sceneCounts.getOrCreateVal(_sceneState.currentScene.sceneID)++;
	}

	if (_ndui) {
		_ndui->onSceneChange(_sceneState.currentScene.sceneID);
	}

	if (g_nancy->getGameType() >= kGameTypeNancy17) {
		_streams.changeEnvironment(_sceneState.summary.sound.name);
	}

	// Re-evaluate taskbar notification states against the new scene.
	if (_taskbar) {
		_taskbar->updateNotificationStates(_sceneState.currentScene.sceneID);
	}

	delete sceneIFF;
	_state = kStartSound;
}

#ifdef ENABLE_NANCY_V4
// Nancy19 scenes are Lua scripts. A script makes the records of its scene when
// it is run, the first of which names the background.
void Scene::loadScriptedScene(bool fromSaveFile) {
	const bool isUINew = fromSaveFile || !_scriptScene;
	if (!fromSaveFile) {
		runSceneEndScript();
	}

	// A scene that goes by name has no number; see _nextScriptSceneName
	const Common::String sceneName = _nextScriptSceneName.empty() ?
		Common::String::format("s%u", _sceneState.nextScene.sceneID) : _nextScriptSceneName;

	Script::SceneContext *scriptScene = new Script::SceneContext(SceneStreamManager::getMainStreamName(), sceneName, _sceneState.nextScene.frameID, 0);
	_streams.beginSceneLoad(scriptScene);
	const bool isLoaded = scriptScene->load();
	_streams.endSceneLoad();

	if (!isLoaded) {
		// A scene that can't be loaded leaves the player where they are
		warning("Failed to load scene %s", sceneName.c_str());
		delete scriptScene;

		if (!_scriptScene) {
			error("There is no scene to go back to");
		}

		_state = kRun;
		return;
	}

	clearSceneData();

	// The streams of the outgoing scene end first, then the scene itself
	_streams.onMainSceneChange();
	if (_scriptScene) {
		_scriptScene->end();
	}

	delete _scriptScene;
	_scriptScene = nullptr;

	debugC(0, kDebugScene, "Loading new scene %s, frame %i", sceneName.c_str(), _sceneState.nextScene.frameID);

	// The name moves along with the description, so the two always describe the
	// same scene
	_sceneState.currentScene = _sceneState.nextScene;
	_scriptSceneName = _nextScriptSceneName;
	_nextScriptSceneName.clear();

	// The script of the new scene runs once the outgoing one is gone
	_streams.beginSceneLoad(scriptScene);
	const bool isActive = scriptScene->activate();
	_streams.endSceneLoad();

	if (!isActive) {
		error("Scene %s has no summary", sceneName.c_str());
	}

	_scriptScene = scriptScene;

	// Nancy26 puts the background at the bottom of the main stream's band
	if (g_nancy->getGameType() >= kGameTypeNancy26) {
		_viewport.setZOrder(Script::RecordGraphic::getBackgroundZOrder(_scriptScene->getZOffset()));
	}

	_viewport.setExactZ(Script::RecordGraphic::getBackgroundExactZ());

	g_nancy->_graphics->suppressNextDraw();

	Script::SummaryRecord *summary = _scriptScene->getSummary();
	_sceneState.summary.description = sceneName;
	_sceneState.summary.videoFile = Common::Path(summary->getBackgroundName());
	_sceneState.summary.sound.name = summary->getEnvironment();
	_sceneState.summary.panningType = kPanNone;

	const bool hasBackground = !summary->getBackgroundName().empty();
	_viewport.setVisible(hasBackground);

	// Nancy21's camera can zoom into the main stream
	_viewport.setViewTransform(_streams.getViewTransform(SceneStreamManager::getMainStreamName()));

	if (hasBackground) {
		// A frame the background doesn't have is ignored. Nancy22 scene 2917 goes
		// back to the frame a scene before it left in its variables, so it asks
		// for frame 5 of scene 2903, which has one.
		_viewport.loadVideo(_sceneState.summary.videoFile, 0, 0, kPanNone, kLargeVideoFormat);
		if (_sceneState.currentScene.frameID != 0 && _sceneState.currentScene.frameID < _viewport.getFrameCount()) {
			_viewport.setFrame(_sceneState.currentScene.frameID);
		}
	}

	// Turning around in a scene is up to its summary
	_viewport.disableEdges(kLeft | kRight | kUp | kDown);
	summary->setBackground(hasBackground ? &_viewport : nullptr);

	_timers.sceneTime = 0;
	_skippedMovieFlags.clear();
	g_nancy->_sound->clearListenerPositionOverride();

	// Only numbered scenes are counted, since the others have no number to count
	if (!fromSaveFile && _scriptSceneName.empty()) {
		_flags.sceneCounts.getOrCreateVal(_sceneState.currentScene.sceneID)++;
	}

	if (_ndui) {
		_ndui->onSceneChange(_sceneState.currentScene.sceneID);
		_ndui->requestAutosave();

		// Dossier2 takes the caption down with every scene of the main stream. Its
		// caption box starts out shown, since its script misspells initialState.
		if (g_nancy->getGameType() == kGameTypeNancyDossier2) {
			_ndui->setCaption(Common::String());
		}

		// Lights, Camera, Curses keeps its UI when a profile gets loaded or a new
		// game starts, and the OnSceneEnd script of the main menu sets the score,
		// which otherwise only shows once it changes. Here the UI is made anew.
		if (isUINew && g_nancy->getGameType() == kGameTypeNancyDossier1) {
			ScriptValueData *values = (ScriptValueData *)getPuzzleData(ScriptValueData::getTag());
			const int32 score = values ? values->values.getValOrDefault("uiScore", 0) : 0;
			_ndui->takeAction(UI::NDUI::kActionSetText, "TotalScore", Common::String::format("%d", score));
		}
	}

	_streams.changeEnvironment(summary->getEnvironment());

	// The profile that was loaded or made waits for the records of this scene
	_isProfileChangePending = g_nancy->_profile.isNewProfileGame || g_nancy->_profile.hasPendingPopup;

	_state = kStartSound;
}
#endif

void Scene::processMainStream() {
#ifdef ENABLE_NANCY_V4
	if (_scriptScene) {
		_scriptScene->run(_isGamePaused ? 0.0 : _frameSeconds);

		if (_isProfileChangePending && _scriptScene->getTime() > 0.0) {
			finishProfileChange();
		}

		return;
	}
#endif

	_actionManager.processActionRecords();
}

#ifdef ENABLE_NANCY_V4
// Lights, Camera, Curses runs the OnSceneEnd script when the scene of the main
// stream ends, and when the game is left, unless the stream is paused. It saves
// the game of the profile, which is done at once, while the scene is still the
// one the player was in.
void Scene::runSceneEndScript() {
	if (g_nancy->getGameType() != kGameTypeNancyDossier1 || !_ndui || !_scriptScene || _scriptScene->isPausedByScript()) {
		return;
	}

	_scriptScene->include("OnSceneEnd");

	const UI::NDUI::Manager::Request request = _ndui->getRequest();
	if (request.type == UI::NDUI::Manager::kRequestSave) {
		_ndui->takeRequest();
		g_nancy->saveGameState(request.slot, request.name, false);
	}
}
#endif

// Lights, Camera, Curses starts the game of a new profile where the profiles
// are picked. Returns whether it did.
bool Scene::startNewProfileGame() {
#ifdef ENABLE_NANCY_V4
	const ScriptBootData *boot = (const ScriptBootData *)g_nancy->getEngineData("ScriptBootData");
	if (g_nancy->_profile.isNewProfileGame && boot && !boot->loadToScene.empty()) {
		changeScene(boot->loadToScene, 0);
		return true;
	}
#endif

	return false;
}

#ifdef ENABLE_NANCY_V4
// Lights, Camera, Curses: a new profile gets saved as soon as its game runs.
// The scene the profiles are picked in then shows them again, unless the arcade
// mode was picked; its records hear that once they have run.
void Scene::finishProfileChange() {
	_isProfileChangePending = false;

	NancyEngine::ProfileState &profile = g_nancy->_profile;
	if (profile.isNewProfileGame) {
		profile.isNewProfileGame = false;
		if (!profile.newProfile.empty() && _ndui) {
			_ndui->requestSave(profile.newProfile);
			profile.current = profile.newProfile;
		}

		profile.newProfile.clear();
	}

	const ScriptBootData *boot = (const ScriptBootData *)g_nancy->getEngineData("ScriptBootData");
	if (profile.hasPendingPopup && boot) {
		profile.hasPendingPopup = false;

		Script::Message message;
		message.action = "show";
		message.target = boot->currentPlayerObject;
		message.value = profile.isPopupForArcade ? 0.0 : 1.0;

		bool wasTaken = false;
		receiveMessage(message, wasTaken);
	}
}
#endif

double Scene::getStreamFrameSeconds(const Common::String &streamName) const {
	return _isGamePaused && !streamName.equalsIgnoreCase(SceneStreamManager::getUIStreamName()) ? 0.0 : _frameSeconds;
}

void Scene::setGamePaused(bool isPaused) {
	if (isPaused != _isGamePaused) {
		_isGamePaused = isPaused;
		g_nancy->_sound->pauseAllSounds(isPaused);

		// The movies of later games run on the time of their stream
		if (g_nancy->getGameType() <= kGameTypeNancy18) {
			_actionManager.onPause(isPaused);
			_streams.onPause(isPaused);
		}
	}
}

void Scene::run() {
	if (_gameStateRequested != NancyState::kNone) {
		g_nancy->setState(_gameStateRequested);

		return;
	}

	// The cheat sheet opens between two frames, and the game stands still while
	// it is open. What it changes, like the scene, is in place before anything
	// runs again.
	if (_isCheatSheetRequested) {
		_isCheatSheetRequested = false;
		g_nancy->openCheatSheet(_cheatSheetPage);
		return;
	}

	if (g_nancy->isCheatSheetOpen()) {
		g_nancy->updateCheatSheet();
		return;
	}

	if (_isQuickLoadRequested) {
		_isQuickLoadRequested = false;
		g_nancy->loadGameState(g_nancy->findSaveSlot(getQuickSaveName()));
		return;
	}

	// Up to Nancy20, a pause stops the clock of the whole game. Later games
	// stop what runs in the game window, and the in-game time.
	const bool isClockStopped = _isGamePaused && g_nancy->getGameType() <= kGameTypeNancy20;
	if (isClockStopped) {
		g_nancy->setTotalPlayTime(_timers.lastTotalTime.getTotalMilliseconds());
	}

	Time currentPlayTime = isClockStopped ? _timers.lastTotalTime : Time(g_nancy->getTotalPlayTime());
	Time deltaTime = currentPlayTime - _timers.lastTotalTime;
	_timers.lastTotalTime = currentPlayTime;

	if (_timers.timerIsActive) {
		_timers.timerTime += deltaTime;
	}

	_timers.sceneTime += deltaTime;
	_frameSeconds = deltaTime.getTotalMilliseconds() / 1000.0;

	// Advance the Nancy 11+ software timers before processing action records,
	// so any flags they fire this frame are visible to record dependencies
	tickSoftwareTimers(deltaTime.getTotalMilliseconds());

	// Calculate the in-game time (playerTime). It stands still while a menu has
	// paused the game, and the rest of the minute is kept for later.
	if (_isGamePaused) {
		_timers.playerTimeNextMinute += deltaTime;
	} else if (currentPlayTime > _timers.playerTimeNextMinute) {
		auto *bootSummary = GetEngineData(BSUM);
		assert(bootSummary);

		uint16 day = _timers.playerTime.getDays();
		_timers.playerTime += 60000; // Add a minute
		_timers.playerTimeNextMinute = currentPlayTime + bootSummary->playerTimeMinuteLength;

		if (g_nancy->getGameType() >= kGameTypeNancy16 && _timers.playerTime.getDays() != day) {
			advanceDayValue();
		}

		if (_ndui) {
			_ndui->updatePlayerTime();
		}
	}

	updateEndOfDay();

	handleInput();

	if (g_nancy->getState() == NancyState::kMainMenu) {
		// Player pressed esc, do not process further
		return;
	}

#ifdef ENABLE_NANCY_V5
	if (g_nancy->getGameType() >= kGameTypeNancy29) {
		Script::updateEquippedItems();
	}
#endif

	// The hotspots of every stream go on the same picture, which starts out empty
	const bool showsHotspots = ConfMan.getBool("debug_hotspots", Common::ConfigManager::kTransientDomain);
	_hotspotDebug.setVisible(showsHotspots);
	if (showsHotspots) {
		_hotspotDebug._drawSurface.clear(_hotspotDebug._drawSurface.getTransparentColor());
		_hotspotDebug.setNeedsRedraw(true);
	}

	// Only the UI goes on while the cheat dialog is open
	if (!_ndui || !_ndui->isCheatDialogOpen()) {
		_streams.process();
	}

	// The scenes of a loaded game have all started by now
	_loadName.clear();

	// The records a skipped cinematic set off have started by now; its dialogue
	// shouldn't go on without it
	if (_hasSkippedMovie || !_skippedMovieFlags.empty()) {
		_actionManager.stopSkippedMovieSounds(_skippedMovieFlags, _hasSkippedMovie);
		_hasSkippedMovie = false;
	}

	if (_isLoadingSecondChance) {
		_isLoadingSecondChance = false;
		if (g_nancy->loadGameState(g_nancy->getMetaEngine()->getMaximumSaveSlot()).getCode() == Common::kNoError) {
			return;
		}

		warning("Scene: no second chance save to go back to");
	}

	if (_ndui) {
		_uiPrepActions.processActionRecords();
		_ndui->update();

		UI::NDUI::Manager::Request request = _ndui->takeRequest();
		switch (request.type) {
		case UI::NDUI::Manager::kRequestNewGame:
			// A new game stops every sound, like loading one does. Nancy22's credits
			// start one when clicked, while their music plays.
			g_nancy->_sound->stopAllSounds();
			setDestroyOnExit();
			g_nancy->setState(NancyState::kScene);
			return;
		case UI::NDUI::Manager::kRequestLoad:
			if (request.slot != -1) {
				g_nancy->loadGameState(request.slot);
				return;
			}

			break;
		case UI::NDUI::Manager::kRequestSave:
			g_nancy->saveGameState(request.slot, request.name, false);
			if (request.hasFollowUpAction) {
				_ndui->runPendingAction();
			}

			break;
		case UI::NDUI::Manager::kRequestQuit:
			g_nancy->quitGame();
			return;
		default:
			break;
		}
	}

	if (_lightning) {
		_lightning->run();
	}

	// Do this after the first records are processed to fix the text in nancy3 intro
	if (_specialEffects.size()) {
		if (_specialEffects.front().isInitialized()) {
			if (_specialEffects.front().isDone()) {
				_specialEffects.pop();
				g_nancy->_graphics->redrawAll();
			}
		} else {
			_specialEffects.front().afterSceneChange();
		}
	}

	g_nancy->_sound->soundEffectMaintenance();

	if (_state == kLoad && !(_viewportFader && _viewportFader->holdsSceneChange())) {
		g_nancy->_graphics->suppressNextDraw();
	}
}

void Scene::updateEndOfDay() {
	auto *bootSummary = GetEngineData(BSUM);
	assert(bootSummary);

	if (bootSummary->lateNightFlag != kEvNoEvent) {
		if (_timers.playerTime.getDays() == 1 && _timers.playerTime.getHours() >= bootSummary->lateNightHour) {
			setEventFlag(bootSummary->lateNightFlag, g_nancy->_true);
		}
	}

	if (bootSummary->endOfDayFlag == kEvNoEvent) {
		return;
	}

	if (!getEventFlag(bootSummary->endOfDayFlag, g_nancy->_true) && _timers.playerTime.getTotalHours() >= bootSummary->endOfDayHour) {
		setEventFlag(bootSummary->endOfDayFlag, g_nancy->_true);
	} else if (_timers.sleepRequested) {
		_timers.sleepRequested = false;
		_timers.playerTime = bootSummary->wakeUpHour * 3600000;
		setPlayerDay(_timers.playerDay + 1);
		setEventFlag(bootSummary->endOfDayFlag, g_nancy->_false);
	}
}

void Scene::advanceDayValue() {
	auto *bootSummary = GetEngineData(BSUM);
	assert(bootSummary);

	TableData *playerTable = (TableData *)getPuzzleData(TableData::getTag());
	if (!playerTable) {
		return;
	}

	int16 day = playerTable->getValue(bootSummary->dayValueIndex);
	playerTable->setValue(bootSummary->dayValueIndex, day == kNoTableValue ? 1 : day + 1);
}

void Scene::setPlayerDay(int16 day) {
	auto *bootSummary = GetEngineData(BSUM);
	assert(bootSummary);

	_timers.playerDay = day;

	TableData *table = (TableData *)getPuzzleData(TableData::getTag());
	assert(table);
	table->setValue(bootSummary->dayValueIndex, day);
}

void Scene::tickSoftwareTimers(uint32 deltaMs) {
	if (g_nancy->getGameType() < kGameTypeNancy11 || deltaMs == 0) {
		return;
	}

	// getPuzzleData() below lazily creates (and thereafter persists) the TimerData
	// chunk. This runs every frame, so without this guard every Nancy 11 save
	// would carry an empty TimerData chunk even if no timer is ever used. The
	// chunk only exists once a timer AR has configured a slot.
	if (!_puzzleData.contains(TimerData::getTag())) {
		return;
	}

	TimerData *timerData = (TimerData *)getPuzzleData(TimerData::getTag());

	for (uint i = 0; i < TimerData::kNumTimers; ++i) {
		TimerData::Timer &timer = timerData->timers[i];

		if (timer.state != TimerData::Timer::kRunning &&
			timer.state != TimerData::Timer::kOneShot &&
			timer.state != TimerData::Timer::kRepeating) {
			continue;
		}

		timer.currentTimeMs += deltaMs;

		// Nancy 11 single-config timers fire directly from the timer state
		if ((timer.state == TimerData::Timer::kOneShot || timer.state == TimerData::Timer::kRepeating) &&
			timer.durationMs > 0 && !timer.hasFired && timer.currentTimeMs >= timer.durationMs) {
			fireSoftwareTimer(timer);

			if (timer.state == TimerData::Timer::kOneShot) {
				// One-shot timers clear themselves once they fire
				timer.reset();
			} else {
				// Repeating timers keep counting up but will not fire again
				timer.state = TimerData::Timer::kRunning;
			}
		}

		// Nancy 12+ running timers fire from their triggers. A one-shot trigger
		// clears the whole timer when it fires; a repeating one leaves it running.
		if (timer.state == TimerData::Timer::kRunning) {
			bool clearTimer = false;
			for (uint j = 0; j < timer.triggers.size(); ++j) {
				TimerData::Trigger &trigger = timer.triggers[j];
				if (!trigger.hasFired && trigger.durationMs > 0 && timer.currentTimeMs >= trigger.durationMs) {
					trigger.hasFired = true;
					fireTimerTrigger(trigger);

					if (trigger.type == TimerData::Trigger::kOneShot) {
						clearTimer = true;
					}
				}
			}

			if (clearTimer) {
				timer.reset();
			}
		}
	}
}

bool Scene::isSoftwareTimerActive(uint16 index) const {
	if (index >= TimerData::kNumTimers || !_puzzleData.contains(TimerData::getTag())) {
		return false;
	}

	const TimerData::Timer &timer = ((const TimerData *)_puzzleData.getVal(TimerData::getTag()))->timers[index];

	// Nancy12+ also counts a paused timer as active
	if (g_nancy->getGameType() >= kGameTypeNancy12) {
		return timer.state != TimerData::Timer::kIdle;
	}

	return timer.state == TimerData::Timer::kRunning ||
		timer.state == TimerData::Timer::kOneShot ||
		timer.state == TimerData::Timer::kRepeating;
}

int32 Scene::getSoftwareTimerState(uint16 index) const {
	if (index >= TimerData::kNumTimers || !_puzzleData.contains(TimerData::getTag())) {
		return TimerData::Timer::kIdle;
	}

	return ((const TimerData *)_puzzleData.getVal(TimerData::getTag()))->timers[index].state;
}

uint32 Scene::getSoftwareTimerElapsed(uint16 index) const {
	if (index >= TimerData::kNumTimers || !_puzzleData.contains(TimerData::getTag())) {
		return 0;
	}

	return ((const TimerData *)_puzzleData.getVal(TimerData::getTag()))->timers[index].currentTimeMs;
}

int32 Scene::getSoftwareTimerPercentLeft(uint16 index) const {
	if (index >= TimerData::kNumTimers || !_puzzleData.contains(TimerData::getTag())) {
		return -1;
	}

	const TimerData::Timer &timer = ((const TimerData *)_puzzleData.getVal(TimerData::getTag()))->timers[index];
	if (timer.state == TimerData::Timer::kIdle) {
		return -1;
	}

	for (const TimerData::Trigger &trigger : timer.triggers) {
		if (trigger.type == TimerData::Trigger::kOneShot && trigger.hasFired) {
			continue;
		}

		if (trigger.durationMs == 0) {
			return -1;
		}

		return (int32)(100.0 - (double)timer.currentTimeMs / trigger.durationMs * 100.0);
	}

	return -1;
}

void Scene::fireSoftwareTimer(TimerData::Timer &timer) {
	timer.hasFired = true;

	// Set the configured event flags
	for (uint i = 0; i < ARRAYSIZE(timer.flags); ++i) {
		if (timer.flags[i].label != kFlagNoLabel) {
			setEventFlag(timer.flags[i]);
		}
	}

	// Play the optional expiry sound
	if (timer.sound.name != "NO SOUND") {
		g_nancy->_sound->loadSound(timer.sound);
		g_nancy->_sound->playSound(timer.sound);
	}

	// Show the optional caption, if captions are enabled
	if (ConfMan.getBool("subtitles", ConfMan.getActiveDomainName())) {
		if (!timer.autotextKey.empty()) {
			const CVTX *autotext = (const CVTX *)g_nancy->getEngineData("AUTOTEXT");
			if (autotext && autotext->texts.contains(timer.autotextKey)) {
				_textbox.addTextLine(autotext->texts[timer.autotextKey]);
			}
		} else if (!timer.caption.empty()) {
			_textbox.addTextLine(timer.caption);
		}
	}
}

void Scene::fireTimerTrigger(TimerData::Trigger &trigger) {
	// Set the trigger's event flags
	for (uint i = 0; i < ARRAYSIZE(trigger.flags); ++i) {
		if (trigger.flags[i].label != kFlagNoLabel) {
			setEventFlag(trigger.flags[i]);
		}
	}

	// Play the trigger's sound
	if (trigger.sound.name != "NO SOUND") {
		g_nancy->_sound->loadSound(trigger.sound);
		g_nancy->_sound->playSound(trigger.sound);
	}

	// Nancy 12+ triggers carry no inline caption; the subtitle is looked up from
	// the played sound's name
	if (ConfMan.getBool("subtitles", ConfMan.getActiveDomainName()) && trigger.sound.name != "NO SOUND") {
		const CVTX *autotext = (const CVTX *)g_nancy->getEngineData("AUTOTEXT");
		if (autotext && autotext->texts.contains(trigger.sound.name)) {
			_textbox.addTextLine(autotext->texts[trigger.sound.name]);
		}
	}
}

Common::Rect Scene::activePopupConfinement() const {
	// Pick the first visible Nancy 10+ popup; if more than one is open
	// (shouldn't normally happen) the priority order matches the input
	// order — conversation, inventory, notebook, cellphone.
	if (_conversationPopup.isVisible()) return _conversationPopup.getScreenPosition();
	if (_inventoryPopup.isVisible())    return _inventoryPopup.getScreenPosition();
	if (_notebookPopup.isVisible())     return _notebookPopup.getScreenPosition();
	// The cellphone stays up during a call it placed, but the conversation
	// (textbox) is the active UI then — don't confine the cursor to the phone,
	// or it fights the textbox as each new line starts. _activeConversation
	// can't gate this: it toggles per dialogue line (null between lines), so the
	// confinement would flicker on and snap the cursor up into the phone. Gate on
	// the phone's own call state instead, which stays set for the whole call.
	if (_cellPhonePopup.isVisible() && !_cellPhonePopup.isInCall())
		return _cellPhonePopup.getScreenPosition();
	return Common::Rect();
}

void Scene::closeActivePopups() {
	if (_conversationPopup.isVisible()) _conversationPopup.close();
	if (_inventoryPopup.isOpen())       _inventoryPopup.close();
	if (_notebookPopup.isVisible())     _notebookPopup.close();
	if (_cellPhonePopup.isVisible())    _cellPhonePopup.close();
}

// Ctrl+Shift+Tab, or Ctrl+Shift+Backspace in The Vampire Diaries, turns the
// cheat mode on or off. With it on, C asks for the cheat sheet, as long as no
// menu has paused the game. Nancy16 also has a quick save on F8, which F7 loads.
bool Scene::handleCheatSheetKeys(const NancyInput &input) {
	const Common::KeyCode toggleKey = g_nancy->getGameType() == kGameTypeVampire ? Common::KEYCODE_BACKSPACE : Common::KEYCODE_TAB;
	for (const Common::KeyState &key : input.otherKbdInput) {
		if (key.keycode == toggleKey && (key.flags & Common::KBD_CTRL) && (key.flags & Common::KBD_SHIFT)) {
			_isCheatMode = !_isCheatMode;
		} else if (!_isCheatMode || _isGamePaused) {
			continue;
		} else if (key.keycode == Common::KEYCODE_c) {
			requestCheatSheet(CheatSheet::kPageGeneral);
			return true;
		} else if (key.keycode == Common::KEYCODE_F8 && g_nancy->getGameType() == kGameTypeNancy16) {
			if (!g_nancy->saveGameByName(getQuickSaveName())) {
				warning("Failed to save quick saved game");
			}
		} else if (key.keycode == Common::KEYCODE_F7 && g_nancy->getGameType() == kGameTypeNancy16) {
			if (g_nancy->findSaveSlot(getQuickSaveName()) == -1) {
				warning("Failed to load quick save game");
			} else {
				_isQuickLoadRequested = true;
				return true;
			}
		}
	}

	return false;
}

void Scene::handleInput() {
	// While a UI prep scene is running the player shouldn't be able to interact
	// with the (hidden, videoless) prep scenes. Swallow all input until the
	// prep's UIPopupPrepScene AR finishes it. A safety timeout guards against a
	// prep scene that never reaches its terminator so the game can't lock up.
	if (_uiPrep.active) {
		if (g_system->getMillis() - _uiPrep.startMillis > 5000) {
			warning("UI prep scene did not finish within timeout; aborting");
			finishUIPrepScene();
		}
		g_nancy->_input->getInput();
		return;
	}

	NancyInput input = g_nancy->_input->getInput();

	// Nancy17 and later open a cheat panel of the UI instead
	if (g_nancy->getGameType() <= kGameTypeNancy16 && handleCheatSheetKeys(input)) {
		return;
	}

	if (_ndui) {
		_ndui->handleCheatKeys(input);
	}

#ifdef ENABLE_NANCY_V5
	if (g_nancy->getGameType() >= kGameTypeNancy26) {
		handleNancy26Input(input);
		return;
	}
#endif

	// Warp the mouse below the inactive zone during dialogue scenes. From Nancy17 on
	// the mouse stays where the player puts it.
	if (_activeConversation != nullptr && g_nancy->getGameType() <= kGameTypeNancy16) {
		const Common::Rect &inactiveZone = g_nancy->_cursor->getPrimaryVideoInactiveZone();

		if (g_nancy->getGameType() == kGameTypeVampire) {
			const Common::Point cursorHotspot = g_nancy->_cursor->getCurrentCursorHotspot();
			Common::Point adjustedMousePos = input.mousePos;
			adjustedMousePos.y -= cursorHotspot.y;

			if (inactiveZone.bottom > adjustedMousePos.y) {
				input.mousePos.y = inactiveZone.bottom + cursorHotspot.y;
				g_nancy->_cursor->warpCursor(input.mousePos);
			}
		} else {
			if (inactiveZone.bottom > input.mousePos.y) {
				input.mousePos.y = inactiveZone.bottom;
				g_nancy->_cursor->warpCursor(input.mousePos);
			}
		}
	}

	// Check if player has pressed esc. While a dialogue line or a cinematic is
	// playing, esc skips it instead of opening the main menu. Only the initial
	// press counts, so holding the key down doesn't skip line after line. A
	// press that skips is taken away, so it can't open the menu afterwards.
	const bool escPressed = (input.input & NancyInput::kOpenMainMenu) != 0;
	const bool escJustPressed = escPressed && !_escHeld;
	_escHeld = escPressed;

	if (escJustPressed) {
		bool isSkipKey = true;
		if (_activeConversation) {
			_activeConversation->skipLine();
		} else if (_activeMovie) {
			_hasSkippedMovie = _activeMovie->skip();
#ifdef ENABLE_NANCY_V4
		} else if (_scriptScene) {
			// The movies of any stream go first, along with what is said in them.
			// Without one, Esc ends what the characters are saying.
			bool hasSkipped = _scriptScene->skipMovies();
			hasSkipped |= _streams.skipMovies();
			if (!hasSkipped) {
				hasSkipped = _scriptScene->skipSpeech();
				hasSkipped |= _streams.skipSpeech();
			}

			isSkipKey = hasSkipped;
#endif
		} else if (g_nancy->getGameType() <= kGameTypeNancy15) {
			// Nancy16 has no main menu state
			g_nancy->setState(NancyState::kMainMenu);
			return;
		} else {
			isSkipKey = false;
		}

		if (isSkipKey) {
			g_nancy->_input->eatMainMenuKey();
			input.eatMainMenuKey();
			_escHeld = false;
		}
	}

	// We handle the textbox and inventory box first because of their scrollbars, which
	// need to take highest priority. On Nancy 10+ the taskbar-driven popups
	// (inventory/notebook/cellphone) sit visually on top of the textbox
	// strip, so they get first crack at input — otherwise a click inside
	// the popup that overlapped the textbox area could accidentally pick
	// a conversation response.
	if (_ndui) {
		_ndui->handleInput(input);
	} else if (g_nancy->getGameType() >= kGameTypeNancy10 && g_nancy->getGameType() <= kGameTypeNancy15) {
		// Confine the cursor to whichever popup is open so the player
		// can't drag it into the underlying scene UI.
		const Common::Rect confine = activePopupConfinement();
		if (!confine.isEmpty() && !confine.contains(input.mousePos)) {
			input.mousePos.x = CLIP<int16>(input.mousePos.x,
											confine.left, confine.right - 1);
			input.mousePos.y = CLIP<int16>(input.mousePos.y,
											confine.top, confine.bottom - 1);
			g_nancy->_cursor->warpCursor(input.mousePos);
		}
		_conversationPopup.handleInput(input);
		_inventoryPopup.handleInput(input);
		_notebookPopup.handleInput(input);
		_cellPhonePopup.handleInput(input);
	}

	// What is behind the menu that paused the game doesn't get the input
	if (_isGamePaused || (_ndui && _ndui->isCheatDialogOpen())) {
		return;
	}

	if (g_nancy->getGameType() <= kGameTypeNancy15) {
		_textbox.handleInput(input);
	}

	if (g_nancy->getGameType() <= kGameTypeNancy9) {
		_inventoryBox.handleInput(input);
	}

	// While the viewfinder is up the scene's own hotspots and its panning are both
	// suppressed; a click in the viewport only takes the shot.
	const bool cameraActive = _camera && _camera->isActive();
	if (cameraActive) {
		_camera->handleInput(input);
	}

	// Handle invisible map button
	// We do this before the viewport since TVD's map button overlaps the viewport's right hotspot
	for (uint16 id : g_nancy->getStaticData().mapAccessSceneIDs) {
		if (cameraActive) {
			break;
		}

		if ((int)_sceneState.currentScene.sceneID == id) {
			if (_mapHotspot.contains(input.mousePos)) {
				g_nancy->_cursor->setCursorType(g_nancy->getGameType() == kGameTypeVampire ? CursorManager::kHotspot : CursorManager::kHotspotArrow);

				if (input.input & NancyInput::kLeftMouseButtonUp) {
					requestStateChange(NancyState::kMap);

					if (g_nancy->getGameType() == kGameTypeVampire) {
						g_nancy->setMouseEnabled(false);
					}
				}

				input.eatMouseInput();
			}

			break;
		}
	}

	// Handle clock before viewport since it overlaps the left hotspot in TVD
	if (getClock() && !cameraActive) {
		getClock()->handleInput(input);
	}

	// The streams in front of the main one get the input first, and may keep it.
	// From Dossier2 on, the records of all streams get it in one order by z,
	// once the viewport picked its cursor.
#ifdef ENABLE_NANCY_V4
	const bool hasScriptInputOrder = _scriptScene && g_nancy->getGameType() >= kGameTypeNancyDossier2;
	const bool isInputCaptured = hasScriptInputOrder ? _streams.hasCapturingStream() : _streams.handleInput(input, true);
#else
	const bool isInputCaptured = _streams.handleInput(input, true);
#endif

	if (!cameraActive && !isInputCaptured) {
		_viewport.handleInput(input);
	}

	_sceneState.currentScene.verticalOffset = _viewport.getCurVerticalScroll();

	if (_sceneState.currentScene.frameID != _viewport.getCurFrame()) {
		_sceneState.currentScene.frameID = _viewport.getCurFrame();
		g_nancy->_sound->recalculateSoundEffects();
	}

#ifdef ENABLE_NANCY_V4
	if (hasScriptInputOrder) {
		_streams.handleScriptInput(input);
	} else
#endif
	if (!cameraActive && !isInputCaptured) {
#ifdef ENABLE_NANCY_V4
		if (_scriptScene) {
			_scriptScene->handleInput(input);
		} else
#endif
		{
			_actionManager.handleInput(input);
		}

		_streams.handleInput(input, false);
	}

	// The whole Nancy 10+ taskbar (inventory / notebook / cell phone / MENU /
	// HELP) stays usable even while a SecondaryMovie is playing; only the
	// standalone Nancy <=9 menu/help buttons further down are disabled during a
	// movie. While a Nancy 10+ popup (inventory / notebook / cellphone /
	// conversation) is open, the original disables the entire taskbar — every
	// button, including MENU and HELP. Skip the taskbar input so it neither
	// hovers nor reacts to clicks until the popup is closed. The taskbar is also
	// skipped while the textbox is in open mode, since it visually covers the
	// buttons.
	const bool popupOpen = g_nancy->getGameType() >= kGameTypeNancy10 &&
							!activePopupConfinement().isEmpty();
	if (_taskbar) {
		// Grey out the whole taskbar while a popup is open (matches the
		// original); restored automatically once the popup closes.
		_taskbar->setPopupLockout(popupOpen);
	}
	if (_taskbar && !_textbox.coversTaskbar() && !popupOpen) {
		// MENU and HELP leave gameplay entirely, which would cut off the
		// taskbar click sound. The original defers the transition until that
		// sound finishes, so we hold the click here and only switch state
		// once the button's click sound has stopped playing.
		if (_pendingTaskbarButton != -1) {
			auto *taskData = GetEngineData(TASK);
			if (!taskData || !g_nancy->_sound->isSoundPlaying(taskData->buttons[_pendingTaskbarButton].button.clickSound)) {
				NancyState::NancyState target = _pendingTaskbarButton == kTaskButtonMenu ? NancyState::kMainMenu : NancyState::kHelp;
				_pendingTaskbarButton = -1;
				requestStateChange(target);
			}
		} else {
			_taskbar->handleInput(input);

			int clicked = _taskbar->getClickedButton();
			switch (clicked) {
			case kTaskButtonMenu:
				_pendingTaskbarButton = kTaskButtonMenu;
				break;
			case kTaskButtonInventory:
				_inventoryPopup.toggle();
				break;
			case kTaskButtonNotebook: {
				// Nancy 11+ populates the notebook lazily: opening it first
				// runs a hidden prep scene (header.linkbackScene) whose ARs
				// add the journal / task entries. Games without a prep scene
				// (linkbackScene == kNoScene, e.g. Nancy 10) just toggle.
				const int16 prepScene = _notebookPopup.getPrepSceneID();
				if (!_notebookPopup.isVisible() && (uint16)prepScene != kNoScene) {
					startUIPrepScene(kUITypeNotebook, prepScene);
				} else {
					_notebookPopup.toggle();
				}
				break;
			}
			case kTaskButtonCellphone:
				_cellPhonePopup.toggle();
				break;
			case -1:
				break;
			default:
				// HELP is always the last taskbar button. Its index shifts from
				// 4 to 5 in Nancy12, where a non-clickable coin purse occupies slot
				// 4 (and never reports a click), so match it as the fall-through.
				_pendingTaskbarButton = clicked;
				break;
			}
		}
	}

	// The standalone Nancy <=9 menu/help buttons leave the scene, so they're
	// disabled while a movie is active.
	if (!_activeMovie) {
		if (_menuButton) {
			_menuButton->handleInput(input);

			if (_menuButton->_isClicked) {
				if (_buttonPressActivationTime == 0) {
					auto *bootSummary = GetEngineData(BSUM);
					assert(bootSummary);

					g_nancy->_sound->playSound("BUOK");
					_buttonPressActivationTime = g_system->getMillis() + bootSummary->buttonPressTimeDelay;
				} else if (g_system->getMillis() > _buttonPressActivationTime) {
					_menuButton->_isClicked = false;
					requestStateChange(NancyState::kMainMenu);
					_buttonPressActivationTime = 0;
				}
			}
		}

		if (_helpButton) {
			_helpButton->handleInput(input);

			if (_helpButton->_isClicked) {
				if (_buttonPressActivationTime == 0) {
					auto *bootSummary = GetEngineData(BSUM);
					assert(bootSummary);

					g_nancy->_sound->playSound("BUOK");
					_buttonPressActivationTime = g_system->getMillis() + bootSummary->buttonPressTimeDelay;
				} else if (g_system->getMillis() > _buttonPressActivationTime) {
					_helpButton->_isClicked = false;
					requestStateChange(NancyState::kHelp);
					_buttonPressActivationTime = 0;
				}
			}
		}
	}
}

void Scene::initStaticData() {
	// Nancy16 describes its whole UI with NDUI panels, which replace the frame,
	// textbox, popups, taskbar and clock of the earlier games
	if (g_nancy->getGameType() >= kGameTypeNancy16) {
		_frame.initBlank();
		_viewport.init();

		if (g_nancy->getGameType() >= kGameTypeNancy17) {
			_streams.clear();
		}

		initUI();

		// The popups of the earlier games go unused, and must never count as open
		_inventoryPopup.setVisible(false);
		_notebookPopup.setVisible(false);
		_cellPhonePopup.setVisible(false);
		_conversationPopup.setVisible(false);

		g_nancy->setMouseEnabled(true);
		_state = kLoad;
		return;
	}

	auto *bootSummary = GetEngineData(BSUM);
	assert(bootSummary);

	Common::Path imageName;

	if (g_nancy->getGameType() <= kGameTypeNancy9) {
		const ImageChunk *fr0 = (const ImageChunk *)g_nancy->getEngineData("FR0");
		assert(fr0);
		imageName = fr0->imageName;
	} else {
		auto *taskData = GetEngineData(TASK);
		assert(taskData);
		imageName = taskData->imageName;
	}

	auto *mapData = GetEngineData(MAP);

	_frame.init(imageName);
	_viewport.init();
	_textbox.init();

	if (g_nancy->getGameType() <= kGameTypeNancy9) {
		_inventoryBox.init();
	} else {
		_inventoryPopup.init();
		_notebookPopup.init();
		_cellPhonePopup.init();
		_conversationPopup.init();
	}

	// Init buttons
	if (g_nancy->getGameType() == kGameTypeVampire) {
		_mapHotspot = bootSummary->extraButtonHotspot;
	} else if (mapData) {
		_mapHotspot = mapData->buttonDest;
	}

	if (g_nancy->getGameType() <= kGameTypeNancy9) {
		// Pre-Nancy 10: free-floating MENU and HELP buttons whose
		// rects come from BSUM. Replaced in Nancy 10+ by the taskbar.
		_menuButton = new UI::Button(5, g_nancy->_graphics->_object0, bootSummary->menuButtonSrc, bootSummary->menuButtonDest, bootSummary->menuButtonHighlightSrc);
		_helpButton = new UI::Button(5, g_nancy->_graphics->_object0, bootSummary->helpButtonSrc, bootSummary->helpButtonDest, bootSummary->helpButtonHighlightSrc);
	} else {
		// Nancy 10+: bottom-of-screen taskbar holds MENU / inventory /
		// notebook / cellphone / HELP buttons. Built from the TASK chunk.
		_taskbar = new UI::Taskbar();
		_taskbar->init();
	}

	g_nancy->setMouseEnabled(true);

	// Init ornaments and clock (TVD only)
	if (g_nancy->getGameType() == kGameTypeVampire) {
		_viewportOrnaments = new UI::ViewportOrnaments(9);
		_viewportOrnaments->init();

		_textboxOrnaments = new UI::TextboxOrnaments(9);
		_textboxOrnaments->init();

		_inventoryBoxOrnaments = new UI::InventoryBoxOrnaments(9);
		_inventoryBoxOrnaments->init();

		_clock = new UI::Clock();
		_clock->init();
	}

	// Init just the clock (nancy2 and up; nancy1 has no clock, only a map button)
	if (g_nancy->getGameType() >= kGameTypeNancy2) {
		auto *clok = GetEngineData(CLOK);
		if (clok->clockIsDay) {
			// nancy5 uses a different "clock" that mostly just indicates the in-game day
			_clock = new UI::Nancy5Clock();
			_clock->init();
		} else if (!clok->clockIsDisabled) {
			_clock = new UI::Clock();
			_clock->init();
		} else {
			// In nancy7 the clock is entirely disabled
			_clock = nullptr;
		}
	}

	// The Nancy14 standalone camera; its photo album switches the viewfinder on.
	auto *uicm = GetEngineData(UICM);
	if (uicm) {
		_camera = new UI::Camera();
		_camera->init();
	}

	_state = kLoad;
}

// The UI starts out empty, and gets filled with the player's items, journal and
// task list; the records that fill the last two run again as their conditions allow
void Scene::initUI() {
	auto *pcui = GetEngineData(PCUI);
	assert(pcui);

	// The menu that paused the game goes away with the old UI
	setGamePaused(false);

	delete _ndui;
	_ndui = new UI::NDUI::Manager();

#ifdef ENABLE_NANCY_V5
	if (g_nancy->getGameType() >= kGameTypeNancy26) {
		initNancy26UI();
		return;
	}
#endif

	// The UI of Nancy19 is made by the scripts of a stream of its own, which
	// gets back to the scene once the panels are there
	if (g_nancy->getGameType() >= kGameTypeNancy19) {
#ifdef ENABLE_NANCY_V4
		_isScriptedUIReady = false;
#endif
		// The panels are there before the first frame of the scene, which can
		// hide some of them right away
		_streams.begin(SceneStreamManager::getUIStreamName(), pcui->uiName.toString(), 0, StreamFlags());
		_streams.loadNow(SceneStreamManager::getUIStreamName());
		return;
	}

	auto *puih = GetEngineData(PUIH);
	assert(puih);

	_ndui->load(pcui->uiName.toString());

	if (g_nancy->getGameType() >= kGameTypeNancy17) {
		_ndui->createItemButtons();
		_ndui->createPhoneBook();
	}

	showInventoryButtons();

	// Nancy17 has no prep records; the script that runs when a character takes
	// over starts the streams that fill the journal and the task list
	_uiPrepActions.clearActionRecords();
	if (!puih->journalPrepName.empty()) {
		loadUIPrepRecords(puih->journalPrepName);
		loadUIPrepRecords(puih->tasklistPrepName);
	}

	if (!puih->becomeScriptName.empty()) {
		StreamFlags flags;
		flags.runsFirst = true;
		const Common::String scriptName = puih->becomeScriptName.toString();
		_streams.begin(scriptName + "_Stream", scriptName, 0, flags);
	}

	_ndui->applyMatteColor();
	_ndui->registerGraphics();
}

// Nancy22 begins the stream of the managers along with the game. They keep what
// the scripts of every scene ask them for, and send each other messages. Up to
// Nancy25, they run once before any scene loads, as they set themselves up in
// RunOnce: e.g. the timer manager reads its timers back from a saved game, and
// Nancy25's StackingWin_SC starts a timer as soon as it loads.
void Scene::beginManagers() {
	// Nancy26's are in front of everything
	StreamFlags flags;
	if (g_nancy->getGameType() >= kGameTypeNancy26) {
		flags.z = 10.0;
	}

	const char *sceneName = g_nancy->getGameType() >= kGameTypeNancy26 ? "MANAGER_MAIN_SC" : "ManagerMain_SC";
	_streams.begin(SceneStreamManager::getManagerStreamName(), sceneName, 0, flags);
	if (g_nancy->getGameType() >= kGameTypeNancy26) {
		_streams.loadNow(SceneStreamManager::getManagerStreamName());
	} else {
		_streams.runNow(SceneStreamManager::getManagerStreamName());
	}
}

#ifdef ENABLE_NANCY_V4
void Scene::beginPlayerScript(const Common::Path &sceneName) {
	if (sceneName.empty()) {
		return;
	}

	StreamFlags flags;
	flags.runsFirst = true;
	_streams.begin(sceneName.toString() + "_Stream", sceneName.toString(), 0, flags);
}

bool Scene::receiveMessage(const Script::Message &message, bool &wasTaken) {
	if (_streams.isEmpty()) {
		return receiveMainSceneMessage(message, wasTaken);
	}

	return _streams.receiveMessage(message, wasTaken);
}

bool Scene::receiveMainSceneMessage(const Script::Message &message, bool &wasTaken) {
	wasTaken = false;
	return _scriptScene && _scriptScene->receiveMessage(message, wasTaken);
}

void Scene::onScriptedUILoaded() {
	_ndui->createItemButtons();
	Script::showPlayerEntries();

	showInventoryButtons();

	_ndui->restoreState(((UIStateData *)getPuzzleData(UIStateData::getTag()))->changes);
	_ndui->applyMatteColor();

	// The character being played takes over now that there is a UI to fill
	_isScriptedUIReady = true;

	const ScriptBootData *boot = (const ScriptBootData *)g_nancy->getEngineData("ScriptBootData");
	if (boot && g_nancy->getPlayerCharacter() < boot->players.size()) {
		beginPlayerScript(boot->players[g_nancy->getPlayerCharacter()].becomeSceneName);
	}
}
#endif

void Scene::loadUIPrepRecords(const Common::Path &name) {
	IFF *iff = g_nancy->_resource->loadIFF(name);
	if (!iff) {
		error("Failed to load IFF %s", name.toString().c_str());
	}

	Common::SeekableReadStream *chunk = nullptr;
	for (uint i = 0; chunk = iff->getChunkStream("ACT", i), chunk != nullptr; ++i) {
		_uiPrepActions.addNewActionRecord(*chunk);
		delete chunk;
	}

	delete iff;
}

void Scene::setMoviePlaylist(const Common::String &name, const Common::Array<Common::String> &movies) {
	_moviePlaylists.setVal(name, movies);
}

bool Scene::takeMoviePlaylist(const Common::String &name, Common::Array<Common::String> &movies) {
	if (!_moviePlaylists.contains(name)) {
		return false;
	}

	movies = _moviePlaylists[name];
	_moviePlaylists.erase(name);
	return true;
}

void Scene::viewInventoryItem(int16 itemID) {
	removeItemFromInventory(itemID, false);

	if (_sceneState.pushedInvItemID == -1) {
		pushScene();
	} else {
		addItemToInventory(_sceneState.pushedInvItemID);
	}

	_sceneState.pushedInvItemID = itemID;
}

void Scene::returnViewedInventoryItem() {
	int16 itemID = _sceneState.pushedInvItemID;
	_sceneState.pushedInvItemID = -1;
	addItemToInventory(itemID);
}

void Scene::clearSceneData(bool nextIsNoArt) {
	// Clear generic flags only
	for (uint16 id : g_nancy->getStaticData().genericEventFlags) {
		_flags.eventFlags[id] = g_nancy->_false;
	}

	clearLogicConditions();

	// Stop a leftover random movie if the outgoing scene didn't include
	// its own PSM(isRandom) AR (so it doesn't bleed into the next scene).
	// A NO_ART_SCENE keeps the previous scene's ambient videos playing, so
	// leave the active movie running in that case.
	if (!nextIsNoArt && _activeMovie && _activeMovie->survivesSceneChange(false) && !_hadRandomMovieARThisScene) {
		_activeMovie->stopRandom();
	}
	_hadRandomMovieARThisScene = false;

	// The active movie is dropped unless it survives this change (a persistent
	// ambient loop). When it survives, clearActionRecords keeps the record alive,
	// so the pointer must be kept too; otherwise it is cleared to avoid dangling.
	bool clearActiveMovie = _activeMovie && !_activeMovie->survivesSceneChange(nextIsNoArt);

	if (clearActiveMovie) {
		Common::Array<int16> cutShortFlags = _skippedMovieFlags;
		_activeMovie->getCutShortFlags(cutShortFlags);
		if (!cutShortFlags.empty()) {
			_actionManager.stopSkippedMovieSounds(cutShortFlags, false);
		}
	}

	_actionManager.clearActionRecords(nextIsNoArt);

	if (_lightning) {
		_lightning->endLightning();
	}

	if (_textbox.hasBeenDrawn()) {
		// Improvement: the dog portrait scenes in nancy7 queue a piece of text,
		// then immediately change the scene. This makes the text disappear instantly;
		// instead, we check if the textbox has been drawn, and don't clear it if it hasn't.
		// Hopefully this doesn't cause issues with earlier games.
		_textbox.clear();
	}

	_activeConversation = nullptr;

	if (clearActiveMovie) {
		_activeMovie = nullptr;
	}
}

void Scene::clearPuzzleData() {
	keepSharedProfileValues();

	for (auto &pd : _puzzleData) {
		delete pd._value;
	}

	_puzzleData.clear();
}

void Scene::keepSharedProfileValues() {
	const ScriptBootData *boot = (const ScriptBootData *)g_nancy->getEngineData("ScriptBootData");
	if (g_nancy->getGameType() != kGameTypeNancyDossier1 || !boot || !_puzzleData.contains(ScriptSavedData::getTag())) {
		return;
	}

	const ScriptSavedData *saved = (const ScriptSavedData *)_puzzleData[ScriptSavedData::getTag()];
	NancyEngine::ProfileState &profile = g_nancy->_profile;
	profile.sharedValues.clear();

	Common::Array<Common::String> names = boot->puzzlesUnlocked;
	names.push_back(boot->currentPlayerObject);
	for (const Common::String &name : names) {
		if (saved->values.contains(name)) {
			profile.sharedValues.setVal(name, saved->values.getVal(name));
		}
	}
}

// A value the saved game has itself takes the place of the shared one
void Scene::restoreSharedProfileValues(ScriptSavedData &saved) const {
	if (g_nancy->getGameType() != kGameTypeNancyDossier1) {
		return;
	}

	for (const auto &value : g_nancy->_profile.sharedValues) {
		if (!saved.values.contains(value._key)) {
			saved.values.setVal(value._key, value._value);
		}
	}
}

Scene::PlayFlags::LogicCondition::LogicCondition() : flag(g_nancy->_false) {}

} // End of namespace State
} // End of namespace Nancy
