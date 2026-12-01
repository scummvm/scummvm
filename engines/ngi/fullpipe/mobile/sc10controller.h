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

#ifndef NGI_FULLPIPE_SC10CONTROLLER_H
#define NGI_FULLPIPE_SC10CONTROLLER_H

#include "common/ptr.h"

#include "ngi/fullpipe/mobile/fpcontroller.h"
#include "ngi/fullpipe/mobile/highlight.h"

namespace NGI {

class PictureObject;

/** CSc10Controller (lift, gum of the blower); sceneHandler10 runs the scene until wired */
class Sc10Controller : public FPController {
public:
	explicit Sc10Controller(int sceneId);
	~Sc10Controller() override;

	void onSceneInit() override;
	bool controllerRunsSceneLogic() const override { return true; }
	void onShow() override;
	int getCursorType(float x, float y) override;
	bool onMouseLKeyDown(uint32 id, float x, float y) override;
	bool onMouseLKeyUp(uint32 id, float x, float y) override;
	void onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) override;
	void onUpdate(uint32 elapsed) override;
	void onRender(Common::Point scroll) override;

	bool canTakeGum();
	void doHideGum();
	void doShowGum();
	void doTakeGum();
	void onClickGum();

private:
	bool _gumEnabled = true; // +215: the gum is there until it is taken
	AniObject *_gum = nullptr; // +216: ANI_GUM
	AniObject *_pack = nullptr; // +220: ANI_PACHKA
	AniObject *_pack2 = nullptr; // +224: ANI_PACHKA2
	AniObject *_blower = nullptr; // +228: ANI_NADUVATEL
	PictureObject *_ladder = nullptr; // +232: PIC_SC10_LADDER
	Common::ScopedPtr<Highlight> _highlight; // +236: PIC_GUM_SEL
};

} // End of namespace NGI

#endif // NGI_FULLPIPE_SC10CONTROLLER_H
