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

#include "common/util.h"

#include "ngi/ngi.h"
#include "ngi/aw/lostpilots/framework.h"
#include "ngi/aw/vladimir/pecheneg.h"
#include "ngi/aw/vladimir/framework.h"

// The level geometry of the Pechenegs: platform rows and spans of the scenes 403 to 410

namespace NGI {

namespace Vladimir {

using namespace Lostpilots;

// the ends of a span that are the bounds of the scene (+852, +856)
static const int kSceneLeft = -0x7FFFFFF0;
static const int kSceneRight = 0x7FFFFFF0;

// One check of a row chain: if the span of the enemy or hero overlaps (from, to) the place is set;
// the checks of a row go in order and the first that hits ends the chain
struct SpanStep {
	int _scene;
	int _row;	// 1..4: the row of the platform flags (Terassa2 .. VozvVerh)
	int _from;
	int _to;
	int _place;	// kPlaceLeft, kPlaceRight or kPlaceCenter
};

// The five rows (y of the feet) of a scene
struct RowLevels {
	int _scene;
	int _y[5];
};

static const RowLevels kRowLevels[] = {
	{ 403, { 770, 600, 410, 680, 510 } },
	{ 404, { 780, 590, 430, 675, 510 } },
	{ 405, { 780, 595, 420, 680, 510 } },
	{ 406, { 780, 590, 410, 680, 495 } },
	{ 407, { 780, 600, 420, 700, 510 } },
	{ 408, { 780, 600, 420, 690, 510 } },
	{ 409, { 755, 590, 415, 680, 500 } },
	{ 410, { 780, 590, 415, 680, 495 } },
};

// CAbstractPecheneg_analyzeLevel (40D990): the checks of the enemy
static const SpanStep kEnemySteps[] = {
	{ 403, 1, kSceneLeft, 655, kPlaceLeft },
	{ 403, 1, 815, kSceneRight, kPlaceRight },
	{ 403, 2, kSceneLeft, 390, kPlaceLeft },
	{ 403, 2, 540, kSceneRight, kPlaceRight },
	{ 403, 3, 460, 499, kPlaceLeft },
	{ 403, 3, 822, 859, kPlaceRight },
	{ 403, 4, 347, 387, kPlaceLeft },
	{ 403, 4, 599, 639, kPlaceRight },
	{ 404, 1, kSceneLeft, 500, kPlaceLeft },
	{ 404, 1, 630, kSceneRight, kPlaceRight },
	{ 404, 2, kSceneLeft, 370, kPlaceLeft },
	{ 404, 2, 524, 655, kPlaceCenter },
	{ 404, 2, 800, kSceneRight, kPlaceRight },
	{ 404, 3, 445, 475, kPlaceLeft },
	{ 404, 3, 680, 710, kPlaceRight },
	{ 404, 4, 345, 375, kPlaceLeft },
	{ 404, 4, 780, 810, kPlaceRight },
	{ 405, 1, kSceneLeft, 330, kPlaceLeft },
	{ 405, 1, 439, 700, kPlaceCenter },
	{ 405, 1, 830, kSceneRight, kPlaceRight },
	{ 405, 2, kSceneLeft, 480, kPlaceLeft },
	{ 405, 2, 705, kSceneRight, kPlaceRight },
	{ 405, 3, 471, 489, kPlaceLeft },
	{ 405, 3, 616, 634, kPlaceRight },
	{ 405, 4, 496, 514, kPlaceLeft },
	{ 405, 4, 636, 654, kPlaceRight },
	{ 406, 1, kSceneLeft, 410, kPlaceLeft },
	{ 406, 1, 535, 590, kPlaceCenter },
	{ 406, 1, 710, kSceneRight, kPlaceRight },
	{ 406, 2, kSceneLeft, 400, kPlaceLeft },
	{ 406, 2, 510, 675, kPlaceCenter },
	{ 406, 2, 790, kSceneRight, kPlaceRight },
	{ 406, 3, 552, 568, kPlaceCenter },
	{ 406, 4, 352, 368, kPlaceLeft },
	{ 406, 4, 562, 578, kPlaceCenter },
	{ 406, 4, 777, 793, kPlaceRight },
	{ 407, 1, kSceneLeft, 520, kPlaceLeft },
	{ 407, 1, 660, kSceneRight, kPlaceRight },
	{ 407, 2, kSceneLeft, 440, kPlaceLeft },
	{ 407, 2, 770, kSceneRight, kPlaceRight },
	{ 407, 3, 344, 356, kPlaceLeft },
	{ 407, 3, 844, 856, kPlaceRight },
	{ 407, 4, 419, 431, kPlaceLeft },
	{ 407, 4, 769, 781, kPlaceRight },
	{ 408, 1, kSceneLeft, 336, kPlaceLeft },
	{ 408, 1, 560, 625, kPlaceCenter },
	{ 408, 1, 850, kSceneRight, kPlaceRight },
	{ 408, 2, kSceneLeft, 457, kPlaceLeft },
	{ 408, 2, 560, 640, kPlaceCenter },
	{ 408, 2, 760, kSceneRight, kPlaceRight },
	{ 408, 3, 321, 331, kPlaceLeft },
	{ 408, 3, 570, 591, kPlaceCenter },
	{ 408, 3, 813, 824, kPlaceRight },
	{ 408, 4, 598, 611, kPlaceCenter },
	{ 409, 1, kSceneLeft, 420, kPlaceLeft },
	{ 409, 1, 750, kSceneRight, kPlaceRight },
	{ 409, 2, kSceneLeft, 352, kPlaceLeft },
	{ 409, 2, 470, 739, kPlaceCenter },
	{ 409, 2, 831, kSceneRight, kPlaceRight },
	{ 409, 3, 575, 615, kPlaceCenter },
	{ 409, 4, 575, 615, kPlaceCenter },
	{ 410, 1, kSceneLeft, 400, kPlaceLeft },
	{ 410, 1, 575, 625, kPlaceCenter },
	{ 410, 1, 800, kSceneRight, kPlaceRight },
	{ 410, 2, kSceneLeft, 400, kPlaceLeft },
	{ 410, 2, 500, 700, kPlaceCenter },
	{ 410, 2, 800, kSceneRight, kPlaceRight },
	{ 410, 3, 575, 625, kPlaceCenter },
	{ 410, 4, 575, 625, kPlaceCenter },
};

// CAbstractPecheneg_analyzeHeroLevel (40E6A0): the checks of the hero (the same, 408 row 2 differs)
static const SpanStep kHeroSteps[] = {
	{ 403, 1, kSceneLeft, 655, kPlaceLeft },
	{ 403, 1, 815, kSceneRight, kPlaceRight },
	{ 403, 2, kSceneLeft, 390, kPlaceLeft },
	{ 403, 2, 540, kSceneRight, kPlaceRight },
	{ 403, 3, 460, 499, kPlaceLeft },
	{ 403, 3, 822, 859, kPlaceRight },
	{ 403, 4, 347, 387, kPlaceLeft },
	{ 403, 4, 599, 639, kPlaceRight },
	{ 404, 1, kSceneLeft, 500, kPlaceLeft },
	{ 404, 1, 630, kSceneRight, kPlaceRight },
	{ 404, 2, kSceneLeft, 370, kPlaceLeft },
	{ 404, 2, 524, 655, kPlaceCenter },
	{ 404, 2, 800, kSceneRight, kPlaceRight },
	{ 404, 3, 445, 475, kPlaceLeft },
	{ 404, 3, 680, 710, kPlaceRight },
	{ 404, 4, 345, 375, kPlaceLeft },
	{ 404, 4, 780, 810, kPlaceRight },
	{ 405, 1, kSceneLeft, 330, kPlaceLeft },
	{ 405, 1, 439, 700, kPlaceCenter },
	{ 405, 1, 830, kSceneRight, kPlaceRight },
	{ 405, 2, kSceneLeft, 480, kPlaceLeft },
	{ 405, 2, 705, kSceneRight, kPlaceRight },
	{ 405, 3, 471, 489, kPlaceLeft },
	{ 405, 3, 616, 634, kPlaceRight },
	{ 405, 4, 496, 514, kPlaceLeft },
	{ 405, 4, 636, 654, kPlaceRight },
	{ 406, 1, kSceneLeft, 410, kPlaceLeft },
	{ 406, 1, 535, 590, kPlaceCenter },
	{ 406, 1, 710, kSceneRight, kPlaceRight },
	{ 406, 2, kSceneLeft, 400, kPlaceLeft },
	{ 406, 2, 510, 675, kPlaceCenter },
	{ 406, 2, 790, kSceneRight, kPlaceRight },
	{ 406, 3, 552, 568, kPlaceCenter },
	{ 406, 4, 352, 368, kPlaceLeft },
	{ 406, 4, 562, 578, kPlaceCenter },
	{ 406, 4, 777, 793, kPlaceRight },
	{ 407, 1, kSceneLeft, 520, kPlaceLeft },
	{ 407, 1, 660, kSceneRight, kPlaceRight },
	{ 407, 2, kSceneLeft, 440, kPlaceLeft },
	{ 407, 2, 770, kSceneRight, kPlaceRight },
	{ 407, 3, 344, 356, kPlaceLeft },
	{ 407, 3, 844, 856, kPlaceRight },
	{ 407, 4, 419, 431, kPlaceLeft },
	{ 407, 4, 769, 781, kPlaceRight },
	{ 408, 1, kSceneLeft, 336, kPlaceLeft },
	{ 408, 1, 560, 625, kPlaceCenter },
	{ 408, 1, 850, kSceneRight, kPlaceRight },
	{ 408, 2, kSceneLeft, 450, kPlaceLeft },
	{ 408, 2, 564, 635, kPlaceCenter },
	{ 408, 2, 765, kSceneRight, kPlaceRight },
	{ 408, 3, 321, 331, kPlaceLeft },
	{ 408, 3, 570, 591, kPlaceCenter },
	{ 408, 3, 813, 824, kPlaceRight },
	{ 408, 4, 598, 611, kPlaceCenter },
	{ 409, 1, kSceneLeft, 420, kPlaceLeft },
	{ 409, 1, 750, kSceneRight, kPlaceRight },
	{ 409, 2, kSceneLeft, 352, kPlaceLeft },
	{ 409, 2, 470, 739, kPlaceCenter },
	{ 409, 2, 831, kSceneRight, kPlaceRight },
	{ 409, 3, 575, 615, kPlaceCenter },
	{ 409, 4, 575, 615, kPlaceCenter },
	{ 410, 1, kSceneLeft, 400, kPlaceLeft },
	{ 410, 1, 575, 625, kPlaceCenter },
	{ 410, 1, 800, kSceneRight, kPlaceRight },
	{ 410, 2, kSceneLeft, 400, kPlaceLeft },
	{ 410, 2, 500, 700, kPlaceCenter },
	{ 410, 2, 800, kSceneRight, kPlaceRight },
	{ 410, 3, 575, 625, kPlaceCenter },
	{ 410, 4, 575, 625, kPlaceCenter },
};

// range_overlap (40D8E0): an end of (a3, a4) lies inside (a1, a2), or it spans it
static bool rangeOverlap(int a1, int a2, int a3, int a4) {
	const bool inside = (a3 > a1 && a3 < a2) || (a4 > a1 && a4 < a2);
	const bool spans = a3 < a1 && a4 > a2;

	return inside || spans;
}

static const RowLevels *findRows(int sceneId) {
	for (uint i = 0; i < ARRAYSIZE(kRowLevels); i++) {
		if (kRowLevels[i]._scene == sceneId)
			return &kRowLevels[i];
	}

	return nullptr;
}

// the first row above the ground that the feet are on: its checks set the first place that hits
static int runChain(const SpanStep *steps, uint count, int sceneId, const int *place, int left, int right,
		CAbstractPecheneg *pecheneg, bool (CAbstractPecheneg::*check)(int, int)) {
	for (int row = 1; row < 5; row++) {
		if (!place[row])
			continue;

		for (uint i = 0; i < count; i++) {
			if (steps[i]._scene != sceneId || steps[i]._row != row)
				continue;

			const int from = steps[i]._from == kSceneLeft ? left : steps[i]._from;
			const int to = steps[i]._to == kSceneRight ? right : steps[i]._to;

			if ((pecheneg->*check)(from, to))
				return steps[i]._place;
		}

		return -1;
	}

	return -1;
}

// CAbstractPecheneg_checkHeroSpan (40D940): the enemy x span overlaps, so it is the platform span
bool CAbstractPecheneg::checkSpan(int from, int to) {
	if (!rangeOverlap(from, to, _myRect.left, _myRect.right))
		return false;

	_spanTo = to;
	_spanFrom = from;

	return true;
}

// CAbstractPecheneg_isSpanOverlapping (40E680)
bool CAbstractPecheneg::isHeroSpanOverlapping(int from, int to) {
	return rangeOverlap(from, to, _heroRect.left, _heroRect.right);
}

// CAbstractPecheneg_analyzeLevel (40D990)
void CAbstractPecheneg::analyzeLevel() {
	_spanFrom = -1;
	_spanTo = -1;
	_limitLeft = -1;
	_limitRight = -1;

	for (int i = 0; i < kPlaceCount; i++)
		_place[i] = 0;

	if (_state >= kPechJumpPrepare && _state <= kPechJump)
		return;

	const int y = _myRect.bottom;
	const int sceneId = _scene->getId();
	const RowLevels *rows = findRows(sceneId);

	if (rows) {
		for (int i = 0; i < 5; i++)
			_place[i] = abs(y - rows->_y[i]) < _levelTolerance;

		const int place = runChain(kEnemySteps, ARRAYSIZE(kEnemySteps), sceneId, _place, _sceneLeft, _sceneRight, this,
				&CAbstractPecheneg::checkSpan);

		if (place >= 0)
			_place[place] = 1;
	}

	if (_place[kPlaceTerassa1]) {
		_spanFrom = _sceneLeft;
		_spanTo = _sceneRight;
		_place[kPlaceCenter] = 1;
	}

	if (_spanFrom != -1 && _spanTo != -1) {
		_limitLeft = _edgeMargin + _spanFrom;
		_limitRight = _spanTo - _edgeMargin;
	}
}

// CAbstractPecheneg_analyzeHeroLevel (40E6A0): the tolerance of the rows is 80
void CAbstractPecheneg::analyzeHeroLevel() {
	for (int i = 0; i < kPlaceCount; i++)
		_heroPlace[i] = 0;

	const int y = _heroRect.bottom;
	const int sceneId = _scene->getId();
	const RowLevels *rows = findRows(sceneId);

	if (rows) {
		for (int i = 0; i < 5; i++)
			_heroPlace[i] = abs(y - rows->_y[i]) < 80;

		const int place = runChain(kHeroSteps, ARRAYSIZE(kHeroSteps), sceneId, _heroPlace, _sceneLeft, _sceneRight,
				this, &CAbstractPecheneg::isHeroSpanOverlapping);

		if (place >= 0)
			_heroPlace[place] = 1;
	}

	if (_heroPlace[kPlaceTerassa1])
		_heroPlace[kPlaceCenter] = 1;
}

// CAbstractPecheneg_calcSameRow (410700)
void CAbstractPecheneg::calcSameRow() {
	_sameRow = abs(_heroPos.y - _myPos.y) < _sameRowRange;
}

// CAbstractPecheneg_calcHeroInFront (410730)
void CAbstractPecheneg::calcHeroInFront() {
	if ((_facing != 0 || _myPos.x <= _heroPos.x) && (_facing != 1 || _myPos.x >= _heroPos.x))
		_heroInFront = 0;
	else
		_heroInFront = 1;
}

// CAbstractPecheneg_calcHeroInReach (410780)
void CAbstractPecheneg::calcHeroInReach() {
	if (_sameRow && _heroRect.right > _spanFrom && _heroRect.left < _spanTo)
		_heroInReach = 1;
	else
		_heroInReach = 0;
}

// CAbstractPecheneg_calcFarEnough (4107C0)
void CAbstractPecheneg::calcFarEnough() {
	if (_facing != 0) {
		const int heroLeft = _heroRect.left;
		const int right = _myRect.right;
		const int range = _closeAttackRange;

		if (heroLeft - right >= range && heroLeft - _myRect.left >= range
				&& (right >= _heroRect.right || right <= heroLeft)) {
			_farEnough = 0;
			return;
		}
	} else {
		const int left = _myRect.left;
		const int heroRight = _heroRect.right;
		const int range = _closeAttackRange;

		if (left - heroRight >= range) {
			const int heroLeft = _heroRect.left;

			if (left - heroLeft >= range && (left >= heroRight || left <= heroLeft)) {
				_farEnough = 0;
				return;
			}
		}
	}

	_farEnough = 1;
}

// CAbstractPecheneg_calcCanAttack (410860)
void CAbstractPecheneg::calcCanAttack() {
	const bool ready = _farEnough != 0 && _heroInFront != 0;
	const int top = _myRect.top;
	const int heroBottom = _heroRect.bottom;
	const bool above = top > heroBottom && top - heroBottom < 25;
	const bool below = top < heroBottom && top > _heroRect.top;

	if (ready && (above || below || _heroInReach != 0))
		_canAttack = 1;
	else
		_canAttack = 0;
}

// CAbstractPecheneg_calcBoundSensor (4108F0)
void CAbstractPecheneg::calcBoundSensor() {
	int result = 1;

	if ((_outOfRange == 0 || _facing != 0 || _spanFrom <= _sceneLeft) && (_facing != 1 || _spanTo >= _sceneRight))
		result = 0;

	_boundSensor = result;
}

// CAbstractPecheneg_calcTerraceFlag (410940)
void CAbstractPecheneg::calcTerraceFlag() {
	_terraceFlag = 0;

	if (!_boundSensor)
		return;

	switch (_scene->getId() - 403) {
	case 0:
	case 1:
	case 2:
	case 3:
	case 5:
		_terraceFlag = _place[kPlaceTerassa2] != 0 || _place[kPlaceTerassa3] != 0;
		break;
	case 4:
		_terraceFlag = _place[kPlaceTerassa2];
		break;
	case 6:
	case 7:
		_terraceFlag = _place[kPlaceTerassa3];
		break;
	default:
		break;
	}
}

// CAbstractPecheneg_calcOnScreen (4109E0)
void CAbstractPecheneg::calcOnScreen() {
	if (_curHitpoints != 0 || _state == kPechLoose) {
		if (_myRect.left <= _sceneLeft || _myRect.right >= _sceneRight)
			_onScreen = 0;
		else
			_onScreen = 1;
	} else {
		_onScreen = 1;
	}
}

// CAbstractPecheneg_calcOutOfRange (410A40)
void CAbstractPecheneg::calcOutOfRange() {
	_outOfRange = 0;

	if (_limitLeft != -1 && _limitRight != -1)
		_outOfRange = _myRect.left < _limitLeft || _myRect.right > _limitRight;
}

// CAbstractPecheneg_calcAtLimit (410A90)
void CAbstractPecheneg::calcAtLimit() {
	_atLimit = 0;

	if (_limitLeft == -1 || _limitRight == -1)
		return;

	if (_place[kPlaceVozvNiz] != 0 || _place[kPlaceVozvVerh] != 0)
		_atLimit = 1;

	_atLimit = (_facing == 0 && _myRect.left < _limitLeft) || (_facing == 1 && _myRect.right > _limitRight);
}

// CAbstractPecheneg_calcJumpAllowed (4104C0)
void CAbstractPecheneg::calcJumpAllowed() {
	_jumpAllowed = 0;

	if (_heroInReach) {
		_jumpAllowed = 1;
	} else if (_place[kPlaceTerassa1] && _heroPlace[kPlaceVozvNiz]) {
		_jumpAllowed = 1;
	} else if (_place[kPlaceTerassa2] && _heroPlace[kPlaceVozvVerh]) {
		_jumpAllowed = 1;
	} else {
		bool first;
		bool second;

		switch (_scene->getId() - 403) {
		case 0:
			first = _place[kPlaceTerassa2] && (_heroPlace[kPlaceTerassa2] || _heroPlace[kPlaceVozvVerh]);
			second = _place[kPlaceTerassa3] && _heroPlace[kPlaceTerassa3];
			_jumpAllowed = first || second;
			break;
		case 1:
			_jumpAllowed = (_place[kPlaceLeft] && _heroPlace[kPlaceLeft]) || (_place[kPlaceRight] && _heroPlace[kPlaceRight]);
			break;
		case 2:
			_jumpAllowed = _place[kPlaceCenter];
			break;
		case 3:
			first = _place[kPlaceTerassa1] && (_heroPlace[kPlaceTerassa1] || _heroPlace[kPlaceVozvNiz]);
			second = _place[kPlaceTerassa2] && (_heroPlace[kPlaceTerassa2] || _heroPlace[kPlaceVozvVerh]);
			_jumpAllowed = first || second || (_place[kPlaceTerassa3] && _heroPlace[kPlaceTerassa3]);
			break;
		case 4:
			first = _place[kPlaceTerassa1] && (_heroPlace[kPlaceTerassa1] || _heroPlace[kPlaceVozvNiz]);
			second = _place[kPlaceTerassa2] && (_heroPlace[kPlaceTerassa2] || _heroPlace[kPlaceVozvVerh]);
			_jumpAllowed = first || second;
			break;
		default:
			break;
		}
	}
}

} // End of namespace Vladimir

} // End of namespace NGI
