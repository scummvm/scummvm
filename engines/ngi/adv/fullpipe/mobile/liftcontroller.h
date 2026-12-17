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

#ifndef NGI_FULLPIPE_LIFTCONTROLLER_H
#define NGI_FULLPIPE_LIFTCONTROLLER_H

#include "common/array.h"

#include "ngi/adv/fullpipe/mobile/fpcontroller.h"

namespace NGI {

class AniObject;

namespace Fullpipe {


/** CLiftController: SC_LIFT, the big view of the lift buttons (CLift::SwitchToBigView) */
class LiftController : public FPController {
public:
	explicit LiftController(int sceneId);

	/** the statics of the buttons go by three (normal, pushed, hilite) from 23070, big view 23040 */
	int getStaticsPushed(int staticsId, bool big) const { return staticsId + 1; }
	int getStaticsNormal(int staticsId, bool big) const;
	int getStaticsHilite(int staticsId, bool big) const { return getStaticsNormal(staticsId, big) + 2; }
	bool isStaticsNormal(int staticsId, bool big) const;
	int countStaticNormal() const;
	/** CLiftController::SortButtons: a big button for every button of the scene (sorted) */
	void sortButtons(const Common::Array<AniObject *> &buttons);

	void onHide() override;
	void onUpdate(uint32 elapsed) override;
	bool onMouseLKeyUp(uint32 id, float x, float y) override;
	int getCursorType(float x, float y) override;
	/** CLiftController::IsNeedReact (153934) */
	bool isNeedReact(float x, float y) override { return false; }
	bool isInventoryRendered() override { return true; }

private:
	struct Button {
		AniObject *big;
		AniObject *small;
	};
	Common::Array<Button> _buttons; // +216: the big button and the button of the scene it belongs to
	AniObject *_selected = nullptr; // +240
	int _time = 0; // +244
};

} // End of namespace Fullpipe

} // End of namespace NGI

#endif // NGI_FULLPIPE_LIFTCONTROLLER_H
