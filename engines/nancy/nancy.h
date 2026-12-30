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

#ifndef NANCY_H
#define NANCY_H

#include "common/file.h"
#include "common/hashmap.h"
#include "common/str.h"
#include "common/ptr.h"

#include "engines/engine.h"

#include "nancy/detection.h"
#include "nancy/time.h"
#include "nancy/commontypes.h"
#include "nancy/enginedata.h"

namespace Common {
class RandomSource;
class Serializer;
}

/**
 * This is the namespace of the Nancy engine.
 *
 * Status of this engine:
 * The Vampire Diaries and all Nancy Drew games up to and including
 * Nancy Drew: The Creature of Kapu Cave are fully completable.
 * Every other game is untested but definitely unplayable.
 *
 * The engine has the following major versions:
 * - v1: TVD, Nancy1-9
 * - v2: Nancy10-11 (revamped interface)
 * - v2a: Nancy12 (moved hardcoded dialog logic)
 * - v2b: Nancy13-14 (32bpp graphics, scene include scripts)
 * - v2c: Nancy15 (multiple characters and UI interfaces)
 * - v3: Nancy16-17 (revamped interface)
 * - v3a: Nancy18 (PNG graphics)
 * - v4: Nancy19 and newer (Lua scripting)
 *
 * Games using this engine:
 *	- The Vampire Diaries (1996)
 *	- Almost every mainline Nancy Drew game by HeR Interactive,
 *		beginning with Nancy Drew: Secrets can Kill (1998)
 *		up to and including Nancy Drew: Sea of Darkness (2015)
 */
namespace Nancy {

// Save game version history:
// - 1: Initial version
// - 2: Conditional dialogue and hints moved to nancy.dat
// - 3: Puzzle data stored as lazily initialized PuzzleData objects
// - 4: Journal entries sync their scene ID (Nancy9+)
// - 5: Nancy10 taskbar notification badges persisted
// - 6: Nancy12 timers reworked
// - 7: Nancy10 unnamed notebook task event flags added
// - 8: Nancy12 DrivingPuzzle fuel state persisted
// - 9: RippedLetterPuzzle stores its scene ID and tried flag
// - 10: Nancy14/15 inventory arrays hold 49 items instead of 50
// - 11: Nancy12+ TableData holds 100 single values instead of 30, and
//       the Nancy14/15 player clock only holds the time of the current
//       day, with the day itself stored separately
// - 12: QuizPuzzle slots are keyed by a 32-bit id, and the Nancy15
//       protagonists each carry their own cell phone
// - 13: Nancy17/18 streams keep whether ending them restarts the scene
//       of the stream that began them
static const int kSavegameVersion = 13;

struct CVTX;
struct ENVS;
struct EVNT;
struct INVD;
struct PCUI;
struct VIEW;
struct ScriptBootData;
class CheatSheet;

class ResourceManager;
class IFF;
class InputManager;
class SoundManager;
class GraphicsManager;
class CursorManager;
class NancyConsole;
class DeferredLoader;
class MoviePlayer;

namespace State {
class State;
}

namespace Script {
class OverrideRecord;
}

class NancyEngine : public Engine {
public:
	NancyEngine(GameType type, OSystem *syst, const ADGameDescription *gd);
	~NancyEngine();

	static NancyEngine *create(GameType type, OSystem *syst, const ADGameDescription *gd);

	void errorString(const char *buf_input, char *buf_output, int buf_output_size) override;
	bool hasFeature(EngineFeature f) const override;

	Common::Error loadGameState(int slot) override;
	Common::Error loadGameStream(Common::SeekableReadStream *stream) override;
	Common::Error saveGameStream(Common::WriteStream *stream, bool isAutosave = false) override;
	Common::Error saveGameState(int slot, const Common::String &desc, bool isAutosave = false) override;
	bool canLoadGameStateCurrently(Common::U32String *msg = nullptr) override;
	bool canSaveGameStateCurrently(Common::U32String *msg = nullptr) override;

	void secondChance();

	// The name of the game being saved, which Nancy19 and later hand to the scripts
	const Common::String &getSaveName() const { return _saveName; }

	const char *getCopyrightString() const;
	uint32 getGameFlags() const;
	const char *getGameId() const;
	GameType getGameType() const;
	Common::Language getGameLanguage() const;
	Common::Platform getPlatform() const;

	const StaticData &getStaticData() const;
	const EngineData *getEngineData(const Common::String &name) const;
	const Common::String getEventFlagName(uint flagID) const;

	// The name of an inventory item, from wherever the game keeps it: the inventory
	// data, Nancy17's item table, or Nancy16's list of names next to the event flags
	Common::String getItemName(uint itemID) const;

	// The Vampire Diaries and Nancy1-18: the cheat sheet, an ImGui window that only
	// builds with ImGui have. It opens on a page given as a CheatSheet::Page. While
	// it is open the game stands still, and updateCheatSheet() takes the place of
	// the scene's frame.
	void openCheatSheet(uint page);
	bool isCheatSheetOpen() const;
	void updateCheatSheet();
#ifdef USE_IMGUI
	void drawCheatSheet();
#endif

	// The slot of the saved game with this name, or -1. The autosave doesn't count.
	int findSaveSlot(const Common::String &name) const;
	// The first slot that is neither used nor the autosave, or -1
	int findFreeSaveSlot() const;
	// The names of the saved games are kept once read, as reading one reads the
	// whole saved game. Whatever removes or renames a saved game forgets them.
	void forgetSaveNames() { _hasSaveNames = false; }
	// Saves the game under this name, over the save that has it or in a free slot.
	// Returns false when the game can't be saved now, or no slot is free.
	bool saveGameByName(const Common::String &name);

	// Nancy15+ lets the player alternate between several protagonists, each of whom
	// carries their own copy of the popup UI. Swaps the engine data describing it to
	// the given PCUI character's, and returns whether anything actually changed.
	// Scene::reloadPlayerCharacterUI() rebuilds the widgets themselves.
	bool setPlayerCharacter(uint characterIndex);
	uint getPlayerCharacter() const { return _playerCharacter; }

	// How many characters there are to play, and the name each goes by
	uint getNumPlayerCharacters() const;
	Common::String getPlayerCharacterName(uint characterIndex) const;

	// The character a new game starts with. Nancy17 names them, the earlier games
	// start with the first one.
	uint getStartPlayerCharacter() const;

	// Adds the texts of a text file to the autotext
	void addAutotext(const Common::Path &name);

	// A character's "design" is the look their UI wears; it names the CIF tree
	// everything is loaded from. Nancy's can be changed on the Design Select
	// screen, and defaults to the character's PCUI entry.
	Common::String getPlayerCharacterDesign(uint characterIndex) const;
	void setPlayerCharacterDesign(uint characterIndex, const Common::String &designName);

	// Whether setPlayerCharacter() would actually have to load anything
	bool playerCharacterNeedsReload(uint characterIndex) const;

	void setState(NancyState::NancyState state, NancyState::NancyState overridePrevious = NancyState::kNone);
	NancyState::NancyState getState() { return _gameFlow.curState; }
	NancyState::NancyState getPreviousState() const { return _gameFlow.prevState; }
	void setToPreviousState();

	void setMouseEnabled(bool enabled);

	void addDeferredLoader(Common::SharedPtr<DeferredLoader> &loaderPtr);

	// The first few games used 1/2 for false/true in
	// inventory, logic conditions, and event flags
	const byte _true;
	const byte _false;

	// Managers
	ResourceManager *_resource;
	GraphicsManager *_graphics;
	CursorManager *_cursor;
	InputManager *_input;
	SoundManager *_sound;

	Common::RandomSource *_randomSource;

	// All loaded movies, for MoviePlayer::findLoadedMovie().
	Common::Array<MoviePlayer *> _loadedMovies;

	// Used to check whether we need to show the SaveDialog
	bool _hasJustSaved;

	// Nancy22: the records that took a name with SetMessagingName. Each name
	// goes to one record at a time; records without one go by the
	// "messagingName" a script stored in them.
	typedef Common::HashMap<Common::String, Script::OverrideRecord *, Common::IgnoreCase_Hash, Common::IgnoreCase_EqualTo> MessagingNameMap;
	MessagingNameMap _messagingNames;

	// Nancy21: what the scripts keep apart from the saved games, packed the way
	// Save:Data packs it. Resorting to Danger keeps its profiles there, in a
	// file of its own.
	Common::HashMap<Common::String, Common::Array<byte> > _scriptAttic;
	bool _isScriptAtticLoaded = false;

	// Lights, Camera, Curses: the profile being played, which is a saved game
	// named after the player. What follows outlasts the game a new profile, or
	// loading another one, takes down.
	struct ProfileState {
		Common::String current;		// the saved game of the profile; empty for none
		Common::String newProfile;	// saved once the new game for it has started
		bool isNewProfileGame = false;
		// The profile popup comes back up once the next scene runs, with a value
		// of 0 when the arcade mode got loaded
		bool hasPendingPopup = false;
		bool isPopupForArcade = false;
		// The saved values every profile shares, packed as Save:Data packs them
		Common::HashMap<Common::String, Common::Array<byte>, Common::IgnoreCase_Hash, Common::IgnoreCase_EqualTo> sharedValues;
	};

	ProfileState _profile;

protected:
	Common::Error run() override;
	void pauseEngineIntern(bool pause) override;

private:
	struct GameFlow {
		NancyState::NancyState curState = NancyState::kNone;
		NancyState::NancyState prevState = NancyState::kNone;
		NancyState::NancyState nextState = NancyState::kNone;
		bool changingState = true;
	};

	void bootGameEngine();
#ifdef ENABLE_NANCY_V4
	void bootScriptedGameEngine();	// Nancy19+
	void bootScriptedGameData(ScriptBootData *boot, EVNT *flags, INVD *inventory, ENVS *environments, PCUI *players, VIEW *viewport, CVTX *autotext, CVTX *convo);
#endif
#ifdef ENABLE_NANCY_V5
	void bootNancy26Data(ScriptBootData *boot, EVNT *flags, INVD *inventory, ENVS *environments, VIEW *viewport, CVTX *autotext);	// Nancy26+
#endif

	State::State *getStateObject(NancyState::NancyState state) const;
	void destroyState(NancyState::NancyState state) const;

	void preloadCals();
	void readDatFile();
	// Nancy12 onwards no longer ship their static data in nancy.dat; the values
	// the engine still needs are provided here instead (see also the EVNT chunk).
	void populateStaticData();

	Common::Error synchronize(Common::Serializer &serializer);

	StaticData _staticData;
	Common::HashMap<Common::String, EngineData *> _engineData;

	// Nancy15+ active player character, the CIF tree their UI came from, and
	// each character's chosen design (empty = their PCUI default)
	uint _playerCharacter = 0;
	Common::String _playerCharacterTree;
	Common::String _playerCharacterDesigns[kMaxPlayerCharacters];

	Common::String _saveName;

	// The names of the saved games by their slots
	const Common::HashMap<int, Common::String> &getSaveNames() const;
	mutable Common::HashMap<int, Common::String> _saveNames;
	mutable bool _hasSaveNames = false;

#ifdef USE_IMGUI
	CheatSheet *_cheatSheet = nullptr;
	PauseToken _cheatSheetPause;
	bool _wasCursorShown = false;	// before the sheet hid it
#endif

	const byte _datFileMajorVersion;
	const byte _datFileMinorVersion;

	GameFlow _gameFlow;

	const ADGameDescription *_gameDescription;
	const GameType _gameType;

	Common::Array<Common::WeakPtr<DeferredLoader>> _deferredLoaderObjects;
};

extern NancyEngine *g_nancy;
#define GetEngineData(s) (const s*)g_nancy->getEngineData(#s);

} // End of namespace Nancy

#endif // NANCY_H
