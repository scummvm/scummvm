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

#ifndef NGI_FULLPIPE_SC34CONTROLLER_H
#define NGI_FULLPIPE_SC34CONTROLLER_H

#include "common/ptr.h"

#include "ngi/fullpipe/mobile/fpcontroller.h"
#include "ngi/fullpipe/floaters.h"

namespace NGI {

/** CSc34Controller (cactus, vent, board, lift); sceneHandler34 runs the scene until wired */
class XmlNode;

class Sc34Controller : public FPController {
public:
	/** CSc34Controller::GetSavePath (1925E0), GetXmlData (192720) and SetXmlData (192578) */
	Common::String getSavePath(bool temp) override;
	void getXmlData(Common::String &text) override;
	void setXmlData(const XmlNode &node) override;
	explicit Sc34Controller(int sceneId);
	~Sc34Controller() override;

	void cleanXml() override;
	bool canSwipeMan(float x, float y) override;
	bool controllerRunsSceneLogic() const override { return true; }
	void onShow() override;
	void onHide() override;
	int getCursorType(float x, float y) override;
	void onUpdate(uint32 elapsed) override;
	bool onMouseLKeyDown(uint32 id, float x, float y) override;
	bool onMouseLKeyUp(uint32 id, float x, float y) override;
	void onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) override;
	void updateScroll() override;

	void doShowBox();
	void doHideStool();
	void onShowVent();
	void startFly();
	void checkBoard();
	bool onCactusMouseDown(float x, float y);
	void onUnclimb();
	void onStandBoard();
	void onLeaveBoard();
	void onClimb();
	void doShowStool();
	void onTestVent();
	bool onMouseDown(float x, float y);
	bool onBoardMouseDown(float x, float y);

private:
	AniObject *_cactus = nullptr; // +216: ANI_CACTUS_34
	AniObject *_vent = nullptr; // +220: ANI_VENT_34
	AniObject *_hatch = nullptr; // +224: ANI_LUK_34
	AniObject *_boot = nullptr; // +228: ANI_BOOT_34
	AniObject *_stool = nullptr; // +232: ANI_STOOL_34
	bool _climbed = false; // +236: the hero stands on the stool and the box
	bool _onBoard = false; // +237: the hero stands on the board
	bool _onCactus = false; // +238: the hero is on the cactus
	int _flyTimer = 0; // +240: ms until the next fly
	Common::ScopedPtr<FlyPack> _flyPack; // +244
	float _savedX = 0.0f; // +248: the hot spot when the hero climbed down
	float _savedY = 0.0f; // +252
};

} // End of namespace NGI

#endif // NGI_FULLPIPE_SC34CONTROLLER_H
