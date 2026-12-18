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

#include "common/debug.h"
#include "common/system.h"

#include "ngi/ngi.h"
#include "ngi/adv/mdream/dispatch_if.h"
#include "ngi/adv/mdream/mdream.h"
#include "ngi/adv/mdream/runtime.h"

namespace NGI {

namespace Mdream {

namespace {

// the margins of the camera: the hero from the edge, the look ahead
const int kCameraMargin = 80;
const int kCameraReach = 540;
const int kCameraLead = 50;

// the point the boy walks to at the stick (dword_4514C0, dword_4514C4)
const int kStickWalkX = 50;
const int kStickWalkY = 370;

// AniObject_getCurrSize (414190) and AniObject_getPivotXY (4141F0)
Common::Point currentSize(AniObject *ani) {
	if (ani->currMovement()) {
		const Dims size = ani->currMovement()->getPhaseSize(-1);

		return Common::Point(size.x, size.y);
	}

	if (ani->currStatics()) {
		const Dims size = ani->currStatics()->getDimensions();

		return Common::Point(size.x, size.y);
	}

	return Common::Point(0, 0);
}

Common::Point pivotOffset(AniObject *ani) {
	if (ani->currMovement())
		return ani->currMovement()->getCurrDynamicPhaseXY();

	if (ani->currStatics())
		return ani->currStatics()->getSomeXY();

	return Common::Point(0, 0);
}

// hero_isFacingRight (41C150)
bool facesRight(AniObject *hero) {
	if (hero->_id == 163)
		return true;

	Movement *mov = hero->currMovement();

	if (!mov)
		return false;

	switch (mov->_id) {
	case 78:
	case 92:
	case 130:
	case 187:
		return true;

	case 82:
	case 93:
	case 131:
	case 293:
		return false;

	default:
		break;
	}

	if (mov->_currMovement)
		return !mov->_flipFlag;

	return mov->_flipFlag;
}

// AniObject_getPixelAtPos (414250): the color of the picture of the object at the point
bool aniPixelAtPos(AniObject *ani, int x, int y, int16 *color) {
	Movement *mov = ani->currMovement();
	Texture *texture;
	bool mirrored;
	int left;
	int top;
	Common::Point offset;

	if (mov) {
		Phase *phase = mov->getPhase(mov->_curFrame);

		if (!phase)
			return false;

		texture = phase->getTexture();
		mirrored = mov->_currMovement != nullptr;
		left = mov->pivotX();
		top = mov->pivotY();
		offset = mov->getCurrDynamicPhaseXY();
	} else if (ani->currStatics()) {
		Statics *statics = ani->currStatics();

		texture = statics->getTexture();
		mirrored = (statics->_id & 0x4000) != 0;
		left = ani->pivotX();
		top = ani->pivotY();
		offset = statics->getSomeXY();
	} else {
		// crash guard: the exe reads the statics without a test
		return false;
	}

	int px = offset.x - left + x;
	const int py = offset.y - top + y;

	if (mirrored)
		px = texture->getDimensions().x - px;

	const int savedX = texture->_x;
	const int savedY = texture->_y;

	texture->_x = 0;
	texture->_y = 0;

	bool result = false;

	if (pictureHit(texture, px, py)) {
		*color = static_cast<int16>(texture->getColor(px, py));
		result = true;
	}

	texture->_x = savedX;
	texture->_y = savedY;

	return result;
}

} // End of anonymous namespace

// sub_40E020: the first object that can be clicked and has a pixel at the point, else the picture
int sceneObjectAt(NGI::Scene *scene, int x, int y) {
	for (int i = scene->_renderableAnis.size() - 1; i >= 0; i--) {
		AniObject *ani = scene->_renderableAnis[i];
		int16 color;

		if ((ani->_flags & 4) && aniPixelAtPos(ani, x, y, &color))
			return ani->_id;
	}

	if (!scene->_pictureObjects.empty())
		return scene->_pictureObjects[0]->_picture->getColor(x, y);

	return 0;
}

// hero_isFacingRight (41C150)
bool Runtime::heroFacesRight() {
	// crash guard: the exe reads g_hero without a test
	if (!_dispatcher._hero)
		return false;

	return facesRight(_dispatcher._hero);
}

// camera_computeScroll (41C2C0): the camera looks at the hero and at the objects that follow
int Runtime::computeScroll(int scroll) {
	AniObject *hero = _dispatcher._hero;
	const Common::Rect &view = _vm->_sceneRect;

	// crash guard: the exe reads g_hero without a test
	if (!hero)
		return scroll - scroll % _vm->_scrollSpeed;

	const int viewLeft = scroll + view.left;
	const int viewRight = scroll + view.right;
	const int heroLeft = hero->pivotX() - pivotOffset(hero).x;
	const int heroRight = heroLeft + currentSize(hero).x;
	int result = scroll;

	for (Common::List<AniObject *>::const_iterator it = _dispatcher._followList.begin(); it != _dispatcher._followList.end(); ++it) {
		AniObject *ani = *it;

		if (!(ani->_flags & 4))
			continue;

		int left;
		int width;

		if (ani->currMovement()) {
			left = ani->pivotX() - ani->currMovement()->getCurrDynamicPhaseXY().x;
			width = ani->currMovement()->getPhaseSize(-1).x;
		} else if (ani->currStatics()) {
			left = ani->pivotX() - ani->currStatics()->getSomeXY().x;
			width = ani->currStatics()->getDimensions().x;
		} else {
			// crash guard: the exe reads the statics without a test
			continue;
		}

		const int right = left + width;

		if (left < viewLeft && view.right - kCameraMargin > heroRight && heroRight - left < kCameraReach) {
			if (!facesRight(hero))
				result += left - viewLeft - kCameraLead;
		}

		if (right > viewRight && view.left + kCameraMargin < heroLeft && right - heroLeft < kCameraReach) {
			if (facesRight(hero))
				result += right - viewRight + kCameraLead;
		}
	}

	return result - result % _vm->_scrollSpeed;
}

// hero_makeWalkQueue (41CAB0): the queue that takes the hero to the point, none when it may not go
MessageQueue *Runtime::makeWalkQueue(int x, int y) {
	Dispatcher &d = _dispatcher;
	AniObject *hero = d._hero;

	// crash guard: the exe reads g_hero without a test
	if (!hero)
		return nullptr;

	if (d._walkLimited && x > 2550)
		x = 2550;

	const int heroX = hero->pivotX();
	const uint16 state = d._heroStateId;

	if (!d._walkLeftAllowed && x < heroX) {
		if (hero->_id != 163 || (hero->_flags & 1))
			return nullptr;

		MessageQueue *queue = newQueue(555);

		queue->addCommandToEnd(newCommand(163, 1, 187, 0, 0, 0, 1, 0, 0, 0));

		return queue;
	}

	if (!d._walkRightAllowed && heroX < x)
		return nullptr;

	if (state == 71) {
		if (hero->_flags & 8) {
			const int mirror = aniGetMirrorMovementId(hero, heroX >= x ? 130 : 127);

			return aniGetLinkedMovements(hero, x, y, mirror, mirror, state ^ 0x4000);
		}

		if (heroX <= x)
			return aniGetLinkedMovements(hero, x, y, 0x82, 0x82, state);

		return aniGetLinkedMovements(hero, x, y, 0x7F, 0x7F, state);
	}

	if (state == 318)
		return aniGetLinkedMovements(hero, x, y, d._heroGoId, d._heroStopId, 318);

	AniObject *opponent = d._opponentObject;

	if (!opponent || state != 31 || ((heroX >= x || opponent->pivotX() >= heroX) && (heroX <= x || opponent->pivotX() <= heroX))) {
		MessageQueue *queue;

		if (x >= heroX) {
			const int go = aniGetMirrorMovementId(hero, d._heroGoId);
			const int stop = aniGetMirrorMovementId(hero, d._heroStopId);

			queue = aniGetLinkedMovements(hero, x, y, go, stop, state ^ 0x4000);
		} else {
			queue = aniGetLinkedMovements(hero, x, y, d._heroGoId, d._heroStopId, state);
		}

		if (state == 276 && queue)
			queue->addCommandToEnd(newCommand(2, 18, x >= heroX ? 446 : 445, 0, 0, 0, 1, 0, 0, 0));

		return queue;
	}

	// the hero stands between the opponent and the point: a step back first
	Movement *mov = hero->currMovement();

	if (heroX < x) {
		if (mov) {
			const int id = mov->_id;
			const bool ready = id > 0x56 ? (id == 89 || id == 92 || id == 424) : (id == 86 || id == 69);

			if (ready)
				return aniGetLinkedMovements(hero, x, y, 0x5C, 0x5C, state);
		}

		aniMoveToStaticChain(hero, state);

		return aniGetLinkedMovements(hero, x, y, 0x5C, 0x5C, state);
	}

	if (mov) {
		const int id = mov->_id;
		const bool ready = id > 0x58 ? (id == 91 || id == 93 || id == 425) : (id == 88 || id == 72);

		if (ready)
			return aniGetLinkedMovements(hero, x, y, 0x5D, 0x5D, state ^ 0x4000);
	}

	aniMoveToStaticChain(hero, state ^ 0x4000);

	return aniGetLinkedMovements(hero, x, y, 0x5D, 0x5D, state ^ 0x4000);
}

// forest_clickStick (41CF70): the boy walks to the stick of the cottage
bool Runtime::clickStick() {
	Dispatcher &d = _dispatcher;

	// sub_40DDF0: the build of 1999 leaves the walk to MSG_ENTER_COTTAGE
	if (czechRules()) {
		if (!d._stageWolfStarted || d._chapter == 255 || d._cottageEnterWatch || d._stickWalkStarted)
			return false;

		dispatch(newMessage(0, 700), true);

		if (d._heroStateId == 31) {
			dispatch(newMessage(0, 3444), true);
		} else {
			// crash guard: the exe reads g_hero without a test
			MessageQueue *queue = d._hero ? aniMoveToStatic(d._hero, 31) : nullptr;

			if (queue)
				queue->addCommandToEnd(Dispatcher::newCommand(0, kCmdMessage, 3444));

			d._inputEnabled = 0;
		}

		return true;
	}

	if (!d._stageWolfStarted || d._chapter == 255 || d._heroStateId == 276 || d._cottageEnterWatch || d._stickWalkStarted)
		return false;

	dispatch(newMessage(0, 700), true);
	d._cottageEnterWatch = 1;

	if (d._heroStateId != 31)
		dispatch(newMessage(2, 2003), true);

	dispatch(newMessage(2, 1003, kStickWalkX - _vm->_sceneRect.left, kStickWalkY, 17), true);
	d._stickWalkStarted = 1;

	return true;
}

// the debug channel shows where a goat can be clicked: the headless runs use it
void Runtime::goatPlanTick() {
	if (!_dispatcher._goatsClickable || !debugChannelSet(3, kDebugEvents) || _frameCounter % 6)
		return;

	static const int kGoats[7] = { 340, 356, 353, 357, 358, 359, 360 };
	NGI::Scene *scene = _vm->_currentScene;

	for (uint i = 0; i < ARRAYSIZE(kGoats); i++) {
		AniObject *ani = sceneAniObject(scene, kGoats[i]);

		if (!ani || !(ani->_flags & 4))
			continue;

		int sumX = 0;
		int sumY = 0;
		int hits = 0;

		for (int y = 0; y < kScreenHeight; y += 6) {
			for (int x = 0; x < kScreenWidth; x += 6) {
				int16 color;

				if (aniPixelAtPos(ani, x, y, &color)) {
					sumX += x;
					sumY += y;
					hits++;
				}
			}
		}

		if (hits > 8)
			debug("GOAT at %u: %d %d %d", g_system->getMillis(), kGoats[i], sumX / hits, sumY / hits);
	}

}

// game_onClick (41D160): a click goes to the object under it, to the scene picture or to a spot
bool Runtime::onClick(const Common::Point &pos) {
	Dispatcher &d = _dispatcher;
	NGI::Scene *scene = _vm->_currentScene;
	bool handled = false;

	for (int i = scene->_renderableAnis.size() - 1; i >= 0 && !handled; i--) {
		AniObject *ani = scene->_renderableAnis[i];
		int16 color;

		if ((ani->_flags & 4) && aniPixelAtPos(ani, pos.x, pos.y, &color)) {
			handled = true;
			dispatch(newMessage(ani->_id, 2002, 0, 0, static_cast<uint16>(color)), true);
		}
	}

	if (!handled && !scene->_pictureObjects.empty()) {
		const uint16 color = scene->_pictureObjects[0]->_picture->getColor(pos.x, pos.y);

		if (color) {
			handled = true;
			dispatch(newMessage(color, 2002, 0, 0, color), true);
		}
	}

	if (!handled && d._chapter == 188 && d._hero) {
		const int heroX = d._hero->pivotX();

		if (pos.x < heroX)
			dispatch(newMessage(2, 1018), true);
		else if (pos.x > heroX)
			dispatch(newMessage(2, 1019), true);

		handled = true;
	}

	if (!handled) {
		if (scene->_sceneId == 288 && d._rectCottageDoor.contains(pos)) {
			handled = true;
			dispatch(newMessage(2, 2900), true);
		}

		if (!handled && scene->_sceneId == 1 && Common::Rect(211, 230, 269, 352).contains(pos))
			return clickStick();
	}

	return handled;
}

// mushroom_findNeighbour (41B470): the last mushroom that lies on the side of the hero
AniObject *Runtime::findNeighbourMushroom(int dir) {
	Dispatcher &d = _dispatcher;
	AniObject *found = nullptr;

	for (int i = 0; i < 4; i++) {
		AniObject *ani = sceneAniObject(_vm->_currentScene, Dispatcher::kMushroomIds[i]);

		if (!ani || !(ani->_flags & 4))
			continue;

		Movement *mov = ani->currMovement();

		if (mov && mov->_id != 466 && mov->_id != 469)
			continue;

		// crash guard: the exe reads g_hero without a test
		if (!d._hero)
			continue;

		if (dir == -1) {
			if (d._hero->pivotX() > ani->pivotX())
				found = ani;
		} else if (dir == 1 && d._hero->pivotX() < ani->pivotX()) {
			found = ani;
		}
	}

	return found;
}

// stone_startFall (41C010): the stone falls to the left or to the right
void Runtime::startStoneFall(int dir) {
	NGI::Scene *scene = _vm->_currentScene;
	AniObject *stone = sceneAniObject(scene, 426);
	MessageQueue *queue = nullptr;
	MessageQueue *source = nullptr;

	_dispatcher._stoneDirection = dir;

	if (dir == -1)
		source = sceneQueue(scene, 586);
	else if (dir == 1)
		source = sceneQueue(scene, 587);

	if (source)
		queue = copyQueue(source, 0);

	// crash guard: the exe reads the stone and the first command without a test
	if (!queue || !stone)
		return;

	Command *first = queue->getCommandByIndex(0);

	if (first) {
		first->_x = stone->pivotX();
		first->_y = stone->pivotY();
	}

	aniGotoMovementEnd(stone);
	aniSetQueue(stone, queue);
}

// goat_makeSpeechQueue (41C710): a copy of the speech queue with a message at its end
MessageQueue *Runtime::makeGoatSpeechQueue(int goatId) {
	int queueId = 0;

	switch (goatId) {
	case 340:
	case 356:
	case 357:
	case 358:
		queueId = _vm->_rnd.getRandomNumber(32767) % 2 == 0 ? 374 : 373;
		break;

	case 353:
	case 359:
	case 360:
		queueId = _vm->_rnd.getRandomNumber(32767) % 2 == 0 ? 372 : 371;
		break;

	default:
		break;
	}

	if (!queueId)
		return nullptr;

	MessageQueue *source = sceneQueue(_vm->_currentScene, queueId);

	// crash guard: the exe copies the queue without a test
	if (!source)
		return nullptr;

	MessageQueue *queue = copyQueue(source, 0);

	switch (goatId) {
	case 340:
		queue->addCommandToEnd(newCommand(0, 17, 1070, 0, 0, 1, 0, 0, 0, 0));
		break;

	case 353:
		queue->addCommandToEnd(newCommand(0, 17, 1070, 0, 0, 3, 0, 0, 0, 0));
		break;

	case 356:
		queue->addCommandToEnd(newCommand(0, 17, 1070, 0, 0, 2, 0, 0, 0, 0));
		break;

	case 357:
		queue->addCommandToEnd(newCommand(0, 17, 1070, 0, 0, 4, 0, 0, 0, 0));
		break;

	case 358:
		queue->addCommandToEnd(newCommand(0, 17, 1072, 0, 0, 0, 0, 0, 0, 0));
		break;

	case 359:
		queue->addCommandToEnd(newCommand(0, 17, 1073, 0, 0, 0, 0, 0, 0, 0));
		break;

	case 360:
		queue->addCommandToEnd(newCommand(0, 17, 1071, 0, 0, 0, 0, 0, 0, 0));
		break;

	default:
		break;
	}

	return queue;
}

} // End of namespace Mdream

} // End of namespace NGI
