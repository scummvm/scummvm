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

#ifndef NGI_FULLPIPE_SC03CONTROLLER_H
#define NGI_FULLPIPE_SC03CONTROLLER_H

#include "ngi/fullpipe/fpcontroller.h"

namespace NGI {

class AniObject;

/** Android: CSc03Controller. Only the parts that are ported: OnShow (the camera margins), OnRender (the hint over the scene) and the tutorials */
class Sc03Controller : public FPController {
public:
	explicit Sc03Controller(int sceneId) : FPController(sceneId), _tutorial("TUTORIAL_MAKE_TASK_BOOT") {}

	void onShow() override;
	void onRender(Common::Point scroll) override;
	bool isInventoryEnabled() override;
	bool onMouseLKeyDown(uint32 id, float x, float y) override;
	bool onMouseLKeyUp(uint32 id, float x, float y) override;
	void checkTutorial() override;

private:
	/** +216: the next tutorial of the scene, "UNDEF" when there is none */
	Common::String _tutorial;
	/** +220: ANI_SC3_BOOT of the scene (found by OnShow) */
	AniObject *_boot = nullptr;

	/** the part of OnMouseLKeyDown and OnMouseLKeyUp that the tutorials decide */
	bool tutorialBlocksTouch() const;
	/** The egg boot of the inventory is there, or an egg was swallowed */
	bool hasEggBootOrEaten() const;
};

} // End of namespace NGI

#endif // NGI_FULLPIPE_SC03CONTROLLER_H
