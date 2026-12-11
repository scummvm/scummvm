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

#ifndef NGI_FULLPIPE_SC32CONTROLLER_H
#define NGI_FULLPIPE_SC32CONTROLLER_H

#include "common/ptr.h"

#include "ngi/fullpipe/mobile/fpcontroller.h"
#include "ngi/fullpipe/mobile/highlight.h"

namespace NGI {

/** CSc32Controller (lift, cactus, ladder); sceneHandler32 runs the scene until wired */
class XmlNode;

class Sc32Controller : public FPController {
public:
	/** CSc32Controller::GetSavePath (19049C), GetXmlData (1905DC) and SetXmlData (190404) */
	Common::String getSavePath(bool temp) override;
	void getXmlData(Common::String &text) override;
	void setXmlData(const XmlNode &node) override;
	explicit Sc32Controller(int sceneId);
	~Sc32Controller() override;

	void onSceneInit() override;
	bool controllerRunsSceneLogic() const override { return true; }
	void onShow() override;
	int getCursorType(float x, float y) override;
	void onUpdate(uint32 elapsed) override;
	bool onMouseLKeyDown(uint32 id, float x, float y) override;
	bool onMouseLKeyUp(uint32 id, float x, float y) override;
	void onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) override;
	void updateScroll() override;
	bool canSwipeMan(float x, float y) override;
	void cleanXml() override;

	bool isCactusEnabled() const;
	void onSpin(MessageQueue *queue);
	void onPrepareCactus();
	void tryKubik();
	void onPushButton();
	void onTrySit(MessageQueue *queue);
	void onCloseUpsell() override;
	void doShowHandle();
	void doStartCactus();
	bool onTryStandup();
	void tryLeaveLadder(float x, float y, VisibleObject *hit);

private:
	AniObject *_cactus = nullptr; // +216: ANI_CACTUS
	AniObject *_orange = nullptr; // +220: ANI_TESTO_ORANGE
	AniObject *_blue = nullptr; // +224: ANI_TESTO_BLUE
	AniObject *_green = nullptr; // +228: ANI_TESTO_GREEN
	AniObject *_button = nullptr; // +232: ANI_BUTTON_32
	bool _sitting = false; // +236
	bool _onLadder = false; // +237
	int _cactusCounter = -1; // +240: ms since the cactus was prepared
	bool _cactusStarted = false; // +244
	int _timer = 0; // +248: ms until the cube is tried
	Common::ScopedPtr<Highlight> _highlight; // +252: PIC_KADKA_SEL
};

} // End of namespace NGI

#endif // NGI_FULLPIPE_SC32CONTROLLER_H
