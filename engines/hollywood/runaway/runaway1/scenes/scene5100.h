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

#ifndef HOLLYWOOD_RUNAWAY_RUNAWAY1_SCENES_SCENE5100_H
#define HOLLYWOOD_RUNAWAY_RUNAWAY1_SCENES_SCENE5100_H

#include "hollywood/runaway/runaway1/scenes/scene.h"

namespace Hollywood {
namespace Runaway {

class Scene5100 : public RunawayRoomScene {
public:
	Scene5100(RunawayAudio &audio, RunawayInventory &inventory, const RunawayStrings &strings, RunawayGameType game);
	void setCameraX(int x) override;
	byte actionCursor(byte id) const override;
	const Common::U32String &subtitle() const override;
	byte subtitleColor() const override;

private:
	bool usesAlternateActor() const override { return false; }
	const char *actionCaptionVariant(byte id, bool look, byte item) const override;
	bool loadCustomResources() override;
	bool adjustCustomWalkTargetToFloorMask(Common::Point &target) const override;
	byte actorWalkZone() const;
	float actorHeight() const override;
	int sceneViewportYOffset() const override;
	void setupActorDepth(RunawayActor::RenderParams &params) const override;
	ActionResult dispatchCustomSceneAction(uint16 action) override;
	void runCustomEntrySequence() override;
	Common::U32String hotspotName(byte id) const override;
	bool applyCustomBackgroundPatches() override;
	void applyCustomHotspotState() override;
	void walkHangar(Common::Point target, byte facing);
	bool prepareSpeech(byte person) override;
	uint studFrame() const;
	void updateStud(uint32 delta);
	void playStudSound(uint step);
	void chooseCanThrow();
	void startHangarSpeech(uint16 cue, byte variation);
	void showHangarSpeechLine(byte color);
	void handleAnimationFrameHook() override;
	void drawRoomComposite(Graphics::ManagedSurface &viewport);
	void drawRoomAnimation(Graphics::ManagedSurface &viewport) override;
	void advanceCustomGameplayLoop(uint32 delta) override;
	bool shouldFollowCamera() const override {
		return !(_roomAction == 468 && drawingRoomAnimation()) && RunawayRoomScene::shouldFollowCamera();
	}
	const RunawayHotspot *hotspot(byte id) const override;
	void drawCustomBackgroundComposite(Graphics::ManagedSurface &viewport) override;
	void drawCustomForegroundComposite(Graphics::ManagedSurface &viewport) override;
	// Stud's scripted gestures and flying cans are in front of Brian.
	bool roomAnimationInForeground() const override { return true; }
	void stopAmbientSpeech() override;

	RunawayAnimation _beerAnimation, _footrestAnimation, _canAnimation;
	RunawayAnimation _studAnimation, _drowsyStudAnimation, _lulaAnimation;
	Common::Array<RunawayHotspot> _hotspots;
	RunawaySpeech _hangarSpeech;
	SceneSpeechCue _hangarCue;
	byte _hangarLine = 0;
	uint _studStep = 0, _studElapsed = 0;
	uint _panElapsed = 0;
	byte _studState = 0xff;
	bool _waitForStudSway = false;
	bool _jarConversation = false;
	byte _hangarShot = 0xff, _hangarShotCount = 0, _hangarShotFrame = 88;
	uint _hangarShotElapsed = 0;
	bool _hangarThrowing = false;
	bool _hangarIntroduction = false;
	uint32 _hangarRadioStart = 0;
};

} // End of namespace Runaway
} // End of namespace Hollywood

#endif // HOLLYWOOD_RUNAWAY_RUNAWAY1_SCENES_SCENE5100_H
