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
class BitmapFont;
class Command;
class GameVar;
class MessageQueue;

/**
 * Android: CSc03Controller (the egg eater: the eggs that it swallowed, the coin, the hint over the scene). Every method is ported; the constructor, CleanXml,
 * CheckTutorial, the touch blocks of the tutorials, the camera margins and the objects that OnShow finds are active, the rest only runs when
 * controllerRunsSceneLogic() is true (the sceneHandler03 code of the Windows engine does it until then).
 */
class Sc03Controller : public FPController {
public:
	explicit Sc03Controller(int sceneId);

	void cleanXml() override;
	void checkTutorial() override;
	void onSceneInit() override;
	void onShow() override;
	void onUpdate(uint32 elapsed) override;
	void onRender(Common::Point scroll) override;
	void onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) override;
	int getCursorType(float x, float y) override;
	bool isInventoryEnabled() override;
	bool onMouseLKeyDown(uint32 id, float x, float y) override;
	bool onMouseLKeyUp(uint32 id, float x, float y) override;

	void onUTrubaClick();
	/** The first of the swallowed eggs (the id of its item), 0 when there is none */
	int getFirstEaten() const;
	/** The second egg becomes the first */
	int removeFirstEaten();
	void prepareReleaseEgg();
	void doTestFat(MessageQueue *queue);
	void updateBehavior();
	void resetEggs();
	void doTakeEgg(MessageQueue *queue);
	void onTakeCoin();
	void addLastEaten(const Common::String &item);
	void onInvDrop(const Common::String &item);

private:
	/** +216: the next tutorial of the scene, "UNDEF" when there is none */
	Common::String _tutorial;
	/** +220: ANI_SC4_BOOT of the scene (found by OnShow) */
	AniObject *_boot = nullptr;
	/** +224: ANI_EGGEATER of the scene (found by OnShow) */
	AniObject *_eggeater = nullptr;
	/** +228, +232, +236: states "Яйцо1" .. "Яйцо3": item id of the swallowed egg, 0 for none */
	GameVar *_egg1 = nullptr;
	GameVar *_egg2 = nullptr;
	GameVar *_egg3 = nullptr;
	/** +240: task_dlg_19.fnt (OnSceneInit) */
	const BitmapFont *_font = nullptr;
	/** +244: the time the hint over the scene is shown, -1 for none */
	int _hintTime = -1;
	/** +248: the text of the hint */
	Common::String _hintText;

	/** the part of OnMouseLKeyDown and OnMouseLKeyUp that the tutorials decide */
	bool tutorialBlocksTouch() const;
	/** The egg boot of the inventory is there, or an egg was swallowed */
	bool hasEggBootOrEaten() const;
	/** CStateManager::GetObjStatePtr("Проглоченные яйца") and GetLogicStatePtr of the three eggs */
	void findEggStates();
};

} // End of namespace NGI

#endif // NGI_FULLPIPE_SC03CONTROLLER_H
