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

#include "common/system.h"
#include "graphics/cursorman.h"
#include "hollywood/runaway/runaway1/presentation.h"
#include "hollywood/runaway/runaway3/engine.h"
#ifdef USE_BINK
#include "video/bink_decoder.h"
#endif

namespace Hollywood {
namespace Runaway3 {

bool RunawayEngine::waitMovie(uint ms) {
	const uint32 start = _system->getMillis();
	while (running() && _system->getMillis() - start < ms) {
		if (poll(false))
			return false;
		_system->delayMillis(5);
	}
	return running();
}

bool RunawayEngine::fadeMovie(uint duration, bool fadeIn) {
	Graphics::ManagedSurface frame;
	frame.copyFrom(_screen);
	const uint32 start = _system->getMillis();
	while (running()) {
		const uint elapsed = MIN<uint>(_system->getMillis() - start, duration);
		_screen.blitFrom(frame);
		dimRunawaySurface(*_screen.surfacePtr(), fadeIn ? elapsed : duration - elapsed, duration);
		drawSubtitle();
		present(_screen);
		if (elapsed == duration)
			return true;
		if (!waitMovie(10))
			break;
	}
	return false;
}

void RunawayEngine::movieCue(const char *file, uint frame) {
	// Most movie subtitles use the current room's dialogue bank.
	struct MovieLine {
		byte movie;
		uint16 frame;
		int8 row;
		byte variant;
	};
	static const MovieLine chapter1[] = {
		{1, 1, 90, 0}, {1, 50, 91, 0}, {1, 131, 90, 1}, {1, 322, 91, 1},
		{1, 451, 91, 4}, {1, 626, 91, 5}, {1, 730, 93, 99},
		{2, 1, 0, 5}, {2, 170, 0, 11}, {2, 350, 0, 6}, {2, 450, 0, 7},
		{2, 520, -1, 0},
		{3, 177, 37, 2}, {3, 456, 37, 3}, {3, 600, 37, 4}, {6, 4, 95, 21},
		{6, 89, 94, 21}, {6, 156, 95, 22}, {6, 357, -1, 0}, {7, 153, 18, 5},
		{7, 372, 18, 7}, {7, 414, -1, 0}, {8, 127, 93, 7}, {8, 386, 93, 8},
		{8, 501, 92, 9}, {8, 547, 93, 10}, {8, 654, 93, 11}, {8, 740, 93, 12},
		{8, 798, -1, 0},
		{10, 548, 22, 13}, {10, 681, 22, 14}, {10, 742, 22, 15}, {10, 954, 22, 16},
		{10, 1030, -1, 0},
		{11, 48, 8, 2}, {11, 96, 8, 4}, {11, 271, 8, 5}, {11, 470, 8, 11},
		{11, 596, 8, 10}, {11, 655, -1, 0},
		{12, 376, 0, 50}, {12, 419, 0, 51}, {12, 567, 0, 52}, {12, 631, 0, 53},
		{12, 783, 0, 54}, {12, 841, 0, 55}, {12, 900, -1, 0},
		{13, 48, 91, 0}, {13, 196, 90, 1}, {13, 222, 91, 1}, {13, 420, 90, 2},
		{13, 499, 91, 2}, {13, 593, -1, 0}, {13, 626, 91, 4}, {13, 758, -1, 0},
		{14, 69, 50, 40}, {14, 163, 50, 31}, {14, 225, 50, 30}, {14, 258, 50, 37},
		{14, 422, 50, 32}, {14, 815, 50, 33}, {14, 908, 50, 34}, {14, 992, 50, 35},
		{14, 1029, 50, 36}, {14, 1187, 50, 20}, {14, 1262, 50, 22}, {14, 1331, 50, 23},
		{14, 1405, -1, 0}, {14, 1415, 50, 20}, {14, 1487, 50, 22}, {14, 1557, 50, 23},
		{14, 1634, -1, 0},
		{15, 170, 42, 1}, {15, 250, -1, 0},
		{16, 206, 90, 0}, {16, 258, 90, 1}, {16, 310, 90, 2}, {16, 348, 90, 3},
		{16, 412, 90, 4}, {16, 516, 90, 5}, {16, 547, 90, 10}, {16, 608, 90, 11},
		{16, 690, 90, 12}, {16, 772, 90, 13}, {16, 812, 90, 14}, {16, 857, 90, 15},
		{16, 900, 90, 16}, {16, 920, 90, 17}, {16, 980, 90, 20}, {16, 1040, 90, 21},
		{16, 1100, 90, 22}, {16, 1125, 90, 23}, {16, 1190, 90, 24}, {16, 1230, -1, 0},
		{16, 1490, 90, 30}, {16, 1616, -1, 0}, {16, 1702, 90, 32}, {16, 1725, 90, 33},
		{16, 1760, 90, 34}, {16, 1805, -1, 0}, {16, 2057, 90, 36}, {16, 2163, 90, 37},
		{16, 2220, -1, 0},
		{20, 100, -1, 0}, {20, 503, 60, 10}, {20, 577, 60, 11}, {20, 676, 60, 12},
		{20, 760, -1, 0}, {20, 1009, 60, 19}, {20, 1070, -1, 0}, {20, 1097, 60, 20},
		{20, 1259, 60, 21}, {20, 1313, 60, 22}, {20, 1359, 60, 23}, {20, 1417, 60, 24},
		{20, 1524, 60, 19}, {20, 1545, -1, 0}, {20, 1889, 60, 30}, {20, 1995, 60, 31},
		{20, 2125, 60, 32}, {20, 2166, 60, 33}, {20, 2204, 60, 34}, {20, 2237, 60, 35},
		{20, 2306, -1, 0},
		{21, 150, 60, 40}, {21, 194, 60, 41}, {21, 226, 60, 42}, {21, 261, 60, 43},
		{21, 336, 60, 44}, {21, 383, 60, 45}, {21, 413, 60, 46}, {21, 471, 60, 47},
		{21, 542, 60, 48}, {21, 600, -1, 0}, {21, 976, 60, 50}, {21, 1052, 60, 51},
		{21, 1080, -1, 0}, {21, 1158, 60, 52}, {21, 1216, 60, 53}, {21, 1266, 60, 54},
		{21, 1340, 60, 55}, {21, 1366, -1, 0}
	};
	static const MovieLine chapter2[] = {
		{2, 34, 31, 50}, {2, 220, -1, 0},
		{4, 52, 90, 0}, {4, 100, -1, 0}, {4, 392, 90, 1}, {4, 449, -1, 0}, {4, 524, 90, 2},
		{4, 640, 90, 3}, {4, 660, -1, 0},
		{5, 27, 5, 26}, {5, 87, 5, 27}, {5, 110, -1, 0}, {5, 204, 5, 30}, {5, 356, -1, 0},
		{5, 767, 5, 32}, {5, 882, 5, 31}, {5, 908, -1, 0}, {5, 983, 5, 33}, {5, 1024, -1, 0},
		{5, 1104, 56, 34}, {5, 1258, 56, 35}, {5, 1342, 56, 36}, {5, 1431, 56, 37}, {5, 1466, -1, 0},
		{5, 1528, 56, 38}, {5, 1570, 56, 39}, {5, 1644, 56, 40}, {5, 1696, 56, 41}, {5, 1848, -1, 0},
		{9, 29, 0, 30}, {9, 80, 0, 31}, {9, 159, 0, 32}, {9, 168, -1, 0}, {9, 201, 0, 33},
		{9, 331, 0, 34}, {9, 384, 0, 35}, {9, 448, 0, 36}, {9, 520, -1, 0}, {9, 536, 0, 37},
		{9, 635, 0, 38}, {9, 758, 0, 39}, {9, 800, -1, 0},
		{10, 107, 0, 0}, {10, 155, 0, 1}, {10, 279, -1, 0}, {10, 644, 0, 2}, {10, 800, -1, 0},
		{11, 16, 91, 20}, {11, 89, -1, 0}, {11, 153, 91, 0}, {11, 195, -1, 0},
		{12, 2, 0, 3}, {12, 75, 0, 4}, {12, 92, 0, 5}, {12, 104, -1, 0}, {12, 140, 0, 6},
		{12, 175, -1, 0},
		{15, 159, 3, 10}, {15, 290, -1, 0},
		{16, 9, 0, 30}, {16, 86, 0, 31}, {16, 130, 0, 32}, {16, 140, -1, 0}, {16, 334, 0, 40},
		{17, 17, 96, 93}, {17, 140, 96, 94}, {17, 274, 96, 95}, {17, 360, 96, 96}, {17, 480, 96, 97},
		{17, 570, -1, 0},
		{19, 60, 10, 2}, {19, 100, -1, 0}, {19, 152, 10, 3}, {19, 180, -1, 0},
		{22, 4, 0, 0}, {22, 95, 0, 1}, {22, 240, 0, 2}, {22, 360, 0, 3}, {22, 510, 0, 4},
		{22, 576, 0, 5}, {22, 630, 0, 6}, {22, 653, -1, 0},
		{23, 89, 0, 0}, {23, 140, 0, 2}, {23, 210, -1, 0}, {23, 360, 0, 1}, {23, 449, -1, 0},
		{23, 952, 0, 10}, {23, 1090, -1, 0},
		{24, 14, 0, 20}, {24, 70, -1, 0}, {24, 144, 0, 22}, {24, 198, 0, 23}, {24, 264, -1, 0},
		{24, 392, 0, 25}, {24, 420, 0, 26}, {24, 490, -1, 0},
		{25, 341, 0, 16}, {25, 461, 0, 17}, {25, 510, 0, 18}, {25, 532, 0, 19}, {25, 570, 0, 20},
		{25, 635, -1, 0},
		{26, 1, 9, 0}, {26, 133, -1, 0},
		{27, 19, 50, 0}, {27, 74, 50, 1}, {27, 145, 50, 2}, {27, 200, -1, 0}, {27, 398, 50, 3},
		{27, 482, 50, 10}, {27, 527, -1, 0}, {27, 1271, 50, 11}, {27, 1325, 50, 12}, {27, 1337, 50, 14},
		{27, 1361, 50, 15}, {27, 1371, 50, 20}, {27, 1464, 50, 22}, {27, 1536, -1, 0}, {27, 1629, 50, 30},
		{27, 1669, 50, 31}, {27, 1723, 50, 32}, {27, 1756, 50, 33}, {27, 1800, -1, 0},
		{28, 574, 0, 6}, {28, 645, -1, 0}, {28, 700, 0, 10}, {28, 728, -1, 0}, {28, 736, 0, 11},
		{28, 808, 0, 12}, {28, 862, 0, 13}, {28, 900, -1, 0}, {28, 937, 0, 7}, {28, 997, 0, 8},
		{28, 1107, 0, 9}, {28, 1264, 0, 20}, {28, 1441, 0, 26}, {28, 1537, 0, 21}, {28, 1681, 0, 22},
		{28, 1771, 0, 23}, {28, 1903, 0, 24}, {28, 2001, 0, 27}, {28, 2130, 0, 25}, {28, 2265, -1, 0},
		{29, 2, 80, 5}, {29, 70, 80, 6}, {29, 110, 80, 8}, {29, 235, 80, 9}, {29, 340, 80, 10},
		{30, 42, 70, 4}, {30, 290, 70, 5}, {30, 472, 70, 6}, {30, 541, 70, 7}, {30, 586, -1, 0},
		{31, 38, 0, 50}, {31, 66, 0, 51}, {31, 178, 0, 52}, {31, 299, 0, 53}, {31, 343, 0, 54},
		{31, 454, 0, 55}, {31, 551, 0, 56}, {31, 686, 0, 59}, {31, 747, 0, 60}, {31, 779, -1, 0},
		{31, 859, 0, 71}, {31, 907, 0, 72}, {31, 945, -1, 0}
	};
	static const MovieLine chapter3[] = {
		{1, 20, 0, 0}, {1, 60, 0, 1}, {1, 101, 0, 2}, {1, 135, 0, 3},
		{1, 192, 0, 4}, {1, 212, 0, 10}, {1, 302, 0, 11}, {1, 530, 0, 12},
		{1, 652, 0, 13}, {1, 776, 0, 14}, {1, 861, 0, 15}, {1, 983, 0, 16},
		{1, 1024, 0, 24}, {1, 1051, 0, 25}, {1, 1099, 0, 17}, {1, 1263, 0, 18},
		{1, 1330, 0, 19}, {1, 1517, 0, 20}, {1, 1603, 0, 21}, {1, 1706, 0, 22},
		{1, 1814, 0, 23}, {1, 1922, -1, 0},
		{3, 4, 92, 50}, {3, 32, 92, 51}, {3, 100, 93, 51}, {3, 177, 92, 52},
		{3, 205, 93, 52}, {3, 247, 93, 53}, {3, 344, 93, 54}, {3, 436, 92, 54},
		{3, 450, -1, 0},
		{4, 10, 99, 0}, {4, 48, 99, 1}, {4, 200, -1, 0}, {4, 319, 99, 2},
		{4, 431, 99, 3}, {4, 624, 99, 4}, {4, 683, -1, 0}, {4, 914, 99, 12},
		{4, 1035, 99, 13}, {4, 1082, 99, 14}, {4, 1106, 99, 15}, {4, 1132, 99, 16},
		{4, 1179, 99, 17}, {4, 1203, 99, 18}, {4, 1245, 99, 19}, {4, 1307, 99, 23},
		{4, 1375, 99, 20}, {4, 1459, -1, 0}, {4, 1568, 99, 21}, {4, 1590, -1, 0},
		{6, 42, 17, 10}, {6, 82, 17, 11}, {6, 170, 17, 20}, {6, 302, 17, 21},
		{6, 377, 17, 22}, {6, 444, 17, 23}, {6, 473, 17, 24}, {6, 488, 17, 25},
		{6, 518, 17, 26}, {6, 656, 17, 27}, {6, 844, 17, 28}, {6, 902, 17, 30},
		{6, 982, 17, 31}, {6, 1014, 17, 40}, {6, 1126, 17, 41}, {6, 1166, -1, 0},
		{7, 11, 70, 0}, {7, 36, 70, 1}, {7, 82, 70, 2}, {7, 120, 70, 3},
		{7, 180, 70, 4}, {7, 224, 70, 5}, {7, 256, 70, 6}, {7, 297, 70, 7},
		{7, 348, 70, 8}, {7, 400, 70, 9}, {7, 481, 70, 10}, {7, 533, 70, 11},
		{7, 570, 70, 12}, {7, 605, -1, 0}, {7, 659, 70, 20}, {7, 697, 70, 21},
		{7, 738, 70, 22}, {7, 785, 70, 23}, {7, 921, 70, 24}, {7, 989, 70, 25},
		{7, 1176, 70, 26}, {7, 1390, 70, 27}, {7, 1447, 70, 28}, {7, 1635, 70, 29},
		{7, 1770, 70, 30}, {7, 1868, -1, 0}, {7, 1933, 70, 31}, {7, 1970, 70, 32},
		{7, 2070, -1, 0}, {7, 2160, 70, 50}, {7, 2217, 70, 51}, {7, 2261, 70, 52},
		{7, 2285, 70, 53}, {7, 2469, 70, 54}, {7, 2573, 70, 55}, {7, 2622, 70, 56},
		{7, 2776, 70, 60}, {7, 2873, 70, 61}, {7, 2970, 70, 62}, {7, 3032, 70, 63},
		{7, 3095, 70, 64}, {7, 3177, -1, 0}, {7, 3235, 70, 65}, {7, 3296, -1, 0},
		{7, 3678, 70, 70}, {7, 3818, 70, 71}, {7, 3860, -1, 0}, {7, 4286, 70, 72},
		{7, 4390, -1, 0}, {7, 4607, 70, 73}, {7, 4723, 70, 74}, {7, 4850, -1, 0},
		{7, 5137, 70, 75}, {7, 5328, 70, 76}, {7, 5366, 70, 80}, {7, 5390, 70, 81},
		{7, 5411, -1, 0}, {7, 5473, 70, 82}, {7, 5526, -1, 0}, {7, 5681, 70, 83},
		{7, 5717, 70, 84}, {7, 5757, -1, 0}, {7, 5848, 70, 85}, {7, 5905, -1, 0},
		{9, 29, 80, 0}, {9, 105, 80, 1}, {9, 166, 80, 2}, {9, 235, 80, 3},
		{9, 361, 80, 4}, {9, 527, 80, 5}, {9, 677, 80, 6}, {9, 866, 80, 7},
		{9, 951, 80, 8}, {9, 1108, 80, 9}, {9, 1230, 80, 10}, {9, 1433, 80, 11},
		{9, 1542, 80, 12}, {9, 1569, 80, 13}, {9, 1780, 80, 14}, {9, 1911, -1, 0},
		{10, 55, 99, 0}, {10, 127, 99, 1}, {10, 182, 99, 2}, {10, 200, -1, 0},
		{10, 207, 99, 3}, {10, 253, 99, 4}, {10, 264, 99, 5}, {10, 308, 99, 6},
		{10, 330, -1, 0},
		{17, 13, 92, 41}, {17, 44, -1, 0}
	};
	static const MovieLine chapterD[] = {
		{1, 97, 50, 0}, {1, 198, 50, 1}, {1, 284, 50, 2}, {1, 367, 50, 3}, {1, 462, 50, 4},
		{1, 500, -1, 0},
		{2, 48, 4, 0}, {2, 98, -1, 0},
		{3, 121, 50, 0}, {3, 165, 50, 1}, {3, 211, 50, 2}, {3, 240, 50, 3}, {3, 290, -1, 0},
		{3, 347, 50, 20}, {3, 432, 50, 21}, {3, 526, -1, 0}, {3, 541, 50, 34}, {3, 615, 50, 35},
		{3, 672, -1, 0},
		{4, 1, 99, 52}, {4, 60, 99, 53}, {4, 165, -1, 0}, {4, 244, 99, 54}, {4, 290, -1, 0},
		{4, 819, 99, 56}, {4, 880, -1, 0},
		{5, 40, 3, 10}, {5, 86, 3, 12}, {5, 154, -1, 0},
		{8, 20, 0, 50}, {8, 77, 0, 51}, {8, 144, 0, 52}, {8, 200, -1, 0}, {8, 243, 0, 53},
		{8, 274, -1, 0}, {8, 486, 0, 54}, {8, 520, -1, 0},
		{9, 45, 91, 0}, {9, 105, 90, 0}, {9, 117, -1, 0}, {9, 155, 91, 1}, {9, 300, -1, 0},
		{11, 400, 0, 13}, {11, 560, -1, 0},
		{12, 6, 31, 3}, {12, 105, 31, 4}, {12, 200, -1, 0},
		{13, 17, 0, 0}, {13, 170, 0, 1}, {13, 280, 0, 2}, {13, 370, -1, 0}, {13, 498, 0, 3},
		{13, 672, -1, 0},
		{18, 182, 6, 30}, {18, 221, 6, 31}, {18, 251, 6, 32}, {18, 317, 6, 33}, {18, 357, 6, 34},
		{18, 380, 6, 35}, {18, 407, 6, 36}, {18, 445, 6, 37}, {18, 480, 6, 38}, {18, 549, 6, 39},
		{18, 591, 6, 40}, {18, 620, -1, 0},
		{20, 10, 0, 12}, {20, 42, 0, 11}, {20, 110, 0, 14}, {20, 138, -1, 0},
		{22, 122, 91, 0}, {22, 302, -1, 0},
		{23, 1, 25, 10}, {23, 150, 25, 11}, {23, 310, -1, 0},
		{29, 186, 42, 3}, {29, 280, 42, 4}, {29, 342, -1, 0},
		{30, 109, 0, 60}, {30, 173, 0, 61}, {30, 246, 0, 62}, {30, 313, 0, 63}, {30, 349, 0, 64},
		{30, 455, 0, 65}, {30, 499, 0, 66}, {30, 635, 0, 67}, {30, 712, 0, 68}, {30, 854, 0, 69},
		{30, 913, 0, 70}, {30, 988, 0, 71}, {30, 1101, 0, 72}, {30, 1140, 0, 73}, {30, 1180, -1, 0},
		{31, 11, 0, 80}, {31, 65, 0, 89}, {31, 183, 0, 81}, {31, 250, 0, 82}, {31, 314, 0, 83},
		{31, 397, 0, 84}, {31, 431, 0, 85}, {31, 465, 0, 86}, {31, 490, 0, 87}, {31, 568, 0, 88},
		{31, 620, -1, 0},
		{32, 4, 30, 0}, {32, 139, 30, 1}, {32, 148, 30, 10}, {32, 218, 30, 11}, {32, 244, 30, 2},
		{32, 384, 30, 3}, {32, 450, -1, 0},
		{50, 1, 1, 11}, {50, 54, 1, 12}, {50, 110, 1, 13}, {50, 216, 1, 14}, {50, 276, -1, 0},
		{51, 3, 2, 11}, {51, 63, 2, 12}, {51, 164, 2, 13}, {51, 240, 2, 14}, {51, 325, -1, 0},
		{52, 3, 3, 11}, {52, 82, 3, 12}, {52, 142, 3, 13}, {52, 263, 3, 14}, {52, 369, -1, 0},
		{53, 3, 4, 11}, {53, 96, 4, 12}, {53, 274, 4, 13}, {53, 380, -1, 0},
		{54, 23, 5, 11}, {54, 137, 5, 12}, {54, 288, -1, 0},
		{55, 3, 6, 11}, {55, 72, 6, 12}, {55, 192, 6, 13}, {55, 254, -1, 0},
		{60, 4, 12, 11}, {60, 100, 12, 12}, {60, 200, -1, 0},
		{61, 23, 13, 11}, {61, 178, -1, 0}, {61, 317, 13, 12}, {61, 440, 13, 13}, {61, 535, -1, 0},
		{62, 99, 14, 11}, {62, 228, -1, 0},
		{63, 70, 15, 11},
		{64, 16, 16, 12}, {64, 190, -1, 0},
		{70, 1, 99, 10}, {70, 31, 31, 11}, {70, 127, 99, 12}, {70, 167, 31, 13}, {70, 200, 99, 14},
		{70, 248, 31, 15}, {70, 261, -1, 0}, {70, 283, 31, 16}, {70, 330, -1, 0},
		{71, 6, 70, 20}, {71, 40, 70, 21}, {71, 70, 70, 22}, {71, 104, 70, 23}, {71, 133, 70, 24},
		{71, 189, 70, 25}, {71, 223, -1, 0},
		{72, 4, 99, 30}, {72, 51, 99, 31}, {72, 75, 99, 32}, {72, 96, 99, 33}, {72, 147, 99, 34},
		{72, 220, -1, 0},
		{90, 523, -1, 0}, {90, 528, 90, 37},
		{91, 70, 91, 0}, {91, 120, 91, 1}, {91, 217, -1, 0}, {91, 284, 91, 2},
		{91, 320, 91, 3}, {91, 418, 91, 4}, {91, 440, 91, 5}, {91, 561, 91, 6},
		{91, 750, 91, 7}, {91, 840, 91, 8}, {91, 895, 91, 9}, {91, 919, 91, 10},
		{91, 1032, -1, 0}, {91, 1495, 91, 11}, {91, 1522, 91, 12}, {91, 1562, -1, 0},
		{91, 1588, 91, 13}, {91, 1651, 91, 14}, {91, 1742, 91, 15}, {91, 1869, 91, 16},
		{91, 1923, -1, 0}, {91, 1985, 91, 17}, {91, 2128, -1, 0}, {91, 3293, 91, 20},
		{91, 3408, 91, 21}, {91, 3533, -1, 0}, {91, 3945, 91, 22}, {91, 4036, 91, 23},
		{91, 4087, 91, 24}, {91, 4170, 91, 25}, {91, 4221, -1, 0}, {91, 4238, 91, 26},
		{91, 4373, 91, 27}, {91, 4470, -1, 0}, {91, 4482, 91, 28}, {91, 4589, 91, 29},
		{91, 4691, 91, 30}, {91, 4740, -1, 0}
	};
	static const MovieLine laundryReplay[] = {
		{31, 12, 0, 80}, {31, 64, 0, 89}, {31, 183, 0, 81}, {31, 250, 0, 82}, {31, 316, 0, 83},
		{31, 400, 0, 84}, {31, 431, 0, 85}, {31, 479, 0, 86}, {31, 503, 0, 87}, {31, 570, 0, 88},
		{31, 620, -1, 0}
	};
	if (!strcmp(file, "DATAVH00.000")) {
		if (frame == 75)
			_audio.play("RESOURCE.S00", 17, Audio::Mixer::kSFXSoundType, _effect, 128, true);
		else if (frame == 169)
			_effect.setVolume(255);
		else if (frame == 172)
			_audio.play("RESOURCE.S02", 80, Audio::Mixer::kSFXSoundType, _footstep, 190);
		else if (frame == 306)
			_audio.play("RESOURCE.S00", 14, Audio::Mixer::kSFXSoundType, _effect, 190, true);
		return;
	}
	if (!strcmp(file, "DATAVZ00.000")) {
		creditsCue(frame);
		return;
	}
	if (!strcmp(file, "DATAVZ03.000") && frame == 160)
		_audio.play("RESOURCE.S02", 5, Audio::Mixer::kMusicSoundType, _music, 100);
	const bool cemetery = !strncmp(file, "DATAVA", 6);
	const bool hospital = !strncmp(file, "DATAVB", 6);
	const bool cabin = !strncmp(file, "DATAVC", 6);
	const bool ending = !strncmp(file, "DATAVD", 6);
	if (!cemetery && !hospital && !cabin && !ending)
		return;

	const uint movie = (file[6] - '0') * 10 + file[7] - '0';
	if (cemetery && movie == 7) {
		if (frame == 100)
			_audio.play(soundBank(), 19, Audio::Mixer::kMusicSoundType, _music, 90, true);
		if (frame == 211)
			playEffect(60);
	} else if (cemetery && movie == 8 && frame == 380) {
		_audio.play(soundBank(), 40, Audio::Mixer::kSFXSoundType, _ambientVoice, 75, true);
	} else if (cemetery && movie == 12 && frame == 893) {
		_audio.play(soundBank(), 125, Audio::Mixer::kSFXSoundType, _effect, 153);
	} else if (cemetery && movie == 20) {
		openingCue(frame);
	} else if (cemetery && movie == 21 && frame == 1) {
		_audio.play(soundBank(), 15, Audio::Mixer::kMusicSoundType, _music, 179);
	} else if (hospital && movie == 20) {
		if (frame == 17 || frame == 35 || frame == 118 || frame == 129 || frame == 136 || frame == 151)
			playEffect(178 + _random.getRandomNumber(2));
		else if (frame == 50)
			playEffect(101);
		else if (frame == 104)
			playEffect(100);
		else if (frame == 520)
			playEffect(77);
		else if (frame == 580)
			playEffect(182);
		if (_speaking && _system->getMillis() - _speechStart >= _audio.lineDuration())
			finishSpeech();
	} else if (hospital && movie == 23) {
		if (frame == 740)
			_audio.play(soundBank(), 200, Audio::Mixer::kMusicSoundType, _music, 179);
		if (frame == 1100)
			_audio.play(soundBank(), 4, Audio::Mixer::kSFXSoundType, _ambience[0], 0, true);
		if (frame > 1100 && frame <= 1124)
			_ambience[0].setVolume(kTreatmentVolume * (frame - 1100) / 24);
	} else if (cabin && movie == 5) {
		if (frame == 51 || frame == 74 || frame == 116)
			playEffect(frame == 51 ? 60 : frame == 74 ? 61 : 59);
		// Gina peers back into the well after the arrow hits the boot.
		if (_restoredContent && frame == 160) {
			const int index = _audio.findLine(lineId(10, 10));
			_speaking = index >= 0 && _audio.playLine(index, _subtitle);
			_speechStart = _system->getMillis();
		} else if (frame > 160 && _speaking && _system->getMillis() - _speechStart >= _audio.lineDuration()) {
			finishSpeech();
		}
	} else if (cabin && movie == 9 && frame == 1) {
		playMusicCue(17);
	} else if (cabin && movie == 18 && frame == 792) {
		playMusicCue(19);
	} else if (cabin && movie == 7 && frame == 1) {
		playMusicCue(18);
	} else if (ending && movie == 0 && frame == 3267) {
		playEffect(115);
	} else if (ending && movie == 4 && frame <= 48) {
		_music.setVolume(100 * (48 - frame) / 48);
	} else if (ending && movie == 16 && frame == 1) {
		playEffect(4);
	} else if (ending && movie == 19 && (frame == 4 || frame == 10)) {
		playEffect(frame == 4 ? 68 : 69);
	} else if (ending && movie == 27 && frame == 80) {
		playEffect(40);
	} else if (ending && movie == 28 && (frame == 1 || frame % 40 == 0)) {
		playEffect(41);
	} else if (ending && movie == 32 && frame <= 24) {
		_music.setVolume(153 * (24 - frame) / 24);
		_musicCue.setVolume(179 * (24 - frame) / 24);
		for (SoundChannel &channel : _ambience)
			channel.setVolume(204 * (24 - frame) / 24);
	} else if (ending && movie >= 91) {
		endingCue(movie, frame);
	}

	const MovieLine *cues = cemetery ? chapter1 : hospital ? chapter2 : cabin ? chapter3 : chapterD;
	uint count = cemetery ? ARRAYSIZE(chapter1) : hospital ? ARRAYSIZE(chapter2) :
		cabin ? ARRAYSIZE(chapter3) : ARRAYSIZE(chapterD);
	if (ending && movie == 31 && _state.flags[kTalkedToGina]) {
		cues = laundryReplay;
		count = ARRAYSIZE(laundryReplay);
	}
	for (uint i = 0; i < count; ++i) {
		const MovieLine &cue = cues[i];
		if (cue.movie != movie || cue.frame != frame)
			continue;
		_subtitle.clear();
		if (cue.row >= 0) {
			uint32 id = lineId(cue.row, cue.variant);
			if (ending && movie == 13)
				id = 60200000 + cue.variant * 10;
			else if (ending && movie == 90)
				id = 41090000 + cue.variant * 10;
			else if (hospital && movie == 15 && _demo)
				id = lineId(3, 70);
			const int index = _audio.findLine(id);
			if (index < 0)
				break;
			// These lines continue past the last frame of their movies.
			// The voices are in the speech archive.
			if ((cemetery && ((movie == 1 && frame == 730) || (movie == 3 && frame == 600))) ||
					(hospital && movie == 16 && frame == 334)) {
				_npc = movie == 1;
				_speaking = _audio.playLine(index, _subtitle);
				_speechStart = _system->getMillis();
			} else {
				_audio.readLine(index, _subtitle);
			}
		}
		break;
	}
}

bool RunawayEngine::playMovieRange(const char *file, uint first, uint last) {
	return playMovie(file, first, 0, 0, last - first);
}

void RunawayEngine::playNarratedMovie(const char *file, uint frame, uint row, uint variant) {
	// Both restored voice-overs consist of two consecutive lines.
	const uint32 speech = lineId(row, variant);
	if (hasRestoredLines(speech, 2))
		playMovie(file, 0, speech, 0, 0, frame, {lineId(row, variant + 1)});
	else
		playMovie(file);
}

bool RunawayEngine::playMovie(const char *file, uint first, uint32 speech, uint hold, uint last,
                              uint speechDelay, const Common::Array<uint32> &following) {
#ifdef USE_BINK
	if (!running())
		return false;
	Video::BinkDecoder decoder;
	if (!decoder.loadFile(Common::Path(file)) || !decoder.setOutputPixelFormat(_screen.format)) {
		fail("Cannot open a Runaway 3 movie");
		return false;
	}
	for (uint i = 1; i < decoder.getAudioTrackCount(); ++i)
		decoder.setAudioTrackMute(i, false);
	if (first > 1 && !decoder.seekToFrame(first - 1)) {
		fail("Cannot seek to a Runaway 3 movie frame");
		return false;
	}
	Common::Rect bounds(decoder.getWidth(), decoder.getHeight());
	bounds.clip(_screen.w, _screen.h);
	CursorMan.showMouse(false);
	if (!_speaking)
		_npc = false;
	int voice = speech ? _audio.findLine(speech) : -1;
	uint32 voiceStart = 0;
	uint nextLine = 0;
	// Delayed speech over a full movie leaves the picture and its own cues running.
	const bool narration = speech && !first && speechDelay;
	// The tent close-ups loop for the duration of a spoken line. Brian's
	// five close-ups occupy separate ranges of the same movie.
	const bool loopVoice = speech && !narration && (!first || !strcmp(file, "DATAVD28.000"));
	uint loopEnd = first ? first + last : decoder.getFrameCount();
	const bool inventoryCues = !strcmp(file, "DATAVD00.000");
	if (loopVoice && voice >= 0 && _audio.playLine(voice, _subtitle))
		voiceStart = _system->getMillis();
	// The password sequence advances by one frame per typed character.
	const bool typing = first == 1268 && !strcmp(file, "DATAVC06.000");
	const bool hasAudio = decoder.getAudioTrackCount() > 0;
	const bool canSkipFrames = (!speech || narration) && !typing && hasAudio;
	bool skippedFrame = false;
	bool skipped = false;
	const Graphics::Surface *still = nullptr;
	while (running() && !decoder.endOfVideo()) {
		if (poll(false)) {
			skipped = true;
			if (_speaking) {
				_audio.stopSpeech();
				_speaking = false;
			}
			break;
		}
		if ((still || ((loopVoice || narration) && voiceStart)) &&
				_system->getMillis() - voiceStart >= _audio.lineDuration()) {
			// Finish all fragments of the current line before starting the next one.
			int next = -1;
			if (voice >= 0 && _audio.lineId(voice + 1) / 10 == speech / 10) {
				next = voice + 1;
			} else if (nextLine < following.size()) {
				speech = following[nextLine++];
				next = _audio.findLine(speech);
			}
			if (next >= 0 && _audio.playLine(next, _subtitle)) {
				voice = next;
				voiceStart = _system->getMillis();
				if (still) {
					_screen.copyRectToSurface(*still, 0, 0, bounds);
					drawSubtitle();
					present(_screen);
				}
			} else if (narration) {
				voiceStart = 0;
				_subtitle.clear();
			} else if (still && hold < last) {
				decoder.pauseVideo(false);
				still = nullptr;
				_subtitle.clear();
			} else {
				break;
			}
		}
		if (!still && decoder.needsUpdate()) {
			const Graphics::Surface *image = decoder.decodeNextFrame();
			// Queue the first packet of every audio track before starting the mixer.
			if (!decoder.isPlaying())
				decoder.start();
			const uint frame = decoder.getCurFrame() + 1;
			if (image) {
				// Tarantula occasionally restarts her close-up before the sound on frame 80.
				if (frame == 1 && !strcmp(file, "DATAVD27.000"))
					loopEnd = _random.getRandomNumber(7) ? 100 : 76;
				if (loopVoice || !first || !speech || inventoryCues)
					movieCue(file, frame);
				if (speech && !loopVoice && frame == first + speechDelay) {
					if (voice >= 0)
						_audio.playLine(voice, _subtitle);
					voiceStart = _system->getMillis();
				}
				if (narration && hasAudio) {
					// Ease the soundtrack down under the narration and back up over six frames.
					const int volume = decoder.getVolume();
					const int target = voiceStart ? 153 : 255;
					if (volume != target)
						decoder.setVolume(volume + CLIP(target - volume, -17, 17));
				}
				if (first && speech && !loopVoice && frame == first + hold) {
					// The decoder owns the current image until the next decode.
					decoder.pauseVideo(true);
					still = image;
				}
				// If another frame is due, keep feeding the mixer. Never skip two in a row.
				skippedFrame = canSkipFrames && !skippedFrame && frame > MAX<uint>(first, 1) &&
					(!first || frame < first + last) && decoder.needsUpdate();
				if (skippedFrame)
					continue;
				_screen.copyRectToSurface(*image, 0, 0, bounds);
				drawSubtitle();
				present(_screen);
				if (typing) {
					playEffect(81 + _random.getRandomNumber(3));
					if (!waitMovie(300)) {
						skipped = true;
						break;
					}
				}
				if (loopVoice && voiceStart && frame == loopEnd) {
					if (!decoder.seekToFrame(first ? first - 1 : 0))
						break;
				} else if (first && frame >= first + last && !still) {
					break;
				}
			}
		} else {
			_system->delayMillis(5);
		}
	}
	decoder.stop();
	if (speech)
		_audio.stopSpeech();
	if (!_speaking)
		_subtitle.clear();
	return !skipped && running();
#else
	return false;
#endif
}

} // End of namespace Runaway3
} // End of namespace Hollywood
