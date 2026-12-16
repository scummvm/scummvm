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

#ifndef HOLLYWOOD_RUNAWAY_RUNAWAY1_SCENES_SCENE8220_H
#define HOLLYWOOD_RUNAWAY_RUNAWAY1_SCENES_SCENE8220_H

#include "hollywood/runaway/runaway1/scenes/oscar.h"
#include "hollywood/runaway/runaway1/scenes/scene.h"

namespace Hollywood {
namespace Runaway {

class Scene8220 : public RunawayRoomScene {
public:
	Scene8220(RunawayAudio &audio, RunawayInventory &inventory, const RunawayStrings &strings, RunawayGameType game);

private:
	enum ArrivalPhase { kNoArrival, kWaitingForCar, kWatchingCar, kTurningToCar, kCommentingOnCar };

	bool loadCustomResources() override;
	void applyCustomHotspotState() override;
	void prepareCustomGameplayLoop() override;
	void runCustomEntrySequence() override;
	void resumeAmbientAudio(bool entering) override;
	void advanceCustomGameplayLoop(uint32 delta) override;
	bool updateCustomSequence() override;
	void drawCustomBackgroundComposite(Graphics::ManagedSurface &viewport) override;
	bool drawCustomComposite(Graphics::ManagedSurface &viewport) override;
	bool shouldDrawActor() const override;
	float actorHeight() const override;
	void setupActorDepth(RunawayActor::RenderParams &params) const override;
	void findWalkPath(Common::Point target) override;
	bool adjustCustomWalkTargetToFloorMask(Common::Point &target) const override;
	ActionResult dispatchCustomSceneAction(uint16 action) override;
	void finishCustomFilm() override;

	void enterFromHotel();
	void updateCarArrival();
	void leaveStreet(uint16 destination, bool advanceResearch);

	OscarAnimation _oscar;
	RunawayAnimation _oscarAnimation, _brianAnimation, _carAnimation;
	bool _oscarTalking = false, _waitingForOscar = false;
	bool _departing = false, _farewell = false;
	ArrivalPhase _arrivalPhase = kNoArrival;
	uint32 _carTick = 0, _brianTick = 0;
	uint _carFrame = 0, _brianStep = 0;
};

} // End of namespace Runaway
} // End of namespace Hollywood

#endif // HOLLYWOOD_RUNAWAY_RUNAWAY1_SCENES_SCENE8220_H
