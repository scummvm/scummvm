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

#ifndef HOLLYWOOD_RUNAWAY_RUNAWAY1_SCENES_SCENE7020_H
#define HOLLYWOOD_RUNAWAY_RUNAWAY1_SCENES_SCENE7020_H

#include "hollywood/runaway/runaway1/scenes/scene.h"

namespace Hollywood {
namespace Runaway {

class Scene7020 : public RunawayRoomScene {
public:
	Scene7020(RunawayAudio &audio, RunawayInventory &inventory, const RunawayStrings &strings, RunawayGameType game);
	RunawayVerb alternateVerb(byte id) const override { return id == 5 || id == 7 ? kVerbWalk : kVerbLook; }

private:
	struct RouteStep {
		int16 x, y;
		int8 level; // -1 walks; otherwise enter this level at the given position.
		byte facing;
	};
	enum GinaPose { kMoving, kSettling, kResting, kTurning, kSittingUp, kTalking, kLyingDown };

	bool loadCustomResources() override;
	bool applyCustomBackgroundPatches() override;
	void applyCustomHotspotState() override;
	void prepareCustomGameplayLoop() override;
	void resumeAmbientAudio(bool entering) override;
	void advanceCustomGameplayLoop(uint32 delta) override;
	void runCustomEntrySequence() override;
	void finishCustomFilm() override;
	void drawCustomBackgroundComposite(Graphics::ManagedSurface &viewport) override;
	void drawCustomForegroundComposite(Graphics::ManagedSurface &viewport) override;
	ActionResult dispatchCustomSceneAction(uint16 action) override;
	void handleAnimationFrameHook() override;
	float actorHeight() const override;
	void findWalkPath(Common::Point target) override;
	void setupActorDepth(RunawayActor::RenderParams &params) const override;
	int sceneViewportYOffset() const override { return _hopi.villageLevel == 4 ? 0 : 200; }
	bool shouldPlayGameplayClickPath() const override { return _hopi.villageLevel == 0; }
	bool adjustCustomWalkTargetToFloorMask(Common::Point &target) const override;
	void startRoute(const RouteStep *route, uint count, uint16 completion = 0);
	void advanceRoute();
	void enterLevel(byte level, Common::Point position, byte facing);
	void returnToGround();
	void updateGina();
	void startSplintAnimation();

	RunawayAnimation _gina, _ginaArrival, _rope;
	GinaPose _ginaPose = kResting;
	byte _ginaFrame = 67, _arrivalStage = 0;
	uint32 _ginaTick = 0;
	const RouteStep *_route = nullptr;
	uint _routeIndex = 0, _routeCount = 0;
	uint16 _routeCompletion = 0;
};

} // End of namespace Runaway
} // End of namespace Hollywood

#endif // HOLLYWOOD_RUNAWAY_RUNAWAY1_SCENES_SCENE7020_H
