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

#include "common/system.h"
#include "common/random.h"
#include "common/debug-channels.h"
#include "common/config-manager.h"
#include "common/memstream.h"
#include "common/compression/installshield_cab.h"
#include "common/serializer.h"
#include "common/translation.h"

#include "engines/metaengine.h"
#include "engines/savestate.h"

#include "graphics/cursorman.h"

#include "gui/message.h"

#include "engines/nancy/nancy.h"
#include "engines/nancy/cheatsheet.h"
#include "engines/nancy/resource/resource.h"
#include "engines/nancy/resource/cif.h"
#include "engines/nancy/resource/iff.h"
#include "engines/nancy/input.h"
#include "engines/nancy/sound.h"
#include "engines/nancy/graphics.h"
#include "engines/nancy/console.h"
#include "engines/nancy/util.h"

#include "engines/nancy/action/conversation.h"

#ifdef ENABLE_NANCY_V4
#include "engines/nancy/script/api.h"
#endif

#include "engines/nancy/state/logo.h"
#include "engines/nancy/state/scene.h"
#include "engines/nancy/state/help.h"
#include "engines/nancy/state/map.h"
#include "engines/nancy/state/credits.h"
#include "engines/nancy/state/mainmenu.h"
#include "engines/nancy/state/setupmenu.h"
#include "engines/nancy/state/designselect.h"
#include "engines/nancy/state/loadsave.h"
#include "engines/nancy/state/savedialog.h"

namespace Nancy {

NancyEngine *g_nancy;

NancyEngine::NancyEngine(GameType type, OSystem *syst, const ADGameDescription *gd) :
		Engine(syst),
		_gameDescription(gd),
		_gameType(type),
		_datFileMajorVersion(1),
		_datFileMinorVersion(0),
		_false(type <= kGameTypeNancy2 ? 1 : 0),
		_true(type <= kGameTypeNancy2 ? 2 : 1) {

	g_nancy = this;

	_randomSource = new Common::RandomSource("Nancy");
	_randomSource->setSeed(Common::RandomSource::generateNewSeed());

	_input = new InputManager();
	_sound = new SoundManager();
	_graphics = new GraphicsManager();
	_cursor = new CursorManager();
	_resource = new ResourceManager();

	_hasJustSaved = false;
}

NancyEngine::~NancyEngine() {
#ifdef USE_IMGUI
	delete _cheatSheet;
#endif

	destroyState(NancyState::kLogo);
	destroyState(NancyState::kCredits);
	destroyState(NancyState::kMap);
	destroyState(NancyState::kHelp);
	destroyState(NancyState::kScene);
	destroyState(NancyState::kMainMenu);
	destroyState(NancyState::kSetup);
	destroyState(NancyState::kDesignSelect);
	destroyState(NancyState::kLoadSave);
	destroyState(NancyState::kSaveDialog);

	delete _randomSource;

	delete _graphics;
	delete _cursor;
	delete _input;
	delete _sound;
	delete _resource;

	for (auto &data : _engineData) {
		delete data._value;
	}
}

NancyEngine *NancyEngine::create(GameType type, OSystem *syst, const ADGameDescription *gd) {
	if (type >= kGameTypeVampire && type <= kGameTypeNancy32) {
		return new NancyEngine(type, syst, gd);
	}

	error("Unknown GameType");
}

Common::Error NancyEngine::loadGameState(int slot) {
	auto save = g_nancy->getMetaEngine()->querySaveMetaInfos(ConfMan.getActiveDomainName().c_str(), slot);
	if (save.isValid() && save.getDescription() != "SECOND CHANCE") {
		// Ensure the nancy8+ save screen will display the last non-autosave name
		ConfMan.setInt("display_slot", slot, Common::ConfigManager::kTransientDomain);
	}

	// Nancy22's scripts know when a game is being loaded, by its name
	if (State::Scene::hasInstance()) {
		NancySceneState.setLoadName(save.isValid() && !save.getDescription().empty() ? save.getDescription() : "Saved game");
	}

	Common::Error result = Engine::loadGameState(slot);
	if (State::Scene::hasInstance() && result.getCode() != Common::kNoError) {
		NancySceneState.setLoadName("");
	}

	if (result.getCode() == Common::kNoError) {
		// Lights, Camera, Curses: the saved game is the profile of a player
		if (getGameType() == kGameTypeNancyDossier1 && save.isValid()) {
			_profile.current = save.getDescription();
		}

		if (_gameFlow.curState != NancyState::kScene)
			destroyState(_gameFlow.curState);
		g_nancy->setState(NancyState::kScene);
		g_nancy->setMouseEnabled(true);
	}
	return result;
}

Common::Error NancyEngine::loadGameStream(Common::SeekableReadStream *stream) {
	Common::Serializer ser(stream, nullptr);
	return synchronize(ser);
}

Common::Error NancyEngine::saveGameStream(Common::WriteStream *stream, bool isAutosave) {
	Common::Serializer ser(nullptr, stream);

	return synchronize(ser);
}

Common::Error NancyEngine::saveGameState(int slot, const Common::String &desc, bool isAutosave) {
	_saveName = desc;
	const Common::Error result = Engine::saveGameState(slot, desc, isAutosave);
	_saveName.clear();

	if (result.getCode() == Common::kNoError) {
		_saveNames[slot] = desc;
	} else {
		forgetSaveNames();
	}

	return result;
}

bool NancyEngine::canLoadGameStateCurrently(Common::U32String *msg) {
	return NancySceneState.getActiveConversation() == nullptr &&
		   NancySceneState.getActiveMovie() == nullptr &&
		   !NancySceneState.isRunningAd();
}

bool NancyEngine::canSaveGameStateCurrently(Common::U32String *msg) {
	return State::Scene::hasInstance() &&
		   NancySceneState.getState() == State::Scene::kRun &&
		   canLoadGameStateCurrently();
}

void NancyEngine::secondChance() {
	uint secondChanceSlot = getMetaEngine()->getMaximumSaveSlot();
	saveGameState(secondChanceSlot, "SECOND CHANCE", true);
}

void NancyEngine::errorString(const char *buf_input, char *buf_output, int buf_output_size) {
	if (State::Scene::hasInstance()) {
		if (NancySceneState.getState() == State::Scene::kLoad) {
			// Error while loading scene
			snprintf(buf_output, buf_output_size, "While loading scene S%u, frame %u, action record %u:\n%s",
				NancySceneState.getSceneInfo().sceneID,
				NancySceneState.getSceneInfo().frameID,
				NancySceneState.getActionManager().getActionRecords().size(),
				buf_input);
		} else {
			// Error while running
			snprintf(buf_output, buf_output_size, "In current scene S%u, frame %u:\n%s",
				NancySceneState.getSceneInfo().sceneID,
				NancySceneState.getSceneInfo().frameID,
				buf_input);
		}
	} else {
		strncpy(buf_output, buf_input, buf_output_size);
		if (buf_output_size > 0)
			buf_output[buf_output_size - 1] = '\0';
	}
}

bool NancyEngine::hasFeature(EngineFeature f) const {
	return	(f == kSupportsReturnToLauncher) ||
			(f == kSupportsLoadingDuringRuntime) ||
			(f == kSupportsSavingDuringRuntime) ||
			(f == kSupportsChangingOptionsDuringRuntime) ||
			(f == kSupportsSubtitleOptions);
}

const char *NancyEngine::getCopyrightString() const {
	return "Copyright 1989-1997 David P Gray, All Rights Reserved.";
}

uint32 NancyEngine::getGameFlags() const {
	return _gameDescription->flags;
}

const char *NancyEngine::getGameId() const {
	return _gameDescription->gameId;
}

GameType NancyEngine::getGameType() const {
	return _gameType;
}

Common::Language NancyEngine::getGameLanguage() const {
	return _gameDescription->language;
}

Common::Platform NancyEngine::getPlatform() const {
	return _gameDescription->platform;
}

const StaticData &NancyEngine::getStaticData() const {
	return _staticData;
}

const EngineData *NancyEngine::getEngineData(const Common::String &name) const {
	if (_engineData.contains(name)) {
		return _engineData[name];
	}

	return nullptr;
}

Common::String NancyEngine::getPlayerCharacterDesign(uint characterIndex) const {
	if (characterIndex < kMaxPlayerCharacters && !_playerCharacterDesigns[characterIndex].empty()) {
		return _playerCharacterDesigns[characterIndex];
	}

	const PCUI *pcui = GetEngineData(PCUI);
	if (pcui && characterIndex < pcui->characters.size()) {
		return pcui->characters[characterIndex].defaultImageName;
	}

	return Common::String();
}

void NancyEngine::setPlayerCharacterDesign(uint characterIndex, const Common::String &designName) {
	if (characterIndex < kMaxPlayerCharacters) {
		_playerCharacterDesigns[characterIndex] = designName;
	}
}

uint NancyEngine::getStartPlayerCharacter() const {
	const PCUI *pcui = GetEngineData(PCUI);
	for (uint i = 0; pcui && i < pcui->characters.size(); ++i) {
		if (!pcui->startCharacterName.empty() && pcui->characters[i].name.equalsIgnoreCase(pcui->startCharacterName)) {
			return i;
		}
	}

	return 0;
}

bool NancyEngine::playerCharacterNeedsReload(uint characterIndex) const {
	const Common::String treeName = getPlayerCharacterDesign(characterIndex);
	return !treeName.empty() && (treeName != _playerCharacterTree || characterIndex != _playerCharacter);
}

bool NancyEngine::setPlayerCharacter(uint characterIndex) {
	const PCUI *pcui = GetEngineData(PCUI);
	if (!pcui || characterIndex >= pcui->characters.size() || characterIndex >= kMaxPlayerCharacters) {
		warning("Invalid player character %u", characterIndex);
		return false;
	}

	const Common::String treeName = getPlayerCharacterDesign(characterIndex);
	if (treeName.empty()) {
		return false;
	}

	// A switch to the character who is already active still has work to do when
	// their design has changed underneath them
	if (!playerCharacterNeedsReload(characterIndex)) {
		return false;
	}

	// Every character ships their own copy of the popup UI resources, so the
	// incoming character's tree has to outrank the ones already loaded
	if (_resource->readCifTree(treeName, "dat", 1)) {
		// Nancy17 has the UI itself in the tree of the character the game starts
		// with, which the others fall back on. It still has to outrank the main
		// tree: both have a file called "convo".
		const int basePriority = getGameType() >= kGameTypeNancy17 ? 2 : 1;

		if (!_playerCharacterTree.empty()) {
			_resource->setCifTreePriority(_playerCharacterTree, basePriority);
		}

		_resource->setCifTreePriority(treeName, basePriority + 1);
	}

#ifdef ENABLE_NANCY_V4
	if (getGameType() >= kGameTypeNancy19) {
		// The character's own data is a script, which only names a few files
		ScriptBootData *boot = (ScriptBootData *)_engineData.getValOrDefault("ScriptBootData", nullptr);
		assert(boot);

		Script::BootTables tables;
		tables.boot = boot;
		tables.playerIndex = characterIndex;

		const Common::String scriptName = treeName + (getGameType() >= kGameTypeNancy20 ? "_BOOT_SC" : "_boot");
		if (!Script::runBootScript(scriptName.c_str(), tables)) {
			error("Failed to load boot script for player character %s", treeName.c_str());
		}

		if (characterIndex < boot->players.size() && !boot->players[characterIndex].autotextName.empty()) {
			addAutotext(boot->players[characterIndex].autotextName);
		}

		_playerCharacter = characterIndex;
		_playerCharacterTree = treeName;

		return true;
	}
#endif

	// The UI description chunks live in the character's own boot IFF, e.g.
	// PUI_CRE_NANCY_DEFAULT_BOOT (PUI_ICE_NANCY_DEFAULT_BOOT in Nancy16)
	IFF *iff = _resource->loadIFF(Common::Path(treeName + "_boot"));
	if (!iff) {
		if (_playerCharacterDesigns[characterIndex].empty()) {
			// The character's default look is part of any working installation
			error("Failed to load boot script for player character %s", treeName.c_str());
		}

		// A design named by a save that this installation doesn't have
		warning("Missing player character design %s, falling back to the default", treeName.c_str());
		_playerCharacterDesigns[characterIndex].clear();
		return setPlayerCharacter(characterIndex);
	}

	Common::SeekableReadStream *chunkStream = nullptr;
	#define LOAD_PLAYER_CHAR(t)	if (chunkStream = iff->getChunkStream(#t), chunkStream) {	\
									delete _engineData.getValOrDefault(#t, nullptr);			\
									_engineData.setVal(#t, new t(chunkStream));				\
									delete chunkStream;										\
								}

	// Nancy16 moved the popup UI descriptions out into one IFF per widget
	// (named by the PCUI and PUIH chunks), leaving only these behind
	if (getGameType() <= kGameTypeNancy15) {
		LOAD_PLAYER_CHAR(TASK)
		LOAD_PLAYER_CHAR(UIIV)
		LOAD_PLAYER_CHAR(UICO)
		LOAD_PLAYER_CHAR(UICL)
		LOAD_PLAYER_CHAR(UIBW)
		LOAD_PLAYER_CHAR(UINB)
		LOAD_PLAYER_CHAR(SCTB)
		LOAD_PLAYER_CHAR(PUIV)	// Player-UI random-sound bank ("can't" responses)
	} else {
		LOAD_PLAYER_CHAR(TSKL)	// Task list sounds
	}

	LOAD_PLAYER_CHAR(UIRC)
	LOAD_PLAYER_CHAR(UICM)
	LOAD_PLAYER_CHAR(PUIH)	// Player-UI header (theme name + swatch image)

	#undef LOAD_PLAYER_CHAR

	delete iff;

	// Nancy17 characters can bring their own UI texts, which join the autotext
	const PUIH *puih = GetEngineData(PUIH);
	if (puih && !puih->textsName.empty()) {
		addAutotext(puih->textsName);
	}

	_playerCharacter = characterIndex;
	_playerCharacterTree = treeName;

	return true;
}

void NancyEngine::addAutotext(const Common::Path &name) {
	CVTX *autotext = (CVTX *)_engineData.getValOrDefault("AUTOTEXT", nullptr);

#ifdef ENABLE_NANCY_V4
	if (autotext && getGameType() >= kGameTypeNancy19) {
		Script::BootTables tables;
		tables.texts = autotext;
		Script::runBootScript(name.toString().c_str(), tables);
		return;
	}
#endif

	IFF *iff = _resource->loadIFF(name);
	if (!autotext || !iff) {
		delete iff;
		return;
	}

	Common::SeekableReadStream *chunkStream = iff->getChunkStream("CVTX");
	if (chunkStream) {
		CVTX texts(chunkStream);
		for (auto &text : texts.texts) {
			autotext->texts.setVal(text._key, text._value);
		}

		delete chunkStream;
	}

	delete iff;
}

// From Nancy12 the event flags are split into two ranges: 1000 generic engine
// flags (labels 1000-1999) followed by the game-specific flags (labels from 2000),
// whose names are listed in the EVNT chunk.
static const uint kNumGenericEventFlags = 1000;

// Nancy12 keeps no names for its engine-internal flags in the 1xxx range; it
// builds them at runtime by joining a category name with the flag's position
// inside the category. These are the label ranges it assigns to each category.
struct GenericEventFlagCategory {
	uint16 firstLabel;
	uint16 lastLabel;
	const char *name;
};

static const GenericEventFlagCategory kGenericEventFlagCategories[] = {
	{ 1010, 1040, "Generic" },
	{ 1100, 1110, "Timer" },
	{ 1512, 1532, "Meta_Award" },
	{ 1533, 1558, "Said_Comment" },
	{ 1559, 1658, "Empty" }
};

// Nancy15 widened the Generic and Timer blocks and dropped the other categories
static const GenericEventFlagCategory kGenericEventFlagCategoriesNancy15[] = {
	{ 1010, 1060, "Generic" },
	{ 1100, 1120, "Timer" }
};

const Common::String NancyEngine::getEventFlagName(uint flagID) const {
	if (getGameType() <= kGameTypeNancy11) {
		// All flag names are stored in the executable
		if (flagID >= 1000) {
			// In nancy3 and onwards flags begin from 1000
			flagID -= 1000;
		}
		return (flagID < _staticData.eventFlagNames.size()) ? _staticData.eventFlagNames[flagID] : "";
	}

	// Nancy12 split the flags in two: the game-specific flags were moved to the
	// EVNT chunk and renumbered from 2000, while the engine's generic flags kept
	// their 1xxx numbering
	if (flagID >= 2000) {
		flagID -= 2000;

		const EVNT *evnt = dynamic_cast<const EVNT *>(getEngineData("EVNT"));
		return evnt && flagID < evnt->eventFlagNames.size() ? evnt->eventFlagNames[flagID] : "";
	}

	const GenericEventFlagCategory *categories = kGenericEventFlagCategories;
	uint numCategories = ARRAYSIZE(kGenericEventFlagCategories);
	if (getGameType() >= kGameTypeNancy15) {
		categories = kGenericEventFlagCategoriesNancy15;
		numCategories = ARRAYSIZE(kGenericEventFlagCategoriesNancy15);
	}

	for (uint i = 0; i < numCategories; ++i) {
		const GenericEventFlagCategory &category = categories[i];
		if (flagID >= category.firstLabel && flagID <= category.lastLabel) {
			return Common::String::format("%s%u", category.name, flagID - category.firstLabel);
		}
	}

	return "";
}

Common::String NancyEngine::getItemName(uint itemID) const {
	const INV *inventoryData = GetEngineData(INV);
	if (inventoryData) {
		return itemID < inventoryData->itemDescriptions.size() ? inventoryData->itemDescriptions[itemID].name : "Invalid";
	}

	const INVD *itemTable = GetEngineData(INVD);
	if (itemTable) {
		for (const INVD::Item &item : itemTable->items) {
			if (item.id == (int16)itemID) {
				return item.name;
			}
		}

		return "Invalid";
	}

	const EVNT *names = GetEngineData(EVNT);
	return names && itemID < names->itemNames.size() ? names->itemNames[itemID] : "Invalid";
}

#ifdef USE_IMGUI
static void drawCheatSheetWindow() {
	g_nancy->drawCheatSheet();
}

void NancyEngine::drawCheatSheet() {
	if (_cheatSheet) {
		_cheatSheet->draw();
	} else {
		CheatSheet::drawClosed();
	}
}
#endif

void NancyEngine::openCheatSheet(uint page) {
#ifdef USE_IMGUI
	if (_cheatSheet) {
		return;
	}

	_cheatSheet = new CheatSheet((CheatSheet::Page)page);
	_cheatSheetPause = pauseEngine();

	// ImGui shows the cursor of the system over its window instead
	_wasCursorShown = CursorMan.isVisible();
	CursorMan.showMouse(false);
#else
	debug("The cheat sheet needs a build with ImGui");
#endif
}

bool NancyEngine::isCheatSheetOpen() const {
#ifdef USE_IMGUI
	return _cheatSheet != nullptr;
#else
	return false;
#endif
}

// What the buttons of the sheet asked for gets done between two frames of the game
void NancyEngine::updateCheatSheet() {
#ifdef USE_IMGUI
	if (!_cheatSheet) {
		return;
	}

	_cheatSheet->update();
	if (!_cheatSheet->isClosed()) {
		return;
	}

	const bool isCheatLoadRequested = _cheatSheet->isCheatLoadRequested();
	delete _cheatSheet;
	_cheatSheet = nullptr;
	_cheatSheetPause.clear();
	CursorMan.showMouse(_wasCursorShown);
	_input->forceCleanInput();

	if (isCheatLoadRequested) {
		loadGameState(findSaveSlot(CheatSheet::getCheatSaveName()));
	}
#endif
}

// The saved games are compressed, and their names are at their ends. Nancy26
// saves its second chances in scenes the player keeps coming back to, e.g.
// scene 2302, where the game stopped for a while with many saved games.
const Common::HashMap<int, Common::String> &NancyEngine::getSaveNames() const {
	if (!_hasSaveNames) {
		_saveNames.clear();
		const SaveStateList saves = getMetaEngine()->listSaves(ConfMan.getActiveDomainName().c_str());
		for (const SaveStateDescriptor &save : saves) {
			_saveNames[save.getSaveSlot()] = save.getDescription();
		}

		_hasSaveNames = true;
	}

	return _saveNames;
}

// The lowest slot, when several saved games have the name
int NancyEngine::findSaveSlot(const Common::String &name) const {
	int slot = -1;
	for (const auto &save : getSaveNames()) {
		if (save._key != getMetaEngine()->getMaximumSaveSlot() && save._key != getAutosaveSlot() &&
				save._value.equalsIgnoreCase(name) && (slot == -1 || save._key < slot)) {
			slot = save._key;
		}
	}

	return slot;
}

int NancyEngine::findFreeSaveSlot() const {
	const Common::HashMap<int, Common::String> &names = getSaveNames();
	for (int i = 1; i < getMetaEngine()->getMaximumSaveSlot(); ++i) {
		if (i != getAutosaveSlot() && !names.contains(i)) {
			return i;
		}
	}

	return -1;
}

bool NancyEngine::saveGameByName(const Common::String &name) {
	int slot = findSaveSlot(name);
	if (slot == -1) {
		slot = findFreeSaveSlot();
	}

	if (slot == -1 || !canSaveGameStateCurrently()) {
		return false;
	}

	return saveGameState(slot, name).getCode() == Common::kNoError;
}

uint NancyEngine::getNumPlayerCharacters() const {
	if (getGameType() < kGameTypeNancy15) {
		return 1;
	}

	// Nancy26 has no characters to pick from, and a single inventory
	const PCUI *pcui = GetEngineData(PCUI);
	return pcui && !pcui->characters.empty() ? MIN<uint>(pcui->characters.size(), kMaxPlayerCharacters) : 1;
}

// The PCUI chunk holds the image names the characters are known by, e.g.
// "PUI_CRE_Nancy"
Common::String NancyEngine::getPlayerCharacterName(uint characterIndex) const {
	const PCUI *pcui = GetEngineData(PCUI);
	if (pcui && characterIndex < pcui->characters.size()) {
		const Common::String &imageName = pcui->characters[characterIndex].imageName;
		size_t lastSeparator = imageName.findLastOf('_');
		if (lastSeparator != Common::String::npos) {
			return imageName.substr(lastSeparator + 1);
		}

		if (!imageName.empty()) {
			return imageName;
		}
	}

	return Common::String::format("character %u", characterIndex);
}

void NancyEngine::setState(NancyState::NancyState state, NancyState::NancyState overridePrevious) {
	// Handle special cases first
	switch (state) {
	case NancyState::kBoot:
		bootGameEngine();
		setState(NancyState::kLogo);
		return;
	case NancyState::kMainMenu: {
		if (!ConfMan.hasKey("original_menus") || ConfMan.getBool("original_menus")) {
			break;
		}

		// Do not use the original engine's menus, call the GMM instead
		openMainMenuDialog();

		if (shouldQuit()) {
			return;
		}

		_input->forceCleanInput();

		return;
	}
	default:
		break;
	}

	if (overridePrevious != NancyState::kNone) {
		_gameFlow.prevState = overridePrevious;
	} else {
		_gameFlow.prevState = _gameFlow.curState;
	}

	_gameFlow.nextState = state;
	_gameFlow.changingState = true;
}

void NancyEngine::setToPreviousState() {
	setState(_gameFlow.prevState);
}

void NancyEngine::setMouseEnabled(bool enabled) {
	_cursor->showCursor(enabled); _input->setMouseInputEnabled(enabled);
}

void NancyEngine::addDeferredLoader(Common::SharedPtr<DeferredLoader> &loaderPtr) {
	_deferredLoaderObjects.push_back(Common::WeakPtr<DeferredLoader>(loaderPtr));
}

Common::Error NancyEngine::run() {
	setDebugger(new NancyConsole());

#ifdef USE_IMGUI
	// The Vampire Diaries and Nancy1-18: the window of the cheat sheet
	if (getGameType() <= kGameTypeNancy18) {
		ImGuiCallbacks callbacks;
		callbacks.init = CheatSheet::initImGui;
		callbacks.render = drawCheatSheetWindow;
		_system->setImGuiCallbacks(callbacks);
	}
#endif

	// Set the default number of saves for earlier games
	if (!ConfMan.hasKey("nancy_max_saves", ConfMan.getActiveDomainName())) {
		if (getGameType() <= kGameTypeNancy7) {
			ConfMan.setInt("nancy_max_saves", 8, ConfMan.getActiveDomainName());
		} else {
			ConfMan.setInt("nancy_max_saves", 999, ConfMan.getActiveDomainName());
		}
	}

	if (!ConfMan.getBool("originalsaveload")) {
		ConfMan.setInt("nancy_max_saves", 999, ConfMan.getActiveDomainName());
	}

	// Boot the engine
	setState(NancyState::kBoot);

	// Check if we need to load a save state from the launcher
	if (ConfMan.hasKey("save_slot")) {
		int saveSlot = ConfMan.getInt("save_slot");
		if (saveSlot >= 0 && saveSlot <= getMetaEngine()->getMaximumSaveSlot()) {
			// Set to Scene but do not do the loading yet
			setState(NancyState::kScene);
		}
	}

	bool graphicsWereSuppressed = false;

	// The frames follow each other at 60 a second, as the original, which waits
	// for the display. Later games step what they move 60 times a second, so a
	// frame that is a little short would make the scrolling jump.
	const double kFrameMillis = 1000.0 / 60.0;
	double nextFrameTime = _system->getMillis();

	// Main loop
	while (true) {
		_input->processEvents();
		if (shouldQuit()) {
#ifdef ENABLE_NANCY_V4
			if (State::Scene::hasInstance() && _gameFlow.curState == NancyState::kScene) {
				NancySceneState.runSceneEndScript();
			}
#endif

			break;
		}

		// A frame that came too late doesn't make the next ones shorter
		nextFrameTime += kFrameMillis;
		if (nextFrameTime < _system->getMillis()) {
			nextFrameTime = _system->getMillis() + kFrameMillis;
		}

		uint32 frameEndTime = (uint32)nextFrameTime;

		if (!graphicsWereSuppressed) {
			_cursor->setCursorType(CursorManager::kNormalArrow);
		}

		State::State *s;

		if (_gameFlow.changingState) {
			_gameFlow.curState = _gameFlow.nextState;
			_gameFlow.nextState = NancyState::kNone;

			s = getStateObject(_gameFlow.curState);
			if (s) {
				s->onStateEnter(_gameFlow.curState);
			}

			_gameFlow.changingState = false;
		}

		s = getStateObject(_gameFlow.curState);
		if (s) {
			s->process();
		}

		graphicsWereSuppressed = _graphics->getIsSuppressed();

		_graphics->draw();

		if (_gameFlow.changingState) {
			_graphics->clearObjects();

			s = getStateObject(_gameFlow.curState);
			if (s) {
				if (s->onStateExit(_gameFlow.nextState)) {
					destroyState(_gameFlow.curState);
				}
			}
		}

		_system->updateScreen();

		// In cases where the graphics were not drawn for a frame, we want to make sure the next
		// frame is processed as fast as possible. Thus, we skip deferred loaders and the time
		// delay that normally maintains 60fps
		if (!graphicsWereSuppressed) {
			// Use the spare time until the next frame to load larger data objects
			// Some loading is guaranteed to happen even with no time left, to ensure
			// slower systems won't be stuck waiting forever
			if (_deferredLoaderObjects.size()) {
				uint i = _deferredLoaderObjects.size() - 1;
				int32 timePerObj = (frameEndTime - g_system->getMillis()) / _deferredLoaderObjects.size();

				if (timePerObj < 0) {
					timePerObj = 0;
				}

				for (auto *iter = _deferredLoaderObjects.begin(); iter < _deferredLoaderObjects.end(); ++iter) {
					if (iter->expired()) {
						iter = _deferredLoaderObjects.erase(iter);
					} else {
						auto objectPtr = iter->lock();
						if (objectPtr) {
							if (objectPtr->load(frameEndTime - (i * timePerObj))) {
								iter = _deferredLoaderObjects.erase(iter);
							}
							--i;
						}

						if (_system->getMillis() > frameEndTime) {
							break;
						}
					}
				}
			}

			uint32 frameFinishTime = _system->getMillis();
			if (frameFinishTime < frameEndTime) {
				_system->delayMillis(frameEndTime - frameFinishTime);
			}
		}
	}

#ifdef USE_IMGUI
	_system->setImGuiCallbacks(ImGuiCallbacks());
#endif

	return Common::kNoError;
}

void NancyEngine::pauseEngineIntern(bool pause) {
	// ScummVM's menus and dialogs pause the game, and can delete saved games
	if (pause) {
		forgetSaveNames();
	}

	State::State *s = getStateObject(_gameFlow.curState);

	if (s) {
		if (pause) {
			s->onStateExit(NancyState::kPause);
		} else {
			s->onStateEnter(NancyState::kPause);
		}
	}

	Engine::pauseEngineIntern(pause);
}

void NancyEngine::bootGameEngine() {
	// Load paths
	const Common::FSNode gameDataDir(ConfMan.getPath("path"));
	SearchMan.addSubDirectoryMatching(gameDataDir, "game");
	SearchMan.addSubDirectoryMatching(gameDataDir, "datafiles");
	SearchMan.addSubDirectoryMatching(gameDataDir, "ciftree");
	SearchMan.addSubDirectoryMatching(gameDataDir, "hdsound");
	SearchMan.addSubDirectoryMatching(gameDataDir, "cdsound");
	SearchMan.addSubDirectoryMatching(gameDataDir, "hdvideo");
	SearchMan.addSubDirectoryMatching(gameDataDir, "cdvideo");
	SearchMan.addSubDirectoryMatching(gameDataDir, "sound");	// Nancy16+
	SearchMan.addSubDirectoryMatching(gameDataDir, "video");	// Nancy16+
	SearchMan.addSubDirectoryMatching(gameDataDir, "video2");	// Nancy18
	SearchMan.addSubDirectoryMatching(gameDataDir, "iff");
	SearchMan.addSubDirectoryMatching(gameDataDir, "art");
	SearchMan.addSubDirectoryMatching(gameDataDir, "font");

	// Load archive if running a compressed variant
	Common::Archive *cabinet = Common::makeInstallShieldArchive("data");
	if (cabinet) {
		SearchMan.add("data1.cab", cabinet);
	}

	_resource->readCifTree("ciftree", "dat", 1);
	_resource->readCifTree("promotree", "dat", 1);

	// Nancy15+ keeps its popup UI resources in one CIF tree per player character
	// (PUI_CRE_Nancy_Default, PUI_CRE_Frank_Default, PUI_CRE_Joe_Default, ...).
	// Those are loaded on demand by setPlayerCharacter(), once the PCUI chunk
	// that names them is available.

	// Read the static data. Up to Nancy11 it lives in nancy.dat; from Nancy12
	// onwards the game ships it in its own data files, so the engine only needs
	// to provide the few remaining hardcoded values itself.
	if (getGameType() <= kGameTypeNancy11) {
		readDatFile();
	} else {
		populateStaticData();
	}

	// Setup mixer
	syncSoundSettings();

#ifdef ENABLE_NANCY_V4
	if (getGameType() >= kGameTypeNancy19) {
		bootScriptedGameEngine();
		return;
	}
#endif

	IFF *iff = _resource->loadIFF("boot");
	if (!iff)
		error("Failed to load boot script");

	// Load BOOT chunks data
	Common::SeekableReadStream *chunkStream = nullptr;
	#define LOAD_BOOT_L2(t, s, k)	if (chunkStream = iff->getChunkStream(s), chunkStream) {	\
										_engineData.setVal(k, new t(chunkStream));				\
										delete chunkStream;										\
									}
	#define LOAD_BOOT_L(t, s) LOAD_BOOT_L2(t, s, s)
	#define LOAD_BOOT(t) LOAD_BOOT_L(t, #t)

	#define LOAD_CHUNK(n, t, s, k)	iff = _resource->loadIFF(n);								\
									if (!iff)													\
										error("Failed to load %s", n);							\
									if (chunkStream = iff->getChunkStream(s), chunkStream) {	\
										_engineData.setVal(k, new t(chunkStream));				\
										delete chunkStream;										\
									}															\
									delete iff;

	LOAD_BOOT_L(ImageChunk, "OB0")
	LOAD_BOOT_L(ImageChunk, "FR0")

	if (getGameType() <= kGameTypeNancy15) {
		LOAD_BOOT_L(ImageChunk, "LG0")
	} else {
		// Nancy16 has a list of logo screens, starting with the HeR logo, which used
		// to be in PLGO
		for (uint i = 0; ; ++i) {
			Common::String name = Common::String::format("LG%u", i);
			chunkStream = iff->getChunkStream(name);
			if (!chunkStream) {
				break;
			}

			_engineData.setVal(name, new LogoScreen(chunkStream));
			delete chunkStream;
		}
	}

	// One weird version of nancy3 has a partner logo implemented the same way as the other image chunks
	LOAD_BOOT_L(ImageChunk, "PLG0")

	// For all other games (starting with nancy4) the partner logo is a larger struct,
	// containing video and sound data as well. Those go unused, however, so we still
	// treat is as a simple image. Note the O instead of the 0 above.
	LOAD_BOOT_L(ImageChunk, "PLGO")

	LOAD_BOOT(BSUM) // This checks for PLG0, do NOT reorder
	LOAD_BOOT(VIEW)
	LOAD_BOOT(PCAL)
	LOAD_BOOT(INV)

	if (getGameType() >= kGameTypeNancy15) {
		// Nancy15 stores the number of inventory items in the INV chunk, so the
		// hardcoded count is only a fallback for the chunks read before this one
		const INV *invData = (const INV *)getEngineData("INV");
		if (invData && invData->itemDescriptions.size()) {
			_staticData.numItems = invData->itemDescriptions.size();
		}
	}

	LOAD_BOOT(TBOX)
	LOAD_BOOT(HELP)
	LOAD_BOOT(CRED)
	LOAD_BOOT(MENU)

	// Nancy16 reused the LOAD chunk name for a small block of savegame naming data;
	// the save/load screen layout moved to the LOADGAME/SAVEGAME IFFs of the new UI
	if (getGameType() <= kGameTypeNancy15) {
		LOAD_BOOT(LOAD)
	}

	LOAD_BOOT(SET)
	LOAD_BOOT(SDLG)
	LOAD_BOOT(MAP)
	LOAD_BOOT(HINT)
	LOAD_BOOT(SPUZ)
	LOAD_BOOT(CLOK)
	LOAD_BOOT(SPEC)
	LOAD_BOOT(RCPR)
	LOAD_BOOT(RCLB)
	LOAD_BOOT(TABL)
	LOAD_BOOT(MARK)

	// Nancy 10+
	// FONT chunk has been moved into a separate file
	// FR0 chunk has been removed
	LOAD_BOOT(SHUI)	// Shared UI elements
	LOAD_BOOT(TASK)	// Task bar (main UI)
	LOAD_BOOT(UIIV)	// Inventory UI
	LOAD_BOOT(UICO)	// Conversation UI
	LOAD_BOOT(UICL)	// Cell phone UI
	LOAD_BOOT(UIBW)	// Web browser UI
	LOAD_BOOT(UINB)	// Notebook UI

	// Nancy 11+
	LOAD_BOOT(SCTB)	// Scrollable text box UI

	// Nancy 12+
	// HINT chunk has been removed (the hint system and its action record were dropped in Nancy12)
	// EVNT chunk added, which contains event flag names (loaded below)
	LOAD_BOOT(UIRC)	// UI overlay element table

	// Nancy 13+
	// RCPR and RCLB chunks have been removed (used in the RayCast puzzle, which has been dropped)
	LOAD_BOOT(MMIX)	// Music mix table (location code -> music tracks)

	// Nancy 14
	LOAD_BOOT(UICM)	// Camera UI

	// Nancy 15+
	// The EVNT, UICO, SCTB, TASK, UIRC, UIIV, UICM, UICL, UIBW, UINB chunks, plus two new ones
	// (PUIH, PUIV) have been moved from the BOOT chunk to different per-character chunks,
	// based on names specified in the PCUI chunk.
	// For now, we load Nancy's chunk at boot below, from PUI_CRE_NANCY_DEFAULT_BOOT
	LOAD_BOOT(LVLN)	// Level name table (scene-prefix code -> display name)
	LOAD_BOOT(PCUI)	// Player-character selector (Nancy / Frank / Joe)
	LOAD_BOOT(LDSN)	// Player-character "Design Select" screen layout

	// Nancy 17
	// LVLN and MMIX have been merged into the new ENVS chunk, and PCAL and CRED are gone.
	// The inventory items are back in the game data, in a file of their own.
	LOAD_BOOT(ENVS)	// Environment table (location code -> name, ambient sounds, music tracks)

	// Nancy 16
	// Only BSUM, PCUI, LVLN, PCAL, LGx, LOAD, CURS, VIEW and MMIX are left in BOOT.
	// The LDSN chunk has been removed along with the player-character switcher, and
	// everything else has moved into the per-character CIF tree, where the popup UI
	// is now described by one IFF per widget instead of a chunk per widget.

	_cursor->init(iff->getChunkStream("CURS"));

	_graphics->init();

	if (getGameType() <= kGameTypeNancy9) {
		_graphics->loadFonts(iff->getChunkStream("FONT"));
	} else {
		IFF *fontIFF = _resource->loadIFF("font");
		if (!fontIFF)
			error("Failed to load font IFF");

		if (getGameType() >= kGameTypeNancy16) {
			_graphics->loadSystemFonts(*fontIFF);
		} else {
			_graphics->loadFonts(fontIFF->getChunkStream("FONT"));
		}

		delete fontIFF;
	}

	preloadCals();

	_sound->initSoundChannels();
	_sound->loadCommonSounds(iff);

	delete iff;

	// Load convo texts and autotext. This has to happen before a player character's
	// tree gets added: Nancy16's has a UI file with the same name as the convo texts.
	auto *bsum = GetEngineData(BSUM);
	if (bsum && !bsum->conversationTextsFilename.empty() && !bsum->autotextFilename.empty()) {
		LOAD_CHUNK(bsum->conversationTextsFilename.toString().c_str(), CVTX, "CVTX", "CONVO")
		LOAD_CHUNK(bsum->autotextFilename.toString().c_str(), CVTX, "CVTX", "AUTOTEXT")
	}

	if (bsum && !bsum->inventoryFilename.empty()) {
		LOAD_CHUNK(bsum->inventoryFilename.toString().c_str(), INVD, "INVD", "INVD")
	}

	if (getGameType() >= kGameTypeNancy15) {
		setPlayerCharacter(getStartPlayerCharacter());
	}

	if (getGameType() >= kGameTypeNancy12) {
		LOAD_CHUNK("FLAGS", EVNT, "EVNT", "EVNT")

		// The total number of event flags is the 1000 generic flags plus the
		// game-specific flags listed in the EVNT chunk, so compute it from the
		// game data instead of relying on the hardcoded value
		auto *evnt = (const EVNT *)getEngineData("EVNT");
		if (evnt) {
			_staticData.numEventFlags = (uint16)(kNumGenericEventFlags + evnt->numRecords);
		}
	}

	#undef LOAD_BOOT_L2
	#undef LOAD_BOOT_L
	#undef LOAD_BOOT
}

#ifdef ENABLE_NANCY_V4
static void runRequiredBootScript(const char *name, const Script::BootTables &tables) {
	// Nancy20 ends the names of all scripts in "_SC"
	Common::String scriptName = name;
	if (g_nancy->getGameType() >= kGameTypeNancy20) {
		scriptName += "_SC";
	}

	if (!Script::runBootScript(scriptName.c_str(), tables)) {
		error("Failed to load boot script %s", scriptName.c_str());
	}
}

void NancyEngine::bootScriptedGameEngine() {
	// Nancy19 has no boot IFF. What its chunks used to hold is spread over a
	// handful of Lua scripts, which fill the same tables.
	EVNT *flags = new EVNT();
	INVD *inventory = new INVD();
	ENVS *environments = new ENVS();
	PCUI *players = new PCUI();
	VIEW *viewport = new VIEW();
	CVTX *autotext = new CVTX();
	CVTX *convo = new CVTX();
	BSUM *bootSummary = new BSUM();
	ScriptBootData *boot = new ScriptBootData();

	_engineData.setVal("EVNT", flags);
	_engineData.setVal("INVD", inventory);
	_engineData.setVal("ENVS", environments);
	_engineData.setVal("PCUI", players);
	_engineData.setVal("VIEW", viewport);
	_engineData.setVal("AUTOTEXT", autotext);
	_engineData.setVal("CONVO", convo);
	_engineData.setVal("BSUM", bootSummary);
	_engineData.setVal("ScriptBootData", boot);

	// Nancy26 can't be started without its scripts, which the metaengine checks
	if (getGameType() < kGameTypeNancy26) {
		bootScriptedGameData(boot, flags, inventory, environments, players, viewport, autotext, convo);
#ifdef ENABLE_NANCY_V5
	} else {
		bootNancy26Data(boot, flags, inventory, environments, viewport, autotext);
#endif
	}

	_staticData.numItems = inventory->items.size();
	_staticData.numEventFlags = (uint16)(kNumGenericEventFlags + flags->numRecords);

	// The name of the game goes into the header of saved games
	Common::String saveName = boot->saveFolderName.empty() ? boot->defaultSaveName : boot->saveFolderName;
	if (saveName.empty()) {
		// Nancy26 and later give no name, so the ID of the game stands in
		saveName = getGameId();
	}

	Common::strlcpy((char *)bootSummary->header, saveName.c_str(), sizeof(bootSummary->header));
	bootSummary->firstScene.sceneID = 0;

	// The clock of the game runs a little faster than a real one
	if (boot->playerTimeScale > 0.0) {
		bootSummary->playerTimeMinuteLength = (uint16)(60000.0 / boot->playerTimeScale);
	}

	_cursor->init(*boot);

	_graphics->init();
	_graphics->loadSystemFonts(*boot);

	_sound->initSoundChannels();

	// Nancy26 has no player characters to pick from
	if (players->characters.empty()) {
		return;
	}

	setPlayerCharacter(getStartPlayerCharacter());
}

void NancyEngine::bootScriptedGameData(ScriptBootData *boot, EVNT *flags, INVD *inventory, ENVS *environments, PCUI *players, VIEW *viewport, CVTX *autotext, CVTX *convo) {
	// The order matters: the cursors of the inventory go by item
	Script::BootTables fontTables;
	fontTables.boot = boot;
	runRequiredBootScript("Font", fontTables);

	Script::BootTables flagTables;
	flagTables.flags = flags;
	runRequiredBootScript("Flags", flagTables);

	// Nancy1New names the values and texts the scripts keep
	if (getGameType() >= kGameTypeNancy1New) {
		Script::BootTables tableTables;
		tableTables.boot = boot;
		runRequiredBootScript("Vars", tableTables);
		runRequiredBootScript("Strs", tableTables);
	}

	Script::BootTables inventoryTables;
	inventoryTables.inventory = inventory;
	inventoryTables.boot = boot;
	runRequiredBootScript("Inventory", inventoryTables);
	runRequiredBootScript("Cursors", inventoryTables);

	Script::BootTables textTables;
	if (getGameType() < kGameTypeNancy20) {
		textTables.texts = autotext;
		runRequiredBootScript("Autotext", textTables);

		textTables.texts = convo;
		runRequiredBootScript("Convo", textTables);
	}

	Script::BootTables bootTables;
	bootTables.boot = boot;
	bootTables.players = players;
	bootTables.environments = environments;
	bootTables.viewport = viewport;
	runRequiredBootScript("Boot", bootTables);

	// Nancy20 names its files of texts in the boot script, and keeps the
	// lines of the conversations together with the other texts
	textTables.texts = autotext;
	for (const Common::String &name : boot->textFileNames) {
		if (!Script::runBootScript(name.c_str(), textTables)) {
			error("Failed to load text file %s", name.c_str());
		}
	}
}
#endif

State::State *NancyEngine::getStateObject(NancyState::NancyState state) const {
	switch (state) {
	case NancyState::kLogo:
		return &State::Logo::instance();
	case NancyState::kCredits:
		return &State::Credits::instance();
	case NancyState::kMap:
		return &State::Map::instance();
	case NancyState::kSetup:
		return &State::SetupMenu::instance();
	case NancyState::kDesignSelect:
		return &State::DesignSelect::instance();
	case NancyState::kHelp:
		return &State::Help::instance();
	case NancyState::kScene:
		return &State::Scene::instance();
	case NancyState::kMainMenu:
		return &State::MainMenu::instance();
	case NancyState::kLoadSave:
		return &State::LoadSaveMenu::instance();
	case NancyState::kSaveDialog:
		return &State::SaveDialog::instance();
	default:
		return nullptr;
	}
}

void NancyEngine::destroyState(NancyState::NancyState state) const {
	switch (state) {
	case NancyState::kLogo:
		if (State::Logo::hasInstance()) {
			State::Logo::instance().destroy();
		}
		break;
	case NancyState::kCredits:
		if (State::Credits::hasInstance()) {
			State::Credits::instance().destroy();
		}
		break;
	case NancyState::kMap:
		if (State::Map::hasInstance()) {
			State::Map::instance().destroy();
		}
		break;
	case NancyState::kHelp:
		if (State::Help::hasInstance()) {
			State::Help::instance().destroy();
		}
		break;
	case NancyState::kScene:
		if (State::Scene::hasInstance()) {
			State::Scene::instance().destroy();
		}
		break;
	case NancyState::kMainMenu:
		if (State::MainMenu::hasInstance()) {
			State::MainMenu::instance().destroy();
		}
		break;
	case NancyState::kSetup:
		if (State::SetupMenu::hasInstance()) {
			State::SetupMenu::instance().destroy();
		}

		break;
	case NancyState::kDesignSelect:
		if (State::DesignSelect::hasInstance()) {
			State::DesignSelect::instance().destroy();
		}
		break;
	case NancyState::kLoadSave:
		if (State::LoadSaveMenu::hasInstance()) {
			State::LoadSaveMenu::instance().destroy();
		}
		break;
	case NancyState::kSaveDialog:
		if (State::SaveDialog::hasInstance()) {
			State::SaveDialog::instance().destroy();
		}
		break;
	default:
		break;
	}
}

void NancyEngine::preloadCals() {
	auto *pcal = GetEngineData(PCAL);
	if (!pcal) {
		// CALs only appeared in nancy2 so a PCAL chunk may not exist
		return;
	}

	for (const Common::String &name : pcal->calNames) {
		if (!_resource->readCifTree(name, "cal", 2)) {
			error("Failed to preload CAL '%s'", name.c_str());
		}
	}
}

void NancyEngine::readDatFile() {
	Common::SeekableReadStream *datFile = SearchMan.createReadStreamForMember("nancy.dat");
	if (!datFile) {
		error("Unable to find nancy.dat");
	}

	if (datFile->readUint32BE() != MKTAG('N', 'N', 'C', 'Y')) {
		error("nancy.dat is invalid");
	}

	int8 major = datFile->readSByte();
	int8 minor = datFile->readSByte();
	if (major != _datFileMajorVersion) {
		error("Incorrect nancy.dat version. Expected '%d.%d', found %d.%d",
			_datFileMajorVersion, _datFileMinorVersion, major, minor);
	} else {
		if (minor < _datFileMinorVersion) {
			warning("Incorrect nancy.dat version. Expected at least '%d.%d', found %d.%d. Game may still work, but expect bugs",
			_datFileMajorVersion, _datFileMinorVersion, major, minor);
		}
	}

	uint16 numGames = datFile->readUint16LE();
	uint16 gameType = getGameType();
	if (gameType > numGames) {
		// Fallback for when no data is present for the current game:
		// throw a warning and use the last available game data
		warning("Data for game type %d is not in nancy.dat", getGameType());
		gameType = numGames;
	}

	// Seek to offset containing current game
	datFile->skip((gameType - 1) * 4);
	uint32 thisGameOffset = datFile->readUint32LE();
	uint32 nextGameOffset = gameType == numGames ? datFile->size() : datFile->readUint32LE();
	datFile->seek(thisGameOffset);

	_staticData.readData(*datFile, _gameDescription->language, nextGameOffset, major, minor);

	delete datFile;
}

void NancyEngine::populateStaticData() {
	// The number of inventory items and cursor types is the only per-game data
	// that still has to be hardcoded: both are needed to parse the INV and CURS
	// chunks, which consume the counts rather than publishing them.
	switch (getGameType()) {
	case kGameTypeNancy12:
		_staticData.numItems = 70;
		_staticData.numCursorTypes = 37;
		break;
	case kGameTypeNancy13:
		_staticData.numItems = 42;
		_staticData.numCursorTypes = 45;
		break;
	case kGameTypeNancy14:
	case kGameTypeNancy15:
	case kGameTypeNancy16:
	case kGameTypeNancy17:
	case kGameTypeNancy18:
		// Nancy16 and Nancy17 have 40 items, but their cursor table still has room for 49,
		// and so does the one of Nancy18
		_staticData.numItems = 49;
		_staticData.numCursorTypes = 45;
		break;
	default:
		_staticData.numItems = 50;
		_staticData.numCursorTypes = 37;
		break;
	}

	// Generic event flags occupy labels 1010-1040 (indices 10-40), or 1010-1060
	// (indices 10-60) in Nancy15, and are cleared on every scene change. The
	// won-game flag is label 1042 (index 42). numEventFlags is computed from the
	// EVNT chunk later in bootGameEngine; this is just a fallback if it is absent.
	_staticData.numEventFlags = kNumGenericEventFlags;
	_staticData.genericEventFlags.resize(getGameType() >= kGameTypeNancy15 ? 51 : 31);
	for (uint i = 0; i < _staticData.genericEventFlags.size(); ++i) {
		_staticData.genericEventFlags[i] = 10 + i;
	}
	_staticData.wonGameFlagID = 42;
	_staticData.logoEndAfter = 4000;

	// Sound channel layout, unchanged since Nancy3
	SoundChannelInfo &sci = _staticData.soundChannelInfo;
	sci.numChannels = 32;
	sci.numSceneSpecificChannels = 14;
	sci.speechChannels = { 12, 13, 30 };
	sci.musicChannels = { 0, 1, 2, 3, 19, 26, 27, 29 };
	sci.sfxChannels = { 4, 5, 6, 7, 8, 9, 10, 11, 17, 18, 20, 21, 22, 23, 24, 25, 31 };

	if (getGameType() >= kGameTypeNancy17) {
		// Nancy17 numbers the channels by kind: six for music, eight for ambience,
		// ten for effects and six for voices
		sci.musicChannels = { 0, 1, 2, 3, 4, 5 };
		sci.ambientChannels = { 6, 7, 8, 9, 10, 11, 12, 13 };
		sci.sfxChannels = { 14, 15, 16, 17, 18, 19, 20, 21, 22, 23 };
		sci.speechChannels = { 24, 25, 26, 27, 28, 29 };
	}

	if (getGameType() >= kGameTypeNancy19) {
		// The scripts of Nancy19 call the channels by name. No channel belongs
		// to a scene anymore; the scripts stop what they don't want to keep.
		sci.numChannels = 30;
		sci.numSceneSpecificChannels = 0;
		sci.ambientChannels.clear();
		sci.sfxChannels = { 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23 };
	}

	if (getGameType() >= kGameTypeNancy22) {
		// Nancy22 has three music channels, five for the sounds that go on from
		// scene to scene, eight for ambience, ten for effects and four for voices
		sci.musicChannels = { 0, 1, 2 };
		sci.sfxChannels = { 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25 };
		sci.speechChannels = { 26, 27, 28, 29 };
	}

	if (getGameType() >= kGameTypeNancy29) {
		// Nancy29 has four music channels, eight for ambience, sixteen for
		// effects and four for voices
		sci.numChannels = 32;
		sci.musicChannels = { 0, 1, 2, 3 };
		sci.sfxChannels = { 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27 };
		sci.speechChannels = { 28, 29, 30, 31 };
	}
}

Common::Error NancyEngine::synchronize(Common::Serializer &ser) {
	auto *bootSummary = GetEngineData(BSUM)
	assert(bootSummary);

	// Sync boot summary header, which includes full game title
	ser.syncVersion(kSavegameVersion);

	if (ser.getVersion() > kSavegameVersion) {
		GUI::MessageDialog dialog(_s("Saved game was created with a newer version of ScummVM. Unable to load."));
		dialog.runModal();
		return Common::kUnknownError;
	}

	ser.matchBytes((const char *)bootSummary->header, 90);

	// Sync scene and action records
	NancySceneState.synchronize(ser);
	NancySceneState.getActionManager().synchronize(ser);

	return Common::kNoError;
}

} // End of namespace Nancy
