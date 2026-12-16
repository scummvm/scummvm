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

#ifndef HOLLYWOOD_RUNAWAY_RUNAWAY1_SCENES_SCENE4030_H
#define HOLLYWOOD_RUNAWAY_RUNAWAY1_SCENES_SCENE4030_H

#include "hollywood/runaway/runaway1/scenes/scene.h"

namespace Hollywood {
namespace Runaway {

class Scene4030 : public RunawayRoomScene {
public:
	Scene4030(RunawayAudio &audio, RunawayInventory &inventory, const RunawayStrings &strings, RunawayGameType game);
	void setCameraX(int x) override;
	void update(uint32 now, int scrollDirection, bool inventoryOpen) override;
	bool busy() const override { return _discoveringKeyhole || _showKeyhole || RunawayRoomScene::busy(); }

private:
	bool usesAlternateActor() const override { return _game == kRunawayMuseumDemo; }
	bool loadCustomResources() override;
	bool applyCustomBackgroundPatches() override;
	void applyCustomHotspotState() override;
	void runCustomEntrySequence() override;
	bool drawCustomComposite(Graphics::ManagedSurface &viewport) override;
	void drawCustomForegroundComposite(Graphics::ManagedSurface &viewport) override;
	ActionResult dispatchCustomSceneAction(uint16 action) override;
	void finishCustomAnimation(uint16 action) override;
	void handleAnimationFrameHook() override;
	float actorHeight() const override;
	int sceneViewportYOffset() const override;
	Common::U32String hotspotName(byte id) const override;
	int8 customizeSceneActionApproach(byte id, bool use, byte item, int8 approach) const override;

	RunawayAnimation _safeAnimation;
	Graphics::ManagedSurface _keyhole;
	bool _discoveringKeyhole = false;
	bool _showKeyhole = false;
};

} // End of namespace Runaway
} // End of namespace Hollywood

#endif // HOLLYWOOD_RUNAWAY_RUNAWAY1_SCENES_SCENE4030_H
