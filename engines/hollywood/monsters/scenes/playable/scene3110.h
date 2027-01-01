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

#ifndef HOLLYWOOD_MONSTERS_SCENES_PLAYABLE_SCENE3110_H
#define HOLLYWOOD_MONSTERS_SCENES_PLAYABLE_SCENE3110_H

#include "common/array.h"

#include "hollywood/monsters/graphics.h"
#include "hollywood/monsters/music.h"
#include "hollywood/resource.h"
#include "hollywood/monsters/scenes/presentation_scene.h"

namespace Hollywood {

class HollywoodEngine;

class Scene3110 : public PresentationScene {
public:
	Scene3110(HollywoodEngine *vm);
	~Scene3110() override;

	bool play();

private:
	struct SpriteTrack {
		uint chunkIndex;
		uint descriptorCount;
		const byte *frameMap;
		uint frameMapSize;
		uint firstTick;
		bool holdLastFrame;
	};

	struct MachineRoomState {
		byte fixedOverlayFrame;
		byte leftMemoryActorFrame;
		byte rightMemoryActorFrame;
		byte leftArcFrame;
		byte rightArcFrame;
		byte finalOverlayFrame;
		uint32 fixedOverlayAccumulator;
		uint32 leftMemoryActorAccumulator;
		uint32 rightMemoryActorAccumulator;
		uint32 leftArcAccumulator;
		uint32 rightArcAccumulator;
		uint32 finalOverlayAccumulator;
		uint32 finalCounterAccumulator;
		uint32 paletteBandAccumulator;
		uint32 palettePulseAccumulator;
		uint finalCounter;
		uint paletteBandPhase;
		bool initialGateDirty;
		bool finalOverlayDirty;
	};

	bool loadFramebufferAndPalette(uint framebufferChunk, uint paletteChunk, uint paletteReadSize = kPaletteSize);
	bool prepareScene(uint framebufferChunk, uint paletteChunk, uint paletteReadSize,
		const SpriteTrack *tracks, uint trackCount);
	void runLongBranch();
	void runShortBranch();
	void runExteriorLightningSequence();
	void runExteriorStormReturnSequence();
	bool revealExterior();
	void drawExteriorFrame(byte foregroundFrameIndex, byte bladeFrame);
	void darkenExteriorPaletteRange(const Common::Array<byte> &referencePalette,
		uint firstColor, uint lastColor, byte threshold, bool snapLowComponentsToBlack);
	void runMachineRoomSequence();
	void runMonsterTableSequence(bool lowering);
	void runBlackFlashSequence();
	void runCloseupFlashSequence();
	bool flashLightningPalette(const Common::Array<byte> &brightPalette, uint flashes);
	void initializeMachineRoomState(MachineRoomState &state) const;
	void composeMachineRoomFrame(const MachineRoomState &state, bool finalPhase);
	void restoreOriginalSpriteFrameBackground(const Common::Array<byte> &resource, uint descriptorCount,
		uint descriptorIndex, Graphics::Surface &destination) const;
	void runMachineRoomInitialPhase(MachineRoomState &state);
	void runMachineRoomFinalPhase(MachineRoomState &state);
	void advanceMachineRoomState(MachineRoomState &state, uint32 elapsedMillis, bool finalPhase);
	void advanceInitialMemoryGate(MachineRoomState &state);
	void advanceFinalMemoryOverlay(MachineRoomState &state);
	void advanceLeftMemoryActor(MachineRoomState &state);
	void advanceRightMemoryActor(MachineRoomState &state);
	void advanceLeftElectricalArc(MachineRoomState &state);
	void advanceRightElectricalArc(MachineRoomState &state);
	void advanceMachineRoomPalette(MachineRoomState &state, uint32 elapsedMillis);
	bool runSpriteSequence(const AnimationFrameRange &range, uint16 viewportX,
		const SpriteTrack *tracks, uint trackCount);
	void drawSpriteSequenceFrame(uint tick, const SpriteTrack *tracks, uint trackCount);
	uint frameForTrack(const SpriteTrack &track, uint tick) const;
	void initializeMemoryEffectPalette();
	void applyMemoryPaletteBand(uint tick);
	void processMemoryPalettePulseStep();
	void adjustMemoryPalettePulseRanges(int delta);
	void restoreMemoryPalettePulseRanges();
	uint16 nextMemoryRandom15Bit();
	void playSound(uint slot, uint16 cueId, byte volumePercent, bool loop);
	void stopSound(uint slot);
	void stopSounds();
	void handleAnimationFrameEvent(const AnimationFrameEvent &event, uint frame) override;
	void presentAnimationFrame() override;
	void stopAudio() override;

	Common::Array<byte> _exteriorStormPalette;
	Common::Array<byte> _memoryPulseSavedPalette;
	IndexedSurfaceBuffer _baseFramebuffer;
	Common::Array<byte> _chunks[kResourceChunkCount];
	SoundBank0Player _sound0;
	SoundBank0Player _sound1;
	SoundBank0Player _sound2;
	const SpriteTrack *_spriteSequenceTracks;
	uint _spriteSequenceTrackCount;
	uint16 _spriteSequenceViewportX;
	byte _spriteSequenceTick;
	uint32 _memoryRandomState;
	byte _memoryPulseLevel;
	bool _memoryPulseActive;
};

} // End of namespace Hollywood

#endif // HOLLYWOOD_MONSTERS_SCENES_PLAYABLE_SCENE3110_H
