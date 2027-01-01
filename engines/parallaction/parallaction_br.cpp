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
#include "common/system.h"
#include "common/util.h"
#include "common/textconsole.h"
#include "common/translation.h"

#include "engines/metaengine.h"

#include "graphics/palette.h"

#include "parallaction/parallaction.h"
#include "parallaction/exec.h"
#include "parallaction/input.h"
#include "parallaction/parser.h"
#include "parallaction/saveload.h"
#include "parallaction/sound.h"
#include "parallaction/walk.h"

namespace Parallaction {


const char *Parallaction_br::_partNames[] = {
	"PART0",
	"PART1",
	"PART2",
	"PART3",
	"PART4"
};

Parallaction_br::Parallaction_br(OSystem* syst, const PARALLACTIONGameDescription *gameDesc) : Parallaction(syst, gameDesc),
	_locationParser(nullptr), _soundManI(nullptr) {
	_part = 0;
	_nextPart = 0;
	_subtitleY = 0;
	_subtitle[0] = nullptr;
	_subtitle[1] = nullptr;
	_countersNames = nullptr;
	_callables = nullptr;
	_walker = nullptr;
	_ferrcycleMode = 0;
	_albcycleMode = 0;
	_blufadeLevel = 0;
	_blufadeDirection = 1;
	_followerIdleSteps = 0;
	_followerFrame = 0;
}

bool Parallaction_br::hasFeature(EngineFeature f) const {
	return Parallaction::hasFeature(f) ||
		(f == kSupportsLoadingDuringRuntime) ||
		(f == kSupportsSavingDuringRuntime);
}

Common::String Parallaction_br::getSaveStateName(int slot) const {
	return getMetaEngine()->getSavegameFile(slot, _targetName.c_str());
}

// When the in-game menu can be opened (see Input::updateGameInput)
bool Parallaction_br::canSaveGameStateCurrently(Common::U32String *msg) {
	return !(getFeatures() & GF_DEMO) && _char._ani->gfxobj &&
		_input->_inputMode == Input::kInputModeGame && _input->isMouseEnabled() &&
		!(g_engineFlags & (kEngineBlockInput | kEngineWalking | kEngineChangeLocation |
			kEngineSaveDisabled));
}

bool Parallaction_br::canLoadGameStateCurrently(Common::U32String *msg) {
	return canSaveGameStateCurrently(msg);
}

Common::Error Parallaction_br::init() {

	_screenWidth = 640;
	_screenHeight = 400;

	Disk_br *brDisk;
	if (getPlatform() == Common::kPlatformDOS) {
		if (getFeatures() & GF_DEMO) {
			brDisk = new DosDemoDisk_br(this);
		} else {
			brDisk = new DosDisk_br(this);
		}
		_soundManI = new DosSoundMan_br(this);
	} else {
		brDisk = new AmigaDisk_br(this);
		_soundManI = new AmigaSoundMan_br(this);
	}
	_disk = brDisk;

	// The original takes the language from the command line (_ALanguage)
	Common::Language gameLanguage = Common::UNK_LANG;
	if (ConfMan.hasKey("language"))
		gameLanguage = Common::parseLanguage(ConfMan.get("language"));
	// no language set for the game: the one of the GUI or the system
	if (gameLanguage == Common::UNK_LANG) {
#ifdef USE_TRANSLATION
		gameLanguage = Common::parseLanguageFromLocale(TransMan.getCurrentLanguage().c_str());
#else
		gameLanguage = Common::parseLanguageFromLocale(_system->getSystemLanguage().c_str());
#endif
	}
	uint languageIndex = kEnglish;
	switch (gameLanguage) {
	case Common::IT_ITA:
		if (getFeatures() & GF_LANG_IT)
			languageIndex = kItalian;
		break;
	case Common::FR_FRA:
		if (getFeatures() & GF_LANG_FR)
			languageIndex = kFrench;
		break;
	case Common::DE_DEU:
		if (getFeatures() & GF_LANG_DE)
			languageIndex = kGerman;
		break;
	default:
		break;
	}
	if (languageIndex != kEnglish && !brDisk->hasLanguage(languageIndex))
		languageIndex = kEnglish;
	setInternLanguage(languageIndex);

	_disk->init();
	_soundMan = new SoundMan(_soundManI);

	initResources();
	initFonts();
	_locationParser = new LocationParser_br(this);
	_locationParser->init();
	_programParser = new ProgramParser_br(this);
	_programParser->init();

	_cmdExec = new CommandExec_br(this);
	_programExec = new ProgramExec_br(this);

	_walker = new PathWalker_BR(this);

	_part = -1;
	_nextPart = -1;

	_subtitle[0] = nullptr;
	_subtitle[1] = nullptr;

	memset(_zoneFlags, 0, sizeof(_zoneFlags));

	_countersNames = nullptr;

	_saveLoad = new SaveLoad_br(this, _saveFileMan);

	initInventory();
	setupBalloonManager();

	Parallaction::init();

	return Common::kNoError;
}

Parallaction_br::~Parallaction_br() {
	freeFonts();
	freeCharacter();

	destroyInventory();

	delete _objects;

	delete _locationParser;

	_location._animations.remove(_char._ani);

	delete _walker;
}

void Parallaction_br::callFunction(uint index, void* parm) {
	assert(index < 6);	// magic value 6 is maximum # of callables for Big Red Adventure

	(this->*_callables[index])(parm);
}

bool Parallaction_br::processGameEvent(int event) {
	if (event == kEvNone) {
		return true;
	}
	if (event == kEvIngameMenu && (g_engineFlags & kEngineSaveDisabled)) {
		return true;
	}

	bool c = true;
	_input->stopHovering();

	switch (event) {
	case kEvIngameMenu:
		startIngameMenu();
		c = false;
		break;
	default:
		break;
	}

	_input->setArrowCursor();

	return c;
}

Common::Error Parallaction_br::go() {

	bool splash = true;
	int saveSlot = ConfMan.getInt("save_slot");
	// the original loads only from its menus: characters without a pointer keep that one
	if (saveSlot >= 0)
		_input->setMenuPointer();
	// as mainloop_ (0x10504), for the starts that skip the menu
	_input->setMouseState(MOUSE_ENABLED_SHOW);

	while (!shouldQuit()) {

		if (getFeatures() & GF_DEMO) {
			scheduleLocationSwitch("camalb");
			_nextPart = 1;
			_input->_inputMode = Input::kInputModeGame;
		} else if (saveSlot >= 0 && loadGameState(saveSlot).getCode() == Common::kNoError) {
			_input->_inputMode = Input::kInputModeGame;
			splash = false;
		} else {
			_input->setMenuPointer();
			startGui(splash);
			 // don't show splash after first time
			splash = false;
		}
		saveSlot = -1;

		// mainloop_ enables the fade out (0x10351)
		_soundMan->execute(SC_SETMUSICFADEOUT, 1);

//		initCharacter();

		while (((g_engineFlags & kEngineReturn) == 0) && (!shouldQuit())) {
			runGame();
		}
		g_engineFlags &= ~(kEngineReturn | kEngineSaveDisabled);

		cleanupGame();
	}

	return Common::kNoError;
}


void Parallaction_br::freeFonts() {
	delete _menuFont;
	_menuFont  = nullptr;

	delete _dialogueFont;
	_dialogueFont = nullptr;

	delete _labelFont;
	_labelFont = nullptr;
}


static const int kFramesBeforeZone = 2;	// ADV.EXE 0x1065f and 0x10669, bigred 0xab8 and 0xacc

// Scripts started along with a dialogue or a comment run before it, as they stop while it is shown
void Parallaction_br::runJobsBeforeZone(ZonePtr z) {
	if (z->_type != kZoneSpeak && z->_type != kZoneExamine)
		return;

	for (int i = 0; i < kFramesBeforeZone; i++) {
		runJobs();
		updateView();
		_gfx->beginFrame();
	}
}

void Parallaction_br::runPendingZones() {
	ZonePtr z;

	_cmdExec->runSuspended();

	while (!_hearZones.empty() && !_soundManI->isSfxPlaying()) {
		z = _hearZones.front();
		_hearZones.pop_front();
		_cmdExec->run(z->_commands, z);
	}

	if (_activeZone) {
		runJobsBeforeZone(_activeZone);
		z = _activeZone;	// speak Zone or sound
		_activeZone.reset();
		runZone(z);
	}

	// wait for the end of the dialogue or comment just started
	if (_activeZone2 && _input->_inputMode == Input::kInputModeGame) {
		runJobsBeforeZone(_activeZone2);
		z = _activeZone2;	// speak Zone or sound
		_activeZone2.reset();
		runZone(z);
	}
}

void Parallaction_br::runZone(ZonePtr z) {
	if (ACTIONTYPE(z) != kZoneHear) {
		Parallaction::runZone(z);
		return;
	}

	if (z->u._hearChannel == MUSIC_HEAR_CHANNEL) {
		// the DOS version restarts the piece, the Amiga one does not
		if (getPlatform() == Common::kPlatformDOS)
			_soundMan->execute(SC_STOPMUSIC);
		playHearSound(z);
		// as processzone_ on DOS, the zone sets the loop of its piece
		if (getPlatform() == Common::kPlatformDOS)
			_soundMan->execute(SC_SETMUSICLOOPING, (int32)((z->_flags & kFlagsLooping) != 0));
		// as processzone_ (ADV.EXE at 0x19f2f), the commands run at once
		_cmdExec->run(z->_commands, z);
		return;
	}

	_soundMan->execute(SC_SETSFXRATE, z->u._hearFreq);
	playHearSound(z);

	// as JEndSound_ (ADV.EXE at 0x15dbc), the commands run when the
	// sound ends, in runPendingZones(); never for a looping sound
	if (!(z->_flags & kFlagsLooping))
		_hearZones.push_back(z);
}

void Parallaction_br::freeCharacter() {
	_gfx->freeCharacterObjects();

	delete _char._talk;
	delete _char._ani->gfxobj;

	_char._talk = nullptr;
	_char._ani->gfxobj = nullptr;
}

void Parallaction_br::freeLocation(bool removeAll) {
	// free open location stuff
	clearSubtitles();
	_hearZones.clear();
	_soundManI->stopAllSfx();

	_localFlagNames->clear();

	_gfx->freeLocationObjects();

	// save zone and animation flags
	ZoneList::iterator zit = _location._zones.begin();
	for ( ; zit != _location._zones.end(); ++zit) {
		restoreOrSaveZoneFlags(*zit, false);
	}
	AnimationList::iterator ait = _location._animations.begin();
	for ( ; ait != _location._animations.end(); ++ait) {
		restoreOrSaveZoneFlags(*ait, false);
	}

	_location._animations.remove(_char._ani);
	_location.cleanup(removeAll);
	_location._animations.push_front(_char._ani);

}

void Parallaction_br::cleanupGame() {
	freeLocation(true);

	freeCharacter();

	delete _globalFlagsNames;
	delete _objectsNames;
	delete _countersNames;

	_globalFlagsNames = nullptr;
	_objectsNames = nullptr;
	_countersNames = nullptr;

	_numLocations = 0;
	g_globalFlags = 0;
	memset(_localFlags, 0, sizeof(_localFlags));
	memset(_locationNames, 0, sizeof(_locationNames));
	memset(_zoneFlags, 0, sizeof(_zoneFlags));
}


void Parallaction_br::loadPart(int part) {
	cleanupGame();

	// more cleanup needed for part changes (see also saveload)
	g_globalFlags = 0;
	cleanInventory(true);
	Common::strcpy_s(_characterName1, "null");

	_part = part;

	if (getFeatures() & GF_DEMO) {
		assert(_part == 1);
	} else {
		assert(_part >= 0 && _part <= 4);
	}

	_disk->selectArchive(_partNames[_part]);

	memset(_counters, 0, sizeof(_counters));

	_globalFlagsNames = _disk->loadTable("global");
	_objectsNames = _disk->loadTable("objects");
	_countersNames = _disk->loadTable("counters");

	// TODO: maybe handle this into Disk
	delete _objects;
	if (getPlatform() == Common::kPlatformDOS) {
		_objects = _disk->loadObjects("icone.ico");
	} else {
		_objects = _disk->loadObjects("icons.ico", _part);
	}

	parseLocation("common.slf");
}

// past this column a character entering a location scrolls the view
// (ADV.EXE at 0x1b2e9, bigred at 0x1cec)
static const int kMaxUnscrolledX = 550;

// a follower without a start position enters at this distance from the
// character: on its left if the x of the animation (not of the foot) is past
// kFollowerMinX, or else on its right (ADV.EXE at 0x1b3fb, bigred at 0x1dbc)
static const int kFollowerDistance = 50;
static const int kFollowerMinX = 100;

static const int kEndCommentFadeSteps = 64;
static const uint32 kEndCommentFadeDelay = 20;

void Parallaction_br::changeLocation() {
	if (_newLocationName.empty()) {
		return;
	}

	// the end comment of the location being left, over the picture faded to grey
	if (!_location._endComment.empty()) {
		Palette grey(_gfx->_palette);
		grey.makeGrayscale();
		Palette pal(_gfx->_palette);
		for (int step = kEndCommentFadeSteps - 1; step >= 0; step--) {
			for (uint i = 0; i < Graphics::PALETTE_COUNT; i++) {
				int r, g, b, greyR, greyG, greyB;
				_gfx->_palette.getEntry(i, r, g, b);
				grey.getEntry(i, greyR, greyG, greyB);
				pal.setEntry(i, greyR + (r - greyR) * step / kEndCommentFadeSteps,
					greyG + (g - greyG) * step / kEndCommentFadeSteps,
					greyB + (b - greyB) * step / kEndCommentFadeSteps);
			}
			_gfx->setPalette(pal);
			_gfx->updateScreen();
			_system->delayMillis(kEndCommentFadeDelay);
		}
		showLocationComment(_location._endComment, true);
		_gfx->updateScreen();
		_input->waitForButtonEvent(kMouseLeftUp);
		_gfx->freeDialogueObjects();
	}

	if (_nextPart != -1) {
		loadPart(_nextPart);
	}

	freeLocation(false);
	_zoneTrap.reset();
	_input->clearDelayedAction();
	// load new location
	Common::strlcpy(_location._name, _newLocationName.c_str(), 100);
	parseLocation(_location._name);

	// the foot is placed on the start frame, as in the original
	if (_location._startPosition.x != -1000) {
		_char._ani->setF(_location._startFrame);
		_char._ani->setFoot(_location._startPosition);
	}

	// re-link the follower animation
	setFollower(_followerName);
	if (_follower) {
		int16 frame = _location._followerStartFrame;
		_follower->setF(frame == kCharacterFrame ? _char._ani->getF() : frame);
		if (_location._followerStartPosition.x != -1000) {
			_follower->setFoot(_location._followerStartPosition);
		} else {
			int16 x = _char._ani->getX();
			_follower->setX(x > kFollowerMinX ? x - kFollowerDistance : x + kFollowerDistance);
			_follower->setY(_char._ani->getY());
		}
	}

	_location._startPosition.x = -1000;
	_location._startPosition.y = -1000;
	_location._followerStartPosition.x = -1000;
	_location._followerStartPosition.y = -1000;

	_gfx->setScrollPosX(0);
	_gfx->setScrollPosY(0);
	if (_char._ani->gfxobj) {
		Common::Point foot;
		_char._ani->getFoot(foot);

		// center the view on the left edge of the character on DOS (ADV.EXE
		// at 0x1b2df), on the right one on Amiga (bigred at 0x1cda)
		Common::Rect frame;
		_char._ani->getFrameRect(frame);
		int edge = (getPlatform() == Common::kPlatformAmiga) ? frame.right : frame.left;
		if (edge > kMaxUnscrolledX)
			_gfx->setScrollPosX(edge - _screenWidth / 2);

		if (foot.y > 350) {
			_gfx->setScrollPosY(foot.y - 350);

			// Z is relative to the visible part of the background (ADV.EXE at
			// 0x1476d, bigred at 0xf794), and on DOS so is Y (0x147c9). Skip the
			// animations kept across locations, or they would move at every visit
			Common::Point scroll;
			_gfx->getScrollPos(scroll);
			for (auto &anim : _location._animations) {
				if (anim == _char._ani || anim == _follower || (anim->_flags & kFlagsSelfuse))
					continue;
				anim->setZ(anim->getZ() + scroll.y);
				if (getPlatform() != Common::kPlatformAmiga)
					anim->setY(anim->getY() + scroll.y);
			}
		}
	}

	// kFlagsRemove is cleared because the character is visible by default.
	// Commands can hide the character, anyway.
	_char._ani->_flags &= ~kFlagsRemove;
	_cmdExec->run(_location._commands);

	doLocationEnterTransition();

	_cmdExec->run(_location._aCommands);

	g_engineFlags &= ~kEngineChangeLocation;
	_newLocationName.clear();
	_nextPart = -1;
}

// FIXME: Parallaction_br::parseLocation() is now a verbatim copy of the same routine from Parallaction_ns.
void Parallaction_br::parseLocation(const char *filename) {
	debugC(1, kDebugParser, "parseLocation('%s')", filename);

	// find a new available slot
	allocateLocationSlot(filename);
	Script *script = _disk->loadLocation(filename);

	// parse the text file
	LocationParserOutput_br out;
	_locationParser->parse(script, &out);
	assert(out._info);
	delete script;

	bool visited = getLocationFlags() & kFlagsVisited;

	// load background, mask and path
	_disk->loadScenery(*out._info,
		out._backgroundName.empty() ? nullptr : out._backgroundName.c_str(),
		out._maskName.empty()       ? nullptr : out._maskName.c_str(),
		out._pathName.empty()       ? nullptr : out._pathName.c_str());
	if (out._flip) {
		out._info->bg.flipHorizontal(Common::Rect(out._info->bg.w, out._info->bg.h));
	}
	// assign background
	_gfx->setBackground(kBackgroundLocation, out._info);


	// process zones
	ZoneList::iterator zit = _location._zones.begin();
	for ( ; zit != _location._zones.end(); ++zit) {
		ZonePtr z = *zit;
		// restore the flags if the location has already been visited
		restoreOrSaveZoneFlags(z, visited);

		// (re)link the bounding animation if needed
		if (z->_flags & kFlagsAnimLinked) {
			z->_linkedAnim = _location.findAnimation(z->_linkedName.c_str());
		}

		bool visible = (z->_flags & kFlagsRemove) == 0;
		if (visible) {
			showZone(z, visible);
		}
	}

	// process animations
	AnimationList::iterator ait = _location._animations.begin();
	for ( ; ait != _location._animations.end(); ++ait) {
		// restore the flags if the location has already been visited
		restoreOrSaveZoneFlags(*ait, visited);

		// load the script
		if (!(*ait)->_scriptName.empty()) {
			loadProgram(*ait, (*ait)->_scriptName.c_str());
		}
	}

	debugC(1, kDebugParser, "parseLocation('%s') done", filename);
	return;
}

void Parallaction_br::linkUnlinkedZoneAnimations() {
	ZoneList::iterator zit = _location._zones.begin();
	for ( ; zit != _location._zones.end(); ++zit) {
		if ((*zit)->_flags & kFlagsActive) {
			(*zit)->_linkedAnim = _location.findAnimation((*zit)->_linkedName.c_str());
		}
	}
}

void Parallaction_br::changeCharacter(const char *name) {

	const char *charName = _char.getName();

	// the character is freed when a part is loaded
	if (scumm_stricmp(charName, name) || !_char._ani->gfxobj) {
		freeCharacter();

		debugC(1, kDebugExec, "changeCharacter(%s)", name);

		_char.setName(name);
		_char._ani->gfxobj = _gfx->loadCharacterAnim(name);
		_char._talk = _disk->loadTalk(name);

		// characters without an inventory keep the current one
		Inventory *targetInventory = findInventory(name);
		if (targetInventory) {
			_inventory = targetInventory;
			_inventoryRenderer->setInventory(_inventory);
		}

		_input->setCharacterPointer(name);
	}

	_char._ani->_flags |= kFlagsActive;
}

bool Parallaction_br::counterExists(const Common::String &name) {
	return Table::notFound != _countersNames->lookup(name.c_str());
}

int	Parallaction_br::getCounterValue(const Common::String &name) {
	int index = _countersNames->lookup(name.c_str());
	if (index != Table::notFound) {
		return _counters[index - 1];
	}
	return 0;
}

void Parallaction_br::setCounterValue(const Common::String &name, int value) {
	int index = _countersNames->lookup(name.c_str());
	if (index != Table::notFound) {
		_counters[index - 1] = value;
	}
}

void Parallaction_br::testCounterCondition(const Common::String &name, int op, int value) {
	int index = _countersNames->lookup(name.c_str());
	if (index == Table::notFound) {
		clearLocationFlags(kFlagsTestTrue);
		return;
	}

	int c = _counters[index - 1];

// these definitions must match those in parser_br.cpp
#define CMD_TEST		25
#define CMD_TEST_GT		26
#define CMD_TEST_LT		27

	bool res = false;
	switch (op) {
	case CMD_TEST:
		res = (c == value);
		break;

	case CMD_TEST_GT:
		res = (c > value);
		break;

	case CMD_TEST_LT:
		res = (c < value);
		break;

	default:
		error("unknown operator in testCounterCondition");
	}

	if (res) {
		setLocationFlags(kFlagsTestTrue);
	} else {
		clearLocationFlags(kFlagsTestTrue);
	}
}

void Parallaction_br::updateWalkers() {
	_walker->walk();

	// the Amiga version doesn't add JAnimClear_ to its jobs (0x640)
	if (getPlatform() == Common::kPlatformDOS)
		restartFollowerScript();
}

// Steps a follower stands still before its script starts again, as JAnimClear_
// (ADV.EXE at 0x145e9)
static const int kFollowerIdleSteps = 4;

void Parallaction_br::restartFollowerScript() {
	if (!_follower)
		return;

	const Common::Point pos(_follower->getX(), _follower->getY());
	const int frame = _follower->getF();
	if (pos == _followerPos && frame == _followerFrame &&
			++_followerIdleSteps == kFollowerIdleSteps) {
		_follower->_flags |= kFlagsActing;
		_followerIdleSteps = 0;
	}
	_followerPos = pos;
	_followerFrame = frame;
}

void Parallaction_br::scheduleWalk(int16 x, int16 y, bool fromUser) {
	AnimationPtr a = _char._ani;

	if ((a->_flags & kFlagsRemove) || (a->_flags & kFlagsActive) == 0) {
		return;
	}

	_walker->setCharacterPath(a, x, y);

	if (fromUser && _follower) {
		_walker->setFollowerPath(_follower, x, y);
	} else {
		_walker->stopFollower();
	}

	g_engineFlags |= kEngineWalking;
}

void Parallaction_br::setFollower(const Common::String &name) {
	if (name.empty()) {
		_followerName.clear();
		_follower.reset();
	} else {
		_followerName = name;
		_follower = _location.findAnimation(name.c_str());
	}
}

void Parallaction_br::restoreOrSaveZoneFlags(ZonePtr z, bool restore) {
	if ((z->_locationIndex == INVALID_LOCATION_INDEX) || (z->_index == INVALID_ZONE_INDEX)) {
		return;
	}

	if (restore) {
		z->_flags = _zoneFlags[z->_locationIndex][z->_index];
	} else {
		_zoneFlags[z->_locationIndex][z->_index] = z->_flags;
	}
}

int Parallaction_br::getSfxStatus() {
	if (!_soundManI) {
		return -1;
	}
	return _soundManI->isSfxEnabled() ? 1 : 0;
}

int Parallaction_br::getMusicStatus() {
	if (!_soundManI) {
		return -1;
	}
	return _soundManI->isMusicEnabled() ? 1 : 0;
}

void Parallaction_br::enableSfx(bool enable) {
	if (_soundManI) {
		_soundManI->enableSfx(enable);
	}
}

void Parallaction_br::enableMusic(bool enable) {
	if (_soundManI) {
		_soundManI->enableMusic(enable);
	}
}

} // namespace Parallaction
