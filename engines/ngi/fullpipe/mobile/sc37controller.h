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

#ifndef NGI_FULLPIPE_SC37CONTROLLER_H
#define NGI_FULLPIPE_SC37CONTROLLER_H

#include "common/array.h"

#include "ngi/fullpipe/mobile/fpcontroller.h"

namespace NGI {

/** _SC37_GUARD (60 bytes): a guard, where the hero passes it, the rings that it turns */
struct Sc37Guard {
	AniObject *ani = nullptr; // +0
	int low = 0; // +4: the hero passes it going right
	int high = 0; // +8: and going left
	int ringCount = 0; // +12
	int rings[10] = {}; // +16: the copies of ANI_RING
	bool toggle = false; // +56
};

/** CSc37Controller (guards and rings); sceneHandler37 runs the scene until wired */
class Sc37Controller : public FPController {
public:
	explicit Sc37Controller(int sceneId);
	~Sc37Controller() override;

	bool controllerRunsSceneLogic() const override { return true; }
	void onShow() override;
	int getCursorType(float x, float y) override;
	void onUpdate(uint32 elapsed) override;
	void onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) override;
	void updateScroll() override;

	void checkRings();
	void clickGuard(int index);
	void testGuards();

private:
	AniObject *_plusMinus1 = nullptr; // +216: ANI_PLUSMINUS (copy 4)
	AniObject *_plusMinus2 = nullptr; // +220: ANI_PLUSMINUS (copy 5)
	AniObject *_plusMinus3 = nullptr; // +224: ANI_PLUSMINUS (copy 6)
	bool _ringsOpen = false; // +228: all the rings are open
	Common::Array<Sc37Guard> _guards; // +232
	int _lastHeroX = -1; // +244
	int _soundPending = 0; // +248: the sound of the rings after the pull
};

} // End of namespace NGI

#endif // NGI_FULLPIPE_SC37CONTROLLER_H
