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
 */

#ifndef MM_MM2_MAPS_EVENT_SCRIPT_H
#define MM_MM2_MAPS_EVENT_SCRIPT_H

#include "common/scummsys.h"
#include "mm/mm2/maps/character_script.h"
#include "mm/mm2/maps/events.h"
#include "mm/mm2/maps/navigation.h"
#include "mm/mm2/sound_effect.h"

namespace MM {
namespace MM2 {
namespace Maps {

enum ScriptStepResult {
	kScriptStepContinue,
	kScriptStepEnd,
	kScriptStepStopped,
	kScriptStepUnsupported,
	kScriptStepInvalid,
	kScriptStepWaiting
};

enum PromptInputMode {
	kPromptIndoorAnimation,
	kPromptOutdoorPoll,
	kPromptAnimationStep
};

class ScriptDelay {
public:
	enum Action { kDone, kPoll, kWait };
	ScriptDelay() = default;
	ScriptDelay(bool pollFirst, byte count);
	Action action() const { return _action; }
	uint16 waitTicks() const { return _waitTicks; }
	uint16 dueTick() const { return _dueTick; }
	void advance(bool gotKey = false);

private:
	Action _action = kDone;
	uint16 _stepsLeft = 0;
	uint16 _waitTicks = 0;
	uint16 _dueTick = 0;
};

struct ScriptPrompt {
	enum Kind { kAnyKey, kYesNo, kMember, kText, kDelay, kOverlay, kEncounter, kSound };
	Kind kind = kAnyKey;
	byte overlay = 0;
	PromptInputMode mode = kPromptIndoorAnimation;
	ScriptDelay delay;
	SoundEffectCursor sound;
};

struct TileEventState {
	enum Phase { kStart, kMapPrompt, kLibraryPrompt, kTileEncounter };
	Phase phase = kStart;
	byte entryTile = 0;
	byte matchingTiles = 0;
	ScriptPrompt prompt;
};

class ScriptInputServices : public SoundEffectServices {
public:
	virtual bool readPromptInput(PromptInputMode mode, uint16 &key) = 0;
	virtual bool waitScriptTimerTicks(uint16 ticks) = 0;
	virtual bool pollScriptKeyboard(uint16 &key) = 0;
	virtual bool readScriptTextLine(byte *buffer, uint maxLength, uint &length) = 0;
};

class EventScriptServices : public MapTransitionServices {
public:
	virtual bool redrawScriptRegions(byte *resident, uint size) = 0;
	virtual void setDisplayPageZero() = 0;
	virtual void drawCenteredMessage(const char *message) = 0;
	virtual void drawMessageAtRow(byte row, const char *message) = 0;
	virtual void drawServiceJunctions() = 0;
	virtual void clearScreenRegion(byte region) = 0;
	virtual void drawOverlayMessage(const char *message) = 0;
	virtual void drawMessageBox(const char *message, byte lineCount) = 0;
	virtual void drawFramedMessage(const char *message) = 0;
	virtual void drawPressSpacePrompt() = 0;
	virtual void drawPlayStatusSeparator() = 0;
	virtual bool writeScriptTextSpace() = 0;
	virtual bool drawScriptTerrainImage(byte image, byte frame) = 0;
	virtual EventBlockServices &eventBlocks() = 0;
	virtual bool yieldsEncounters() const { return false; }
	virtual bool startPlayEncounter() = 0;
	virtual bool runScriptOverlay(byte command) { return false; }
};

bool skipEventScriptCommands(const byte *script, uint size, uint &cursor, byte count);

ScriptStepResult executeEventScriptStep(CharacterScriptState &state, const byte *script,
	uint size, uint &cursor, byte *resident = nullptr, uint residentSize = 0,
	EventScriptServices *services = nullptr, ScriptPrompt *pending = nullptr);

ScriptStepResult runEventScript(CharacterScriptState &state, const byte *script, uint size,
	byte skipCount, byte *resident, uint residentSize, EventScriptServices &services,
	ScriptPrompt *pending = nullptr);

ScriptStepResult processTileEvent(CharacterScriptState &state, const byte *events, uint size,
	byte *resident, uint residentSize, EventScriptServices &services, TileEventState *progress = nullptr);

ScriptStepResult resumeTilePrompt(TileEventState &progress, uint16 key, CharacterScriptState &state,
	byte *resident, uint residentSize, EventScriptServices &services);

ScriptStepResult submitTileText(TileEventState &progress, uint length, CharacterScriptState &state,
	byte *resident, uint residentSize, EventScriptServices &services);

ScriptStepResult finishTileDelay(TileEventState &progress, CharacterScriptState &state,
	byte *resident, uint residentSize, EventScriptServices &services);
ScriptStepResult finishTileSound(TileEventState &progress, CharacterScriptState &state,
	byte *resident, uint residentSize, EventScriptServices &services);

ScriptStepResult finishTileEncounter(TileEventState &progress, CharacterScriptState &state,
		byte *resident, uint residentSize, EventScriptServices &services);
ScriptStepResult finishTownVisit(TileEventState &progress, CharacterScriptState &state,
	byte *resident, uint residentSize, EventScriptServices &services);

uint16 getEventStateOffset(byte index, byte &dirtyFlags);

} // namespace Maps
} // namespace MM2
} // namespace MM

#endif
