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

#ifndef NGI_FULLPIPE_SC16CONTROLLER_H
#define NGI_FULLPIPE_SC16CONTROLLER_H

#include "common/array.h"
#include "common/ptr.h"

#include "ngi/fullpipe/mobile/fpcontroller.h"
#include "ngi/fullpipe/mobile/highlight.h"

namespace NGI {

/** CSc16Controller (children, mug, bearded man); sceneHandler16 runs the scene until wired */
class Sc16Controller : public FPController {
public:
	explicit Sc16Controller(int sceneId);
	~Sc16Controller() override;

	void onSceneInit() override;
	bool controllerRunsSceneLogic() const override { return true; }
	void onShow() override;
	void onHide() override;
	int getCursorType(float x, float y) override;
	void onUpdate(uint32 elapsed) override;
	void onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) override;

	void doHideWire();
	void doShowWire();
	void doHideMug();
	void doShowMug();
	void doShowMugFull();
	void doHideMan();
	void doShowMan();
	void doSwitchGirl();
	void makeLaughSound();
	void doStartLaugh();
	void doFillMug();
	bool checkMug();
	void doMug();
	void doTryBearded();
	void onMugFall();
	void onMugClick();
	void doNextChild();

private:
	AniObject *_wire = nullptr; // +216: ANI_WIRE16
	AniObject *_mug = nullptr; // +220: ANI_MUG
	AniObject *_jettie = nullptr; // +224: ANI_JETTIE
	AniObject *_boot = nullptr; // +228: ANI_BOOT_16
	int _childTimer = 0; // +232: ms until the next child comes
	AniObject *_boy = nullptr; // +236: the boy that is on the scene
	AniObject *_girl = nullptr; // +240: the girl that is on the scene
	Common::Array<AniObject *> _children; // +244: who comes next
	bool _childrenMode = true; // +256: the bridge is folded: the children come, else the bearded man
	bool _girlLaughs = false; // +257: the girl falls when the hero turns
	int _laughSound = 0; // +260: the sound of the next laugh
	bool _countChildren = true; // +264: the timer for the next child runs
	int _beardedTimer = 0; // +268: ms until the bearded man is tried
	Common::ScopedPtr<Highlight> _highlight; // +272: PIC_MUG_SEL
};

} // End of namespace NGI

#endif // NGI_FULLPIPE_SC16CONTROLLER_H
