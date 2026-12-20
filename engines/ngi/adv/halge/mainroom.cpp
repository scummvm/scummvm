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
#include "ngi/adv/halge/towertools.h"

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

// the sides of the door
const int kDoorSigns[3][4] = {
	{ 1, -1, -1, 1 },
	{ 1, -1, -1, 1 },
	{ -1, -1, 1, 1 }
};

// the corners of the door area
const int kDoorCorners[3][4] = {
	{ 1393, 188, 1183, 343 },
	{ 204, 241, 39, 369 },
	{ 397, 275, 588, 395 }
};

// where the boy sits down
const int kIdleSpots[3][2] = {
	{ 524, 691 },
	{ 1247, 206 },
	{ 1600, 731 }
};

// the segment of an exit and the room behind it, by room and segment (dword_4FA0A8)
const int kExits[4][16][2] = {
	{ { 4, 0 }, { -1, -1 }, { 8, 0 }, { -1, -1 }, { 0, 0 }, { 1, 2 }, { 8, 2 }, { -1, -1 }, { 2, 0 }, { 1, 1 }, { 4, 1 }, { -1, -1 }, { 0, 1 }, { 1, 3 }, { 2, 2 }, { -1, -1 } },
	{ { 12, 0 }, { 9, 0 }, { 8, 1 }, { -1, -1 }, { 10, 0 }, { 9, 2 }, { 8, 3 }, { -1, -1 }, { 2, 1 }, { -1, -1 }, { 12, 1 }, { -1, -1 }, { 10, 1 }, { -1, -1 }, { 2, 3 }, { -1, -1 } },
	{ { 4, 2 }, { 5, 0 }, { 14, 0 }, { -1, -1 }, { 0, 2 }, { -1, -1 }, { 14, 2 }, { -1, -1 }, { 6, 0 }, { 5, 1 }, { 4, 3 }, { -1, -1 }, { 0, 3 }, { -1, -1 }, { 6, 2 }, { -1, -1 } },
	{ { 12, 2 }, { 13, 0 }, { 14, 1 }, { -1, -1 }, { 10, 2 }, { -1, -1 }, { 14, 3 }, { -1, -1 }, { 6, 1 }, { -1, -1 }, { 12, 3 }, { -1, -1 }, { 10, 3 }, { -1, -1 }, { 6, 3 }, { -1, -1 } }
};

// the door of the room that blocks a way: its room, its wall segment (word_4FA358, dword_4FA360)
const int kDoorRoom[3] = { 0, 1, 1 };
const int kDoorSegment[3] = { 11, 0, 3 };
// the idle show of the boy at the hole: sounds and movements (word_4FA3E0 to 4FA3F8)
const uint16 kIdleSound[3] = { 1193, 1198, 1202 };
const uint16 kIdleFirst[3] = { 1081, 1084, 1087 };
const uint16 kIdleSecond[3] = { 1080, 1083, 1086 };
const uint16 kIdleThird[3] = { 1082, 1085, 1088 };
// the animations that are sorted by depth (unk_4FA400)
const uint16 kDepthAnis[6] = { 703, 1032, 760, 1043, 778, 873 };

// the number of the moved phases of a movement (field +84 without the one that phaseCount adds)
int phases(AniObject *ani, int movementId) {
	return phaseCount(ani, movementId) - 1;
}

// the place of every item slot
const int kSlotPos[20][2] = {
	{ 867, 552 },
	{ 289, 930 },
	{ 1449, 910 },
	{ 1433, 181 },
	{ 238, 192 },
	{ 867, 552 },
	{ 289, 930 },
	{ 1449, 910 },
	{ 1433, 181 },
	{ 238, 192 },
	{ 867, 552 },
	{ 289, 930 },
	{ 1449, 910 },
	{ 1433, 181 },
	{ 238, 192 },
	{ 867, 552 },
	{ 289, 930 },
	{ 1449, 910 },
	{ 1433, 181 },
	{ 238, 192 }
};

// the stone of every tower hint, far
const int kHintPoint[7][2] = {
	{ 202, 6 },
	{ 1390, 10 },
	{ 1651, 887 },
	{ 88, 869 },
	{ 1636, 857 },
	{ 3, 967 },
	{ 1677, 886 }
};

// hint stone, second
const int kHintPoint2[7][2] = {
	{ 3, -67 },
	{ 1499, 19 },
	{ 1600, 1028 },
	{ -4, 1020 },
	{ 1609, 1037 },
	{ -44, 1075 },
	{ 1606, 1034 }
};

// hint stone, third
const int kHintPoint3[7][2] = {
	{ 186, 6 },
	{ 1374, -9 },
	{ 1628, 887 },
	{ 74, 870 },
	{ 1613, 857 },
	{ -11, 967 },
	{ 1654, 886 }
};

// the door animation when shut
const int kDoorShutPos[3][2] = {
	{ 1358, 193 },
	{ 79, 384 },
	{ 547, 403 }
};

// the leaf of a door that is shut
const int kLeafShut[3][4] = {
	{ 1273, 356, 1273, 356 },
	{ 147, 397, 147, 397 },
	{ 705, 368, 705, 368 }
};

// the door animation when open
const int kDoorOpenPos[3][2] = {
	{ 1293, 266 },
	{ 134, 319 },
	{ 498, 340 }
};

// the leaf of a door that is open
const int kLeafOpen[3][4] = {
	{ 1333, 364, 1333, 364 },
	{ 207, 405, 207, 405 },
	{ 765, 376, 765, 376 }
};

// the room of every slot at the start (dword_4FA2E8)
const int kItemRoom[20] = { 0, 0, 0, 0, 0, 2, 2, 2, 2, 2, 1, 1, 1, 1, 1, 3, 3, 3, 3, 3 };
// the four things that are laid out: picture and inventory item (word_4FA338, dword_4FA340)
const uint16 kLaidPicture[4] = { 895, 871, 905, 1241 };
const int kLaidItem[4] = { 82, 83, 84, -1 };
// the doors: animation, leaf animation and the movements (word_4FA350 to word_4FA38C)
const int kDoorAni[3] = { 630, 732, 737 };
const int kLeafAni[3] = { 843, 856, 861 };
const uint16 kLeafShutMove[3] = { 853, 857, 862 };
const uint16 kLeafOpenMove[3] = { 852, 860, 865 };
const uint16 kDoorShutMove[3] = { 631, 733, 738 };
const uint16 kDoorOpenMove[3] = { 712, 736, 741 };
// the state of the doors at the start (dword_4FA2B4)
const int kDoorStart[3] = { 2, 2, 2 };
// the hint pictures (word_4FA394, 4FA3A4, 4FA3B4) and the rooms of the hints (unk_4FA3C4)
const int kHintPicture[7] = { 743, 745, 747, 749, 751, 753, 755 };
const int kHintPicture3[7] = { 1242, 1243, 1244, 1245, 1246, 1247, 1248 };
const int kHintPicture2[7] = { 744, 746, 748, 750, 752, 754, 756 };
const int kHintRoom[7] = { 0, 1, 1, 2, 2, 3, 3 };


// the picture of an item of the common scene, a copy in the scene that plays
PictureObject *copyItemPicture(Game &game, int id) {
	Scene *source = game.sceneById(kCommonScene);
	PictureObject *model = source ? source->pictureById(id, 0) : nullptr;

	// crash guard: the original copies the picture without a test
	if (!model)
		return nullptr;

	PictureObject *copy = new PictureObject(model);

	game._scene->addPicture(copy);

	return copy;
}

// a picture of the scene goes to a place, none when it is missing
void movePicture(Game &game, int id, int x, int y, int z = -1) {
	PictureObject *picture = game._scene->pictureById(id, 0);

	// crash guard: the original takes the picture without a test
	if (!picture)
		return;

	picture->setPos(x, y);

	if (z >= 0)
		picture->_z = z;
}

// the spots of the animal of the hole
const int kHoleSpots[3][2] = {
	{ 357, 695 },
	{ 1052, 208 },
	{ 1479, 657 }
};

// where the hunter dog shows
const int kHunterSpots[3][2] = {
	{ 988, 479 },
	{ 1442, 765 },
	{ 421, 851 }
};

// where the hunter dog meets the dog
const int kHunterSpots2[3][2] = {
	{ 890, 537 },
	{ 1346, 834 },
	{ 310, 914 }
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


// MainRoom_cancelAniQueue (413D60)
void MainRoom::cancelAniQueue(int aniId) {
	Game *game = activeGame();

	// crash guard: the original takes the game without a test
	if (!game)
		return;

	Message message(aniId, 1018, 0, 0, 0, 1, 0, 0, 0);

	game->_handler(*game, &message);

	for (uint i = 0; i < game->_timedCommands.size();) {
		TimedCommand *command = game->_timedCommands[i];

		if (command->_message && static_cast<uint16>(command->_message->_parentId) == static_cast<uint16>(aniId)) {
			delete command->_message;
			delete command;
			game->_timedCommands.remove_at(i);
		} else {
			i++;
		}
	}
}

// MainRoom_isSegmentBlocked (412B10)
bool MainRoom::isSegmentBlocked(const Walker &walker, int x, int y) {
	for (int i = 0; i < kDoors; i++) {
		if (kDoorRoom[i] != _room || kDoorSegment[i] != walker._segment || _door[i] == 2)
			continue;

		AniObject *ani = aniOf(_game, walker._aniId);

		// crash guard: the original takes the animation without a test
		if (!ani)
			continue;

		const int ax = ani->pivotX();
		const int ay = ani->pivotY();
		const int half = Ani::currentSize(ani).y / 2;
		const int cy = half + ay;
		const int *sign = kDoorSigns[i];
		const int *corner = kDoorCorners[i];

		y += half;

		if (sign[0] * (ax - corner[0]) > 0 && sign[1] * (cy - corner[1]) > 0
				&& (sign[0] * (x - corner[0]) < 0 || sign[1] * (y - corner[1]) < 0))
			return true;

		if (sign[2] * (ax - corner[2]) > 0 && sign[3] * (cy - corner[3]) > 0
				&& (sign[2] * (x - corner[2]) < 0 || sign[3] * (y - corner[3]) < 0))
			return true;
	}

	return false;
}

// MainRoom_isBlockedPoint (415B30)
bool MainRoom::isBlockedPoint(int x, int y) {
	const int segment = snapToWall(x, y);

	if (!segment)
		return true;

	const bool noExit = kExits[_room][segment - 1][1] == -1;
	bool blocked = false;

	if (x < 80)
		blocked = noExit;

	if (x > 1674 && noExit)
		blocked = true;

	if (y < 80 && noExit)
		blocked = true;

	if (y > 1049 && noExit)
		return true;

	return blocked;
}

// MainRoom_buildWalkQueue (412570)
MessageQueue *MainRoom::buildWalkQueue(Walker &walker, int x, int y) {
	const int id = walker._aniId;

	if (id == kBoy && (_leaving || _state == 0 || _state == 6 || _state == 7))
		return nullptr;

	if (id == kDog && _dogState != 3 && _dogState != 10)
		return nullptr;

	if (static_cast<uint>(x) > 1754 || static_cast<uint>(y) > 1129)
		return nullptr;

	walker._turned = false;

	AniObject *ani = aniOf(_game, id);

	// crash guard: the original takes the animation without a test
	if (!ani)
		return nullptr;

	const int half = Ani::currentSize(ani).y / 2;
	Common::Point from(ani->pivotX(), ani->pivotY() + half);

	for (int i = 0; i < kSegments; i++) {
		const int *wall = kWalls[i];

		if ((y - wall[1]) * (y - wall[1]) + (x - wall[0]) * (x - wall[0]) < 2500) {
			x = wall[0];
			y = wall[1];
		}

		if ((y - wall[3]) * (y - wall[3]) + (x - wall[2]) * (x - wall[2]) < 2500) {
			x = wall[2];
			y = wall[3];
		}
	}

	int cornerX = x;
	int cornerY = y;
	const int segment = snapToWall(cornerX, cornerY);

	if (!segment)
		return nullptr;

	const int snappedX = cornerX;
	const int snappedY = cornerY;
	if (id == kBoy)
		walker._segment = _zone;

	Common::Point corner(snappedX, snappedY);

	nextSegment(walker._segment, segment - 1, from, corner);

	if (id == kBoy)
		_zone = walker._segment;

	if (!corner.x && !corner.y)
		return nullptr;

	if (snappedX != corner.x || snappedY != corner.y)
		walker._turned = true;

	walker._targetX = snappedX;
	walker._targetY = snappedY;

	const int distanceX = from.x - corner.x;
	const int distanceY = from.y - corner.y;

	if (sqrt(static_cast<double>(distanceY * distanceY + distanceX * distanceX)) >= 900.0 && !ani->currMovement())
		return nullptr;

	int movement = 0;
	int statics = 0;
	const uint16 *run = walker._run;
	const uint16 *end = walker._runStatics;

	if (!(from.x < corner.x || from.y < corner.y)) {
		movement = run[3];
		statics = end[3];
	}

	bool skip = false;

	if (from.x <= corner.x) {
		if (from.y <= corner.y) {
			movement = run[0];
			statics = end[0];
		}

		if (from.x < corner.x)
			skip = true;
	}

	if (!skip) {
		if (from.y <= corner.y) {
			movement = run[2];
			statics = end[2];
		}

		if (from.x <= corner.x && from.y >= corner.y) {
			movement = run[1];
			statics = end[1];
		}
	} else if (from.y >= corner.y) {
		movement = run[1];
		statics = end[1];
	}

	y = corner.y - half;

	MessageQueue *queue = Ani::makeRunQueueTo(ani, corner.x, y, movement, statics);

	if (!queue)
		return nullptr;

	if (id == kBoy) {
		switch (movement) {
		case 709:
			walker._movement = 711;
			break;

		case 704:
			walker._movement = 706;
			break;

		case 718:
			walker._movement = 719;
			break;

		case 715:
			walker._movement = 716;
			break;

		default:
			break;
		}
	} else if (id == kDog) {
		walker._movement = movement;
	}

	queue->addCommandToEnd(new Command(id, 17, walker._turned ? 111114 : 111115, 0, 0, 0, 1, 0, 0, 0));

	if (isSegmentBlocked(walker, corner.x, y)) {
		delete queue;
		return nullptr;
	}

	return queue;
}

// MainRoom_sortDepth (4129D0)
void MainRoom::sortDepth() {
	AniObject *anis[6];

	for (int i = 0; i < 6; i++)
		anis[i] = aniOf(_game, kDepthAnis[i]);

	for (int i = 0; i < 5; i++) {
		for (int j = i + 1; j < 6; j++) {
			AniObject *a = anis[i];
			AniObject *b = anis[j];

			if (a && b && a->pivotY() + Ani::currentSize(a).y / 2 < b->pivotY() + Ani::currentSize(b).y / 2) {
				anis[i] = b;
				anis[j] = a;
			}
		}
	}

	for (int i = 0; i < 6; i++) {
		if (anis[i])
			anis[i]->_z = i + 100;
	}
}

// MainRoom_startRoomExit (415BE0)
void MainRoom::startRoomExit() {
	if (_leaving || _state == 8 || _state == 6)
		return;

	_exitRoom = 0;
	_exitSegment = 0;

	const int x = _boy->pivotX();
	const int y = _boy->pivotY() + 88;

	if (x < 80 || y < 80 || x > 1674 || y > 1049) {
		const int room = kExits[_room][_zone][1];

		if (room != -1) {
			_leaving = true;
			_exitRoom = room;
			_exitSegment = kExits[_room][_zone][0];
		}
	}

	if (!_leaving)
		return;

	AniObject *ani = aniOf(_game, kBoy);

	// crash guard: the original takes the animation without a test
	if (!ani)
		return;

	const bool other = _exitRoom != _room;
	int dx = 0;
	int dy = 0;
	int movement = 0;
	int statics = 0;
	bool known = true;

	switch (_zone) {
	case 0:
	case 5:
		dx = -100;
		dy = 100;
		movement = 715;
		statics = 17089;
		break;

	case 1:
	case 4:
		dx = -100;
		dy = -100;
		movement = 718;
		statics = 17094;
		break;

	case 2:
		dx = other ? 200 : 400;
		dy = other ? -200 : -400;
		movement = 709;
		statics = 710;
		break;

	case 6:
		dx = other ? 200 : 500;
		dy = other ? 200 : 500;
		movement = 704;
		statics = 705;
		break;

	case 8:
		dx = other ? -200 : -400;
		dy = other ? -200 : -400;
		movement = 718;
		statics = 17094;
		break;

	case 9:
		dx = 100;
		dy = -100;
		movement = 709;
		statics = 710;
		break;

	case 10:
		dx = 100;
		dy = 100;
		movement = 704;
		statics = 705;
		break;

	case 12:
		dx = 100;
		dy = -100;
		movement = 709;
		statics = 710;

		if (!_room && _door[1] != 2)
			_door[1] = 2;
		break;

	case 13:
		dx = 150;
		dy = 150;
		movement = 704;
		statics = 705;
		break;

	case 14:
		dx = other ? -200 : -500;
		dy = other ? 200 : 500;
		movement = 715;
		statics = 17089;
		break;

	default:
		known = false;
		break;
	}

	// crash guard: the original runs the queue with the pointer of the animation as movement
	if (known) {
		MessageQueue *queue = Ani::makeRunQueueTo(ani, ani->pivotX() + dx, ani->pivotY() + dy, movement, statics);

		if (queue) {
			queue->addCommandToEnd(new Command(kBoy, 17, 111116, 0, 0, 0, 1, 0, 0, 0));
			runOnObject(ani, queue);
		}
	}

	_state = 8;
}

// MainRoom_setCursor (412390)
void MainRoom::setCursor() {
	const int x = _game._mouse.x + g_ngi->_sceneRect.left;
	const int y = _game._mouse.y + g_ngi->_sceneRect.top;
	const int id = static_cast<uint16>(_game._scene->hitTest(x, y, nullptr));

	if (id == 909 || id == 871 || id == 895 || id == 905 || id == 1329 || id == 1332) {
		_game.setCursor(Barmalei::kCursorHand);
		return;
	}

	if (_game._statusBar->_inventory->held()) {
		_game.setCursor(Barmalei::kCursorNone);
		return;
	}

	int kind = Barmalei::kCursorPointer;

	if (x < 80 || y < 80 || x > 1674 || y > 1049) {
		int pointX = x;
		int pointY = y;

		switch (snapToWall(pointX, pointY)) {
		case 1:
		case 6:
		case 15:
			kind = Barmalei::kCursorLeftDown;
			break;

		case 2:
		case 5:
		case 9:
			kind = Barmalei::kCursorLeftUp;
			break;

		case 3:
		case 13:
			kind = Barmalei::kCursorRightUp;
			break;

		case 7:
		case 11:
		case 14:
			kind = Barmalei::kCursorRightDown;
			break;

		case 10:
			kind = _room == 3 ? Barmalei::kCursorPointer : Barmalei::kCursorRightUp;
			break;

		default:
			break;
		}
	}

	_game.setCursor(kind);
}

// MainRoom_updatePlayerIdle (412FA0)
void MainRoom::updateBoyIdle() {
	if (_state == 7) {
		AniObject *ani = aniOf(_game, kBoy);

		if (!_takeClock) {
			Ani::queueMessageQueue(ani, nullptr);
			Ani::startAnim(ani, 929, 0);
			_takeClock = phaseCount(ani, 929);
			return;
		}

		_takeClock--;

		if (!_takeClock) {
			_state = 1;
			pickUpItem(871);
		}
	}

	if (_room != _critterRoom)
		return;

	AniObject *ani = aniOf(_game, kBoy);

	if (!_idleState && _state != 6) {
		const int spot = _critterSpot;
		const int dx = ani->pivotX() - kIdleSpots[spot][0];
		const int dy = ani->pivotY() - kIdleSpots[spot][1];

		if (dy * dy + dx * dx < 2500) {
			_idleWait = 1;
			_idleState = 4;
			_state = 8;
			_idleVariant = randomNumber() % 3;
			Ani::queueMessageQueue(ani, nullptr);
			Ani::gotoMovementEnd(ani);
			Ani::stopAnimPlain(ani);
			Ani::stopAnim(ani);
			cancelAniQueue(kBoy);
			ani->setPos(kIdleSpots[_critterSpot][0], kIdleSpots[_critterSpot][1]);
			_idleCount = 0;
		}
	}

	if (_idleWait)
		_idleWait--;

	if (_idleWait || !_idleState || _state == 6)
		return;

	int movement = 0;
	const int variant = _idleVariant;

	switch (_idleState) {
	case 1:
		_idleState = 2;
		movement = kIdleFirst[variant];
		break;

	case 2:
		if (_idleCount >= 14) {
			_idleState = 3;
			movement = kIdleThird[variant];
		} else {
			movement = kIdleFirst[variant];

			if (!_idleCount)
				sendGlobal(_game, kIdleSound[variant]);

			_idleState = 2;
			_idleCount++;
		}
		break;

	case 3:
		_idleState = 5;
		_state = 1;
		_idleWait = 48;
		return;

	case 4:
		_idleState = 1;
		movement = kIdleSecond[variant];
		break;

	case 5:
		_idleState = 0;
		return;

	default:
		return;
	}

	if (movement) {
		_idleWait = phases(ani, movement);
		Ani::startAnim(ani, movement, 0);
	}
}


// MainRoom_pickUpItem (417E60)
void MainRoom::pickUpItem(int itemId) {
	int slot = 0;

	while (slot < kSlots && !(itemId == _itemId[slot] && _itemShown[slot]))
		slot++;

	if (slot == kSlots)
		return;

	// crash guard: the original takes the picture without a test
	if (_itemPicture[slot])
		_itemPicture[slot]->setPos(-1000, -1000);

	_itemShown[slot] = 0;

	if (_itemInventory[slot] != -1) {
		_game._statusBar->_inventory->addItem(_itemInventory[slot], true);
		return;
	}

	if (itemId == 1241 && _game._progress >= 1 && _game._progress <= 12) {
		sendGlobal(_game, 1336);
		_game._progress++;
		_game._frame->removePictures();
		_game._frame->removeAnis();
		_game._frame->init(true);
		_game._frame->setMargins(200, 200, 300, 300);
		_game._frame->setLocked(false);
		_game._frame->scrollUpdate(0, 0);
		_game._statusBar->_inventory->setPage(1);
	}
}

// MainRoom_handleItemClick (4157E0)
bool MainRoom::handleItemClick(int id) {
	const int hit = static_cast<uint16>(id);
	Inventory *inventory = _game._statusBar->_inventory.get();

	if (hit == 905 || hit == 871 || hit == 895 || hit == 1241) {
		pickUpItem(id);
		return true;
	}

	PictureObject *held = inventory->held();

	if (!held)
		return false;

	const int heldId = static_cast<uint16>(held->_id);

	if (heldId == 898) {
		if (useDoorOrExit(id)) {
			inventory->dropHeld(false);
			_game._scene->removePicture(held);
			inventory->addItem(84, true);
		}

		return true;
	}

	if (heldId != 927 && heldId != 928)
		return false;

	int slot = 0;

	for (; slot < kSlots; slot++) {
		if (_itemShown[slot])
			continue;

		if (heldId == 927 && _itemId[slot] == 871)
			break;

		if (heldId == 928 && _itemId[slot] == 895)
			break;
	}

	if (slot == kSlots)
		return false;

	int x = _mouseX;
	int y = _mouseY;

	if (!snapToWall(x, y))
		return false;

	for (int i = 0; i < kDoors; i++) {
		if (kDoorRoom[i] != _room)
			continue;

		const int *sign = kDoorSigns[i];
		const int *corner = kDoorCorners[i];
		bool first = false;
		bool second = false;

		if (sign[0] * (x - corner[0]) < 0)
			first = sign[1] * (y - corner[1]) < 0;

		if (sign[2] * (x - corner[2]) < 0 && sign[3] * (y - corner[3]) < 0)
			second = true;

		if (first && second)
			return false;
	}

	inventory->dropHeld(true);
	inventory->setItemState(_itemInventory[slot], 0);
	_game._scene->removePicture(held);
	_itemX[slot] = x;
	_itemY[slot] = y;
	_itemRoom[slot] = _room;

	PictureObject *picture = copyItemPicture(_game, _itemId[slot]);

	_itemPicture[slot] = picture;
	_itemShown[slot] = 1;

	// crash guard: the original takes the picture without a test
	if (picture) {
		picture->setPos(_itemX[slot], _itemY[slot]);
		picture->_z = 300;
	}

	return true;
}

// MainRoom_checkItemPickup (415F10)
void MainRoom::checkItemPickup() {
	AniObject *boy = aniOf(_game, kBoy);
	AniObject *dog = aniOf(_game, kDog);

	if (!dog || !boy)
		return;

	const int boyX = boy->pivotX();
	const int boyY = boy->pivotY() + Ani::currentSize(boy).y / 2;
	const int dogX = dog->pivotX();
	const int dogY = dog->pivotY() + Ani::currentSize(dog).y / 2;

	for (int i = 0; i < kSlots; i++) {
		if (_itemRoom[i] != _room || _itemShown[i] != 1)
			continue;

		PictureObject *picture = _itemPicture[i];
		const int id = _itemId[i];
		const int dogDistance = (dogY - _itemY[i]) * (dogY - _itemY[i]) + (dogX - _itemX[i]) * (dogX - _itemX[i]);

		if (id == 871) {
			const int boyDistance = (boyY - _itemY[i]) * (boyY - _itemY[i]) + (boyX - _itemX[i]) * (boyX - _itemX[i]);

			if (boyDistance < 2500) {
				sendGlobal(_game, 1100);
				_state = 7;
				sendGlobal(_game, 1172);

				if (!picture)
					continue;

				picture->setPos(-1000, -1000);
				_itemX[i] = -1000;
				_itemY[i] = -1000;
			}

			const int moved = (dogY - _itemY[i]) * (dogY - _itemY[i]) + (dogX - _itemX[i]) * (dogX - _itemX[i]);

			if (_dogState == 3 && moved < 2500) {
				sendGlobal(_game, 1100);
				_dogState = 6;
				sendGlobal(_game, 1368);

				if (picture) {
					picture->setPos(-1000, -1000);
					_itemX[i] = -1000;
					_itemY[i] = -1000;
				}
			}
		} else if (id == 895 && _dogState == 3 && dogDistance < 2500) {
			_dogState = 8;

			if (picture) {
				picture->setPos(-1000, -1000);
				_itemX[i] = -1000;
				_itemY[i] = -1000;
			}
		}
	}
}

// MainRoom_resetItems (417BA0)
void MainRoom::resetItems() {
	if (!_fresh)
		return;

	for (int i = 0; i < kSlots; i++) {
		_itemId[i] = 0;
		_itemPicture[i] = nullptr;
		_itemInventory[i] = -1;
		_itemShown[i] = 1;
		_itemX[i] = 0;
		_itemY[i] = 0;
		_itemRoom[i] = 0;
	}

	for (int placed = 0; placed < 4;) {
		const int slot = randomNumber() % kSlots;

		if (_itemId[slot])
			continue;

		_itemId[slot] = kLaidPicture[placed];
		_itemInventory[slot] = kLaidItem[placed];
		_itemX[slot] = kSlotPos[slot][0];
		_itemY[slot] = kSlotPos[slot][1];
		_itemRoom[slot] = kItemRoom[slot];
		placed++;
	}
}

// MainRoom_createItemPictures (417C80)
void MainRoom::createItemPictures() {
	Inventory *inventory = _game._statusBar->_inventory.get();

	inventory->hideAllIcons();
	inventory->setPage(1);
	inventory->resetPage();

	for (int i = 0; i < kSlots; i++) {
		const int id = _itemId[i];

		if (id == 1241 && _game._progress < _game._globals._tower + 6)
			continue;

		if (id && _itemRoom[i] == _room) {
			PictureObject *picture = copyItemPicture(_game, id);

			_itemPicture[i] = picture;

			// crash guard: the original takes the picture without a test
			if (picture) {
				if (_itemShown[i] == 1)
					picture->setPos(_itemX[i], _itemY[i]);
				else
					picture->setPos(-1000, -1000);

				picture->_z = 300;
			}
		}

		if (!_itemShown[i] && _itemInventory[i] != -1) {
			inventory->setItemState(_itemInventory[i], 0);
			inventory->addItem(_itemInventory[i], false);
		}
	}
}

// MainRoom_removeRoomPictures (417E10)
void MainRoom::removeRoomPictures() {
	for (int i = 0; i < kSlots; i++) {
		if (_itemId[i] && _itemRoom[i] == _room && _itemPicture[i])
			_game._scene->removePicture(_itemPicture[i]);
	}
}

// MainRoom_placeDoors (416D00)
void MainRoom::placeDoors() {
	for (int i = 0; i < kDoors; i++) {
		if (_fresh)
			_door[i] = kDoorStart[i];

		if (_room != kDoorRoom[i])
			continue;

		AniObject *door = aniOf(_game, kDoorAni[i]);
		AniObject *leaf = aniOf(_game, kLeafAni[i]);

		// crash guard: the original takes the animations without a test
		if (!door || !leaf)
			continue;

		if (_door[i] < 2) {
			Ani::setStaticsAt(door, kDoorShutPos[i][0], kDoorShutPos[i][1], kDoorShutMove[i], 0);
			door->_z = 200;
			Ani::setStaticsAt(leaf, kLeafShut[i][0], kLeafShut[i][1], kLeafShutMove[i], 0);
		} else if (_door[i] == 2) {
			Ani::setStaticsAt(door, kDoorOpenPos[i][0], kDoorOpenPos[i][1], kDoorOpenMove[i], 0);
			door->_z = 200;
			Ani::setStaticsAt(leaf, kLeafOpen[i][0], kLeafOpen[i][1], kLeafOpenMove[i], 0);
		} else {
			continue;
		}

		leaf->_z = 200;
	}
}

// MainRoom_useDoorOrExit (416E60)
bool MainRoom::useDoorOrExit(int id) {
	bool isDoor = false;
	bool isLeaf = false;
	int index = id;

	for (int i = 0; i < kDoors; i++) {
		if (kDoorAni[i] == static_cast<uint16>(id)) {
			isDoor = true;
			index = i;
		}

		if (kLeafAni[i] == static_cast<uint16>(id)) {
			isLeaf = true;
			index = i;
		}
	}

	if (!isDoor && !isLeaf)
		return false;

	AniObject *boy = aniOf(_game, kBoy);
	const int *sign = kDoorSigns[index];
	const int *corner = kDoorCorners[index];
	const int bx = boy->pivotX();
	const int by = boy->pivotY() + 88;
	int side = 2;

	if (sign[0] * (bx - corner[0]) > 0 && sign[1] * (by - corner[1]) > 0)
		side = 0;

	if (sign[2] * (bx - corner[2]) <= 0 || sign[3] * (by - corner[3]) <= 0) {
		if (side == 2) {
			if (isDoor && kDoorSegment[index] == _zone)
				return false;

			side = 0;
		}
	} else {
		side = 1;
	}

	if (isDoor && (_dogState == 3 || _dogState == 10)) {
		AniObject *dog = aniOf(_game, kDog);
		const int dx = dog->pivotX();
		const int dy = Ani::currentSize(dog).y / 2 + dog->pivotY();
		int dogSide = 2;

		if (sign[0] * (dx - corner[0]) > 0 && sign[1] * (dy - corner[1]) > 0)
			dogSide = 0;

		if (sign[2] * (dx - corner[2]) > 0 && sign[3] * (dy - corner[3]) > 0)
			dogSide = 1;

		if (kDoorSegment[index] == _dogWalker._segment && dogSide == 2)
			return false;
	}

	if (isDoor)
		sendGlobal(_game, 1098);

	if (isLeaf)
		sendGlobal(_game, 1099);

	if (_dogState == 3) {
		AniObject *dog = aniOf(_game, kDog);

		_dogState = 10;
		Ani::gotoMovementEnd(dog);
		Ani::queueMessageQueue(dog, nullptr);
		Ani::stopAnimPlain(dog);
		Ani::stopAnim(dog);
		Ani::startAnimEx(dog, 776, 0);
	}

	AniObject *door = aniOf(_game, kDoorAni[index]);
	AniObject *leaf = aniOf(_game, kLeafAni[index]);

	// crash guard: the original takes the animations without a test
	if (!door || !leaf)
		return false;

	if (_door[index] && _door[index] != 1) {
		if (_door[index] != 2)
			return false;

		Ani::setStaticsAt(leaf, kLeafOpen[index][side * 2], kLeafOpen[index][side * 2 + 1], kLeafShutMove[index], 0);
		Ani::startAnim(leaf, kLeafOpenMove[index], 0);
		Ani::startAnim(door, kDoorOpenMove[index], 0);
		_door[index] = 4;
	} else {
		Ani::setStaticsAt(door, kDoorShutPos[index][0], kDoorShutPos[index][1], kDoorShutMove[index], 0);
		Ani::startAnim(door, kDoorShutMove[index], 0);
		Ani::startAnim(leaf, kLeafShutMove[index], 0);
		_door[index] = 3;
	}

	return true;
}


// MainRoom_enterRoom (412C90)
void MainRoom::enterRoom() {
	const bool coming = _fresh || _towerEntered;

	if (coming) {
		_zone = 11;
		_state = 9;
		_boyWalker._movement = 716;
	}

	const int *wall = kWalls[_zone];

	_takeClock = 0;
	_stingClock = 0;
	_idleState = 0;
	_idleWait = 0;
	_idleVariant = 0;

	const int dy = wall[1] - wall[3];
	const int dx = wall[0] - wall[2];
	const double length = sqrt(static_cast<double>(dy * dy + dx * dx));
	int pointY = static_cast<int>(static_cast<double>(dy) / length * 200.0 + static_cast<double>(wall[3]));
	int pointX = static_cast<int>(static_cast<double>(dx) / length * 200.0 + static_cast<double>(wall[2]));

	if (coming) {
		pointX = 1433;
		pointY = 184;
	}

	AniObject *boy = aniOf(_game, kBoy);

	_boy = boy;

	// crash guard: the original takes the animation without a test
	if (!boy)
		return;

	if (coming) {
		AniObject *door = aniOf(_game, kDoorHero);

		if (door) {
			Ani::setStaticsAt(door, 1602, 118, 1039, 0);
			door->_z = 150;

			MessageQueue *queue = copyQueue(_game._scene, 1072);

			if (queue) {
				queue->addCommandToEnd(new Command(2, 17, 111121, 0, 0, 0, 1, 0, 0, 0));
				Ani::queueMessageQueue(door, queue);
			}
		}

		_entering = true;
		boy->setPos(pointX, pointY - 88);
		boy->_z = 100;
	} else {
		Ani::setStaticsAt(boy, wall[2], wall[3] - 88, _boyWalker._movement, 0);
		boy->_z = 100;
		_leaving = false;

		MessageQueue *queue = buildWalkQueue(_boyWalker, pointX, pointY);

		_state = 8;

		// crash guard: the original adds the command to a queue that may be missing
		if (queue) {
			queue->addCommandToEnd(new Command(2, 17, 111125, 0, 0, 0, 1, 0, 0, 0));
			runOnObject(boy, queue);
		}
	}

	_leaving = false;
}

// MainRoom_setupTowerState (4181D0)
void MainRoom::setupTowerState() {
	const int tower = _game._globals._tower;

	_tower = tower;

	if (!_towerEntered && !_fresh)
		return;

	_dogState = 1;
	_hunterState = 1;

	if (_fresh) {
		for (int i = 0; i < kTowerHints; i++)
			_hint[i] = 1;
	}

	for (int i = 0; i < kTowerHints; i++) {
		if (_hint[i] == 2)
			_hint[i] = 3;
	}

	for (int i = 0; i < kTowerHints; i++) {
		if (i < tower)
			_hint[i] = 3;

		if (i == tower)
			_hint[i] = 2;

		if (i > tower)
			_hint[i] = 1;
	}

	_towerEntered = 0;
}

// MainRoom_placeHintPictures (418020)
void MainRoom::placeHintPictures() {
	_hintLock = false;

	for (int i = 0; i < kTowerHints; i++) {
		if (kHintRoom[i] != _room)
			continue;

		movePicture(_game, kHintPicture[i], -1000, -1000, 200);
		movePicture(_game, kHintPicture2[i], -1000, -1000, 200);
		movePicture(_game, kHintPicture3[i], -1000, -1000, 200);

		if (_hint[i] == 2)
			movePicture(_game, kHintPicture[i], kHintPoint[i][0], kHintPoint[i][1]);

		if (_hint[i] == 3)
			movePicture(_game, kHintPicture2[i], kHintPoint3[i][0], kHintPoint3[i][1]);

		if (_hint[i] == 1) {
			movePicture(_game, kHintPicture[i], kHintPoint[i][0], kHintPoint[i][1]);
			movePicture(_game, kHintPicture3[i], kHintPoint2[i][0], kHintPoint2[i][1]);
		}
	}
}

// MainRoom_checkTowerProximity (418270)
void MainRoom::checkTowerProximity() {
	for (int i = 0; i < kTowerHints; i++) {
		if (_hint[i] != 2 || _room != kHintRoom[i])
			continue;

		const int dy = kHintPoint[i][1] - _game._hero->pivotY();
		const int dx = kHintPoint[i][0] - _game._hero->pivotX();

		if (dy * dy + dx * dx < 0x3840)
			enterTower(i);
	}
}

// MainRoom_enterTower (418310)
void MainRoom::enterTower(int tower) {
	_towerEntered = tower + 1;
	_room = 2;
	_game._globals._nextStage = _tower + 34;

	for (int i = 0; i < kSlots; i++) {
		if (_itemId[i] && _itemRoom[i] == 2 && _itemPicture[i])
			_game._scene->removePicture(_itemPicture[i]);
	}

	_game._help->removeAll();
	_game.sceneEnd();
}

// MainRoom_updateSoundHints (417460)
void MainRoom::updateSoundHints() {
	if (!_game._sound.enabled())
		return;

	for (int i = 0; i < kTowerHints; i++) {
		if (_hint[i] != 2 || _room != kHintRoom[i])
			continue;

		if (g_ngi->_sceneRect.contains(kHintPoint[i][0], kHintPoint[i][1])) {
			if (!_soundHint)
				sendGlobal(_game, 1134);

			_soundHint = true;
		} else {
			_soundHint = false;
		}
	}
}

// MainRoom_enter (416300)
void MainRoom::enter() {
	_game._hero = aniOf(_game, kBoy);
	_boy = _game._hero;
	_idleClock = 0;
	_game._scrollStep = 8;

	Inventory *inventory = _game._statusBar->_inventory.get();

	inventory->setCarryFlag(true);
	inventory->setScrollFlag(true);

	SoundList *common = _game._sound.list(kCommonScene);

	if (common)
		_game._sound._lists.push_back(common);

	_soundHint = false;

	if (_fresh || _towerEntered) {
		_room = 2;

		if (_game._sound.enabled()) {
			SoundList *list = _game._sound.list(_game._scene->_sceneId);

			if (list)
				_game._sound._music = list->byId(1115);
		}
	}

	enterRoom();
	placeDoors();
	setupTowerState();
	placeHintPictures();
	inventory->setCompass(true);

	if (_dogState || _fresh)
		_dogState = 1;

	_dogTargetX = 0;
	_dogEdgeX = 0;
	_dogTargetY = 0;
	_dogEdgeY = 0;
	_dogClock = 0;
	_dogTicks = 0;
	_catch = 1;
	_catchOld = 0;
	resetItems();
	createItemPictures();
	_beeState = 0;
	_beeClock = 0;
	_beeSting = 1;
	startDogEvent();
	updateMouseHole();

	// crash guard: the original takes the hero without a test
	if (_game._hero) {
		const int x = _game._hero->pivotX();
		const int y = _game._hero->pivotY();

		g_ngi->_sceneRect.bottom = y + 258;
		g_ngi->_sceneRect.left = x - 400;
		g_ngi->_sceneRect.top = y - 258;
		g_ngi->_sceneRect.right = x + 400;
	}

	_game._frame->init(true);
	_game._frame->setMargins(200, 200, 300, 300);
	_game._frame->setLocked(false);
	_game._frame->scrollUpdate(0, 0);
	_fresh = false;

	if (_room == 2) {
		AniObject *door = aniOf(_game, kDoorHero);

		// crash guard: the original takes the animation without a test
		if (door) {
			Ani::setStaticsAt(door, 1601, 117, 1039, 0);
			door->_z = 150;
		}
	}
}

// MainRoom_stageInit (418490)
void MainRoom::stageInit() {
	_game._scene->update(0);
	_game._scene->update(0);
	enter();
}


// MainRoom_startDogEvent (413820)
void MainRoom::startDogEvent() {
	if (_fresh) {
		_hunterSpot = randomNumber() % 3;
		_hunterRoom = _hunterSpot;
		_hunterState = 1;
	}

	if (_room == _hunterRoom && _dogState == 1) {
		AniObject *hunter = aniOf(_game, kHunter);

		// crash guard: the original takes the animation without a test
		if (!hunter)
			return;

		Ani::setStaticsAt(hunter, kHunterSpots[_hunterSpot][0], kHunterSpots[_hunterSpot][1], 1089, 0);
		hunter->_z = 150;
		Ani::startAnimEx(hunter, 1089, 0);
		_hunterAux = 0;
	}
}

// MainRoom_updateDogEvent (4138F0)
void MainRoom::updateDogEvent() {
	if (_room != _hunterRoom)
		return;

	AniObject *hunter = aniOf(_game, kHunter);
	AniObject *dog = aniOf(_game, kDog);

	// crash guard: the original takes the animations without a test
	if (!hunter || !dog)
		return;

	if (_hunterState == 2 && !hunter->currMovement()) {
		_hunterState = 3;
		Ani::startAnimEx(hunter, 1091, 0);
		sendGlobal(_game, 1335);
	}

	if (_hunterState == 3 && hunter->pivotX() < -100) {
		_hunterState = 0;
		Ani::hide(hunter);
	}

	if (_dogState == 3 && _hunterState == 1) {
		const int dy = dog->pivotY() - kHunterSpots2[_hunterSpot][1];
		const int dx = dog->pivotX() - kHunterSpots2[_hunterSpot][0];

		if (dx * dx + dy * dy <= 2500) {
			Ani::queueMessageQueue(dog, nullptr);
			Ani::gotoMovementEnd(dog);
			Ani::startAnimEx(dog, 776, 0);
			Ani::stopAnimPlain(hunter);
			Ani::startAnim(hunter, 1090, 0);
			_hunterState = 2;
			_dogState = 4;
		}
	}
}

// MainRoom_updateMouseHole (413350)
void MainRoom::updateMouseHole() {
	if (_fresh) {
		_critterSpot = randomNumber() % 3;
		_critterRoom = _critterSpot;
	}

	if (_room != _critterRoom)
		return;

	AniObject *critter = aniOf(_game, kCritter);

	// crash guard: the original takes the animation without a test
	if (!critter)
		return;

	Ani::setStaticsAt(critter, kHoleSpots[_critterSpot][0], kHoleSpots[_critterSpot][1], 1079, 0);
	critter->_z = 150;
	Ani::startAnim(critter, 1079, 0);
	_critterState = 3;
	_critterClock = phaseCount(critter, 1079);
}

// MainRoom_updateAni1049 (413440)
void MainRoom::updateCritter() {
	if (_room != _critterRoom)
		return;

	if (_critterClock)
		_critterClock--;

	if (_critterClock)
		return;

	int next = 6;
	const int roll = randomNumber() % 100;

	switch (_critterState) {
	case 1:
	case 4:
		if (roll >= 75)
			next = 4;
		else if (roll >= 50)
			next = 2;
		break;

	case 2:
	case 3:
	case 8:
		if (roll >= 80)
			next = 7;
		else if (roll >= 65)
			next = 1;
		else if (roll >= 50)
			next = 3;
		break;

	case 5:
		next = 8;
		break;

	case 7:
		next = 5;

		if (roll < 33)
			sendGlobal(_game, 1309);
		else if (roll < 66)
			sendGlobal(_game, 1315);
		else
			sendGlobal(_game, 1318);
		break;

	default:
		break;
	}

	if (!_idleState) {
		if (next == 7)
			next = 3;
		else if (next == 4)
			next = 6;
	}

	if (next == 6) {
		_critterClock = 6;
		return;
	}

	static const uint16 movements[9] = { 0, 1078, 1074, 1079, 1077, 1073, 0, 1075, 1076 };
	AniObject *critter = aniOf(_game, kCritter);

	// crash guard: the original takes the animation without a test
	if (!critter)
		return;

	_critterClock = phaseCount(critter, movements[next]);
	Ani::startAnim(critter, movements[next], 0);
	_critterState = next;
}

// MainRoom_updateDogCatchUp (413B10)
void MainRoom::updateDogCatchUp() {
	if (_dogState != 3 && _dogState != 10)
		return;

	AniObject *dog = aniOf(_game, kDog);
	AniObject *boy = aniOf(_game, kBoy);

	// crash guard: the original takes the animations without a test
	if (!dog || !boy)
		return;

	const int dogX = dog->pivotX();
	const int boyX = boy->pivotX();
	const int dy = dog->pivotY() + Ani::currentSize(dog).y / 2 - (boy->pivotY() + Ani::currentSize(boy).y / 2);

	if (dy * dy + (dogX - boyX) * (dogX - boyX) >= 4900)
		return;

	Ani::queueMessageQueue(boy, nullptr);
	Ani::queueMessageQueue(dog, nullptr);
	cancelAniQueue(kDog);

	int movement = 0;

	switch (_dogWalker._movement) {
	case 768:
		movement = 772;
		break;

	case 769:
		movement = 776;
		break;

	case 793:
		movement = 796;
		break;

	case 794:
		movement = 799;
		break;

	default:
		break;
	}

	// crash guard: the original starts the movement with the position of the boy as its id
	if (movement)
		Ani::startAnimEx(dog, movement, 0);

	_catch = 3;
	Ani::gotoMovementEnd(boy);
	Ani::queueMessageQueue(boy, nullptr);
	Ani::stopAnim(boy);
	Ani::stopAnimPlain(boy);
	cancelAniQueue(kBoy);
	Ani::startAnimEx(boy, dogX > boyX ? 1092 : 1095, 0);

	if (_idleState == 2) {
		SoundList *list = _game._sound.list(_game._scene->_sceneId);
		Sound *sound = list ? list->byId(kIdleSound[_idleVariant]) : nullptr;

		if (sound)
			sound->release();

		_idleState = 0;
	}

	_state = 6;
	_dogState = 5;
}

// MainRoom_updateChase (416550)
void MainRoom::updateChase() {
	if (_catch != 3 || randomNumber() % 12)
		return;

	AniObject *third = aniOf(_game, kThird);

	// crash guard: the original takes the animation without a test
	if (!third)
		return;

	const int *zoneWall = kWalls[_zone];
	const Common::Point corner(zoneWall[2], zoneWall[3]);
	Common::Point best(0, 0);

	for (int k = 0; k < kSegments; k++) {
		if (sharedCorner(k, _zone) != corner)
			continue;

		const int *wall = kWalls[k];
		Common::Point other;

		if (wall[0] == corner.x && wall[1] == corner.y)
			other = Common::Point(wall[2], wall[3]);
		else
			other = Common::Point(wall[0], wall[1]);

		Common::Point far;

		if (zoneWall[0] == corner.x && zoneWall[1] == corner.y)
			far = Common::Point(zoneWall[2], zoneWall[3]);
		else
			far = Common::Point(zoneWall[0], zoneWall[1]);

		if (g_ngi->_sceneRect.contains(far.x, far.y))
			continue;

		bool take = false;

		if (far.x > corner.x) {
			if (far.y > corner.y && other.x < corner.x)
				take = other.y < corner.y;

			if (far.y < corner.y && other.x < corner.x && other.y > corner.y)
				take = true;
		}

		if (far.x < corner.x) {
			if (far.y > corner.y && other.x > corner.x && other.y < corner.y)
				take = true;

			if (far.y < corner.y && other.x > corner.x && other.y > corner.y)
				take = true;
		}

		if (take)
			best = far;
	}

	if (!best.x && !best.y)
		best = corner;

	int movement = 0;
	int statics = 0;

	if (best.x > _boyX && best.y > _boyY) {
		movement = 802;
		statics = 17168;
		_catchMovement = 803;
	}

	if (best.x > _boyX && best.y < _boyY) {
		movement = 801;
		statics = 17164;
		_catchMovement = 804;
	}

	if (best.x < _boyX && best.y < _boyY) {
		movement = 779;
		statics = 780;
		_catchMovement = 781;
	}

	if (best.x < _boyX && best.y > _boyY) {
		movement = 783;
		statics = 784;
		_catchMovement = 785;
	}

	// crash guard: the original runs the walk with leftovers when the animal is level with the boy
	if (!movement)
		return;

	Ani::setStaticsAt(third, best.x, best.y, movement, 0);
	third->_z = 50;

	const int dy = _boyY - best.y;
	const int dx = _boyX - best.x;
	const double length = sqrt(static_cast<double>(static_cast<uint>(dy * dy + dx * dx)));
	int x = static_cast<int>(static_cast<double>(dx) / length * 100.0 + best.x);
	int y = static_cast<int>(static_cast<double>(dy) / length * 100.0 + best.y);

	for (int i = 0; !g_ngi->_sceneRect.contains(x, y) && i < 3; i++) {
		x = static_cast<int>(static_cast<double>(dx) / length * 100.0 + x);
		y = static_cast<int>(static_cast<double>(dy) / length * 100.0 + y);
	}

	MessageQueue *queue = Ani::makeRunQueueTo(third, x, y, movement, statics);

	// crash guard: the original adds the command to a queue that may be missing
	if (queue) {
		queue->addCommandToEnd(new Command(kThird, 17, 2004, 0, 0, 0, 1, 0, 0, 0));
		runOnObject(third, queue);
	}

	_catch = 2;
}

} // End of namespace Halge

} // End of namespace NGI
