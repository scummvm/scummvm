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
#include "ngi/adv/mdream/dispatcher.h"

namespace NGI {

namespace Mdream {

// The router of kinds up to 998 and MSG_TEST_DIST
bool Dispatcher::partA(Message *msg) {
	switch (msg->_cmd) {
	case 138:	// MSG_VORON_BOY_DIST
		return run(&Dispatcher::onVoronBoyDist, "onVoronBoyDist", msg);
	case 79:	// MSG_TEST_HIT_BOY
		return run(&Dispatcher::onTestHitBoy, "onTestHitBoy", msg);
	case 183:	// MSG_STOP_SHIFT
		return run(&Dispatcher::onStopShift, "onStopShift", msg);
	case 171:	// MSG_VORON_SHIFT
		return run(&Dispatcher::onVoronShift, "onVoronShift", msg);
	case 204:	// MSG_BASKET_FALLING
		return run(&Dispatcher::onBasketFalling, "onBasketFalling", msg);
	case 205:	// MSG_BASKET_HITS
		return run(&Dispatcher::onBasketHits, "onBasketHits", msg);
	case 214:	// MSG_TEST_DIST
		return run(&Dispatcher::onTestDist, "onTestDist", msg);
	case 311:	// MSG_SHOW_POT
		return run(&Dispatcher::onShowPot, "onShowPot", msg);
	case 282:	// MSG_BOY_SCARED
		return run(&Dispatcher::onBoyScared, "onBoyScared", msg);
	case 330:	// MSG_BOY_HIDE
		return run(&Dispatcher::onBoyHide, "onBoyHide", msg);
	case 312:	// MSG_HIDE_POT
		return run(&Dispatcher::onHidePot, "onHidePot", msg);
	case 332:	// MSG_SHOW_SQUIRREL
		return run(&Dispatcher::onShowSquirrel, "onShowSquirrel", msg);
	case 429:	// MSG_DROP_STONE
		return run(&Dispatcher::onDropStone, "onDropStone", msg);
	case 463:	// MSG_NEGATIVE_SHIFT
		return run(&Dispatcher::onNegativeShift, "onNegativeShift", msg);
	case 456:	// MSG_STUMP_SCARES
		return run(&Dispatcher::onStumpScares, "onStumpScares", msg);
	case 499:	// MSG_HIDE_MUSH
		return run(&Dispatcher::onHideMush, "onHideMush", msg);
	case 489:	// MSG_MUSHROOM_SHOW
		return run(&Dispatcher::onMushroomShow, "onMushroomShow", msg);
	case 523:	// MSG_TEST_MUSH_HERE
		return run(&Dispatcher::onTestMushHere, "onTestMushHere", msg);
	case 561:	// MSG_TEST_BAD_MUSH
		return run(&Dispatcher::onTestBadMush, "onTestBadMush", msg);
	case 608:	// MSG_HIDE_SWING_MUSH
		return run(&Dispatcher::onHideSwingMush, "onHideSwingMush", msg);
	case 616:	// MSG_STONE_FALLING
		return run(&Dispatcher::onStoneFalling, "onStoneFalling", msg);
	case 764:	// MSG_WOLF_SCARES_BOY
		return run(&Dispatcher::onWolfScaresBoy, "onWolfScaresBoy", msg);
	case 695:	// MSG_MUSHMAN_SHOW
		return run(&Dispatcher::onMushmanShow, "onMushmanShow", msg);
	case 998:	// MSG_STOP_NOW
		return run(&Dispatcher::onStopNow, "onStopNow", msg);
	case 827:	// MSGWAV_BOY_CHOOSE_CRY_BEAR
		return run(&Dispatcher::onBoyChooseCryBear, "onBoyChooseCryBear", msg);
	default:
		return false;
	}
}

// MSG_VORON_BOY_DIST (41DDC0) 920-940
void Dispatcher::onVoronBoyDist(Message *msg) {
	warning("STUB/untested: Dispatcher::onVoronBoyDist (kind %d) not ported", msg->_cmd);
}

// MSG_TEST_HIT_BOY (41D9A2) 941-1059
void Dispatcher::onTestHitBoy(Message *msg) {
	warning("STUB/untested: Dispatcher::onTestHitBoy (kind %d) not ported", msg->_cmd);
}

// MSG_STOP_SHIFT (41DF67) 1067-1073
void Dispatcher::onStopShift(Message *msg) {
	warning("STUB/untested: Dispatcher::onStopShift (kind %d) not ported", msg->_cmd);
}

// MSG_VORON_SHIFT (41DE63) 1075-1110
void Dispatcher::onVoronShift(Message *msg) {
	warning("STUB/untested: Dispatcher::onVoronShift (kind %d) not ported", msg->_cmd);
}

// MSG_BASKET_FALLING (41DF9B) 1117-1121
void Dispatcher::onBasketFalling(Message *msg) {
	warning("STUB/untested: Dispatcher::onBasketFalling (kind %d) not ported", msg->_cmd);
}

// MSG_BASKET_HITS (41DFAB) 1122-1265
void Dispatcher::onBasketHits(Message *msg) {
	warning("STUB/untested: Dispatcher::onBasketHits (kind %d) not ported", msg->_cmd);
}

// MSG_TEST_DIST (41E403) 1268-2581
void Dispatcher::onTestDist(Message *msg) {
	testDistCameraScroll();

	if (_hero) {
		testDistCarefulZone();
		testDistForestDrift();
		testDistBackLayerFlag();

		// the blocks E to J leave the chain at LABEL_372 when they act, K is the else of J
		if (!(testDistStump() || testDistVoron() || testDistStartTriggers() || testDistBearApproach()
				|| testDistBearHero() || testDistWolfApproachBoy()))
			testDistSquirrelLookAndBasketWall();

		testDistFinalRun();
		testDistMushman();
		testDistCottageEnter();
	}

	testDistBearWatch();
	testDistBasketWatch();
	testDistWolfChase();
	testDistWolfAttackWatch();
	testDistPotPickWatch();
	testDistBearGivePot();
	testDistStumpScareCamera();
}

// MSG_TEST_DIST block A (41E403) 1268-1320
void Dispatcher::testDistCameraScroll() {
	warning("STUB/untested: Dispatcher::testDistCameraScroll not ported");
}

// MSG_TEST_DIST block B (41E577) 1322-1343
void Dispatcher::testDistCarefulZone() {
	warning("STUB/untested: Dispatcher::testDistCarefulZone not ported");
}

// MSG_TEST_DIST block C (41E5F9) 1344-1365
void Dispatcher::testDistForestDrift() {
	warning("STUB/untested: Dispatcher::testDistForestDrift not ported");
}

// MSG_TEST_DIST block D (41E6F3) 1366-1378
void Dispatcher::testDistBackLayerFlag() {
	warning("STUB/untested: Dispatcher::testDistBackLayerFlag not ported");
}

// MSG_TEST_DIST block E (41E762) 1380-1497
bool Dispatcher::testDistStump() {
	warning("STUB/untested: Dispatcher::testDistStump not ported");
	return false;
}

// MSG_TEST_DIST block F (41EB84) 1499-1580
bool Dispatcher::testDistVoron() {
	warning("STUB/untested: Dispatcher::testDistVoron not ported");
	return false;
}

// MSG_TEST_DIST block G (41EDF5) 1582-1620
bool Dispatcher::testDistStartTriggers() {
	warning("STUB/untested: Dispatcher::testDistStartTriggers not ported");
	return false;
}

// MSG_TEST_DIST block H (41EF49) 1622-1659
bool Dispatcher::testDistBearApproach() {
	warning("STUB/untested: Dispatcher::testDistBearApproach not ported");
	return false;
}

// MSG_TEST_DIST block I (41F071) 1661-1714
bool Dispatcher::testDistBearHero() {
	warning("STUB/untested: Dispatcher::testDistBearHero not ported");
	return false;
}

// MSG_TEST_DIST block J (41F211) 1716-1733
bool Dispatcher::testDistWolfApproachBoy() {
	warning("STUB/untested: Dispatcher::testDistWolfApproachBoy not ported");
	return false;
}

// MSG_TEST_DIST block K (41D4FE) 1734-1827
void Dispatcher::testDistSquirrelLookAndBasketWall() {
	warning("STUB/untested: Dispatcher::testDistSquirrelLookAndBasketWall not ported");
}

// MSG_TEST_DIST block L (41F61F) 1829-1852
void Dispatcher::testDistFinalRun() {
	warning("STUB/untested: Dispatcher::testDistFinalRun not ported");
}

// MSG_TEST_DIST block M (41F6C2) 1854-2043 and 2583-2638
void Dispatcher::testDistMushman() {
	warning("STUB/untested: Dispatcher::testDistMushman not ported");
}

// MSG_TEST_DIST block N (41FDF1) 2045-2107
void Dispatcher::testDistCottageEnter() {
	warning("STUB/untested: Dispatcher::testDistCottageEnter not ported");
}

// MSG_TEST_DIST block O (41FFCF) 2108-2243
void Dispatcher::testDistBearWatch() {
	warning("STUB/untested: Dispatcher::testDistBearWatch not ported");
}

// MSG_TEST_DIST block P (420165) 2245-2305
void Dispatcher::testDistBasketWatch() {
	warning("STUB/untested: Dispatcher::testDistBasketWatch not ported");
}

// MSG_TEST_DIST block Q (4204D8) 2306-2366
void Dispatcher::testDistWolfChase() {
	warning("STUB/untested: Dispatcher::testDistWolfChase not ported");
}

// MSG_TEST_DIST block R (420712) 2368-2479
void Dispatcher::testDistWolfAttackWatch() {
	warning("STUB/untested: Dispatcher::testDistWolfAttackWatch not ported");
}

// MSG_TEST_DIST block S (4207B3) 2482-2511
void Dispatcher::testDistPotPickWatch() {
	warning("STUB/untested: Dispatcher::testDistPotPickWatch not ported");
}

// MSG_TEST_DIST block T (420B60) 2512-2571
void Dispatcher::testDistBearGivePot() {
	warning("STUB/untested: Dispatcher::testDistBearGivePot not ported");
}

// MSG_TEST_DIST block U (420D1E) 2573-2580
void Dispatcher::testDistStumpScareCamera() {
	warning("STUB/untested: Dispatcher::testDistStumpScareCamera not ported");
}

// MSG_SHOW_POT (420E8E) 2642-2673
void Dispatcher::onShowPot(Message *msg) {
	warning("STUB/untested: Dispatcher::onShowPot (kind %d) not ported", msg->_cmd);
}

// MSG_BOY_SCARED (420DC4) 2675-2700
void Dispatcher::onBoyScared(Message *msg) {
	warning("STUB/untested: Dispatcher::onBoyScared (kind %d) not ported", msg->_cmd);
}

// MSG_BOY_HIDE (420FC7) 2706-2709
void Dispatcher::onBoyHide(Message *msg) {
	warning("STUB/untested: Dispatcher::onBoyHide (kind %d) not ported", msg->_cmd);
}

// MSG_HIDE_POT (420FAB) 2711-2715
void Dispatcher::onHidePot(Message *msg) {
	warning("STUB/untested: Dispatcher::onHidePot (kind %d) not ported", msg->_cmd);
}

// MSG_SHOW_SQUIRREL (420FD7) 2723-2766
void Dispatcher::onShowSquirrel(Message *msg) {
	warning("STUB/untested: Dispatcher::onShowSquirrel (kind %d) not ported", msg->_cmd);
}

// MSG_DROP_STONE (421117) 2770-2827
void Dispatcher::onDropStone(Message *msg) {
	warning("STUB/untested: Dispatcher::onDropStone (kind %d) not ported", msg->_cmd);
}

// MSG_NEGATIVE_SHIFT (42135C) 2831-2843
void Dispatcher::onNegativeShift(Message *msg) {
	warning("STUB/untested: Dispatcher::onNegativeShift (kind %d) not ported", msg->_cmd);
}

// MSG_STUMP_SCARES (4212D1) 2845-2859
void Dispatcher::onStumpScares(Message *msg) {
	warning("STUB/untested: Dispatcher::onStumpScares (kind %d) not ported", msg->_cmd);
}

// MSG_HIDE_MUSH (4216E8) 2867-2884
void Dispatcher::onHideMush(Message *msg) {
	warning("STUB/untested: Dispatcher::onHideMush (kind %d) not ported", msg->_cmd);
}

// MSG_MUSHROOM_SHOW (4213C8) 2886-2986
void Dispatcher::onMushroomShow(Message *msg) {
	warning("STUB/untested: Dispatcher::onMushroomShow (kind %d) not ported", msg->_cmd);
}

// MSG_TEST_MUSH_HERE (42178B) 2994-3097
void Dispatcher::onTestMushHere(Message *msg) {
	warning("STUB/untested: Dispatcher::onTestMushHere (kind %d) not ported", msg->_cmd);
}

// MSG_TEST_BAD_MUSH (4219AD) 3099-3169
void Dispatcher::onTestBadMush(Message *msg) {
	warning("STUB/untested: Dispatcher::onTestBadMush (kind %d) not ported", msg->_cmd);
}

// MSG_HIDE_SWING_MUSH (421BB4) 3175-3183
void Dispatcher::onHideSwingMush(Message *msg) {
	warning("STUB/untested: Dispatcher::onHideSwingMush (kind %d) not ported", msg->_cmd);
}

// MSG_STONE_FALLING (421BF9) 3187-3236
void Dispatcher::onStoneFalling(Message *msg) {
	warning("STUB/untested: Dispatcher::onStoneFalling (kind %d) not ported", msg->_cmd);
}

// MSG_WOLF_SCARES_BOY (421DD9) 3240-3260
void Dispatcher::onWolfScaresBoy(Message *msg) {
	warning("STUB/untested: Dispatcher::onWolfScaresBoy (kind %d) not ported", msg->_cmd);
}

// MSG_MUSHMAN_SHOW (421D01) 3262-3291
void Dispatcher::onMushmanShow(Message *msg) {
	warning("STUB/untested: Dispatcher::onMushmanShow (kind %d) not ported", msg->_cmd);
}

// MSG_STOP_NOW (422083) 3295-3300
void Dispatcher::onStopNow(Message *msg) {
	warning("STUB/untested: Dispatcher::onStopNow (kind %d) not ported", msg->_cmd);
}

// MSGWAV_BOY_CHOOSE_CRY_BEAR (421E76) 3302-3376
void Dispatcher::onBoyChooseCryBear(Message *msg) {
	warning("STUB/untested: Dispatcher::onBoyChooseCryBear (kind %d) not ported", msg->_cmd);
}

} // End of namespace Mdream

} // End of namespace NGI
