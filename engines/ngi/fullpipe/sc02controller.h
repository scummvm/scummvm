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

#ifndef NGI_FULLPIPE_SC02CONTROLLER_H
#define NGI_FULLPIPE_SC02CONTROLLER_H

#include "common/ptr.h"
#include "common/str.h"

#include "ngi/fullpipe/floaters.h"
#include "ngi/fullpipe/fpcontroller.h"

namespace NGI {

/**
 * Android: CSc02Controller. The tutorials, the camera margins, the constructor, CleanXml, IsInventoryEnabled and the helpers are active; OnShow beyond the
 * margins and the tutorial, OnUpdate, OnMessage and the touch are ported but wait for controllerRunsSceneLogic() (the scene runs with sceneHandler02 of
 * scene02.cpp until D02).
 */
class Sc02Controller : public FPController {
public:
	explicit Sc02Controller(int sceneId);
	void cleanXml() override;
	void onShow() override;
	void onHide() override;
	int getCursorType(float x, float y) override;
	void onUpdate(uint32 elapsed) override;
	void onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) override;
	bool onMouseLKeyUp(uint32 id, float x, float y) override;
	void onKeyUp(uint32 key) override;
	bool isInventoryEnabled() override;
	void checkTutorial() override;

	/** CSc02Controller::OnHideLadder (162EA8) for MSG_SC2_HIDELADDER: ladder hidden, hero z 25 */
	void onHideLadder();
	/** CSc02Controller::OnShowLadder (162ECC) for MSG_SC2_SHOWLADDER */
	void onShowLadder();
	/** CSc02Controller::OnClickLadder (163168) for MSG_SC2_LADDERCLICK: lower pipe interaction */
	void onClickLadder();

private:
	/** +216: the next tutorial of the scene, TUTORIAL_DO_EGG after OnShow and CleanXml */
	Common::String _tutorial;
	/** +220: ANI_DADAYASHIK of the scene */
	AniObject *_guvTheDrawer = nullptr;
	/** +224: the flies that come out of the box */
	Common::ScopedPtr<FlyPack> _flyPack;
	/** +228: the box is open (a fly may come out) */
	bool _boxOpen = false;
	/** +232: the time in ms until the next fly comes or goes */
	int _boxDelay = 0;
	/** +236: the egg interaction INT_418 was started and has not ended (MSG_SC2_END_INTER) */
	bool _eggInteracting = false;
};


} // End of namespace NGI

#endif // NGI_FULLPIPE_SC02CONTROLLER_H
