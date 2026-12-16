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

#ifndef HOLLYWOOD_RUNAWAY_RUNAWAY1_SCENES_SCENE5060_H
#define HOLLYWOOD_RUNAWAY_RUNAWAY1_SCENES_SCENE5060_H

#include "hollywood/runaway/runaway1/scenes/scene.h"

namespace Hollywood {
namespace Runaway {

class Scene5060 : public RunawayRoomScene {
public:
	Scene5060(RunawayAudio &audio, RunawayInventory &inventory, const RunawayStrings &strings, RunawayGameType game);

private:
	bool loadCustomResources() override;
	bool applyCustomBackgroundPatches() override;
	void applyCustomHotspotState() override;
	float actorHeight() const override;
	bool canWalkDuringSpeech() const override { return _roomAction == 459 && speaker() == 2; }
	ActionResult dispatchCustomSceneAction(uint16 action) override;
	void runCustomEntrySequence() override;
	Common::U32String hotspotName(byte id) const override;
	void resumeAmbientAudio(bool entering) override;
	void advanceCustomGameplayLoop(uint32 delta) override;
	void drawCustomBackgroundComposite(Graphics::ManagedSurface &viewport) override;
	void drawCustomForegroundComposite(Graphics::ManagedSurface &viewport) override;
	void handleAnimationFrameHook() override;
	bool lulaDancing() const;
	void playLulaFootstep(uint frame);

	RunawayAnimation _ambientAnimations[4];
	RunawayAnimation _mariolaAnimation, _lulaAnimation, _basketball;
	Common::Array<byte> _foregroundTree;
	bool _darkGlasses = false;
};

} // End of namespace Runaway
} // End of namespace Hollywood

#endif // HOLLYWOOD_RUNAWAY_RUNAWAY1_SCENES_SCENE5060_H
