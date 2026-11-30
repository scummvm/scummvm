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

#ifndef TOPGUN_GAMES_TAMA_TAMA7TH_H
#define TOPGUN_GAMES_TAMA_TAMA7TH_H

#include "common/formats/winexe_pe.h"
#include "common/scummsys.h"
#include "common/str.h"

#include "topgun/plugin.h"

namespace Topgun {

enum {
	kTama7thMaxArguments = 6,
	kTama7thStringTitle = 0x2010,
	kTama7thMaxTitleLength = 255,
	kTama7thMessageZoomed = 1,
	kTama7thMaxIdleCallbacks = 2,
	kTama7thMidiChannelCount = 16,
	kTama7thMidiVoiceCount = 24,
	kTama7thMidiLastChannel = 15,
	kTama7thMidiDrumChannel = 9,
	kTama7thMidiRemappedDrumChannel = 15,
	kTama7thMidiDefaultFirstChannel = 0,
	kTama7thMidiDefaultLastChannel = 4,
	kTama7thMidiMaxProgramDistance = 140,
	kTama7thMidiMaxData = 0x7F,
	kTama7thMidiDefaultNote = 60,
	kTama7thMidiNoteOff = 0x80,
	kTama7thMidiNoteOn = 0x90,
	kTama7thMidiControlChange = 0xB0,
	kTama7thMidiProgramChange = 0xC0,
	kTama7thMidiPitchBend = 0xE0,
	kTama7thMidiPitchBendCenter = 0x2000,
	kTama7thMidiPitchBendLowBits = 0x7F,
	kTama7thMidiPitchBendHighBits = 0x3F80,
	kTama7thMidiPitchBendResult = 10,
	kTama7thFullVolume = 0xFFFF,
	kTama7thMaxVolumeLevel = 31,
	kTama7thVolumeIncrements = 32,
	kTama7thVolumeLevelShift = 11
};

class Tama7thPlugin;

typedef void (Tama7thPlugin::*TamaIdleCallback)();

struct TamaMidiVoice {
	bool active = false;
	uint32 channel = 0;
	uint32 program = 0;
	uint32 note = 0;
	uint32 startTime = 0;
	uint32 duration = 0;
};

struct Tama7thContext {
	bool initialized = false;
	bool selfLoaded = false;

	uint32 midiDrumChannel = 0;
	uint32 midiFirstChannel = 0;
	uint32 midiLastChannel = 0;
	uint32 midiChannelTable[kTama7thMidiChannelCount] = {};
	bool midiActive = false;
	TamaMidiVoice midiVoices[kTama7thMidiVoiceCount];

	TamaIdleCallback idleCallbacks[kTama7thMaxIdleCallbacks] = {};
	uint32 idleCallbackCount = 0;

	bool windowAttached = false;
	int32 activeScriptId = 0;
	bool sizeMismatch = false;
	uint32 canvasWidth = 0;
	uint32 canvasHeight = 0;
	uint32 maxViewportWidth = 0;
	uint32 maxViewportHeight = 0;
	bool lastZoomed = false;
	uint32 dialogLanguage = 0;
};

class Tama7thPlugin : public Plugin32 {
public:
	Tama7thPlugin(PluginServices32 *host, const Common::String &fileName);
	~Tama7thPlugin() override;

	bool init() override;
	void free() override;
	int findFunction(const Common::String &name) const override;
	int32 callFunction(int function, const int32 *arguments, uint32 count) override;
	void tick() override;
	int32 hostWindowCallback(uint32 message, uint32 wParam, uint32 lParam) override;

private:
	PluginServices32 *_host;
	Common::String _fileName;
	Common::PEResources _resources;
	Tama7thContext *_context = nullptr;

	// Lifecycle
	bool createContext();
	bool initializeContext();
	void freeContext();
	void shutdownContext();
	void makePersistent();
	void addOrReleaseSelfReference(bool add);

	// Idle callbacks
	bool registerIdleCallback(TamaIdleCallback callback);
	void unregisterIdleCallback(TamaIdleCallback callback);

	// MIDI player
	bool midiInit();
	void midiShutdown();
	void buildMidiChannelAssignmentTable();
	int32 midiPlayController(int32 channel, int32 controller, int32 value);
	int32 midiPlayNote(int32 channel, int32 program, int32 note, int32 velocity, uint32 duration);
	void allocateMidiChannelForProgram(uint32 channel, uint32 program);
	bool midiChannelHasNoProgramConflict(uint32 channel, uint32 program) const;
	void playMidiNoteOn(uint32 channel, uint32 program, uint32 note, uint32 velocity, uint32 duration);
	uint32 allocateMidiVoiceSlot();
	void stopMidiVoiceAtSlot(uint32 slot);
	void refreshMidiActiveFlag();
	int32 midiPlayPitchBend(int32 channel, int32 bend);
	int32 midiPlaySetChannels(uint32 first, uint32 last);
	int32 midiStopNote(int32 channel, int32 note);
	int findMidiVoiceSlotByChannelAndNote(uint32 channel, uint32 note) const;
	int32 midiStopAll();
	void midiVoiceExpiryIdleTick();

	// Volume
	int32 volumeSetWaveVolume(int32 level);
	int32 volumeGetWaveVolume();
	int32 volumeGetWaveIncrements() const;
	int32 volumeSetMidiVolume(int32 level);
	int32 volumeGetMidiVolume();
	int32 volumeGetMidiIncrements() const;

	// Window
	bool attachToParentWindow();
	void detachFromParentWindow();
	int32 windowShow(uint32 normalWidth, uint32 normalHeight, uint32 maxWidth, uint32 maxHeight, int32 script);
	int32 windowShowFullScreen(int32 script);
	void windowEnterFullScreen(int32 script);
	void computeAspectConstrainedWindowSize(uint32 &width, uint32 &height) const;
	void saveOrRestoreWindowPlacement(uint32 width, uint32 height);
	void windowSetupNormalViewport();
	void windowSetupStretchedViewport();
	int32 windowClose();
	int32 windowFlashTitleBar() const;
	int32 windowGenerateMouseMove();
	int32 windowRestore() const;
	int32 windowSetName(int32 name);
};

} // End of namespace Topgun

#endif // TOPGUN_GAMES_TAMA_TAMA7TH_H
