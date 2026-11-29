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

#ifndef HOLLYWOOD_RUNAWAY_SCENE8370_H
#define HOLLYWOOD_RUNAWAY_SCENE8370_H

#include "hollywood/runaway/scene6370.h"

namespace Hollywood {
namespace Runaway {

class Scene8370 : public Scene6370 {
public:
	Scene8370(RunawayAudio &audio, RunawayInventory &inventory, const RunawayStrings &strings, RunawayGameType game);

private:
	bool loadCustomResources() override;
	bool applyCustomBackgroundPatches() override;
	void applyCustomHotspotState() override;
	void prepareCustomGameplayLoop() override;
	void runCustomEntrySequence() override;
	void resumeAmbientAudio(bool entering) override;
	void advanceCustomGameplayLoop(uint32 delta) override;
	void updateSatelliteDish();
	void drawCustomBackgroundComposite(Graphics::ManagedSurface &viewport) override;
	float actorHeight() const override;
	int sceneViewportYOffset() const override;
	bool shouldFollowCamera() const override { return !_lookingUp && Scene6370::shouldFollowCamera(); }
	bool canWalkDuringSpeech() const override { return _sushiGreeting; }
	void setupActorDepth(RunawayActor::RenderParams &params) const override;
	void findWalkPath(Common::Point target) override;
	bool adjustCustomWalkTargetToFloorMask(Common::Point &target) const override;
	ActionResult dispatchCustomSceneAction(uint16 action) override;
	void handleAnimationFrameHook() override;
	bool updateCustomSequence() override;

	RunawayAnimation _sushi, _fire, _dish;
	uint32 _dishTick = 0;
	byte _dishFrame = 0, _dishTarget = 0;
	bool _dishMoving = false;
	uint32 _sushiTick = 0, _heatUntil = 0;
	uint _sushiStep = 70;
	byte _sushiState = 1;
	bool _sushiGreeting = false, _sushiCalling = false;
	bool _lookingUp = false;
	uint16 _upstairsScene = 8380;
};

} // End of namespace Runaway
} // End of namespace Hollywood

#endif // HOLLYWOOD_RUNAWAY_SCENE8370_H
