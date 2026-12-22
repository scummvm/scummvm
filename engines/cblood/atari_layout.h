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
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <http://www.gnu.org/licenses/>.
 *
 */

#ifndef CBLOOD_ATARI_LAYOUT_H
#define CBLOOD_ATARI_LAYOUT_H

#include "common/scummsys.h"

namespace CBlood {
namespace Atari {

enum BaseAddress {
	kBloodHBase = 0x16000,
	kEthnicolBase = 0x1e084,
	kBloodPBase = 0x363e8,
	kSpeechBase = 0x4b400,
	kBloodMBase = 0x58000,
	kDialogueBase = 0x61400,
	kBackupBase = 0x68000,
	kVisualBase = 0x70000,
	kScreenBase = 0x78000
};

enum StateAddress {
	kRuntime = 0x16ab8,
	kPlanetSeed = 0x1a8ea,
	kPlanetState = 0x1ac36
};

enum CockpitAddress {
	kHandGate = 0x174aa,
	kHandDelayX = 0x174ac,
	kHandReloadX = 0x174ae,
	kHandStepX = 0x174b0,
	kHandDelayY = 0x174b4,
	kHandReloadY = 0x174b6,
	kHandStepY = 0x174b8,
	kFrameWait = 0x174be,
	kDigitGlyphs = 0x17cf0,
	kClockDigits = 0x17d54,
	kCoordinates = 0x17d6a,
	kActiveButtons = 0x17dfa,
	kButtonCovers = 0x17dfe,
	kReturnPatch = 0x17ec0,
	kDisintegrateBase = 0x17f72,
	kDisintegratePhase = 0x17f74,
	kDisintegrateRamp = 0x17f76,
	kShipControls = 0x187ee,
	kLanguageFlags = 0x1d7be
};

enum ScreenAddress {
	kUpcomStrips = 0x17e6e,
	kMapStrips = 0x17e7c,
	kFlightStrips = 0x17e86,
	kCockpitPalette = 0x17fc2,
	kMapPalette = 0x18002,
	kFlightPalette = 0x18042,
	kUpcomPalette = 0x18062,
	kUpcomAlternate = 0x18082,
	kPlanetColors = 0x180a2,
	kEdgeMasks = 0x18154,
	kStripPatterns = 0x18174,
	kMapControls = 0x188b4,
	kSurfacePalettes = 0x1aa32
};

enum ContactAddress {
	kUpcomActions = 0x18846,
	kLandingControls = 0x188a2,
	kMouthPhase = 0x18f41,
	kLastWord = 0x18f7f,
	kSentenceCursor = 0x18fe6,
	kScrollPhase = 0x19008,
	kDictionaryBase = 0x1900a,
	kMarkerShift = 0x19540
};

enum EffectsAddress {
	kTravelRings = 0x19bec,
	kDepthState = 0x19df0,
	kRasterToggle = 0x1a2dc,
	kRasterCountdown = 0x1a2de,
	kRasterStep = 0x1a2e0,
	kRasterOffset = 0x1a2e2,
	kRasterDelays = 0x1a2ee,
	kJumpSequence = 0x1a48a,
	kBlastSequence = 0x1a65a,
	kBlastPattern = 0x1b9a2,
	kBlastFactor = 0x1ba8c,
	kRasterColors = 0x1d242,
	kDepthPoints = 0x1db46
};

enum ScanAddress {
	kScanModeBounds = 0x1b4de,
	kScanExitBounds = 0x1b4e6,
	kScanColorStep = 0x1b830,
	kScanColors = 0x1b832,
	kScanMasks = 0x1b852
};

enum FlightAddress {
	kExposureToggle = 0x17a78,
	kFlightPsg = 0x17a7a,
	kFlightMasks = 0x1c206,
	kFlightState = 0x1c2c0,
	kFlightRecords = 0x1c2fe,
	kCurveSeed = 0x1c6ec,
	kVariations = 0x1c6ee,
	kTerrain = 0x1c72e,
	kCanyonCallback = 0x1c874,
	kPreviousCurve = 0x1c9c6,
	kScenerySpans = 0x1cb52,
	kSceneryThresholds = 0x1ce80
};

namespace Terrain {

enum Address {
	kProgress = kTerrain,
	kRemaining = kTerrain + 22,
	kDriftDelay = kTerrain + 24,
	kDriftDelta = kTerrain + 26,
	kCenter = kTerrain + 28,
	kDriftIndex = kTerrain + 30,
	kDrift = kTerrain + 32,
	kTarget = kTerrain + 64,
	kEntryStep = kTerrain + 66,
	kWidth = kTerrain + 68
};

} // namespace Terrain

enum AudioAddress {
	kInitSequence = 0x171e8,
	kPsgLevels = 0x17658,
	kIdlePsg = 0x1bc20,
	kCrashPsg = 0x1bc44,
	kSpeechSegments = 0x1cf1a,
	kSyllableSegments = 0x1cfaa,
	kCollision = 0x1cfba,
	kSyllableStream = 0x1cfe2,
	kSpeechTimer = 0x1d1ec,
	kMusicSegments = 0x1df3e,
	kMusicStart = 0x1df8e
};

enum PhraseAddress {
	kGalaxyMapActivated = 0x1cfea,
	kDestroyPlanetActivated = 0x1cff2,
	kLandingActivated = 0x1cffa,
	kDisintegrateActivated = 0x1d002,
	kTeleportActivated = 0x1d008,
	kVisionPlanet = 0x1d00e,
	kVisionSpaceActivated = 0x1d016,
	kUpcomActivated = 0x1d01e,
	kVisionOorxx = 0x1d02c,
	kHyperspaceActivated = 0x1d034,
	kHyperspaceArrival = 0x1d184
};

static const uint32 kCurveCallbacks[] = {
	0x1c664, 0x1c676, 0x1c68a, 0x1c6a2, 0x1c6ba,
	0x1c6be, 0x1c6c2, 0x1c6d0, 0x1c6de, 0x1c6e8
};

enum BloodMOffset {
	kHandRest = 0x400,
	kHandLower = 0x500,
	kTextCursor = 0xb50,
	kButtonCover = 0xbc0,
	kMouthFrameA = 0xd00,
	kMouthFrameB = 0xed0,
	kOorxxFrames = 0x10a0,
	kCockpitPatch = 0x1582,
	kBloodMSize = 0x1922
};

enum BloodIOffset {
	kCreatureImage = 0,
	kTitleImage = 32000,
	kCreaturePalette = 64000,
	kTitlePalette = 64032,
	kBloodISize = 64064
};

struct ButtonCover {
	enum Field {
		kDestination = 2,
		kWidth = 4,
		kHeight = 6,
		kSize = 8
	};

	static uint32 address(uint index) {
		return kButtonCovers + index * kSize;
	}
};

} // namespace Atari
} // namespace CBlood

#endif
