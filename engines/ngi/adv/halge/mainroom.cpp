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

#include "ngi/ngi.h"
#include "ngi/adv/barmalei/motion.h"
#include "ngi/adv/barmalei/picker.h"
#include "ngi/adv/barmalei/scenetools.h"
#include "ngi/adv/halge/help.h"
#include "ngi/adv/halge/inventory.h"
#include "ngi/adv/halge/mainroom.h"
#include "ngi/adv/halge/statusbar.h"
#include "ngi/adv/halge/tools.h"

namespace NGI {

namespace Halge {

namespace {

enum {
	kBoy = 703,
	kDog = 760,
	kThird = 778,
	kHunter = 1043,
	kCritter = 1049,
	kBee = 873,
	kDoorHero = 1032,
	kCommonScene = 867
};

// the walls of the rooms: 16 segments from a corner to the centre or an edge, two points each
const int kWalls[16][4] = {
	{ 238, 192, 0, 410 },
	{ 238, 192, 0, 17 },
	{ 238, 192, 532, 0 },
	{ 238, 192, 867, 552 },
	{ 289, 930, 0, 725 },
	{ 289, 930, 0, 1120 },
	{ 289, 930, 569, 1128 },
	{ 289, 930, 867, 552 },
	{ 1433, 181, 1139, 0 },
	{ 1433, 181, 1710, 0 },
	{ 1433, 181, 1753, 379 },
	{ 1433, 181, 867, 552 },
	{ 1449, 910, 1753, 692 },
	{ 1449, 910, 1753, 1098 },
	{ 1449, 910, 1145, 1128 },
	{ 1449, 910, 867, 552 }
};

} // End of anonymous namespace

MainRoom::MainRoom(Game &game) : _game(game) {
	reset();
}

// MainRoom_ctor (4183A0)
void MainRoom::reset() {
	_game._globals._rounds = 0;
	_fresh = true;
	_idleClock = 0;
	_tower = 0;
	_towerEntered = 0;

	const uint16 boy[8] = { 704, 709, 715, 718, 707, 713, 17091, 17097 };
	const uint16 dog[8] = { 768, 769, 793, 794, 742, 762, 17126, 17146 };

	_boyWalker._aniId = kBoy;
	_boyWalker._movement = 0;
	_dogWalker._aniId = kDog;
	_dogWalker._movement = 0;

	for (int i = 0; i < 4; i++) {
		_boyWalker._run[i] = boy[i];
		_boyWalker._runStatics[i] = boy[4 + i];
		_dogWalker._run[i] = dog[i];
		_dogWalker._runStatics[i] = dog[4 + i];
	}
}

// MainRoom_snapToWall (416990)
int MainRoom::snapToWall(int &x, int &y) {
	double best = 1000000.0;
	int found = 0;
	int footX = 0;
	int footY = 0;
	const double px = x;
	const double py = y;

	for (int i = 0; i < kSegments; i++) {
		const int *s = kWalls[i];
		const double slope = static_cast<double>(s[1] - s[3]) / static_cast<double>(s[0] - s[2]);
		const double offset = static_cast<double>(s[1]) - static_cast<double>(s[0]) * slope;
		const int fx = static_cast<int>((py - px * (-1.0 / slope) - offset) / (slope - -1.0 / slope));
		const int fy = static_cast<int>(static_cast<double>(fx) * slope + offset);
		const double dist = static_cast<double>((fx - x) * (fx - x) + (fy - y) * (fy - y));

		if (dist > 2500.0)
			continue;

		const int dx = s[0] - s[2];
		const int dy = s[1] - s[3];
		const double length = sqrt(static_cast<double>(dx * dx + dy * dy));

		if (sqrt(static_cast<double>((s[1] - y) * (s[1] - y) + (s[0] - x) * (s[0] - x))) > length)
			continue;

		if (sqrt(static_cast<double>((s[3] - y) * (s[3] - y) + (s[2] - x) * (s[2] - x))) > length)
			continue;

		if (dist < best) {
			best = dist;
			footX = fx;
			footY = fy;
			found = i + 1;
		}
	}

	if (found) {
		x = footX;
		y = footY;
	}

	return found;
}

// MainRoom_getSharedCorner (416B50)
Common::Point MainRoom::sharedCorner(int segment, int other) {
	const int *a = kWalls[segment];
	const int *b = kWalls[other];

	if ((a[0] == b[0] && a[1] == b[1]) || (a[0] == b[2] && a[1] == b[3]))
		return Common::Point(a[0], a[1]);

	if ((a[2] == b[0] && a[3] == b[1]) || (a[2] == b[2] && a[3] == b[3]))
		return Common::Point(a[2], a[3]);

	return Common::Point(0, 0);
}

// MainRoom_getNextSegment (416C20)
void MainRoom::nextSegment(int &segment, int target, const Common::Point &from, Common::Point &out) {
	const int current = segment;
	Common::Point corner;
	int k = 0;

	for (; k < kSegments; k++) {
		corner = sharedCorner(current, k);

		if ((corner.y - from.y) * (corner.y - from.y) + (corner.x - from.x) * (corner.x - from.x) < 2500)
			break;
	}

	if (k == kSegments) {
		if (current != target)
			out = sharedCorner(current, target);

		return;
	}

	const Common::Point next = sharedCorner(current, target);

	if (next == corner)
		segment = target;
	else if (current != target)
		out = next;
}

} // End of namespace Halge

} // End of namespace NGI
