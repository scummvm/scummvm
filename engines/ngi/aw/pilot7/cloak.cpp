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
#include "ngi/gameloader.h"
#include "ngi/messages.h"
#include "ngi/objects.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/aw/pilot7/pilot7.h"
#include "ngi/aw/pilot7/framework.h"

namespace NGI {

namespace Pilot7 {

namespace {

enum {
	SC_CK_301 = 301,
	SC_CK_302 = 302,
	SC_CK_303 = 303,
	SC_CK_304 = 304,
	SC_CK_305 = 305,
	SC_CK_306 = 306,
	SC_CK_307 = 307,
	SC_CK_308 = 308,
	SC_CK_309 = 309,
	SC_CK_310 = 310,
	SC_CK_311 = 311,
	SC_CK_312 = 312,
	SC_CK_313 = 313,
	SC_CK_314 = 314,
	SC_CK_315 = 315,
	SC_CK_316 = 316,
	SC_CK_317 = 317,
	SC_CK_318 = 318,
	SC_CK_319 = 319,
	SC_CK_320 = 320,
	SC_CK_379 = 379,
	ANI_CK_333 = 333,
	ANI_CK01_1064 = 1064,
	ANI_CK01_1074 = 1074,
	ANI_CK01_1078 = 1078,
	ANI_CK01_1093 = 1093,
	ANI_CK01_1099 = 1099,
	ANI_CK01_1106 = 1106,
	ANI_CK02_1120 = 1120,
	ANI_CK02_1124 = 1124,
	ANI_CK02_1139 = 1139,
	ANI_CK02_1145 = 1145,
	ANI_CK02_1152 = 1152,
	ANI_CK02_1159 = 1159,
	ANI_CK02_3485 = 3485,
	ANI_CK03_1916 = 1916,
	ANI_CK03_1926 = 1926,
	ANI_CK03_1937 = 1937,
	ANI_CK03_1943 = 1943,
	ANI_CK03_1950 = 1950,
	ANI_CK03_1960 = 1960,
	ANI_CK03_3490 = 3490,
	ANI_CK04_1785 = 1785,
	ANI_CK04_1795 = 1795,
	ANI_CK04_1806 = 1806,
	ANI_CK04_1813 = 1813,
	ANI_CK04_1819 = 1819,
	ANI_CK04_1829 = 1829,
	ANI_CK04_3494 = 3494,
	ANI_CK05_1837 = 1837,
	ANI_CK05_1850 = 1850,
	ANI_CK05_1854 = 1854,
	ANI_CK05_1857 = 1857,
	ANI_CK05_1874 = 1874,
	ANI_CK05_3499 = 3499,
	ANI_CK06_2413 = 2413,
	ANI_CK06_2415 = 2415,
	ANI_CK06_2416 = 2416,
	ANI_CK06_2417 = 2417,
	ANI_CK06_2472 = 2472,
	ANI_CK06_2487 = 2487,
	ANI_CK06_3504 = 3504,
	ANI_CK07_2464 = 2464,
	ANI_CK07_2511 = 2511,
	ANI_CK07_2530 = 2530,
	ANI_CK07_2534 = 2534,
	ANI_CK07_2537 = 2537,
	ANI_CK07_2561 = 2561,
	ANI_CK07_3509 = 3509,
	ST_CK01_1067 = 1067,
	ST_CK01_1076 = 1076,
	ST_CK01_1095 = 1095,
	ST_CK01_1101 = 1101,
	ST_CK01_1109 = 1109,
	ST_CK02_1122 = 1122,
	ST_CK02_1141 = 1141,
	ST_CK02_1147 = 1147,
	ST_CK02_1154 = 1154,
	ST_CK02_1161 = 1161,
	ST_CK03_1939 = 1939,
	ST_CK03_1945 = 1945,
	ST_CK03_1952 = 1952,
	ST_CK03_1962 = 1962,
	ST_CK03_2047 = 2047,
	ST_CK04_1808 = 1808,
	ST_CK04_1815 = 1815,
	ST_CK04_1821 = 1821,
	ST_CK04_1831 = 1831,
	ST_CK04_1894 = 1894,
	ST_CK05_1852 = 1852,
	ST_CK05_1856 = 1856,
	ST_CK05_1859 = 1859,
	ST_CK05_1860 = 1860,
	ST_CK05_1876 = 1876,
	ST_CK06_2419 = 2419,
	ST_CK06_2431 = 2431,
	ST_CK06_2439 = 2439,
	ST_CK06_2474 = 2474,
	ST_CK06_2490 = 2490,
	ST_CK07_2539 = 2539,
	ST_CK07_2564 = 2564,
	MV_CK02_1163 = 1163,
	MV_CK03_1920 = 1920,
	MV_CK04_1790 = 1790,
	MV_CK06_2491 = 2491,
	MV_CK07_3617 = 3617,
	QU_CK01_1213 = 1213,
	QU_CK01_1215 = 1215,
	QU_CK01_1216 = 1216,
	QU_CK01_1217 = 1217,
	QU_CK01_1221 = 1221,
	QU_CK01_1222 = 1222,
	QU_CK01_1223 = 1223,
	QU_CK01_1225 = 1225,
	QU_CK01_1230 = 1230,
	QU_CK01_3517 = 3517,
	QU_CK01_3603 = 3603,
	QU_CK02_1234 = 1234,
	QU_CK02_1236 = 1236,
	QU_CK02_1237 = 1237,
	QU_CK02_1238 = 1238,
	QU_CK02_1242 = 1242,
	QU_CK02_1243 = 1243,
	QU_CK02_1245 = 1245,
	QU_CK02_1246 = 1246,
	QU_CK02_3513 = 3513,
	QU_CK02_3516 = 3516,
	QU_CK02_3605 = 3605,
	QU_CK03_1968 = 1968,
	QU_CK03_1969 = 1969,
	QU_CK03_1970 = 1970,
	QU_CK03_1972 = 1972,
	QU_CK03_1973 = 1973,
	QU_CK03_1974 = 1974,
	QU_CK03_1977 = 1977,
	QU_CK03_3520 = 3520,
	QU_CK03_3521 = 3521,
	QU_CK03_3606 = 3606,
	QU_CK04_1883 = 1883,
	QU_CK04_1884 = 1884,
	QU_CK04_1888 = 1888,
	QU_CK04_1890 = 1890,
	QU_CK04_1891 = 1891,
	QU_CK04_1895 = 1895,
	QU_CK04_3438 = 3438,
	QU_CK04_3441 = 3441,
	QU_CK04_3442 = 3442,
	QU_CK04_3522 = 3522,
	QU_CK04_3523 = 3523,
	QU_CK04_3607 = 3607,
	QU_CK05_1900 = 1900,
	QU_CK05_1901 = 1901,
	QU_CK05_1902 = 1902,
	QU_CK05_1904 = 1904,
	QU_CK05_1905 = 1905,
	QU_CK05_1907 = 1907,
	QU_CK05_1908 = 1908,
	QU_CK05_3524 = 3524,
	QU_CK05_3525 = 3525,
	QU_CK05_3608 = 3608,
	QU_CK06_2459 = 2459,
	QU_CK06_2460 = 2460,
	QU_CK06_2462 = 2462,
	QU_CK06_2463 = 2463,
	QU_CK06_2498 = 2498,
	QU_CK06_2499 = 2499,
	QU_CK06_2500 = 2500,
	QU_CK06_2503 = 2503,
	QU_CK06_3526 = 3526,
	QU_CK06_3527 = 3527,
	QU_CK06_3609 = 3609,
	QU_CK07_2542 = 2542,
	QU_CK07_2543 = 2543,
	QU_CK07_2545 = 2545,
	QU_CK07_2554 = 2554,
	QU_CK07_2557 = 2557,
	QU_CK07_2558 = 2558,
	QU_CK07_3528 = 3528,
	QU_CK07_3529 = 3529,
	QU_CK07_3610 = 3610,
	PIC_CK01_1115 = 1115,
	PIC_CK01_1116 = 1116,
	PIC_CK01_1117 = 1117,
	PIC_CK01_1118 = 1118,
	PIC_CK01_3655 = 3655,
	PIC_CK01_3656 = 3656,
	PIC_CK01_3657 = 3657,
	PIC_CK01_3658 = 3658,
	PIC_CK02_1170 = 1170,
	PIC_CK02_1171 = 1171,
	PIC_CK02_1172 = 1172,
	PIC_CK02_3659 = 3659,
	PIC_CK02_3660 = 3660,
	PIC_CK02_3661 = 3661,
	PIC_CK03_1913 = 1913,
	PIC_CK03_1914 = 1914,
	PIC_CK03_3662 = 3662,
	PIC_CK03_3663 = 3663,
	PIC_CK04_1783 = 1783,
	PIC_CK04_1784 = 1784,
	PIC_CK04_3664 = 3664,
	PIC_CK04_3665 = 3665,
	PIC_CK05_1833 = 1833,
	PIC_CK05_1834 = 1834,
	PIC_CK05_1835 = 1835,
	PIC_CK05_3666 = 3666,
	PIC_CK05_3667 = 3667,
	PIC_CK05_3668 = 3668,
	PIC_CK06_469 = 469,
	PIC_CK06_2144 = 2144,
	PIC_CK06_2493 = 2493,
	PIC_CK06_3669 = 3669,
	PIC_CK06_3670 = 3670,
	PIC_CK06_3672 = 3672,
	PIC_CK07_470 = 470,
	PIC_CK07_2504 = 2504,
	PIC_CK07_2506 = 2506,
	PIC_CK07_3673 = 3673,
	PIC_CK07_3674 = 3674,
	PIC_CK07_3675 = 3675,
	OBJ_CK01_1069 = 1069,
	OBJ_CK01_1115 = 1115,
	OBJ_CK01_1116 = 1116,
	OBJ_CK01_1117 = 1117,
	OBJ_CK01_1118 = 1118,
	OBJ_CK01_3611 = 3611,
	OBJ_CK02_1164 = 1164,
	OBJ_CK02_1170 = 1170,
	OBJ_CK02_1171 = 1171,
	OBJ_CK02_1172 = 1172,
	OBJ_CK02_3612 = 3612,
	OBJ_CK03_1913 = 1913,
	OBJ_CK03_1914 = 1914,
	OBJ_CK03_1921 = 1921,
	OBJ_CK03_3613 = 3613,
	OBJ_CK04_1783 = 1783,
	OBJ_CK04_1784 = 1784,
	OBJ_CK04_3614 = 3614,
	OBJ_CK05_1833 = 1833,
	OBJ_CK05_1834 = 1834,
	OBJ_CK05_1835 = 1835,
	OBJ_CK05_1912 = 1912,
	OBJ_CK06_469 = 469,
	OBJ_CK06_2144 = 2144,
	OBJ_CK06_2481 = 2481,
	OBJ_CK06_2493 = 2493,
	OBJ_CK06_3615 = 3615,
	OBJ_CK07_470 = 470,
	OBJ_CK07_2504 = 2504,
	OBJ_CK07_2506 = 2506,
	OBJ_CK07_2549 = 2549,
	OBJ_CK07_3616 = 3616,
	MSG_CK_3515 = 3515,
	MSG_CK_3696 = 3696,
	MSG_CK01_1214 = 1214,
	MSG_CK01_1224 = 1224,
	MSG_CK01_1226 = 1226,
	MSG_CK01_1227 = 1227,
	MSG_CK01_1228 = 1228,
	MSG_CK01_1229 = 1229,
	MSG_CK01_1231 = 1231,
	MSG_CK02_1235 = 1235,
	MSG_CK02_1244 = 1244,
	MSG_CK02_1248 = 1248,
	MSG_CK02_1249 = 1249,
	MSG_CK02_1250 = 1250,
	MSG_CK02_1251 = 1251,
	MSG_CK03_1929 = 1929,
	MSG_CK03_1933 = 1933,
	MSG_CK03_1971 = 1971,
	MSG_CK03_1976 = 1976,
	MSG_CK03_1978 = 1978,
	MSG_CK04_1800 = 1800,
	MSG_CK04_1802 = 1802,
	MSG_CK04_1887 = 1887,
	MSG_CK04_1889 = 1889,
	MSG_CK04_1896 = 1896,
	MSG_CK04_3440 = 3440,
	MSG_CK04_3443 = 3443,
	MSG_CK05_1840 = 1840,
	MSG_CK05_1842 = 1842,
	MSG_CK05_1844 = 1844,
	MSG_CK05_1903 = 1903,
	MSG_CK05_1909 = 1909,
	MSG_CK05_1911 = 1911,
	MSG_CK06_2434 = 2434,
	MSG_CK06_2465 = 2465,
	MSG_CK06_2466 = 2466,
	MSG_CK06_2467 = 2467,
	MSG_CK06_2501 = 2501,
	MSG_CK06_2502 = 2502,
	MSG_CK07_2461 = 2461,
	MSG_CK07_2495 = 2495,
	MSG_CK07_2522 = 2522,
	MSG_CK07_2523 = 2523,
	MSG_CK07_2524 = 2524,
	MSG_CK07_2556 = 2556,
	MSG_CK07_2559 = 2559,
	MSG_CK07_2560 = 2560,
	MSG_CK07_3680 = 3680,
	SC_CK_327 = 327,
	SC_MAP_3518 = 3518,
	SC_TITLE_3578 = 3578,
	SND_CK01_2065 = 2065,
	SND_CK01_3697 = 3697,
	SND_CK01_3698 = 3698,
	SND_CK01_3699 = 3699,
	SND_CK02_3598 = 3598,
	SND_CK02_3700 = 3700,
	SND_CK02_3701 = 3701,
	SND_CK02_3702 = 3702,
	SND_CK03_3599 = 3599,
	SND_CK03_3703 = 3703,
	SND_CK03_3704 = 3704,
	SND_CK03_3705 = 3705,
	SND_CK04_3600 = 3600,
	SND_CK04_3706 = 3706,
	SND_CK04_3707 = 3707,
	SND_CK04_3708 = 3708,
	SND_CK05_3601 = 3601,
	SND_CK05_3709 = 3709,
	SND_CK05_3710 = 3710,
	SND_CK05_3711 = 3711,
	SND_CK06_3602 = 3602,
	SND_CK06_3712 = 3712,
	SND_CK06_3713 = 3713,
	SND_CK06_3714 = 3714,
};

// the state of one locker room (the globals of the original)
struct CloakRoom {
	AniObject *hero = nullptr;
	AniObject *walker = nullptr;
	AniObject *extra = nullptr;
	AniObject *cheer[3] = {};
	int accuracy = 0;
	int z = 0;
	int flag = 0;
	int exitKey = 0;
	int counter = 0;
};

CloakRoom g_cloak01;
CloakRoom g_cloak02;
CloakRoom g_cloak03;
CloakRoom g_cloak04;
CloakRoom g_cloak05;
CloakRoom g_cloak06;
CloakRoom g_cloak07;

}

// cloak_buildWalkQueue (427D10): the walk of the hero to the goal with the steps of the walker
MessageQueue *cloak_buildWalkQueue(AniObject *walker, int heroId, int z, int accuracy, int x, int y, int goalX, int goalY, int queueId) {
	MessageQueue *queue = new MessageQueue(g_ngi->_globalMessageQueueList->compact());

	Command *cmd = new Command(heroId, kCmdHide, 0, 0, 0, 0, 1, 0, 0, 0);

	cmd->_param = -1;
	cmd->_excFlags |= 3;
	queue->addCommandToEnd(cmd);

	int pos = x;
	bool toggle = true;

	if (goalX <= x) {
		cmd = new Command(ANI_CK_333, kCmdShowFromScene, 392, 0, 0, 0, 1, 0, 0, 0);
		cmd->_param = -1;
		cmd->_excFlags |= 2;
		cmd->_x = pos;
		cmd->_y = y;
		cmd->_z = z;
		cmd->_invId = SC_CK_379;
		cmd->_wait = 1;
		queue->addCommandToEnd(cmd);

		while (pos - goalX > accuracy) {
			Movement *movement = walker->getMovement(toggle ? 394 : 396);

			cmd = new Command(ANI_CK_333, kCmdStartMovement, movement->_id, 0, 0, 0, 1, 0, 0, 0);
			cmd->_param = -1;
			cmd->_excFlags |= 2;
			cmd->_wait = 1;
			queue->addCommandToEnd(cmd);

			pos += movement->getMovementSize(0, -1).x;
			toggle = !toggle;
		}

		cmd = new Command(ANI_CK_333, kCmdStartMovement, 398 - toggle, 0, 0, 0, 1, 0, 0, 0);
	} else {
		cmd = new Command(ANI_CK_333, kCmdShowFromScene, 334, 0, 0, 0, 1, 0, 0, 0);
		cmd->_param = -1;
		cmd->_excFlags |= 2;
		cmd->_x = pos;
		cmd->_y = y;
		cmd->_z = z;
		cmd->_invId = SC_CK_379;
		cmd->_wait = 1;
		queue->addCommandToEnd(cmd);

		while (goalX - pos > accuracy) {
			Movement *movement = walker->getMovement(toggle ? 337 : 339);

			cmd = new Command(ANI_CK_333, kCmdStartMovement, movement->_id, 0, 0, 0, 1, 0, 0, 0);
			cmd->_param = -1;
			cmd->_excFlags |= 2;
			cmd->_wait = 1;
			queue->addCommandToEnd(cmd);

			pos += movement->getMovementSize(0, -1).x;
			toggle = !toggle;
		}

		cmd = new Command(ANI_CK_333, kCmdStartMovement, 341 - toggle, 0, 0, 0, 1, 0, 0, 0);
	}

	cmd->_param = -1;
	cmd->_excFlags |= 2;
	cmd->_wait = 1;
	queue->addCommandToEnd(cmd);

	cmd = new Command(ANI_CK_333, kCmdHide, 0, 0, 0, 0, 1, 0, 0, 0);
	cmd->_param = -1;
	cmd->_excFlags |= 3;
	queue->addCommandToEnd(cmd);

	cmd = new Command(0, kCmdQueue, queueId, 0, 0, 0, 1, 0, 0, 0);
	cmd->_excFlags |= 3;
	queue->addCommandToEnd(cmd);

	return queue;
}

// cloak_walkTo (428200): the hero walks to the first position of the queue, then the queue runs
void cloak_walkTo(AniObject *walker, AniObject *hero, int heroId, int z, int accuracy, int queueId) {
	game_setState(1, 0);

	if (!(hero->_flags & 4))
		hero->setFlags(hero->_flags | 4);

	MessageQueue *queue = g_ngi->_currentScene->findMessageQueue(queueId);

	// guard: the original reads the queue, its first command and the movement without a test
	if (!queue || !queue->getCommandByIndex(0) || !hero->getMovement(queue->getCommandByIndex(0)->_messageNum)) {
		warning("cloak_walkTo: no queue %d", queueId);
		return;
	}

	Command *first = queue->getCommandByIndex(0);

	hero->setStatic(hero->getMovement(first->_messageNum)->_prevStatic->_id);

	first = queue->getCommandByIndex(0);

	if (abs(hero->pivotX() - first->_x) > accuracy) {
		MessageQueue *walk = cloak_buildWalkQueue(walker, heroId, z, accuracy, hero->pivotX(), hero->pivotY(), first->_x, first->_y, queueId);

		g_ngi->_globalMessageQueueList->addMessageQueue(walk);
		hero->setQueue(walk);
	} else {
		runQueueByIdWithAni(hero, queueId, 1);
	}

	g_ngi->stopAllSoundInstances(3200);
}

// cloak_playRandomOf4 (428300)
void cloak_playRandomOf4(int a, int b, int c, int d) {
	const int value = g_ngi->_rnd.getRandomNumber(32767);

	if (value < 0x1FFF)
		g_ngi->playSound(a, 0);
	else if (value < 0x3FFF)
		g_ngi->playSound(b, 0);
	else if (value < 0x5FFF)
		g_ngi->playSound(c, 0);
	else
		g_ngi->playSound(d, 0);
}

// ---- cloak room 01 ----

// sceneCloak01_walkToQueue (4259A0)
static void sceneCloak01_walkToQueue(int queueId) {
	cloak_walkTo(g_cloak01.walker, g_cloak01.hero, ANI_CK01_1078, 10, g_cloak01.accuracy, queueId);
}

// sceneCloak01_openDoor (4259C0)
static void sceneCloak01_openDoor(int pictureId) {
	PictureObject *door = g_ngi->_currentScene->findPictureObjectById(pictureId, 0);

	// guard: the original has no test
	if (door)
		door->setFlags(door->_flags & 0xFFFB);

	g_cloak01.exitKey = pictureId;
}

// sceneCloak01_walkExtra (4259F0)
static void sceneCloak01_walkExtra() {
	sceneCloak01_walkToQueue(QU_CK01_1230);
}

// sceneHandlerCloak01 (425A00)
int sceneHandlerCloak01(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	switch (cmd->_messageNum) {
	case kMsgLButtonDown:
		if (!(g_gameState & 2))
			return 0;

		switch (g_ngi->_objectIdAtCursor) {
		case OBJ_CK01_1069:
			sceneCloak01_walkToQueue(QU_CK01_1222);
			break;

		case OBJ_CK01_1115:
			sceneCloak01_walkToQueue(QU_CK01_1213);
			break;

		case OBJ_CK01_1116:
			sceneCloak01_walkToQueue(QU_CK01_1215);
			break;

		case OBJ_CK01_1117:
			sceneCloak01_walkToQueue(QU_CK01_1217);
			break;

		case OBJ_CK01_1118:
			sceneCloak01_walkToQueue(QU_CK01_1216);
			break;

		case OBJ_CK01_3611:
			if (profile_playerBeat(g_profile, 0, 1)) {
				game_setState(1, 0);
				sceneCloak01_walkToQueue(QU_CK01_3517);
				g_ngi->_currentScene->findAniObjectById(ANI_CK01_1074, -1)->setStatic(ST_CK01_1076);
				runQueue(QU_CK01_3603, 0);
			} else {
				sceneCloak01_walkToQueue(QU_CK01_1223);
			}
			break;

		default:
			break;
		}
		break;

	case kMsgUpdate:
		g_ngi->_behaviorManager->update();
		break;

	case MSG_CK01_1214:
		sceneCloak01_walkExtra();
		break;

	case MSG_CK01_1226:
		sceneCloak01_openDoor(PIC_CK01_1115);
		break;

	case MSG_CK01_1227:
		sceneCloak01_openDoor(PIC_CK01_1117);
		break;

	case MSG_CK01_1228:
		sceneCloak01_openDoor(PIC_CK01_1118);
		break;

	case MSG_CK01_1229:
		sceneCloak01_openDoor(PIC_CK01_1116);
		break;

	case MSG_CK01_1224:
		g_cloak01.cheer[0]->setStatic(ST_CK01_1095);
		g_cloak01.cheer[1]->setStatic(ST_CK01_1101);
		g_cloak01.cheer[2]->setStatic(ST_CK01_1109);
		if (g_cloak01.flag) {
			runQueue(QU_CK01_1225, 0);
		} else {
			runQueue(QU_CK01_1221, 1);
			g_cloak01.flag = 1;
		}
		break;

	case MSG_CK01_1231:
		g_ngi->_gameLoader->preloadScene(g_ngi->_currentScene->_sceneId, g_cloak01.exitKey);
		break;

	case MSG_CK_3696:
		cloak_playRandomOf4(SND_CK01_2065, SND_CK01_3697, SND_CK01_3698, SND_CK01_3699);
		break;

	default:
		break;
	}

	return 0;
}

// sceneCloak01_loadSettings (425C40)
void sceneCloak01_loadSettings(Scene *sc, GameVar *var) {
	g_cloak01.accuracy = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nWalkAccur"), "value");
}

// sceneCloak01_initScene (425C70)
void sceneCloak01_initScene(Scene *sc, int entrance) {
	CloakRoom &room = g_cloak01;

	room.hero = sc->findAniObjectById(ANI_CK01_1078, -1);
	room.walker = g_ngi->findScene(SC_CK_379)->findAniObjectById(ANI_CK_333, -1);
	room.cheer[0] = sc->findAniObjectById(ANI_CK01_1093, -1);
	room.cheer[1] = sc->findAniObjectById(ANI_CK01_1099, -1);
	room.cheer[2] = sc->findAniObjectById(ANI_CK01_1106, -1);
	room.flag = 0;
	room.exitKey = 0;

	profile_setRoomState(g_profile, sc->_sceneId, 1);

	if (profile_playerBeat(g_profile, 0, 1)) {
		room.cheer[0]->hide();
		room.cheer[1]->hide();
		room.cheer[2]->hide();
		Scene_setAniStaticsById(sc, ANI_CK01_1064, ST_CK01_1067);
	}

	if (!profile_isSceneDone(g_profile, 0, SC_CK_301)) {
		PictureObject *mark0 = sc->findPictureObjectById(PIC_CK01_3655, 0);
		mark0->setFlags(0);
	}

	if (!profile_isSceneDone(g_profile, 0, SC_CK_302)) {
		PictureObject *mark1 = sc->findPictureObjectById(PIC_CK01_3656, 0);
		mark1->setFlags(0);
	}

	if (!profile_isSceneDone(g_profile, 0, SC_CK_304)) {
		PictureObject *mark2 = sc->findPictureObjectById(PIC_CK01_3657, 0);
		mark2->setFlags(0);
	}

	if (!profile_isSceneDone(g_profile, 0, SC_CK_303)) {
		PictureObject *mark3 = sc->findPictureObjectById(PIC_CK01_3658, 0);
		mark3->setFlags(0);
	}
}

// ---- cloak room 02 ----

// sceneCloak02_walkToQueue (425E00)
static void sceneCloak02_walkToQueue(int queueId) {
	cloak_walkTo(g_cloak02.walker, g_cloak02.hero, ANI_CK02_1124, g_cloak02.z, g_cloak02.accuracy, queueId);
}

// sceneCloak02_openDoor (425E30)
static void sceneCloak02_openDoor(int pictureId) {
	PictureObject *door = g_ngi->_currentScene->findPictureObjectById(pictureId, 0);

	// guard: the original has no test
	if (door)
		door->setFlags(door->_flags & 0xFFFB);

	g_cloak02.exitKey = pictureId;
}

// sceneCloak02_walkExtra (425E60)
static void sceneCloak02_walkExtra() {
	sceneCloak02_walkToQueue(QU_CK02_1246);
}

// sceneHandlerCloak02 (425E70)
int sceneHandlerCloak02(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	switch (cmd->_messageNum) {
	case kMsgLButtonDown:
		if (!(g_gameState & 2))
			return 0;

		switch (g_ngi->_objectIdAtCursor) {
		case OBJ_CK02_1164:
			sceneCloak02_walkToQueue(QU_CK02_1245);
			break;

		case OBJ_CK02_1170:
			sceneCloak02_walkToQueue(QU_CK02_1237);
			break;

		case OBJ_CK02_1171:
			sceneCloak02_walkToQueue(QU_CK02_1236);
			break;

		case OBJ_CK02_1172:
			sceneCloak02_walkToQueue(QU_CK02_1234);
			break;

		case OBJ_CK02_3612:
			if (profile_playerBeat(g_profile, 0, 1)) {
				game_setState(1, 0);
				sceneCloak02_walkToQueue(QU_CK02_3516);
				g_ngi->_currentScene->findAniObjectById(ANI_CK02_1120, -1)->setStatic(ST_CK02_1122);
				runQueue(QU_CK02_3605, 0);
			} else {
				sceneCloak02_walkToQueue(QU_CK02_1243);
			}
			break;

		default:
			break;
		}
		break;

	case kMsgUpdate:
		g_ngi->_behaviorManager->update();
		break;

	case MSG_CK02_1235:
		sceneCloak02_walkExtra();
		break;

	case MSG_CK02_1249:
		sceneCloak02_openDoor(PIC_CK02_1170);
		break;

	case MSG_CK02_1250:
		sceneCloak02_openDoor(PIC_CK02_1172);
		break;

	case MSG_CK02_1251:
		sceneCloak02_openDoor(PIC_CK02_1171);
		break;

	case MSG_CK02_1244:
		g_cloak02.cheer[0]->setStatic(ST_CK02_1141);
		g_cloak02.cheer[1]->setStatic(ST_CK02_1147);
		g_cloak02.cheer[2]->setStatic(ST_CK02_1154);
		if (g_cloak02.flag) {
			runQueue(QU_CK02_1242, 0);
		} else {
			runQueue(QU_CK02_1238, 1);
			g_cloak02.flag = 1;
		}
		break;

	case MSG_CK02_1248:
		g_ngi->_gameLoader->preloadScene(g_ngi->_currentScene->_sceneId, g_cloak02.exitKey);
		break;

	case MSG_CK_3515:
		profile_setRoomState(g_profile, g_ngi->_currentScene->_sceneId, 1);
		g_ngi->_currentScene->findAniObjectById(ANI_CK02_1159, -1)->startMovement(MV_CK02_1163, 0, -1);
		break;

	case MSG_CK_3696:
		cloak_playRandomOf4(SND_CK02_3598, SND_CK02_3700, SND_CK02_3701, SND_CK02_3702);
		break;

	default:
		break;
	}

	return 0;
}

// sceneCloak02_loadSettings (4260E0)
void sceneCloak02_loadSettings(Scene *sc, GameVar *var) {
	g_cloak02.accuracy = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nWalkAccur"), "value");
	g_cloak02.z = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nWalkZ"), "value");
}

// sceneCloak02_initScene (426140)
void sceneCloak02_initScene(Scene *sc, int entrance) {
	CloakRoom &room = g_cloak02;

	room.hero = sc->findAniObjectById(ANI_CK02_1124, -1);
	room.walker = g_ngi->findScene(SC_CK_379)->findAniObjectById(ANI_CK_333, -1);
	room.cheer[0] = sc->findAniObjectById(ANI_CK02_1139, -1);
	room.cheer[1] = sc->findAniObjectById(ANI_CK02_1145, -1);
	room.cheer[2] = sc->findAniObjectById(ANI_CK02_1152, -1);
	room.flag = 0;
	room.exitKey = 0;

	if (profile_getRoomState(g_profile, sc->_sceneId)) {
		sc->findAniObjectById(ANI_CK02_3485, -1)->hide();
		game_setState(2, 0);
	} else {
		game_setState(1, 0);
		sc->findAniObjectById(ANI_CK02_1120, -1)->hide();
		Scene_setAniStaticsById(sc, ANI_CK02_1159, ST_CK02_1161);

		Scene *current = g_ngi->_currentScene;
		g_ngi->_currentScene = sc;
		runQueue(QU_CK02_3513, 1);
		g_ngi->_currentScene = current;
	}

	if (profile_playerBeat(g_profile, 0, 1)) {
		room.cheer[0]->hide();
		room.cheer[1]->hide();
		room.cheer[2]->hide();
		Scene_setAniStaticsById(sc, ANI_CK02_1159, ST_CK02_1161);
	}

	if (!profile_isSceneDone(g_profile, 0, SC_CK_305)) {
		PictureObject *mark0 = sc->findPictureObjectById(PIC_CK02_3659, 0);
		mark0->setFlags(0);
	}

	if (!profile_isSceneDone(g_profile, 0, SC_CK_306)) {
		PictureObject *mark1 = sc->findPictureObjectById(PIC_CK02_3660, 0);
		mark1->setFlags(0);
	}

	if (!profile_isSceneDone(g_profile, 0, SC_CK_307)) {
		PictureObject *mark2 = sc->findPictureObjectById(PIC_CK02_3661, 0);
		mark2->setFlags(0);
	}
}

// ---- cloak room 03 ----

// sceneCloak03_walkToQueue (426320)
static void sceneCloak03_walkToQueue(int queueId) {
	cloak_walkTo(g_cloak03.walker, g_cloak03.hero, ANI_CK03_1926, g_cloak03.z, g_cloak03.accuracy, queueId);
}

// sceneCloak03_openDoor (426350)
static void sceneCloak03_openDoor(int pictureId) {
	PictureObject *door = g_ngi->_currentScene->findPictureObjectById(pictureId, 0);

	// guard: the original has no test
	if (door)
		door->setFlags(door->_flags & 0xFFFB);

	g_cloak03.exitKey = pictureId;
}

// sceneCloak03_walkExtra (426380)
static void sceneCloak03_walkExtra() {
	sceneCloak03_walkToQueue(QU_CK03_1974);
}

// sceneHandlerCloak03 (426390)
int sceneHandlerCloak03(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	switch (cmd->_messageNum) {
	case kMsgLButtonDown:
		if (!(g_gameState & 2))
			return 0;

		switch (g_ngi->_objectIdAtCursor) {
		case OBJ_CK03_1913:
			sceneCloak03_walkToQueue(QU_CK03_1970);
			break;

		case OBJ_CK03_1914:
			sceneCloak03_walkToQueue(QU_CK03_1972);
			break;

		case OBJ_CK03_1921:
			sceneCloak03_walkToQueue(QU_CK03_1973);
			break;

		case OBJ_CK03_3613:
			if (profile_playerBeat(g_profile, 0, 1)) {
				game_setState(1, 0);
				sceneCloak03_walkToQueue(QU_CK03_3521);
				g_ngi->_currentScene->findAniObjectById(ANI_CK03_1960, -1)->setStatic(ST_CK03_1962);
				runQueue(QU_CK03_3606, 0);
			} else {
				sceneCloak03_walkToQueue(QU_CK03_1977);
			}
			break;

		default:
			break;
		}
		break;

	case kMsgUpdate:
		g_ngi->_behaviorManager->update();
		break;

	case MSG_CK03_1971:
		sceneCloak03_walkExtra();
		break;

	case MSG_CK03_1929:
		sceneCloak03_openDoor(PIC_CK03_1913);
		break;

	case MSG_CK03_1933:
		sceneCloak03_openDoor(PIC_CK03_1914);
		break;

	case MSG_CK03_1978:
		g_cloak03.cheer[0]->setStatic(ST_CK03_1939);
		g_cloak03.cheer[1]->setStatic(ST_CK03_1945);
		g_cloak03.cheer[2]->setStatic(ST_CK03_1952);
		if (g_cloak03.flag) {
			runQueue(QU_CK03_1969, 0);
		} else {
			runQueue(QU_CK03_1968, 1);
			g_cloak03.flag = 1;
		}
		break;

	case MSG_CK03_1976:
		g_ngi->_gameLoader->preloadScene(g_ngi->_currentScene->_sceneId, g_cloak03.exitKey);
		break;

	case MSG_CK_3515:
		profile_setRoomState(g_profile, g_ngi->_currentScene->_sceneId, 1);
		g_ngi->_currentScene->findAniObjectById(ANI_CK03_1916, -1)->startMovement(MV_CK03_1920, 0, -1);
		break;

	case MSG_CK_3696:
		cloak_playRandomOf4(SND_CK03_3599, SND_CK03_3703, SND_CK03_3704, SND_CK03_3705);
		break;

	default:
		break;
	}

	return 0;
}

// sceneCloak03_loadSettings (4265E0)
void sceneCloak03_loadSettings(Scene *sc, GameVar *var) {
	g_cloak03.accuracy = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nWalkAccur"), "value");
	g_cloak03.z = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nWalkZ"), "value");
}

// sceneCloak03_initScene (426640)
void sceneCloak03_initScene(Scene *sc, int entrance) {
	CloakRoom &room = g_cloak03;

	room.hero = sc->findAniObjectById(ANI_CK03_1926, -1);
	room.walker = g_ngi->findScene(SC_CK_379)->findAniObjectById(ANI_CK_333, -1);
	room.cheer[0] = sc->findAniObjectById(ANI_CK03_1937, -1);
	room.cheer[1] = sc->findAniObjectById(ANI_CK03_1943, -1);
	room.cheer[2] = sc->findAniObjectById(ANI_CK03_1950, -1);
	room.flag = 0;
	room.exitKey = 0;

	if (profile_getRoomState(g_profile, sc->_sceneId)) {
		sc->findAniObjectById(ANI_CK03_3490, -1)->hide();
		game_setState(2, 0);
	} else {
		game_setState(1, 0);
		sc->findAniObjectById(ANI_CK03_1960, -1)->hide();
		Scene_setAniStaticsById(sc, ANI_CK03_1916, ST_CK03_2047);

		Scene *current = g_ngi->_currentScene;
		g_ngi->_currentScene = sc;
		runQueue(QU_CK03_3520, 1);
		g_ngi->_currentScene = current;
	}

	if (profile_playerBeat(g_profile, 0, 1)) {
		room.cheer[0]->hide();
		room.cheer[1]->hide();
		room.cheer[2]->hide();
		Scene_setAniStaticsById(sc, ANI_CK03_1916, ST_CK03_2047);
	}

	if (!profile_isSceneDone(g_profile, 0, SC_CK_308)) {
		PictureObject *mark0 = sc->findPictureObjectById(PIC_CK03_3662, 0);
		mark0->setFlags(0);
	}

	if (!profile_isSceneDone(g_profile, 0, SC_CK_309)) {
		PictureObject *mark1 = sc->findPictureObjectById(PIC_CK03_3663, 0);
		mark1->setFlags(0);
	}
}

// ---- cloak room 04 ----

// sceneCloak04_walkToQueue (4267F0)
static void sceneCloak04_walkToQueue(int queueId) {
	cloak_walkTo(g_cloak04.walker, g_cloak04.hero, ANI_CK04_1795, g_cloak04.z, g_cloak04.accuracy, queueId);
}

// sceneCloak04_openDoor (426820)
static void sceneCloak04_openDoor(int pictureId) {
	PictureObject *door = g_ngi->_currentScene->findPictureObjectById(pictureId, 0);

	// guard: the original has no test
	if (door)
		door->setFlags(door->_flags & 0xFFFB);

	g_cloak04.exitKey = pictureId;
}

// sceneCloak04_walkAndTalk (426850)
static void sceneCloak04_walkAndTalk() {
	sceneCloak04_walkToQueue(QU_CK04_3438);
	g_cloak04.extra->setStatic(ST_CK04_1831);
	runQueueByIdWithAni(g_cloak04.extra, QU_CK04_1895, 1);
}

// sceneHandlerCloak04 (426880)
int sceneHandlerCloak04(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	switch (cmd->_messageNum) {
	case kMsgLButtonDown:
		if (!(g_gameState & 2))
			return 0;

		switch (g_ngi->_objectIdAtCursor) {
		case OBJ_CK04_1783:
			sceneCloak04_walkToQueue(QU_CK04_1888);
			break;

		case OBJ_CK04_1784:
			sceneCloak04_walkToQueue(QU_CK04_1890);
			break;

		case OBJ_CK04_3614:
			if (profile_playerBeat(g_profile, 0, 1)) {
				game_setState(1, 0);
				sceneCloak04_walkToQueue(QU_CK04_3522);
				g_ngi->_currentScene->findAniObjectById(ANI_CK04_1829, -1)->setStatic(ST_CK04_1831);
				runQueue(QU_CK04_3607, 0);
			} else {
				sceneCloak04_walkToQueue(QU_CK04_1891);
			}
			break;

		default:
			break;
		}
		break;

	case kMsgUpdate:
		g_ngi->_behaviorManager->update();
		break;

	case MSG_CK04_1800:
		sceneCloak04_openDoor(PIC_CK04_1783);
		break;

	case MSG_CK04_1802:
		sceneCloak04_openDoor(PIC_CK04_1784);
		break;

	case MSG_CK04_1887:
		g_cloak04.cheer[0]->setStatic(ST_CK04_1815);
		g_cloak04.cheer[1]->setStatic(ST_CK04_1808);
		g_cloak04.cheer[2]->setStatic(ST_CK04_1821);
		if (g_cloak04.flag) {
			runQueue(QU_CK04_1884, 0);
		} else {
			runQueue(QU_CK04_1883, 1);
			g_cloak04.flag = 1;
		}
		break;

	case MSG_CK04_1889:
		sceneCloak04_walkAndTalk();
		break;

	case MSG_CK04_3440:
		g_cloak04.counter++;

		if (g_cloak04.counter > 1) {
			if (g_cloak04.exitKey == PIC_CK04_1783)
				runQueue(QU_CK04_3441, 1);
			else if (g_cloak04.exitKey == PIC_CK04_1784)
				runQueue(QU_CK04_3442, 1);
		}
		break;

	case MSG_CK04_3443:
		g_cloak04.extra->hide();
		g_cloak04.hero->hide();
		break;

	case MSG_CK04_1896:
		g_ngi->_gameLoader->preloadScene(g_ngi->_currentScene->_sceneId, g_cloak04.exitKey);
		break;

	case MSG_CK_3515:
		profile_setRoomState(g_profile, g_ngi->_currentScene->_sceneId, 1);
		g_ngi->_currentScene->findAniObjectById(ANI_CK04_1785, -1)->startMovement(MV_CK04_1790, 0, -1);
		break;

	case MSG_CK_3696:
		cloak_playRandomOf4(SND_CK04_3600, SND_CK04_3706, SND_CK04_3707, SND_CK04_3708);
		break;

	default:
		break;
	}

	return 0;
}

// sceneCloak04_loadSettings (426B30)
void sceneCloak04_loadSettings(Scene *sc, GameVar *var) {
	g_cloak04.accuracy = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nWalkAccur"), "value");
	g_cloak04.z = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nWalkZ"), "value");
}

// sceneCloak04_initScene (426B90)
void sceneCloak04_initScene(Scene *sc, int entrance) {
	CloakRoom &room = g_cloak04;

	room.hero = sc->findAniObjectById(ANI_CK04_1795, -1);
	room.walker = g_ngi->findScene(SC_CK_379)->findAniObjectById(ANI_CK_333, -1);
	room.extra = sc->findAniObjectById(ANI_CK04_1829, -1);
	room.cheer[0] = sc->findAniObjectById(ANI_CK04_1813, -1);
	room.cheer[1] = sc->findAniObjectById(ANI_CK04_1806, -1);
	room.cheer[2] = sc->findAniObjectById(ANI_CK04_1819, -1);
	room.flag = 0;
	room.exitKey = 0;
	room.counter = 0;

	if (profile_getRoomState(g_profile, sc->_sceneId)) {
		sc->findAniObjectById(ANI_CK04_3494, -1)->hide();
		game_setState(2, 0);
	} else {
		game_setState(1, 0);
		sc->findAniObjectById(ANI_CK04_1829, -1)->hide();
		Scene_setAniStaticsById(sc, ANI_CK04_1785, ST_CK04_1894);

		Scene *current = g_ngi->_currentScene;
		g_ngi->_currentScene = sc;
		runQueue(QU_CK04_3523, 1);
		g_ngi->_currentScene = current;
	}

	if (profile_playerBeat(g_profile, 0, 1)) {
		room.cheer[0]->hide();
		room.cheer[1]->hide();
		room.cheer[2]->hide();
		Scene_setAniStaticsById(sc, ANI_CK04_1785, ST_CK04_1894);
	}

	if (!profile_isSceneDone(g_profile, 0, SC_CK_311)) {
		PictureObject *mark0 = sc->findPictureObjectById(PIC_CK04_3664, 0);
		mark0->setFlags(0);
	}

	if (!profile_isSceneDone(g_profile, 0, SC_CK_310)) {
		PictureObject *mark1 = sc->findPictureObjectById(PIC_CK04_3665, 0);
		mark1->setFlags(0);
	}
}

// ---- cloak room 05 ----

// sceneCloak05_walkToQueue (426D60)
static void sceneCloak05_walkToQueue(int queueId) {
	cloak_walkTo(g_cloak05.walker, g_cloak05.hero, ANI_CK05_1837, g_cloak05.z, g_cloak05.accuracy, queueId);
}

// sceneCloak05_openDoor (426D90)
static void sceneCloak05_openDoor(int pictureId) {
	PictureObject *door = g_ngi->_currentScene->findPictureObjectById(pictureId, 0);

	// guard: the original has no test
	if (door)
		door->setFlags(door->_flags & 0xFFFB);

	g_cloak05.exitKey = pictureId;
}

// sceneCloak05_walkExtra (426DC0)
static void sceneCloak05_walkExtra() {
	sceneCloak05_walkToQueue(QU_CK05_1907);
}

// sceneHandlerCloak05 (426DD0)
int sceneHandlerCloak05(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	switch (cmd->_messageNum) {
	case kMsgLButtonDown:
		if (!(g_gameState & 2))
			return 0;

		switch (g_ngi->_objectIdAtCursor) {
		case OBJ_CK05_1833:
			sceneCloak05_walkToQueue(QU_CK05_1905);
			break;

		case OBJ_CK05_1834:
			sceneCloak05_walkToQueue(QU_CK05_1902);
			break;

		case OBJ_CK05_1835:
			sceneCloak05_walkToQueue(QU_CK05_1904);
			break;

		case OBJ_CK05_1912:
			if (profile_playerBeat(g_profile, 0, 1)) {
				game_setState(1, 0);
				sceneCloak05_walkToQueue(QU_CK05_3524);
				g_ngi->_currentScene->findAniObjectById(ANI_CK05_1874, -1)->setStatic(ST_CK05_1876);
				runQueue(QU_CK05_3608, 0);
			} else {
				sceneCloak05_walkToQueue(QU_CK05_1908);
			}
			break;

		default:
			break;
		}
		break;

	case kMsgUpdate:
		g_ngi->_behaviorManager->update();
		break;

	case MSG_CK05_1903:
		sceneCloak05_walkExtra();
		break;

	case MSG_CK05_1840:
		sceneCloak05_openDoor(PIC_CK05_1834);
		break;

	case MSG_CK05_1842:
		sceneCloak05_openDoor(PIC_CK05_1835);
		break;

	case MSG_CK05_1844:
		sceneCloak05_openDoor(PIC_CK05_1833);
		break;

	case MSG_CK05_1909:
		g_cloak05.cheer[0]->setStatic(ST_CK05_1852);
		g_cloak05.cheer[1]->setStatic(ST_CK05_1856);
		if (g_cloak05.flag) {
			g_cloak05.cheer[2]->setStatic(ST_CK05_1860);
			runQueue(QU_CK05_1901, 0);
		} else {
			g_cloak05.cheer[2]->setStatic(ST_CK05_1859);
			runQueue(QU_CK05_1900, 1);
			g_cloak05.flag = 1;
		}
		break;

	case MSG_CK05_1911:
		g_ngi->_gameLoader->preloadScene(g_ngi->_currentScene->_sceneId, g_cloak05.exitKey);
		break;

	case MSG_CK_3515:
		profile_setRoomState(g_profile, g_ngi->_currentScene->_sceneId, 1);
		break;

	case MSG_CK_3696:
		cloak_playRandomOf4(SND_CK05_3601, SND_CK05_3709, SND_CK05_3710, SND_CK05_3711);
		break;

	default:
		break;
	}

	return 0;
}

// sceneCloak05_loadSettings (427080)
void sceneCloak05_loadSettings(Scene *sc, GameVar *var) {
	g_cloak05.accuracy = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nWalkAccur"), "value");
	g_cloak05.z = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nWalkZ"), "value");
}

// sceneCloak05_initScene (4270E0)
void sceneCloak05_initScene(Scene *sc, int entrance) {
	CloakRoom &room = g_cloak05;

	room.hero = sc->findAniObjectById(ANI_CK05_1837, -1);
	room.walker = g_ngi->findScene(SC_CK_379)->findAniObjectById(ANI_CK_333, -1);
	room.cheer[0] = sc->findAniObjectById(ANI_CK05_1850, -1);
	room.cheer[1] = sc->findAniObjectById(ANI_CK05_1854, -1);
	room.cheer[2] = sc->findAniObjectById(ANI_CK05_1857, -1);
	room.flag = 0;
	room.exitKey = 0;

	if (profile_getRoomState(g_profile, sc->_sceneId)) {
		sc->findAniObjectById(ANI_CK05_3499, -1)->hide();
		game_setState(2, 0);
	} else {
		game_setState(1, 0);
		sc->findAniObjectById(ANI_CK05_1874, -1)->hide();

		Scene *current = g_ngi->_currentScene;
		g_ngi->_currentScene = sc;
		runQueue(QU_CK05_3525, 1);
		g_ngi->_currentScene = current;
	}

	if (profile_playerBeat(g_profile, 0, 1)) {
		room.cheer[0]->hide();
		room.cheer[1]->hide();
		room.cheer[2]->hide();
	}

	if (!profile_isSceneDone(g_profile, 0, SC_CK_312)) {
		PictureObject *mark0 = sc->findPictureObjectById(PIC_CK05_3666, 0);
		mark0->setFlags(0);
	}

	if (!profile_isSceneDone(g_profile, 0, SC_CK_313)) {
		PictureObject *mark1 = sc->findPictureObjectById(PIC_CK05_3667, 0);
		mark1->setFlags(0);
	}

	if (!profile_isSceneDone(g_profile, 0, SC_CK_314)) {
		PictureObject *mark2 = sc->findPictureObjectById(PIC_CK05_3668, 0);
		mark2->setFlags(0);
	}
}

// ---- cloak room 06 ----

// sceneCloak06_walkToQueue (4272A0)
static void sceneCloak06_walkToQueue(int queueId) {
	cloak_walkTo(g_cloak06.walker, g_cloak06.hero, ANI_CK06_2413, g_cloak06.z, g_cloak06.accuracy, queueId);
}

// sceneCloak06_openDoor (4272D0)
static void sceneCloak06_openDoor(int pictureId) {
	PictureObject *door = g_ngi->_currentScene->findPictureObjectById(pictureId, 0);

	// guard: the original has no test
	if (door)
		door->setFlags(door->_flags & 0xFFFB);

	g_cloak06.exitKey = pictureId;
}

// sceneCloak06_walkExtra (427300)
static void sceneCloak06_walkExtra() {
	sceneCloak06_walkToQueue(QU_CK06_2460);
}

// sceneHandlerCloak06 (427310)
int sceneHandlerCloak06(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	switch (cmd->_messageNum) {
	case kMsgLButtonDown:
		if (!(g_gameState & 2))
			return 0;

		switch (g_ngi->_objectIdAtCursor) {
		case OBJ_CK06_469:
			sceneCloak06_walkToQueue(QU_CK06_2500);
			break;

		case OBJ_CK06_2144:
			sceneCloak06_walkToQueue(QU_CK06_2498);
			break;

		case OBJ_CK06_2481:
			sceneCloak06_walkToQueue(QU_CK06_2463);
			break;

		case OBJ_CK06_2493:
			sceneCloak06_walkToQueue(QU_CK06_2499);
			break;

		case OBJ_CK06_3615:
			if (profile_playerBeat(g_profile, 0, 1)) {
				game_setState(1, 0);
				sceneCloak06_walkToQueue(QU_CK06_3526);
				g_ngi->_currentScene->findAniObjectById(ANI_CK06_2472, -1)->setStatic(ST_CK06_2474);
				runQueue(QU_CK06_3609, 0);
			} else {
				sceneCloak06_walkToQueue(QU_CK06_2462);
			}
			break;

		default:
			break;
		}
		break;

	case kMsgUpdate:
		g_ngi->_behaviorManager->update();
		break;

	case MSG_CK06_2501:
		sceneCloak06_walkExtra();
		break;

	case MSG_CK06_2465:
		sceneCloak06_openDoor(PIC_CK06_2144);
		break;

	case MSG_CK06_2466:
		sceneCloak06_openDoor(PIC_CK06_2493);
		break;

	case MSG_CK06_2467:
		sceneCloak06_openDoor(PIC_CK06_469);
		break;

	case MSG_CK06_2502:
		g_cloak06.cheer[0]->setStatic(ST_CK06_2439);
		g_cloak06.cheer[1]->setStatic(ST_CK06_2431);
		g_cloak06.cheer[2]->setStatic(ST_CK06_2419);
		if (g_cloak06.flag) {
			runQueue(QU_CK06_2503, 0);
		} else {
			runQueue(QU_CK06_2459, 1);
			g_cloak06.flag = 1;
		}
		break;

	case MSG_CK06_2434:
		g_ngi->_gameLoader->preloadScene(g_ngi->_currentScene->_sceneId, g_cloak06.exitKey);
		break;

	case MSG_CK_3515:
		profile_setRoomState(g_profile, g_ngi->_currentScene->_sceneId, 1);
		g_ngi->_currentScene->findAniObjectById(ANI_CK06_2487, -1)->startMovement(MV_CK06_2491, 0, -1);
		break;

	case MSG_CK_3696:
		cloak_playRandomOf4(SND_CK06_3602, SND_CK06_3712, SND_CK06_3713, SND_CK06_3714);
		break;

	default:
		break;
	}

	return 0;
}

// sceneCloak06_loadSettings (427580)
void sceneCloak06_loadSettings(Scene *sc, GameVar *var) {
	g_cloak06.accuracy = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nWalkAccur"), "value");
	g_cloak06.z = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nWalkZ"), "value");
}

// sceneCloak06_initScene (4275E0)
void sceneCloak06_initScene(Scene *sc, int entrance) {
	CloakRoom &room = g_cloak06;

	room.hero = sc->findAniObjectById(ANI_CK06_2413, -1);
	room.walker = g_ngi->findScene(SC_CK_379)->findAniObjectById(ANI_CK_333, -1);
	room.cheer[0] = sc->findAniObjectById(ANI_CK06_2415, -1);
	room.cheer[1] = sc->findAniObjectById(ANI_CK06_2416, -1);
	room.cheer[2] = sc->findAniObjectById(ANI_CK06_2417, -1);
	room.flag = 0;
	room.exitKey = 0;

	if (profile_getRoomState(g_profile, sc->_sceneId)) {
		sc->findAniObjectById(ANI_CK06_3504, -1)->hide();
		game_setState(2, 0);
	} else {
		game_setState(1, 0);
		sc->findAniObjectById(ANI_CK06_2472, -1)->hide();
		Scene_setAniStaticsById(sc, ANI_CK06_2487, ST_CK06_2490);

		Scene *current = g_ngi->_currentScene;
		g_ngi->_currentScene = sc;
		runQueue(QU_CK06_3527, 1);
		g_ngi->_currentScene = current;
	}

	if (profile_playerBeat(g_profile, 0, 1)) {
		room.cheer[0]->hide();
		room.cheer[1]->hide();
		room.cheer[2]->hide();
		Scene_setAniStaticsById(sc, ANI_CK06_2487, ST_CK06_2490);
	}

	if (!profile_isSceneDone(g_profile, 0, SC_CK_315)) {
		PictureObject *mark0 = sc->findPictureObjectById(PIC_CK06_3669, 0);
		mark0->setFlags(0);
	}

	if (!profile_isSceneDone(g_profile, 0, SC_CK_316)) {
		PictureObject *mark1 = sc->findPictureObjectById(PIC_CK06_3670, 0);
		mark1->setFlags(0);
	}

	if (!profile_isSceneDone(g_profile, 0, SC_CK_317)) {
		PictureObject *mark2 = sc->findPictureObjectById(PIC_CK06_3672, 0);
		mark2->setFlags(0);
	}
}

// ---- cloak room 07 ----

// sceneCloak07_walkToQueue (4277C0)
static void sceneCloak07_walkToQueue(int queueId) {
	cloak_walkTo(g_cloak07.walker, g_cloak07.hero, ANI_CK07_2511, g_cloak07.z, g_cloak07.accuracy, queueId);
}

// sceneCloak07_openDoor (4277F0)
static void sceneCloak07_openDoor(int pictureId) {
	PictureObject *door = g_ngi->_currentScene->findPictureObjectById(pictureId, 0);

	// guard: the original has no test
	if (door)
		door->setFlags(door->_flags & 0xFFFB);

	g_cloak07.exitKey = pictureId;
}

// sceneCloak07_walkExtra (427820)
static void sceneCloak07_walkExtra() {
	sceneCloak07_walkToQueue(QU_CK07_2545);
}

// sceneHandlerCloak07 (427830)
int sceneHandlerCloak07(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	switch (cmd->_messageNum) {
	case kMsgLButtonDown:
		if (!(g_gameState & 2))
			return 0;

		switch (g_ngi->_objectIdAtCursor) {
		case OBJ_CK07_470:
			sceneCloak07_walkToQueue(QU_CK07_2558);
			break;

		case OBJ_CK07_2504:
			sceneCloak07_walkToQueue(QU_CK07_2557);
			break;

		case OBJ_CK07_2506:
			sceneCloak07_walkToQueue(QU_CK07_2554);
			break;

		case OBJ_CK07_2549:
			sceneCloak07_walkToQueue(QU_CK07_2543);
			break;

		case OBJ_CK07_3616:
			if (profile_playerBeat(g_profile, 0, 1)) {
				game_setState(1, 0);
				sceneCloak07_walkToQueue(QU_CK07_3528);
				g_ngi->_currentScene->findAniObjectById(ANI_CK07_2537, -1)->setStatic(ST_CK07_2539);
				runQueue(QU_CK07_3610, 0);
			} else {
				sceneCloak07_walkToQueue(QU_CK07_2542);
			}
			break;

		default:
			break;
		}
		break;

	case kMsgUpdate:
		g_ngi->_behaviorManager->update();
		break;

	case MSG_CK07_2556:
		sceneCloak07_walkExtra();
		break;

	case MSG_CK07_2522:
		sceneCloak07_openDoor(PIC_CK07_470);
		break;

	case MSG_CK07_2523:
		sceneCloak07_openDoor(PIC_CK07_2504);
		break;

	case MSG_CK07_2524:
		sceneCloak07_openDoor(PIC_CK07_2506);
		break;

	case MSG_CK07_2461:
		g_gameState |= 2;
		break;

	case MSG_CK07_2559: {
		AniObject *ani = g_ngi->_currentScene->findAniObjectById(ANI_CK07_2561, -1);

		ani->setFlags(ani->_flags & 0xFFFB);
		break;
	}

	case MSG_CK07_2560: {
		AniObject *ani = g_ngi->_currentScene->findAniObjectById(ANI_CK07_2561, -1);

		ani->setFlags(ani->_flags | 4);
		break;
	}

	case MSG_CK07_2495:
		g_ngi->_gameLoader->preloadScene(g_ngi->_currentScene->_sceneId, g_cloak07.exitKey);
		break;

	case MSG_CK07_3680:
		if (profile_isFinished(g_profile))
			g_ngi->_gameLoader->preloadScene(SC_CK_327, SC_MAP_3518);
		else
			g_ngi->_gameLoader->preloadScene(SC_CK_327, SC_TITLE_3578);
		break;

	case MSG_CK_3515:
		profile_setRoomState(g_profile, g_ngi->_currentScene->_sceneId, 1);
		g_ngi->_currentScene->findAniObjectById(ANI_CK07_2561, -1)->startMovement(MV_CK07_3617, 0, -1);
		break;

	default:
		break;
	}

	return 0;
}

// sceneCloak07_loadSettings (427AD0)
void sceneCloak07_loadSettings(Scene *sc, GameVar *var) {
	g_cloak07.accuracy = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nWalkAccur"), "value");
	g_cloak07.z = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nWalkZ"), "value");
}

// sceneCloak07_initScene (427B30)
void sceneCloak07_initScene(Scene *sc, int entrance) {
	CloakRoom &room = g_cloak07;

	room.hero = sc->findAniObjectById(ANI_CK07_2511, -1);
	room.walker = g_ngi->findScene(SC_CK_379)->findAniObjectById(ANI_CK_333, -1);
	room.cheer[0] = sc->findAniObjectById(ANI_CK07_2464, -1);
	room.cheer[1] = sc->findAniObjectById(ANI_CK07_2530, -1);
	room.cheer[2] = sc->findAniObjectById(ANI_CK07_2534, -1);
	room.flag = 0;
	room.exitKey = 0;

	if (profile_getRoomState(g_profile, sc->_sceneId)) {
		sc->findAniObjectById(ANI_CK07_3509, -1)->hide();
		game_setState(2, 0);
	} else {
		game_setState(1, 0);
		sc->findAniObjectById(ANI_CK07_2537, -1)->hide();
		Scene_setAniStaticsById(sc, ANI_CK07_2561, ST_CK07_2564);

		Scene *current = g_ngi->_currentScene;
		g_ngi->_currentScene = sc;
		runQueue(QU_CK07_3529, 1);
		g_ngi->_currentScene = current;
	}

	if (profile_playerBeat(g_profile, 0, 1)) {
		room.cheer[0]->hide();
		room.cheer[1]->hide();
		room.cheer[2]->hide();
		Scene_setAniStaticsById(sc, ANI_CK07_2561, ST_CK07_2564);
	}

	if (!profile_isSceneDone(g_profile, 0, SC_CK_318)) {
		PictureObject *mark0 = sc->findPictureObjectById(PIC_CK07_3673, 0);
		mark0->setFlags(0);
	}

	if (!profile_isSceneDone(g_profile, 0, SC_CK_319)) {
		PictureObject *mark1 = sc->findPictureObjectById(PIC_CK07_3674, 0);
		mark1->setFlags(0);
	}

	if (!profile_isSceneDone(g_profile, 0, SC_CK_320)) {
		PictureObject *mark2 = sc->findPictureObjectById(PIC_CK07_3675, 0);
		mark2->setFlags(0);
	}
}

} // End of namespace Pilot7

} // End of namespace NGI
