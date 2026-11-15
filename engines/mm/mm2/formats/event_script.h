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
 */

#ifndef MM_MM2_FORMATS_EVENT_SCRIPT_H
#define MM_MM2_FORMATS_EVENT_SCRIPT_H

#include "mm/mm2/formats/character_script.h"
#include "mm/mm2/formats/sound_effect.h"
#include "mm/mm2/formats/world.h"

namespace MM {
namespace MM2 {
namespace Formats {

enum ScriptStepResult {
	kScriptStepContinue,
	kScriptStepEnd,
	kScriptStepStopped,
	kScriptStepUnsupported,
	kScriptStepInvalid
};

enum PromptInputMode {
	kPromptIndoorAnimation,
	kPromptOutdoorPoll,
	kPromptAnimationStep
};

class EventScriptServices : public DirtyRegionServices, public SoundEffectServices, public MapTransitionServices {
public:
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
	virtual bool readPromptInput(PromptInputMode mode, uint16 &key) = 0;
	virtual bool waitScriptTimerTicks(uint16 ticks) = 0;
	virtual bool pollScriptKeyboard(uint16 &key) = 0;
	virtual bool writeScriptTextSpace() = 0;
	virtual bool readScriptTextLine(byte *buffer, uint maxLength, uint &length) = 0;
	virtual bool drawScriptTerrainImage(byte image, byte frame) = 0;
	virtual EventBlockServices &eventBlocks() = 0;
	virtual bool startPlayEncounter() = 0;
	virtual bool runScriptOverlay(byte command) { return false; }
};

bool skipEventScriptCommands(const byte *script, uint size, uint &cursor, byte count);
ScriptStepResult executeEventScriptStep(CharacterScriptState &state, const byte *script,
	uint size, uint &cursor, byte *resident = nullptr, uint residentSize = 0,
	EventScriptServices *services = nullptr);
ScriptStepResult runEventScript(CharacterScriptState &state, const byte *script, uint size,
	byte skipCount, byte *resident, uint residentSize, EventScriptServices &services);
ScriptStepResult processTileEvent(CharacterScriptState &state, const byte *events, uint size,
	byte *resident, uint residentSize, EventScriptServices &services);
uint16 getEventStateOffset(byte index, byte &dirtyFlags);

} // namespace Formats
} // namespace MM2
} // namespace MM

#endif
