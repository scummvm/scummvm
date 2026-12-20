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
#include "ngi/adv/barmalei/cursor.h"
#include "ngi/adv/barmalei/scenetools.h"
#include "ngi/adv/halge/help.h"
#include "ngi/adv/halge/inventory.h"
#include "ngi/adv/halge/scenes.h"
#include "ngi/adv/halge/statusbar.h"
#include "ngi/adv/halge/tools.h"
#include "ngi/adv/halge/towertools.h"

namespace NGI {

namespace Halge {

namespace {

enum {
	kScene = 659,
	kStage = 49,
	kLever = 679,
	kLeverFlip = 683,
	kGauge = 684,
	kGaugeMovement = 685,
	kGaugeQueue = 696,
	kSmoke = 688,
	kSmokeDone = 692,
	kSmokeQueue = 697,
	kFlame = 693,
	kFlameMovement = 694,
	kShade = 678,
	kStartItem = 81,
	kLeverHit = 197,
	kHelpButton = 909,
	kRulesHit = 1329,
	kHintHit = 1332,
	kStageOwlMenu = 55,
	kStageNext = 47
};

// unk_4FAA84: the messages of the music
const uint16 kMusic[10] = { 1204, 1196, 1195, 1193, 1192, 1191, 1189, 1182, 1181, 1180 };

struct LeverState {
	// the lever is held (5524)
	bool _holding = false;
	// the gauge (5532) and the phase it shows (5612)
	AniObject *_gauge = nullptr;
	int _phase = 0;
	// the ticks the aim is right (5536)
	int _aimTicks = 0;
	// the smoke burns (5544)
	bool _smoking = false;
	// the mouse (5548, 5552)
	int _mouseX = 0;
	int _mouseY = 0;
	// the ticks of the end (5556)
	int _endTimer = 0;
	// the input is on (5620)
	int _inputEnabled = 0;
};

LeverState s_state;

// Scene0659_getGaugePhase (427A50)
void gaugeFrame(int *frame) {
	*frame = s_state._phase;
}

void hideSmoke(Game &game) {
	AniObject *smoke = aniOf(game, kSmoke);

	// crash guard: the original takes the animation without a test
	if (smoke)
		Ani::hide(smoke);

	s_state._smoking = false;
}

void exitStage(Game &game) {
	game._globals._nextStage = kStageNext;
	game._keepMusic = true;
	game._help->removeAll();
	game._loadScreenOverride = 1;
	game.sceneEnd();
}

void updateCursor(Game &game) {
	const int x = game._mouse.x + g_ngi->_sceneRect.left;
	const int y = game._mouse.y + g_ngi->_sceneRect.top;
	const int id = static_cast<uint16>(game._scene->hitTest(x, y, nullptr));
	const bool hand = id == kHelpButton || id == kRulesHit || id == kHintHit;

	game.showCursor(true);

	if (hand)
		game.setCursor(Barmalei::kCursorHand);
	else if (s_state._holding)
		game.setCursor(Barmalei::kCursorNone);
	else
		game.setCursor(Barmalei::kCursorPointer);
}

// the lever is pulled: the aim shows on the gauge and the smoke and the flame follow
void updateLever(Game &game) {
	const int mouseY = s_state._mouseY + 11;
	const int mouseX = s_state._mouseX + 28;

	if (s_state._aimTicks == 30) {
		MessageQueue *queue = copyQueue(game.sceneById(kScene), kSmokeQueue);

		// crash guard: the original appends to the queue without a test
		if (queue)
			queue->addCommandToEnd(new Command(kSmoke, 17, 2004, 0, 0, 0, 1, 0, 0, 0));

		Command *command = queue ? queue->getCommandByIndex(0) : nullptr;

		// crash guard: the original takes the command without a test
		if (command) {
			command->_x = 393;
			command->_y = 252;
		}

		queueOn(aniOf(game, kSmoke), queue);
		s_state._smoking = true;
	} else if (s_state._smoking && s_state._aimTicks < 30) {
		hideSmoke(game);
	}

	if (s_state._aimTicks == 60) {
		hideSmoke(game);

		AniObject *flame = aniOf(game, kFlame);

		// crash guard: the original takes the animation without a test
		if (flame) {
			Ani::setStaticsAt(flame, 388, 207, kFlameMovement, 0);
			flame->_z = 30;
			Ani::startAnimEx(flame, kFlameMovement, 0);
		}

		s_state._endTimer = 30;
		game._globals._leverWon = true;
	}

	if (fabs(mouseY - (mouseX * 3.04878 - 936.28601)) >= 20.0 || abs(mouseY - 143) >= 70) {
		s_state._phase = 0;
		s_state._aimTicks = 0;
		hideSmoke(game);
	} else {
		// crash guard: the original takes the gauge without a test
		if (s_state._gauge)
			s_state._gauge->setPos(396, 273);

		int phase = static_cast<int>(10.0 - abs(143 - mouseY) * 0.14285715);

		if (phase == 10)
			phase = 9;

		s_state._phase = phase;

		if (static_cast<uint>(phase) <= 8)
			s_state._aimTicks = 0;
		else
			s_state._aimTicks++;
	}
}

void handleTick(Game &game) {
	game._shuffler->tick();
	game._statusBar->tick(0);
	updateCursor(game);

	if (s_state._holding && !s_state._endTimer)
		updateLever(game);

	if (s_state._endTimer) {
		if (++s_state._endTimer > 50)
			exitStage(game);
	}
}

void handleObjectClick(Game &game, Message *message) {
	switch (static_cast<uint16>(message->_parentId)) {
	case kLeverHit:
		s_state._holding = true;
		break;

	case kRulesHit:
		showHelpPage(game, 41, 0);
		break;

	case kHintHit:
		showHelpPage(game, 42, 1);
		break;

	default:
		break;
	}
}

// the clock ran out
void handleTimeOut(Game &game) {
	if (s_state._endTimer)
		return;

	AniObject *lever = aniOf(game, kLever);

	// crash guard: the original takes the animation without a test
	if (lever)
		Ani::startAnim(lever, kLeverFlip, 0);

	s_state._endTimer = 20;
	s_state._aimTicks = 0;

	AniObject *gauge = aniOf(game, kGauge);

	// crash guard: the original takes the animation without a test
	if (gauge) {
		gauge->setPos(-10000, -10000);
		Ani::hide(gauge);
	}

	hideSmoke(game);
}

// Scene0659_handleMessage (426EC0)
void handler(Game &game, Message *message) {
	Game::globalHandler(game, message);

	const bool taken = game._statusBar->_inventory->handleMessage(message);

	switch (message->_cmd) {
	case 130:
		handleTimeOut(game);
		break;

	case 1001:
		game._scene->clickHit(g_ngi->_sceneRect.left + message->_x, g_ngi->_sceneRect.top + message->_y);

		if (!taken)
			dropHeldAfterClick(game);
		break;

	case 1006: {
		s_state._mouseX = g_ngi->_sceneRect.left + message->_x;
		s_state._mouseY = g_ngi->_sceneRect.top + message->_y;

		PictureObject *shade = game._scene->pictureById(kShade, 0);

		// crash guard: the original takes the picture without a test
		if (s_state._holding && shade)
			shade->setPos(s_state._mouseX, s_state._mouseY);
		break;
	}

	case 1008:
		handleTick(game);
		break;

	case 2001:
		game._frame->scrollUpdate(0, 0);
		break;

	case 2004: {
		AniObject *smoke = aniOf(game, kSmoke);

		// crash guard: the original takes the animation without a test
		if (smoke)
			Ani::startAnimEx(smoke, kSmokeDone, 0);
		break;
	}

	case 2100:
		s_state._inputEnabled = message->_z;

		if (!s_state._inputEnabled)
			game.setWaitCursor();
		break;

	case 2103:
		handleObjectClick(game, message);
		break;

	case 111112:
		game._help->removeAll();
		game._globals._nextStage = kStageOwlMenu;
		game._loadScreenOverride = 1;
		game._globals._returnStage = kStageNext;
		game.showCursor(true);
		game.sceneEnd();
		break;

	case 111126:
		showHelpPage(game, 41, 0);
		break;

	default:
		break;
	}
}

// Scene0659_init (427780)
void init(Game &game) {
	Scene *scene = game._scene;

	scene->reset();
	game._handler = handler;

	SoundList *list = game._sound.list(867);

	if (list)
		game._sound._lists.push_back(list);

	game._shuffler.reset(new MusicShuffler(game));
	game._shuffler->setTable(kMusic, ARRAYSIZE(kMusic));
	game._shuffler->enable(true, 0);
	s_state = LeverState();

	PictureObject *shade = scene->pictureById(kShade, 0);

	// crash guard: the original takes the picture without a test
	if (shade) {
		shade->setPos(-1000, -1000);
		shade->_z = 10;
	}

	AniObject *lever = aniOf(game, kLever);

	// crash guard: the original takes the animation without a test
	if (lever) {
		Ani::setStaticsAt(lever, 356, 351, kLeverFlip, 0);
		lever->_z = 100;
	}

	scene->update(0);
	scene->update(0);

	Inventory *inventory = game._statusBar->_inventory.get();

	game._statusBar->setup(261, 1, 15, 261, 261, 0, 0, 0, 0);
	inventory->hideAllIcons();
	inventory->setPage(1);
	inventory->resetPage();
	inventory->setCarryFlag(false);
	inventory->setScrollFlag(false);
	inventory->addItem(kStartItem, true);

	// Scene0659_setupGauge (427980)
	s_state._gauge = aniOf(game, kGauge);

	// crash guard: the original takes the animation without a test
	if (s_state._gauge) {
		s_state._gauge->_callback2 = gaugeFrame;
		Ani::setStaticsAt(s_state._gauge, 394, 237, kGaugeMovement, 0);
		s_state._phase = 0;
		s_state._gauge->_z = 50;
		queueOn(s_state._gauge, copyQueue(scene, kGaugeQueue));
		s_state._gauge->setPos(-1000000, -100000);
	}

	game._globals._leverWon = false;
	game._frame->init(true);
	game._frame->setMargins(200, 200, 300, 300);
	game._frame->setLocked(true);
}

} // End of anonymous namespace

// Scene0659 (stage 49): the lever of the tower
void registerScene0659(Game &game) {
	game.registerStage(kStage, init);
}

} // End of namespace Halge

} // End of namespace NGI
