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

#ifndef MM_MM2_MAPS_EVENT_SCRIPT_H
#define MM_MM2_MAPS_EVENT_SCRIPT_H

#include "common/scummsys.h"
#include "common/str.h"
#include "mm/mm2/maps/character_script.h"
#include "mm/mm2/maps/events.h"
#include "mm/mm2/maps/navigation.h"
#include "mm/mm2/sound_effect.h"

namespace MM {
namespace MM2 {
namespace Maps {

/**
 * How the caller should proceed after an event command or a whole tile event.
 */
enum ScriptStepResult {
	kScriptStepContinue,    ///< Advance to the next opcode, or return to play after a completed tile.
	kScriptStepEnd,         ///< The script reached its end marker.
	kScriptStepStopped,     ///< Stop executing this script without reading another command.
	kScriptStepUnsupported, ///< A command or required engine service is unavailable.
	kScriptStepInvalid,     ///< The command, its operands or the continuation state are invalid.
	kScriptStepWaiting      ///< Keep the continuation until the requested operation completes.
};

/**
 * What runs between keyboard polls while a script waits.
 */
enum PromptInputMode {
	kPromptIndoorAnimation, ///< Continue the indoor scene animation.
	kPromptOutdoorPoll,     ///< Poll outdoors without advancing an indoor scene.
	kPromptAnimationStep    ///< Advance the monster animation between polls.
};

/**
 * Alternates timed waits and keyboard polls for a script delay.
 */
class ScriptDelay {
public:
	/**
	 * Next step in a delay, performed by the view.
	 */
	enum Action {
		kDone, ///< Delay expired or a key interrupted it.
		kPoll, ///< Check for a key without blocking.
		kWait  ///< Wait until dueTick() relative to the start of the delay.
	};

	/**
	 * Create an already completed delay with no pending polls or waits.
	 */
	ScriptDelay() = default;

	/**
	 * Start with a poll and five-tick waits, or a wait and ten-tick intervals.
	 * Expand the script count into alternating steps.
	 */
	ScriptDelay(bool pollFirst, byte count);

	/**
	 * Return the step the caller must perform before advancing the delay.
	 */
	Action action() const { return _action; }

	/**
	 * Complete one step. A key ends the delay only during a poll.
	 */
	void advance(bool gotKey = false);

	/**
	 * Return the cumulative wait deadline in ticks from the start of this delay.
	 */
	uint16 dueTick() const { return _dueTick; }

	/**
	 * Return the interval in game ticks for one wait step.
	 */
	uint16 waitTicks() const { return _waitTicks; }

private:
	Action _action = kDone; ///< Next operation for the caller.
	uint16 _stepsLeft = 0;  ///< Remaining poll and wait steps.
	uint16 _waitTicks = 0;  ///< Timer ticks per wait.
	uint16 _dueTick = 0;    ///< Cumulative deadline relative to the delay start.
};

/**
 * Direct destinations for the Run Service opcode (0x0e), not map tile IDs.
 */
enum ScriptService : byte {
	kServiceNone = 0,              ///< No direct service is pending.
	kServiceInn = 1,               ///< Select a party at the inn.
	kServiceTraining = 2,          ///< Train a party member.
	kServiceTavern = 3,            ///< Visit the tavern.
	kServiceTemple = 4,            ///< Request temple services.
	kServiceGuild = 5,             ///< Use the temple view in guild mode.
	kServiceBlacksmith = 6,        ///< Buy, sell or identify equipment.
	kServiceDetox = 7,             ///< Visit the detox service.
	kServiceArena = 8,             ///< Enter an arena challenge.
	kServiceCircus = 0x64,         ///< Play a circus game.
	kServiceTeleport = 0x7e,       ///< Choose a teleport destination.
	kServiceCaveEncounter = 0x7f,  ///< Prepare a cave battle before starting the encounter.
	kServiceSlide = 0x80,          ///< Take the slide.
	kServiceFirstRack = 0x81,      ///< Take an item from rack zero.
	kServiceSecondRack = 0x82,     ///< Take an item from rack one.
	kServiceLastRack = 0x83,       ///< Take an item from rack two.
	kServiceHoardall = 0xc9,       ///< Visit the item quest giver.
	kServiceSlayer = 0xca,         ///< Visit the monster quest giver.
	kServiceTradeGold = 0xcb,      ///< Trade one member's gold for experience.
	kServiceTradePartyGold = 0xcc, ///< Exchange gold for the party.
	kServiceDonateGems = 0xcd,     ///< Donate the selected member's gems.
	kServiceRaiseMaxHp = 0xce,     ///< Select a member for a maximum hit point increase.
	kServiceWayback = 0xcf,        ///< Visit the time machine.
	kServiceJoke = 0xe2,           ///< Display the cave joke.
	kServiceControlRoom = 0xfd     ///< Enter the Control Room and handle its outcome on return.
};

/**
 * An event command has yielded to Views::TilePrompt. The next instruction
 * is stored in the resident event cursor, not in this request.
 * Run Service (0x0e) copies a direct service operand into overlay. For example,
 * 0xfd opens the Control Room. A library selector loads another script instead.
 * The view returns the result through resumeTilePrompt(), submitTileText()
 * or the matching finish function. A direct service ends the current script.
 */
struct ScriptPrompt {
	/**
	 * Which part of the request the view must satisfy.
	 */
	enum Kind {
		kAnyKey,    ///< Wait for an acknowledgement using mode.
		kYesNo,     ///< Accept Y or N, ignoring case.
		kMember,    ///< Choose an eligible party member by number or cancel with Escape.
		kText,      ///< Edit up to ten bytes in the resident input buffer.
		kDelay,     ///< Run the poll and wait sequence in delay.
		kOverlay,   ///< Dispatch the service named by overlay.
		kEncounter, ///< Wait for the encounter outcome.
		kSound      ///< Play the remaining notes in sound.
	};
	Kind kind = kAnyKey;                           ///< Input or operation needed before resuming.
	ScriptService overlay = kServiceNone;          ///< For kOverlay, a ScriptService operand, not an overlay file index.
	PromptInputMode mode = kPromptIndoorAnimation; ///< Scene to animate while waiting for a key.
	ScriptDelay delay;                             ///< Remaining keyboard polls and waits for kDelay.
	SoundEffectCursor sound;                       ///< Note sequence for kSound.
};

/**
 * Continuation retained while a tile event hands control to a view.
 */
struct TileEventState {
	/**
	 * Where control must return after a view finishes.
	 */
	enum Phase {
		kStart,         ///< No suspended event.
		kMapPrompt,     ///< Resume the current map block.
		kLibraryPrompt, ///< Resume the library block, then reload the map events.
		kTileEncounter  ///< Resolve the encounter check for a tile with no matching entries.
	};
	Phase phase = kStart;   ///< Stage to resume when the prompt completes.
	byte entryTile = 0;     ///< Original position encoded as y * 16 + x.
	byte matchingTiles = 0; ///< Event entries matching the original position.
	ScriptPrompt prompt;    ///< Operation currently blocking script execution.
};

/**
 * Blocking input and sound operations for callers that do not yield to a view.
 */
class ScriptInputServices : public SoundEffectServices {
public:
	/**
	 * Poll once during a script delay. A zero key means no input; false indicates the poll failed.
	 */
	virtual bool pollScriptKeyboard(uint16 &key) = 0;

	/**
	 * Read a response using the prompt's input mode. Return false if the prompt cannot supply a key.
	 */
	virtual bool readPromptInput(PromptInputMode mode, uint16 &key) = 0;

	/**
	 * Read a bounded script answer into the supplied buffer and report its length. Return false if
	 * input cannot be completed.
	 */
	virtual bool readScriptTextLine(byte *buffer, uint maxLength, uint &length) = 0;

	/**
	 * Wait the requested game timer ticks between script operations and report whether the wait completed.
	 */
	virtual bool waitScriptTimerTicks(uint16 ticks) = 0;
};

/**
 * Display, travel and encounter operations supplied by the play session.
 */
class EventScriptServices : public MapTransitionServices {
public:
	/**
	 * Clear the play screen region selected by the script operand.
	 */
	virtual void clearScreenRegion(byte region) = 0;

	/**
	 * Display a centered message and prepare its text window for subsequent input.
	 */
	virtual void drawCenteredMessage(const char *message) = 0;

	/**
	 * Draw the script's framed sign and place the supplied text inside it.
	 */
	virtual void drawFramedMessage(const char *message) = 0;

	/**
	 * Clear the message area from the requested row and write the text at column one.
	 */
	virtual void drawMessageAtRow(byte row, const char *message) = 0;

	/**
	 * Wrap the message in the script box, positioning it vertically from the supplied line count.
	 */
	virtual void drawMessageBox(const char *message, byte lineCount) = 0;

	/**
	 * Draw a location or event label over the current scene.
	 */
	virtual void drawOverlayMessage(const char *message) = 0;

	/**
	 * Draw the separator between the scene and play status area.
	 */
	virtual void drawPlayStatusSeparator() = 0;

	/**
	 * Display the acknowledgement prompt without reading the response.
	 */
	virtual void drawPressSpacePrompt() = 0;

	/**
	 * Draw a terrain resource frame requested by an event and report whether it succeeded.
	 */
	virtual bool drawScriptTerrainImage(byte image, byte frame) = 0;

	/**
	 * Draw the play border junctions used by service screens.
	 */
	virtual void drawServiceJunctions() = 0;

	/**
	 * Provide access to map and library event blocks during script execution.
	 */
	virtual EventBlockServices &eventBlocks() = 0;

	/**
	 * Redraw the regions requested in resident state and report whether all requests were handled.
	 */
	virtual bool redrawScriptRegions(byte *resident, uint size) = 0;

	/**
	 * Dispatch a direct service operand. The default has no service handler.
	 */
	virtual bool runScriptOverlay(byte command) { return false; }

	/**
	 * Direct subsequent script drawing to the visible page.
	 */
	virtual void setDisplayPageZero() = 0;

	/**
	 * Start the encounter prepared by the script and report whether it could be opened.
	 */
	virtual bool startPlayEncounter() = 0;

	/**
	 * Write a space at the current script text cursor and report whether the window accepted it.
	 */
	virtual bool writeScriptTextSpace() = 0;

	/**
	 * Whether to return a pending encounter instead of running it synchronously.
	 */
	virtual bool yieldsEncounters() const { return false; }
};

/**
 * Read a location name without executing the event. Only a centered message followed
 * by the end marker qualifies. Darkness suppresses the name.
 */
bool locationMessage(const byte *events, uint size, const byte *resident, Common::String &message);

/**
 * Advance cursor over count commands, accounting for their operands. Return false on invalid input.
 */
bool skipEventScriptCommands(const byte *script, uint size, uint &cursor, byte count);

/**
 * Execute one command at cursor. Size is the script buffer length in bytes.
 * With pending supplied, an interactive command can return kScriptStepWaiting
 * instead of completing the operation synchronously.
 */
ScriptStepResult executeEventScriptStep(CharacterScriptState &state, const byte *script,
	uint size, uint &cursor, byte *resident = nullptr, uint residentSize = 0,
	EventScriptServices *services = nullptr, ScriptPrompt *pending = nullptr);

/**
 * Skip skipCount scripts from the resident cursor, then run until the script ends, stops or yields.
 */
ScriptStepResult runEventScript(CharacterScriptState &state, const byte *script, uint size,
	byte skipCount, byte *resident, uint residentSize, EventScriptServices &services,
	ScriptPrompt *pending = nullptr);

/**
 * Scan the current tile and facing, then run its script or the encounter check.
 * Callers that pass progress must keep it and the character state alive across waits.
 */
ScriptStepResult processTileEvent(CharacterScriptState &state, const byte *events, uint size,
	byte *resident, uint residentSize, EventScriptServices &services, TileEventState *progress = nullptr);

/**
 * Supply a key to a suspended key, member or yes/no prompt. An unacceptable key leaves it waiting.
 */
ScriptStepResult resumeTilePrompt(TileEventState &progress, uint16 key, CharacterScriptState &state,
	byte *resident, uint residentSize, EventScriptServices &services);

/**
 * Commit length bytes already in the resident input buffer. Empty input waits;
 * more than ten bytes is invalid. Pad shorter answers with spaces before resuming.
 */
ScriptStepResult submitTileText(TileEventState &progress, uint length, CharacterScriptState &state,
	byte *resident, uint residentSize, EventScriptServices &services);

/**
 * Continue at the saved cursor only after the last wait or an interrupting key.
 */
ScriptStepResult finishTileDelay(TileEventState &progress, CharacterScriptState &state,
	byte *resident, uint residentSize, EventScriptServices &services);

/**
 * Resume the suspended script after playback of the requested effect.
 */
ScriptStepResult finishTileSound(TileEventState &progress, CharacterScriptState &state,
	byte *resident, uint residentSize, EventScriptServices &services);

/**
 * Apply an encounter result and distinguish a scripted fight from an unmatched tile check.
 */
ScriptStepResult finishTileEncounter(TileEventState &progress, CharacterScriptState &state,
		byte *resident, uint residentSize, EventScriptServices &services);

/**
 * Finish a direct service, including cave and Control Room visits. Stop the calling script
 * and restore the map event block if the service ran in a library.
 */
ScriptStepResult finishTownVisit(TileEventState &progress, CharacterScriptState &state,
	byte *resident, uint residentSize, EventScriptServices &services);

/**
 * Translate a script variable index into a resident offset and report affected display regions.
 */
uint16 getEventStateOffset(byte index, byte &dirtyFlags);

} // namespace Maps
} // namespace MM2
} // namespace MM

#endif
