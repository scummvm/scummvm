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

#include "ngi/fullpipe/arcadeinterface.h"
#include "ngi/fullpipe/objectnames.h"
#include "ngi/fullpipe/constants.h"
#include "ngi/utils.h"
#include "ngi/gfx.h"
#include "ngi/messages.h"
#include "ngi/motion.h"
#include "ngi/fullpipe/scenes.h"
#include "ngi/statics.h"
#include "ngi/scene.h"
#include "ngi/interaction.h"
#include "ngi/gameloader.h"
#include "ngi/behavior.h"
#include "ngi/fullpipe/taskmanager.h"
#include "ngi/fullpipe/sc04controller.h"
#include "ngi/sound.h"

#include "common/formats/xmlparser.h"

#include "audio/mixer.h"

namespace NGI {

static const int scene04_speakerPhases[] = {
	0, 1,  2,  3, -1, -1,
	0, 2,  3, -1, -1, -1,
	0, 2, -1, -1, -1, -1
};

void sceneHandler04_putKozyawkaBack(AniObject *ani);
static bool scene04_click(Common::Point pos);

// the camera follows the hero (CFPController +60) or not
static void scene04_followHero(bool follow) {
	sceneController(*g_ngi->_currentScene).setFollowHero(follow);
}

static void scene04_startArcade();
static void scene04_stopArcade();
static void scene04_winArcade();
static void scene04_speedUpBall();

// Ids of the Android arcade (obj.h)
static const int kQueueGoLamps = 23151; // QU_SC4_GOLAMPS
static const int kMovLampsToRed = 23149; // MV_SC4_LAMPS_TORED
static const int kMovKozawToPlank = 497; // MV_KZW_TOPLANK
static const int kAniLamps = 23146; // ANI_SC4_LAMPS
static const int kAniBigBall = 4923;
static const int kQueueBallWalkRight = 4919; // QU_BALL_WALKR
static const int kQueueBallWalkLeft = 4920;
static const int kSoundStart = 63310; // SND_MUS_SC04_START, _LOOP, _STOP1, _STOP2
static const int kSoundLoop = 63311;
static const int kSoundStop1 = 63312;
static const int kSoundStop2 = 63313;
// the hint 1_05 ("Подсказка_1_05") is on while the arcade runs
#define SC4_HINT_STATE "\xcf\xee\xe4\xf1\xea\xe0\xe7\xea\xe0\x5f\x31\x5f\x30\x35"
#define SC4_HINT_ON "\xc2\xea\xeb\xfe\xf7\xe5\xed\xe0"

// sc_4_settings.xml (CSc04Controller::ReadSettingsXml)
class Scene04SettingsParser : public Common::XMLParser {
private:
	CUSTOM_XML_PARSER(Scene04SettingsParser) {
		XML_KEY(SETTINGS)
			XML_KEY(KOZAWKA)
				XML_PROP(frameDelayK, false)
				XML_PROP(startDelay, false)
			KEY_END()
			XML_KEY(CLOCK)
				XML_PROP(frameDelayK, false)
			KEY_END()
		KEY_END()
	} PARSER_END()

	bool parserCallback_SETTINGS(ParserNode *) { return true; }

	bool parserCallback_KOZAWKA(ParserNode *node) {
		g_vars->scene04_kozawDelayK = atof(node->values.getValOrDefault("frameDelayK", "1.0").c_str());
		g_vars->scene04_kozawStartDelay = atof(node->values.getValOrDefault("startDelay", "0.0").c_str());
		return true;
	}

	bool parserCallback_CLOCK(ParserNode *node) {
		g_vars->scene04_clockDelayK = atof(node->values.getValOrDefault("frameDelayK", "1.0").c_str());
		return true;
	}
};

void scene04_speakerCallback(int *phase) {
	if (g_vars->scene04_soundPlaying) {
		if (g_vars->scene04_speakerPhase >= 0) {
			*phase = scene04_speakerPhases[g_vars->scene04_speakerPhase + 6 * g_vars->scene04_speakerVariant];

			g_vars->scene04_speakerPhase++;

			if (scene04_speakerPhases[g_vars->scene04_speakerPhase + 6 * g_vars->scene04_speakerVariant] < 0) {
				g_vars->scene04_speakerPhase = 0;
				g_vars->scene04_speakerVariant = g_ngi->_rnd.getRandomNumber(2);
			}
		} else {
			++g_vars->scene04_speakerPhase;
		}
	}
}

void scene04_springCallback(int *phase) {
	// do nothing
}

void scene04_initScene(Scene *sc) {
	debugC(1, kDebugSceneLogic, "scene04_initScene()");

#if 0
	Inventory2 *inv = getGameLoaderInventory();
	inv->addItem(ANI_INV_COIN, 1);
	inv->recalcItemPos();
#endif

	g_vars->scene04_dudeOnLadder = false;
	g_vars->scene04_bottle = sc->findPictureObjectById(PIC_SC4_BOTTLE, 0);
	g_vars->scene04_hand = sc->findAniObjectById(ANI_HAND, -1);
	g_vars->scene04_plank = sc->findAniObjectById(ANI_PLANK, -1);
	g_vars->scene04_clock = sc->findAniObjectById(ANI_CLOCK, -1);
	g_vars->scene04_spring = sc->findAniObjectById(ANI_SPRING, -1);
	g_vars->scene04_mamasha = sc->findAniObjectById(ANI_MAMASHA_4, -1);
	g_vars->scene04_boot = sc->findAniObjectById(ANI_SC4_BOOT, -1);
	g_vars->scene04_ladder = nullptr;

	AniObject *koz = sc->findAniObjectById(ANI_KOZAWKA, -1);

	if (koz) {
		Movement *kozmov = koz->getMovement(MV_KZW_JUMP);
		if (kozmov) {
			uint kozsize = kozmov->_currMovement ? kozmov->_currMovement->_phases.size() : kozmov->_phases.size();

			for (uint i = 0; i < kozsize; i++) {
				kozmov->setCurFrame(i);

				if (kozmov->_framePosOffsets.size()) {
					g_vars->scene04_jumpingKozyawki[i] = kozmov->_framePosOffsets[kozmov->_curFrame];
				} else {
					kozmov->_somePoint.x = 0;
					kozmov->_somePoint.y = 0;
					g_vars->scene04_jumpingKozyawki[i] = kozmov->_somePoint;
				}
			}
		}

		kozmov = koz->getMovement(MV_KZW_JUMPROTATE);
		if (kozmov) {
			uint kozsize = kozmov->_currMovement ? kozmov->_currMovement->_phases.size() : kozmov->_phases.size();

			for (uint i = 0; i < kozsize; i++) {
				kozmov->setCurFrame(i);

				if (kozmov->_framePosOffsets.size()) {
					g_vars->scene04_jumpRotateKozyawki[i] = kozmov->_framePosOffsets[kozmov->_curFrame];
				} else {
					kozmov->_somePoint.x = 0;
					kozmov->_somePoint.y = 0;
					g_vars->scene04_jumpRotateKozyawki[i] = kozmov->_somePoint;
				}
			}
		}
	}

	Interact *plank = getGameLoaderInteractionController()->findInteraction(ANI_PLANK, 0, 0);
	if (plank)
		plank->_flags |= 8;

	if (g_ngi->getStateId(sO_Jar_4) == g_ngi->getStateValue(sO_Jar_4, sO_UpsideDown)) {
		debugC(2, kDebugSceneLogic, "scene04: Jar is upside down");

		g_vars->scene04_bottleObjList.clear();
		g_vars->scene04_kozyawkiObjList.clear();

		sc->findPictureObjectById(PIC_SC4_BOTTLE, 0)->_flags &= 0xfffb;
		sc->findPictureObjectById(PIC_SC4_MASK, 0)->_flags &= 0xfffb;
		sc->findAniObjectById(ANI_SPRING, 0)->_flags &= 0xfffb;

		g_vars->scene04_clockCanGo = false;
		g_vars->scene04_objectIsTaken = false;
	} else {
		debugC(2, kDebugSceneLogic, "scene04: Jar is NOT upside down");

		AniObject *spring = sc->findAniObjectById(ANI_SPRING, -1);

		if (spring)
			spring->_callback2 = scene04_springCallback;

		g_vars->scene04_bottleObjList.clear();
		g_vars->scene04_bottleObjList.push_back(sc->findPictureObjectById(PIC_SC4_BOTTLE, 0));
		g_vars->scene04_bottleObjList.push_back(sc->findPictureObjectById(PIC_SC4_MASK, 0));

		g_vars->scene04_kozyawkiObjList.clear();

		if (koz) {
			debugC(2, kDebugSceneLogic, "scene04: We're in koz");

			// Android: the PNG phases are loaded with the scene
			if (!g_ngi->isAndroidFullPipe())
				koz->loadMovements();

			koz->_statics = koz->getStatic(ST_KZW_EMPTY);
			koz->setPos(0, 0);
			koz->hide();

			g_vars->scene04_kozyawkiObjList.push_back(koz);

			for (int i = 0; i < 6; i++) {
				AniObject *koz1 = new AniObject(koz);

				sc->addAni(koz1, 1);
				koz1->_statics = koz->getStatic(ST_KZW_EMPTY);
				koz1->setPos(0, 0);
				koz1->hide();
				g_vars->scene04_kozyawkiObjList.push_back(koz1);
			}
		}
		sc->findPictureObjectById(PIC_SC4_BOTTLE2, 0)->_flags &= 0xfffb;

		g_vars->scene04_clockCanGo = true;
		g_vars->scene04_objectIsTaken = true;

		debugC(2, kDebugSceneLogic, "scene04: kozObjList size: %d", g_vars->scene04_kozyawkiObjList.size());
	}

	g_vars->scene04_bottleIsTaken = false;
	g_vars->scene04_soundPlaying = false;
	g_vars->scene04_kozyawkaOnLadder = false;
	g_vars->scene04_walkingKozyawka = nullptr;
	g_vars->scene04_bottleWeight = 2;
	g_vars->scene04_dynamicPhaseIndex = 0;

	g_vars->scene04_kozyawkiAni.clear();

	g_ngi->setState(sO_LowerPipe, g_ngi->getStateValue(sO_LowerPipe, sO_IsClosed));

	g_vars->scene04_var07 = false;
	g_vars->scene04_ladderClickable = false;
	g_vars->scene04_coinPut = false;
	g_vars->scene04_handIsDown = false;
	g_vars->scene04_dudeInBottle = false;
	g_vars->scene04_kozHeadRaised = false;
	g_vars->scene04_bottleIsDropped = false;
	g_vars->scene04_bigBallIn = true;
	g_vars->scene04_bigBallCounter = 0;
	g_vars->scene04_bigBallFromLeft = true;

	if (g_ngi->getStateId(sO_BigMumsy) != g_ngi->getStateValue(sO_BigMumsy, sO_IsGone))
		g_vars->scene04_mamasha->hide();

	g_vars->scene04_speaker = sc->findAniObjectById(ANI_SPEAKER_4, -1);
	g_vars->scene04_speaker->_callback2 = scene04_speakerCallback;
	g_vars->scene04_speaker->startMovement(MV_SPK4_PLAY, 0, -1);

	g_vars->scene04_speakerVariant = 0;
	g_vars->scene04_speakerPhase = 0;

	g_vars->scene04_musicStage = 0;

	g_ngi->initArcadeKeys("SC_4");

	if (g_ngi->isAndroidFullPipe()) {
		g_vars->scene04_cameraLocked = false;
		g_vars->scene04_demoScroll = false;
		g_vars->scene04_hintPending = false;
		g_vars->scene04_kozawInBottle = false;
		g_vars->scene04_ladderActed = false;
		g_vars->scene04_ladderArrow = sc->findPictureObjectById(PIC_SC_4_ARROW_1, 0);
		g_vars->scene04_ladderTimer = -1;
		g_vars->scene04_blinkTimer = -1;
		g_vars->scene04_blinkToggle = false;
		g_vars->scene04_lamps = sc->findAniObjectById(kAniLamps, 0);
		g_vars->scene04_musicStopped = false;
		g_vars->scene04_ballFromRight = false;

		Scene04SettingsParser settings;
		if (!settings.loadFile("data/sc_4_settings.xml") || !settings.parse())
			warning("Could not read sc_4_settings.xml");
	}
}

// CSc04Controller::OnShow: after CFPController::OnShow the margins and offsets of the camera (the rest is in scene04_initScene)
void Sc04Controller::onShow() {
	FPController::onShow();
	_marginX = 300;
	_marginY = 200;
	_offsetX = 400;
	_offsetY = 300;
}

// CSc04Controller::OnRender: the arcade interface over the scene
void Sc04Controller::onRender(Common::Point) {
	g_ngi->arcadeInterface().render();
}

// CSc04Controller::CanSwipeMan: not while the camera is held
bool Sc04Controller::canSwipeMan(float, float) {
	return !g_vars->scene04_cameraLocked;
}

// CSc04Controller::OnMouseLKeyUp: the ladder, the plank and the hero on the ladder, between the swipe and the tap of the base class
// (ADAPTATION: in the original the base call comes first and includes the tap, see FPController::onMouseLKeyUp)
bool Sc04Controller::onMouseLKeyUp(uint32 id, float x, float y) {
	if (onMouseLKeyUpSwipe(x, y))
		return true;
	if (scene04_click(Common::Point(x - _scene->_x, y - _scene->_y)))
		return true;
	return onTap(x, y);
}

// CSc04Controller::UpdateScroll: while the arcade runs or the hand moves, the camera is held at x 380 (the jar, the plank and the ladder
// are in view); the camera follows the hero again when neither the ladder nor the arcade are used and no demo scroll is running
void Sc04Controller::updateScroll() {
	if (!g_vars->scene04_dudeOnLadder && !g_vars->scene04_soundPlaying)
		g_vars->scene04_cameraLocked = false;

	const bool handMoves = g_vars->scene04_hand && (g_vars->scene04_hand->_flags & 4) && g_vars->scene04_hand->_movement;
	if (handMoves)
		g_vars->scene04_cameraLocked = true;

	if (g_vars->scene04_cameraLocked) {
		if (handMoves || (g_vars->scene04_soundPlaying && g_ngi->_aniMan)) {
			setFollowHero(false);
			if (fabsf(_scene->_x - 380.0f) > 3.0f)
				setScrollTarget(380.0f - _scene->_x);
		}
	} else if (!g_vars->scene04_demoScroll) {
		setFollowHero(true);
	}
	FPController::updateScroll();
}

bool sceneHandler04_friesAreWalking() {
	if (g_vars->scene04_dudeOnLadder && g_ngi->_aniMan->isIdle() && !(g_ngi->_aniMan->_flags & 0x100)) {
		int col = g_vars->scene04_ladder->getCurrentStep(g_ngi->_aniMan);
		if (col >= 3 && col <= 6 ) {
			Movement *koz;

			if (!g_vars->scene04_walkingKozyawka
				 || (koz = g_vars->scene04_walkingKozyawka->_movement) == nullptr
				 || koz->_id != MV_KZW_WALKPLANK
				 || koz->_curFrame < 10
				 || koz->_curFrame > 41)
				return true;
		}
	}

	return false;
}

int scene04_updateCursor() {
	g_ngi->updateCursorCommon();

	if (g_ngi->_objectIdAtCursor == PIC_SC4_LRTRUBA) {
		if (!g_vars->scene04_objectIsTaken) {
			g_ngi->_cursorId = PIC_CSR_DEFAULT;

			return g_ngi->_cursorId;
		}
	} else if (g_ngi->_objectIdAtCursor == ANI_PLANK || g_ngi->_objectIdAtCursor == PIC_SC4_PLANK) {
		if (g_ngi->_objectIdAtCursor == ANI_PLANK && g_ngi->_cursorId != PIC_CSR_ITN)
			return g_ngi->_cursorId;

		if (g_ngi->_objectIdAtCursor == ANI_PLANK || (g_ngi->_objectIdAtCursor == PIC_SC4_PLANK && g_ngi->_cursorId == PIC_CSR_DEFAULT)) {
			if (sceneHandler04_friesAreWalking()) {
				g_ngi->_cursorId = PIC_CSR_ARCADE1;
				return g_ngi->_cursorId;
			}
			if (g_vars->scene04_soundPlaying) {
				g_ngi->_cursorId = PIC_CSR_DEFAULT;
				return g_ngi->_cursorId;
			}
		}
	}

	if (g_ngi->_cursorId == PIC_CSR_ITN && g_ngi->_objectIdAtCursor == PIC_SC4_DOWNTRUBA)
		g_ngi->_cursorId = PIC_CSR_GOD;

	return g_ngi->_cursorId;
}

void sceneHandler04_checkBigBallClick() {
	AniObject *ball = g_ngi->_currentScene->findAniObjectById(ANI_BIGBALL, -1);

	if (ball)
		for (uint i = 0; i < ball->_movements.size(); i++)
			ball->_movements[i]->_loopDelay = 73;

	g_vars->scene04_bigBallIn = true;
}

void sceneHandler04_clickBottle() {
	if (!g_vars->scene04_bottleIsTaken)
		g_vars->scene04_springOffset += 5;
}

void sceneHandler04_clickButton() {
	AniObject *but = g_ngi->_currentScene->findAniObjectById(ANI_BUTTON, -1);

	if (but) {
		if (!g_vars->scene04_clock->_movement ||
			(g_vars->scene04_clock->_movement->_id == MV_CLK_GO && g_vars->scene04_clock->_movement->_curFrame > 3 &&
			 g_vars->scene04_clock->_movement->_curFrame < 105)) {
			if (!g_vars->scene04_hand->_movement && !g_vars->scene04_bottleIsTaken) {
				but->startMovement(MV_BTN_CLICK, 0, -1);
				g_vars->scene04_hand->startMovement(MV_HND_POINT, 0, -1);
			}
		}
	}
}

static Command *scene04_addCommand(MessageQueue *mq, const char *name, bool user) {
	Command *cmd = new Command();
	cmd->_cmd = user ? kCmdUser : kCmdMessage;
	cmd->_messageName = name;
	cmd->_wait = 0;
	cmd->_excFlags = 2;
	mq->addCommandToEnd(cmd);
	return cmd;
}

// CSc04Controller::DoWalkLadder
void sceneHandler04_downLadder(int x, int y) {
	if (!g_ngi->isAndroidFullPipe()) {
		g_vars->scene04_ladder->startMove(g_ngi->_aniMan, x + g_vars->scene04_ladder->_entryOffsetX, y + g_vars->scene04_ladder->_entryOffsetY, 0, 0);
		return;
	}

	g_vars->scene04_cameraLocked = true;
	MessageQueue *mq = g_vars->scene04_ladder->startMove(g_ngi->_aniMan, x + g_vars->scene04_ladder->_entryOffsetX, y + g_vars->scene04_ladder->_entryOffsetY, 0, 0);
	if (!mq)
		return; // the original lets the hero jump here (ManCanJump, DoManJump): not ported

	if (g_vars->scene04_kozawInBottle) {
		g_vars->scene04_kozawInBottle = false;
		scene04_addCommand(mq, "MSG_KOZAWRESTART", false);
	}
	Command *rotate = scene04_addCommand(mq, "EXIT_ROTATE", true);
	rotate->_args["picId"] = "GD_SC4_LADDER";
	rotate->_args["where"] = "MSG_TOLADDER";
	if (g_vars->scene04_hintPending)
		scene04_addCommand(mq, "MSG_SC4_SHOW_HINT", false);
	scene04_addCommand(mq, "MSG_SC4_START_LADDER_TIMER", false);
}

void sceneHandler04_walkClimbLadder(Command *ex) {
	MessageQueue *mq = new MessageQueue(g_ngi->_globalMessageQueueList->compact());

	Command *ex1 = new Command(ANI_MAN, kCmdStartMovement, MV_MAN_TOLADDER, 0, 0, 0, 1, 0, 0, 0);

	ex1->_param = g_ngi->_aniMan->_copyId;
	ex1->_excFlags |= 2;

	mq->addCommandToEnd(ex1);

	Command *ex2 = new Command(ANI_MAN, kCmdStartMovement, MV_MAN_STOPLADDER, 0, 0, 0, 1, 0, 0, 0);

	ex2->_param = g_ngi->_aniMan->_copyId;
	ex2->_excFlags |= 2;

	mq->addCommandToEnd(ex2);

	Command *ex3;

	if (ex) {
		ex3 = ex->createClone();
	} else {
		ex3 = new Command(0, kCmdMessage, MSG_SC4_CLICKLADDER, 0, 0, 0, 1, 0, 0, 0);
		ex3->_excFlags |= 3;
	}

	mq->addCommandToEnd(ex3);

	mq->setFlags(mq->getFlags() | 1);

	mq->run(nullptr);

	g_vars->scene04_dudeOnLadder = 1;

	g_vars->scene04_ladder = new MctlLadder;
	g_vars->scene04_ladder->_x = 1089;
	g_vars->scene04_ladder->_y = 406;
	g_vars->scene04_ladder->_z = 12;
	g_vars->scene04_ladder->_stepX = 0;
	g_vars->scene04_ladder->_stepY = -40;
	g_vars->scene04_ladder->_entryOffsetX = 0;
	g_vars->scene04_ladder->_entryOffsetY = -60;

	g_vars->scene04_ladder->attachObject(g_ngi->_aniMan);

	if (g_vars->scene04_ladder->_ladmovements.empty()) {
		warning("STUB/untested: the ladder could not attach the hero (no Test_Ladder data)");
	} else if (g_vars->scene04_soundPlaying) {
		g_vars->scene04_ladder->_ladmovements.front()->movementIds->upStartId = MV_MAN_STARTLADDER2;
		g_vars->scene04_ladder->_ladmovements.front()->movementIds->upGoId = MV_MAN_GOLADDER2;
		g_vars->scene04_ladder->_ladmovements.front()->movementIds->upStopId = MV_MAN_STOPLADDER2;
		g_vars->scene04_ladder->_ladmovements.front()->staticIds[2] = ST_MAN_GOLADDER2;
	} else {
		g_vars->scene04_ladder->_ladmovements.front()->movementIds->upStartId = MV_MAN_STARTLADDER;
		g_vars->scene04_ladder->_ladmovements.front()->movementIds->upGoId = MV_MAN_GOLADDER;
		g_vars->scene04_ladder->_ladmovements.front()->movementIds->upStopId = MV_MAN_STOPLADDER;
		g_vars->scene04_ladder->_ladmovements.front()->staticIds[2] = ST_MAN_GOLADDER;
	}

	g_ngi->_aniMan->_z = 12;

	getSc2MctlCompoundBySceneId(g_ngi->_currentScene->_sceneId)->deactivate();
	getGameLoaderInteractionController()->disable();
}

void sceneHandler04_clickLadder() {
	g_vars->scene04_dudePosX = g_ngi->_aniMan->_x;
	g_vars->scene04_dudePosY = g_ngi->_aniMan->_y;

	if (g_vars->scene04_dudeOnLadder) {
		if (!g_ngi->_aniMan->isIdle() || (g_ngi->_aniMan->_flags & 0x100)) {
			g_vars->scene04_ladderClickable = true;
		} else {
			int h3 = 3 * g_vars->scene04_ladder->_stepY;
			int half = abs(g_vars->scene04_ladder->_stepY) / 2;
			int start = g_vars->scene04_ladder->_y - g_vars->scene04_ladder->_entryOffsetY;
			int min = 2 * h3 + start + half + 1;
			int max =     h3 + start - half - 1;

			if (g_vars->scene04_sceneClickY > max)
				g_vars->scene04_sceneClickY = max;

			if (g_vars->scene04_sceneClickY < min)
				g_vars->scene04_sceneClickY = min;

			sceneHandler04_downLadder(g_vars->scene04_sceneClickX, g_vars->scene04_sceneClickY);

			g_vars->scene04_ladderClickable = false;
		}
	} else {
		if (g_ngi->_aniMan->isIdle() && !(g_ngi->_aniMan->_flags & 0x100)) {
			if (abs(1095 - g_vars->scene04_dudePosX) > 1 || abs(434 - g_vars->scene04_dudePosY) > 1) {
				MessageQueue *mq = getSc2MctlCompoundBySceneId(g_ngi->_currentScene->_sceneId)->startMove(g_ngi->_aniMan, 1095, 434, 1, ST_MAN_UP);
				if (mq) {
					Command *ex = new Command(0, kCmdMessage, MSG_SC4_CLICKLADDER, 0, 0, 0, 1, 0, 0, 0);

					ex->_excFlags = 3;
					mq->addCommandToEnd(ex);

					postExCommand(g_ngi->_aniMan->_id, 2, 1095, 434, 0, -1);
				}
			} else {
				sceneHandler04_walkClimbLadder(nullptr);
			}
		}
	}
}

void sceneHandler04_jumpOnLadder() {
	if (g_ngi->_aniMan->_movement && g_ngi->_aniMan->_movement->_id != MV_MAN_LOOKLADDER)
		return;

	if (g_ngi->_aniMan->_statics->_staticsId != ST_MAN_STANDLADDER && g_ngi->_aniMan->_statics->_staticsId != ST_MAN_LADDERDOWN)
		return;

	g_ngi->_aniMan->setStatic(ST_MAN_LADDERDOWN);

	g_ngi->_aniMan->_flags |= 0x100;

	AniHandler aniHandler;
	MakeQueueStruct mkQueue;

	aniHandler.attachObject(ANI_MAN);

	mkQueue.ani = g_ngi->_aniMan;
	mkQueue.staticsId2 = ST_MAN_ONPLANK;
	mkQueue.x1 = 938;
	mkQueue.y1 = 442;
	mkQueue.destZ = 10;
	mkQueue.cycleCount = 1;
	mkQueue.flags = 78;
	mkQueue.movementId = MV_MAN_JUMPONPLANK;

	MessageQueue *mq = aniHandler.makeRunQueue(&mkQueue);

	if (mq) {
		mq->_flags |= 1;

		if (!mq->run(g_ngi->_aniMan))
			delete mq;

		g_ngi->_aniMan->_z = 10;
	}

	g_vars->scene04_ladderOffset = g_vars->scene04_ladder->getCurrentStep(g_ngi->_aniMan);
}

void sceneHandler04_clickPlank() {
	if (sceneHandler04_friesAreWalking())
		sceneHandler04_jumpOnLadder();
	else if (g_vars->scene04_dudeOnLadder)
		g_ngi->playSound(SND_4_033, 0);
	else if (!g_vars->scene04_soundPlaying)
		runQueue(QU_PNK_CLICK, 0);
}

void sceneHandler04_doDropBottle() {
	g_vars->scene04_bottleIsDropped = true;
	g_vars->scene04_bottleY = 10;
	g_vars->scene04_bottleWeight = 0;

	while (g_vars->scene04_kozyawkiAni.size()) {
		AniObject *koz = g_vars->scene04_kozyawkiAni.front();
		g_vars->scene04_kozyawkiAni.pop_front();

		for (Common::List<GameObject *>::iterator it = g_vars->scene04_bottleObjList.begin(); it != g_vars->scene04_bottleObjList.end(); ++it)
			if (*it == koz) {
				g_vars->scene04_bottleObjList.erase(it);
				break;
			}

		koz->setQueue(nullptr);
		koz->hide();

		g_vars->scene04_kozyawkiObjList.push_back(koz);
	}

	g_vars->scene04_hand->setStatic(ST_HND_EMPTY);

	g_vars->scene04_hand->setPos(429, 21);
	g_vars->scene04_hand->_z = 15;
}

void sceneHandler04_gotoLadder(Command *ex) {
	AniHandler aniHandler;
	MakeQueueStruct mkQueue;

	aniHandler.attachObject(ANI_MAN);

	mkQueue.ani = g_ngi->_aniMan;
	mkQueue.staticsId2 = ST_MAN_UP;
	mkQueue.x1 = 1095;
	mkQueue.y1 = 434;
	mkQueue.destZ = 12;
	mkQueue.cycleCount = 1;
	mkQueue.flags = 78;
	mkQueue.movementId = MV_MAN_PLANKTOLADDER;

	MessageQueue *mq = aniHandler.makeRunQueue(&mkQueue);

	if (mq) {
		mq->removeCommand(mq->getCount() - 1, 1);

		Command *ex1 = new Command(ANI_MAN, kCmdStartMovement, MV_MAN_TOLADDER, 0, 0, 0, 1, 0, 0, 0);
		ex1->_excFlags = 2;
		ex1->_wait = 1;
		ex1->_param = -1;
		mq->addCommandToEnd(ex1);

		Command *ex2 = new Command(ANI_MAN, kCmdStartMovement, MV_MAN_STOPLADDER, 0, 0, 0, 1, 0, 0, 0);
		ex2->_excFlags = 2;
		ex2->_wait = 1;
		ex2->_param = -1;
		mq->addCommandToEnd(ex2);

		Command *ex3 = new Command(g_ngi->_aniMan->_id, kCmdSetFlags, 256, 0, 0, 0, 1, 0, 0, 0);
		ex3->_z = 256;
		ex3->_messageNum = 0;
		ex3->_excFlags |= 3;
		mq->addCommandToEnd(ex3);

		if (ex) {
			Command *ex4 = ex->createClone();

			mq->addCommandToEnd(ex4);
		}

		mq->setFlags(mq->getFlags() | 1);

		if (mq->run(g_ngi->_aniMan)) {
			g_ngi->_aniMan->_z = 12;
			g_ngi->_aniMan->_flags |= 0x100;
		} else {
			delete mq;
		}
	}

	g_vars->scene04_kozyawkaOnLadder = false;
}

void sceneHandler04_lowerPlank() {
	g_vars->scene04_plank->startMovement(MV_PNK_WEIGHTRIGHT, 0, -1);
}

void sceneHandler04_manFromBottle() {
	for (Common::List<GameObject *>::iterator it = g_vars->scene04_bottleObjList.begin(); it != g_vars->scene04_bottleObjList.end(); ++it)
		if (*it == g_ngi->_aniMan) {
			g_vars->scene04_bottleObjList.erase(it);
			g_vars->scene04_bottleWeight -= 9;
			break;
		}

	if (g_vars->scene04_ladder)
		delete g_vars->scene04_ladder;

	g_vars->scene04_ladder = nullptr;

	getSc2MctlCompoundBySceneId(g_ngi->_currentScene->_sceneId)->activate();
	getGameLoaderInteractionController()->enable();
}

void sceneHandler04_manToBottle() {
	g_vars->scene04_bottleObjList.push_back(g_ngi->_aniMan);
	g_vars->scene04_springOffset = 5;
	g_vars->scene04_bottleWeight += 9;
	g_ngi->_aniMan2 = g_ngi->_aniMan;
	g_vars->scene04_dudeInBottle = 1;
}

void sceneHandler04_raisePlank() {
	g_vars->scene04_plank->startMovement(MV_PNK_WEIGHTLEFT, 0, -1);
}

MessageQueue *sceneHandler04_kozFly3(AniObject *ani, double phase) {
	AniHandler aniHandler;
	MakeQueueStruct mkQueue;

	debugC(2, kDebugSceneLogic, "scene04: kozFly3 (OK)");

	aniHandler.attachObject(ANI_KOZAWKA);

	mkQueue.ani = ani;
	mkQueue.staticsId2 = ST_KZW_SIT;
	mkQueue.x1 = (int)(723.0 - phase * 185.0);
	mkQueue.y1 = 486;
	mkQueue.destZ = 10;
	mkQueue.cycleCount = 1;
	mkQueue.flags = 78;
	mkQueue.movementId = MV_KZW_JUMP;

	MessageQueue *mq = aniHandler.makeRunQueue(&mkQueue);

	if (mq) {
		Command *ex = new Command(ANI_KOZAWKA, kCmdStartMovement, MV_KZW_STANDUP, 0, 0, 0, 1, 0, 0, 0);
		ex->_excFlags |= 2;
		ex->_param = ani->_copyId;
		mq->addCommandToEnd(ex);

		ex = new Command(ANI_KOZAWKA, kCmdStartMovement, MV_KZW_TURN, 0, 0, 0, 1, 0, 0, 0);
		ex->_excFlags |= 2;
		ex->_param = ani->_copyId;
		mq->addCommandToEnd(ex);

		for (int i = 0; i < 5; i++) {
			ex = new Command(ANI_KOZAWKA, kCmdStartMovement, rMV_KZW_GOR, 0, 0, 0, 1, 0, 0, 0);
			ex->_excFlags |= 2;
			ex->_param = ani->_copyId;
			mq->addCommandToEnd(ex);
		}

		ex = new Command(ANI_KOZAWKA, kCmdHide, 0, 0, 0, 0, 1, 0, 0, 0);
		ex->_excFlags |= 3;
		ex->_param = ani->_copyId;
		mq->addCommandToEnd(ex);

		ex = new Command(ANI_KOZAWKA, kCmdMessage, MSG_KOZAWRESTART, 0, 0, 0, 1, 0, 0, 0);
		ex->_excFlags |= 3;
		ex->_param = ani->_copyId;
		mq->addCommandToEnd(ex);
	}

	return mq;
}

MessageQueue *sceneHandler04_kozFly5(AniObject *ani, double phase) {
	AniHandler aniHandler;
	MakeQueueStruct mkQueue;

	debugC(2, kDebugSceneLogic, "scene04: kozFly5 (OK)");

	aniHandler.attachObject(ANI_KOZAWKA);

	mkQueue.ani = ani;
	mkQueue.staticsId2 = ST_KZW_JUMPOUT;
	mkQueue.x1 = 525;
	mkQueue.y1 = (int)(344.0 - (double)(320 - g_vars->scene04_bottle->_y) * phase);
	mkQueue.destZ = 10;
	mkQueue.cycleCount = 1;
	mkQueue.flags = 78;
	mkQueue.movementId = MV_KZW_JUMPHIT;

	MessageQueue *mq1 = aniHandler.makeRunQueue(&mkQueue);

	mkQueue.reset();
	mkQueue.ani = ani;
	mkQueue.staticsId1 = ST_KZW_JUMPOUT;
	mkQueue.staticsId2 = ST_KZW_SIT;
	mkQueue.x2 = 525;
	mkQueue.y2 = (int)(344.0 - (double)(320 - g_vars->scene04_bottle->_y) * phase);
	mkQueue.y1 = 486;
	mkQueue.destZ = 10;
	mkQueue.cycleCount = 1;
	mkQueue.flags = 117;
	mkQueue.movementId = MV_KZW_JUMPOUT;

	MessageQueue *mq2 = aniHandler.makeRunQueue(&mkQueue);

	if (mq1 && mq2) {
		mq1->addCommandToEnd(mq2->getCommandByIndex(0)->createClone());

		delete mq2;
		mq2 = nullptr;

		Command *ex = new Command(ANI_KOZAWKA, kCmdStartMovement, MV_KZW_STANDUP, 0, 0, 0, 1, 0, 0, 0);
		ex->_excFlags |= 2;
		ex->_param = ani->_copyId;
		mq1->addCommandToEnd(ex);

		ex = new Command(ANI_KOZAWKA, kCmdStartMovement, MV_KZW_TURN, 0, 0, 0, 1, 0, 0, 0);
		ex->_excFlags |= 2;
		ex->_param = ani->_copyId;
		mq1->addCommandToEnd(ex);

		for (int i = 0; i < 5; i++) {
			ex = new Command(ANI_KOZAWKA, kCmdStartMovement, rMV_KZW_GOR, 0, 0, 0, 1, 0, 0, 0);
			ex->_excFlags |= 2;
			ex->_param = ani->_copyId;
			mq1->addCommandToEnd(ex);
		}

		ex = new Command(ANI_KOZAWKA, kCmdHide, 0, 0, 0, 0, 1, 0, 0, 0);
		ex->_excFlags |= 3;
		ex->_param = ani->_copyId;
		mq1->addCommandToEnd(ex);

		ex = new Command(ANI_KOZAWKA, kCmdMessage, MSG_KOZAWRESTART, 0, 0, 0, 1, 0, 0, 0);
		ex->_excFlags |= 3;
		ex->_param = ani->_copyId;
		mq1->addCommandToEnd(ex);
	}

	if (mq2)
		delete mq2;

	return mq1;
}

MessageQueue *sceneHandler04_kozFly6(AniObject *ani) {
	AniHandler aniHandler;
	MakeQueueStruct mkQueue;

	debugC(2, kDebugSceneLogic, "scene04: kozFly6 (OK)");

	aniHandler.attachObject(ANI_KOZAWKA);

	mkQueue.ani = ani;
	mkQueue.staticsId2 = ST_KZW_SIT;
	mkQueue.x1 = 397 - 4 * g_ngi->_rnd.getRandomNumber(1);
	mkQueue.destZ = ani->_z;
	mkQueue.y1 = g_vars->scene04_bottle->_y - 4 * g_ngi->_rnd.getRandomNumber(1) + 109;
	mkQueue.cycleCount = 1;
	mkQueue.flags = 78;
	mkQueue.movementId = MV_KZW_JUMPROTATE;

	MessageQueue *mq = aniHandler.makeRunQueue(&mkQueue);

	if (mq) {
		mq->removeCommand(mq->getCount() - 1, 1);

		Command *ex = new Command(ANI_KOZAWKA, kCmdStartMovement, MV_KZW_STANDUP, 0, 0, 0, 1, 0, 0, 0);
		ex->_excFlags |= 2;
		ex->_param = ani->_copyId;
		mq->addCommandToEnd(ex);

		ex = new Command(ANI_KOZAWKA, kCmdStartMovement, MV_KZW_GOR, 0, 0, 0, 1, 0, 0, 0);
		ex->_excFlags |= 2;
		ex->_param = ani->_copyId;
		mq->addCommandToEnd(ex);

		ex = new Command(ANI_KOZAWKA, kCmdStartMovement, MV_KZW_RAISEHEAD, 0, 0, 0, 1, 0, 0, 0);
		ex->_excFlags |= 2;
		ex->_param = ani->_copyId;
		mq->addCommandToEnd(ex);

		g_vars->scene04_kozHeadRaised = true;
	}

	return mq;
}

void sceneHandler04_kozMove(Movement *mov, int from, int to, Common::Point *points, double phase) {
	for (int i = from; i < to; i++) {
		mov->setCurFrame(i);

		Common::Point *p;
		if (mov->_framePosOffsets.size()) {
			p = &mov->_framePosOffsets[mov->_curFrame];
		} else {
			p = &mov->_somePoint;
			p->x = 0;
			p->y = 0;
		}

		p->y = (int)((double)points[i].y * phase);
	}
}

MessageQueue *sceneHandler04_kozFly7(AniObject *ani, double phase) {
	AniHandler aniHandler;
	MakeQueueStruct mkQueue;

	debugC(2, kDebugSceneLogic, "scene04: kozFly7");

	aniHandler.attachObject(ANI_KOZAWKA);

	mkQueue.ani = ani;
	mkQueue.staticsId2 = 560;
	mkQueue.x1 = (int)(250.0 - phase * 100.0);
	mkQueue.y1 = 455;
	mkQueue.destZ = 10;
	mkQueue.cycleCount = 1;
	mkQueue.flags = 78;
	mkQueue.movementId = MV_KZW_JUMPROTATE;

	MessageQueue *mq = aniHandler.makeRunQueue(&mkQueue);

	if (mq) {
		sceneHandler04_kozMove(ani->getMovement(MV_KZW_JUMPROTATE), 1, 9, g_vars->scene04_jumpRotateKozyawki, phase * 0.5 + 1.5);

		ani->_z = 10;

		Command *ex = new Command(ANI_KOZAWKA, kCmdStartMovement, MV_KZW_STANDUP, 0, 0, 0, 1, 0, 0, 0);
		ex->_excFlags |= 2;
		ex->_param = ani->_copyId;
		mq->addCommandToEnd(ex);

		ex = new Command(ANI_KOZAWKA, kCmdStartMovement, MV_KZW_TURN, 0, 0, 0, 1, 0, 0, 0);
		ex->_excFlags |= 2;
		ex->_param = ani->_copyId;
		mq->addCommandToEnd(ex);

		for (int i = 0; i < 2; i++) {
			ex = new Command(ANI_KOZAWKA, kCmdStartMovement, rMV_KZW_GOR, 0, 0, 0, 1, 0, 0, 0);
			ex->_excFlags |= 2;
			ex->_param = ani->_copyId;
			mq->addCommandToEnd(ex);
		}

		ex = new Command(ANI_KOZAWKA, kCmdHide, 0, 0, 0, 0, 1, 0, 0, 0);
		ex->_excFlags |= 3;
		ex->_param = ani->_copyId;
		mq->addCommandToEnd(ex);

		ex = new Command(ANI_KOZAWKA, kCmdMessage, MSG_KOZAWRESTART, 0, 0, 0, 1, 0, 0, 0);
		ex->_excFlags |= 3;
		ex->_param = ani->_copyId;
		mq->addCommandToEnd(ex);
	}

	return mq;
}

static const int kozTrajectory3[] = {
	3, 2, 0,
	3, 2, 0,
	3, 2, 0
};

static const int kozTrajectory4[] = {
	5, 3, 1,
	5, 4, 1,
	5, 3, 1
};

static const int kozTrajectory5[] = {
	6, 5, 4,
	6, 5, 4,
	6, 5, 4
};

static const int kozTrajectory6[] = {
	7, 6, 5,
	7, 6, 5,
	7, 6, 5
};

void sceneHandler04_shootKozyawka() {
	g_vars->scene04_plank->setStatic(ST_PNK_WEIGHTRIGHT);

	if (!g_vars->scene04_walkingKozyawka)
		return;

	if (g_vars->scene04_walkingKozyawka->_movement) {
		if (g_vars->scene04_walkingKozyawka->_movement->_id == MV_KZW_WALKPLANK) {
			int dphase = g_vars->scene04_walkingKozyawka->_movement->_curFrame;

			if (dphase < 41) {
				int col = 3 * dphase / 15;
				if (col > 2)
					col = 2;

				int row = g_vars->scene04_kozyawkiAni.size();
				if (row > 2)
					row = 2;

				int idx = 3 * row + col;
				int phase;

				if (g_vars->scene04_ladderOffset == 3) {
					phase = kozTrajectory3[idx];
				} else if (g_vars->scene04_ladderOffset == 4) {
					phase = kozTrajectory4[idx];
				} else {
					if (g_vars->scene04_ladderOffset == 5)
						phase = kozTrajectory5[idx];
					else
						phase = kozTrajectory6[idx];
				}

				g_vars->scene04_walkingKozyawka->setQueue(nullptr);
				g_vars->scene04_walkingKozyawka->_movement = nullptr;
				g_vars->scene04_walkingKozyawka->_statics = g_vars->scene04_walkingKozyawka->getStatic(ST_KZW_RIGHT);

				MessageQueue *mq;

				if (phase > 2) {
					if (phase > 5) {
						if (phase == 6)
							mq = sceneHandler04_kozFly6(g_vars->scene04_walkingKozyawka);
						else
							mq = sceneHandler04_kozFly7(g_vars->scene04_walkingKozyawka, (double)(phase - 6) * 0.3333333333333333);
					} else {
						mq = sceneHandler04_kozFly5(g_vars->scene04_walkingKozyawka, (double)(phase - 2) * 0.3333333333333333);
					}
				} else {
					mq = sceneHandler04_kozFly3(g_vars->scene04_walkingKozyawka, (double)phase * 0.5);
				}

				if (mq) {
					g_vars->scene04_lastKozyawka = g_vars->scene04_walkingKozyawka;

					if (!mq->run(g_vars->scene04_walkingKozyawka) )
						delete mq;
				}
			}
		}
	}

	if (g_vars->scene04_ladderOffset > 3)
		g_ngi->_aniMan->moveToStatic(ST_MAN_LOOKPLANK);

	g_vars->scene04_kozyawkaOnLadder = true;
}

void sceneHandler04_doShowCoin() {
	AniObject *ani = g_ngi->_currentScene->findAniObjectById(ANI_SC4_COIN, -1);

	if (ani) {
		ani->show1(MV_BDG_OPEN, MV_MAN_GOU, MV_SC4_COIN_default, 0);

		ani->_z = 40;
	}
}

void sceneHandler04_stopSound() {
	if (g_ngi->isAndroidFullPipe()) {
		scene04_stopArcade();
		return;
	}

	g_vars->scene04_soundPlaying = false;

	g_ngi->stopSoundStream2();
}

void sceneHandler04_animOutOfBottle(Command *ex) {
	g_ngi->_aniMan->setStatic(ST_MAN_SIT);

	MessageQueue *mq = new MessageQueue(g_ngi->_currentScene->findMessageQueue(QU_SC4_MANFROMBOTTLE), 0, 0);

	if (ex) {
		Command *newex = ex->createClone();

		mq->addCommandToEnd(newex);
	  }

	mq->_flags |= 1;
	mq->run(nullptr);

	g_vars->scene04_dudeInBottle = false;
	g_ngi->_behaviorManager->enableAllQueuesForAni(g_ngi->_aniMan, 1);
}

void sceneHandler04_walkKozyawka() {
	debugC(1, kDebugSceneLogic, "scene04: walkKozyawka");

	if (g_vars->scene04_kozyawkiObjList.size()) {
		debugC(1, kDebugSceneLogic, "scene04: walkKozyawka: getting one");

		g_vars->scene04_walkingKozyawka = g_vars->scene04_kozyawkiObjList.front();
		g_vars->scene04_kozyawkiObjList.pop_front();

		MessageQueue *mq = new MessageQueue(g_ngi->_currentScene->findMessageQueue(QU_KOZAW_WALK), 0, 1);
		mq->setObjectCopy(-1, g_vars->scene04_walkingKozyawka->_copyId);
		mq->run(nullptr);
	}
}

void sceneHandler04_bottleUpdateObjects(int off) {
	for (Common::List<GameObject *>::iterator it = g_vars->scene04_bottleObjList.begin(); it != g_vars->scene04_bottleObjList.end(); ++it) {
		if ((*it)->_objtype == kObjTypeStaticANIObject) {
			AniObject *st = static_cast<AniObject *>(*it);

			st->setPos(st->_x, off + st->_y);
		} else {
			GameObject *obj = *it;

			obj->setPos(obj->_x, off + obj->_y);
		}
	}
}

void sceneHandler04_springWobble() {
	int oldDynIndex = g_vars->scene04_dynamicPhaseIndex;
	int newdelta = g_vars->scene04_springOffset + g_vars->scene04_dynamicPhaseIndex;

	g_vars->scene04_dynamicPhaseIndex += g_vars->scene04_springOffset;

	if (newdelta < 0) {
		newdelta = 0;
		g_vars->scene04_dynamicPhaseIndex = 0;
		g_vars->scene04_springOffset = 0;
	}

	if (newdelta > 14) {
		newdelta = 14;
		g_vars->scene04_dynamicPhaseIndex = 14;
		g_vars->scene04_springOffset = 0;
	}

	if (g_vars->scene04_bottleWeight > newdelta)
		g_vars->scene04_springOffset++;

	if (g_vars->scene04_bottleWeight < newdelta)
		g_vars->scene04_springOffset--;

	if ((oldDynIndex <= g_vars->scene04_bottleWeight && newdelta > g_vars->scene04_bottleWeight)
		|| (oldDynIndex > g_vars->scene04_bottleWeight && newdelta <= g_vars->scene04_bottleWeight)) {
		g_vars->scene04_springDelay++;

		if (g_vars->scene04_springOffset && g_vars->scene04_springDelay > 1) {
			g_vars->scene04_springDelay = 0;
			g_vars->scene04_springOffset = g_vars->scene04_springOffset - g_vars->scene04_springOffset / abs(g_vars->scene04_springOffset);
		}
	}

	int oldpos = g_vars->scene04_spring->getFullSize().y - oldDynIndex;

	if (g_vars->scene04_dynamicPhaseIndex) {
		if (!g_vars->scene04_spring->_movement)
			g_vars->scene04_spring->startMovement(MV_SPR_LOWER, 0, -1);

		g_vars->scene04_spring->_movement->setCurFrame(g_vars->scene04_dynamicPhaseIndex);
	} else {
		g_vars->scene04_spring->setStatic(ST_SPR_UP);
	}

	if (g_vars->scene04_dynamicPhaseIndex != oldDynIndex) {
		sceneHandler04_bottleUpdateObjects(oldpos - (g_vars->scene04_spring->getFullSize().y - g_vars->scene04_dynamicPhaseIndex));
	}
}

void sceneHandler04_leaveScene() {
	g_ngi->_aniMan2 = nullptr;

	MessageQueue *mq = new MessageQueue(g_ngi->_currentScene->findMessageQueue(QU_SC4_MANTOBOTTLE), 0, 0);
	Command *ex = nullptr;

	for (uint i = 0; i < mq->getCount(); i++) {
		if (mq->getCommandByIndex(i)->_cmd == kCmdShowFromScene) {
			ex = mq->getCommandByIndex(i);
			break;
		}
	}

	if (!ex) {
		error("sceneHandler04_leaveScene(): Cannot find exit");
	}

	ex->_y = g_vars->scene04_bottle->_y - 304;

	mq->run(nullptr);

	g_vars->scene04_var07 = false;
	g_vars->scene04_dudeOnLadder = 0;

	g_ngi->_behaviorManager->enableAllQueuesForAni(g_ngi->_aniMan, 0);

	g_ngi->updateMapPiece(PIC_MAP_P03, 1);
}

void sceneHandler04_liftBottle() {
	int newy = g_vars->scene04_bottleY + g_vars->scene04_spring->_y;

	g_vars->scene04_bottleY += 5;

	sceneHandler04_bottleUpdateObjects(newy - g_vars->scene04_spring->_y);

	g_vars->scene04_spring->setPos(g_vars->scene04_spring->_x, newy);

	if (g_vars->scene04_bottle->_y >= 226) {
		sceneHandler04_bottleUpdateObjects(226 - g_vars->scene04_bottle->_y);

		g_vars->scene04_spring->setPos(g_vars->scene04_spring->_x, 437);
		g_vars->scene04_bottleIsDropped = false;
		g_vars->scene04_handIsDown = false;
		g_vars->scene04_objectIsTaken = true;
		g_vars->scene04_bottleWeight = 2;
		g_vars->scene04_springOffset = 10;
		g_vars->scene04_bottleIsTaken = false;

		g_ngi->setState(sO_LowerPipe, g_ngi->getStateValue(sO_LowerPipe, sO_IsClosed));
	}
}

void sceneHandler04_startSounds(const char *snd1, const char *snd2, const char *snd3) {
	g_ngi->playOggSound(snd1, g_ngi->_soundStream2);

	g_ngi->_stream2playing = true;

	g_vars->scene04_musicStage = 1;
}

void updateSound() {
	switch (g_vars->scene04_musicStage) {
	case 0:
	default:
		break;
	case 1:
		if (!g_ngi->_mixer->isSoundHandleActive(g_ngi->_soundStream2)) {
			g_ngi->playOggSound("sc4_loop.ogg", g_ngi->_soundStream3);
			g_vars->scene04_musicStage = 2;
		}
		break;
	case 2:
		if (!g_ngi->_mixer->isSoundHandleActive(g_ngi->_soundStream3)) {
			if (g_ngi->_stream2playing) { // Looop it
				g_ngi->playOggSound("sc4_loop.ogg", g_ngi->_soundStream3);
			} else {
				g_ngi->playOggSound("sc4_stop2.ogg", g_ngi->_soundStream4);
				g_vars->scene04_musicStage = 3;
			}
		}
		break;
	case 3:
		if (!g_ngi->_mixer->isSoundHandleActive(g_ngi->_soundStream4)) {
			g_vars->scene04_musicStage = 0;
		}
		break;
	}
}

void sceneHandler04_goClock() {
	if (g_ngi->isAndroidFullPipe()) {
		scene04_startArcade();
		return;
	}

	sceneHandler04_walkKozyawka();
	runQueue(QU_SC4_GOCLOCK, 0);
	g_vars->scene04_soundPlaying = true;
	g_vars->scene04_coinPut = false;

	g_ngi->stopAllSoundStreams();

	sceneHandler04_startSounds("sc4_start.ogg", "sc4_loop.ogg", "sc4_stop2.ogg");

	g_vars->scene04_bigBallCounter = 0;
}

void sceneHandler04_bigBallOut() {
	AniObject *ball =  g_ngi->_currentScene->findAniObjectById(ANI_BIGBALL, -1);

	if (ball && ball->_flags & 4)
		for (uint i = 0; i < ball->_movements.size(); i++)
			ball->_movements[i]->_loopDelay = 0;

	g_vars->scene04_bigBallIn = false;
}

void sceneHandler04_leaveLadder(Command *ex) {
	if (!g_ngi->_aniMan->isIdle())
		return;

	if (!(g_ngi->_aniMan->_flags & 0x100)) {
		if (getSc2MctlCompoundBySceneId(g_ngi->_currentScene->_sceneId)->_objtype == kObjTypeMctlCompound) {
			MctlCompound *mc = static_cast<MctlCompound *>(getSc2MctlCompoundBySceneId(g_ngi->_currentScene->_sceneId));

			if (mc->_motionControllers[0]->_movGraphReactObj->hitTest(g_ngi->_sceneRect.left + ex->_x, g_ngi->_sceneRect.top + ex->_y)) {
				if (g_vars->scene04_ladder->getCurrentStep(g_ngi->_aniMan)) {
					MessageQueue *mq = g_vars->scene04_ladder->makeQueue(g_ngi->_aniMan, 0);

					if (mq) {
						mq->addCommandToEnd(ex->createClone());

						if (mq->run(g_ngi->_aniMan) )
							ex->_cmd = kCmdNone;
						else
							delete mq;

						if (g_vars->scene04_bigBallIn) {
							sceneHandler04_bigBallOut();
							return;
						}
					}
				} else {
					MessageQueue *mq = new MessageQueue(g_ngi->_globalMessageQueueList->compact());
					Command *ex1;

					if (g_ngi->_aniMan->_statics->_staticsId == ST_MAN_LADDERDOWN) {
						ex1 = new Command(ANI_MAN, kCmdStartMovement, MV_MAN_LOOKLADDERRV, 0, 0, 0, 1, 0, 0, 0);
						ex1->_param = g_ngi->_aniMan->_copyId;
						ex1->_excFlags |= 2;
						mq->addCommandToEnd(ex1);
					}

					ex1 = new Command(ANI_MAN, kCmdStartMovement, MV_MAN_STARTLADDERD, 0, 0, 0, 1, 0, 0, 0);
					ex1->_param = g_ngi->_aniMan->_copyId;
					ex1->_excFlags |= 2;
					mq->addCommandToEnd(ex1);

					ex1 = new Command(ANI_MAN, kCmdStartMovement, MV_MAN_FROMLADDER, 0, 0, 0, 1, 0, 0, 0);
					ex1->_param = g_ngi->_aniMan->_copyId;
					ex1->_excFlags |= 2;
					mq->addCommandToEnd(ex1);

					ex1 = ex->createClone();
					mq->addCommandToEnd(ex1);

					mq->setFlags(mq->getFlags() | 1);

					if (mq->run(g_ngi->_aniMan)) {
						if (g_vars->scene04_ladder)
							delete g_vars->scene04_ladder;

						g_vars->scene04_ladder = nullptr;
						g_vars->scene04_dudeOnLadder = 0;
						if (g_ngi->isAndroidFullPipe())
							scene04_speedUpBall(); // CSc04Controller::AfterLadder

						ex->_cmd = kCmdNone;

						mc->activate();
						getGameLoaderInteractionController()->enable();
					} else {
						delete mq;
					}

					if (g_vars->scene04_bigBallIn) {
						sceneHandler04_bigBallOut();
						return;
					}
				}
			}
		}
	}
}

void sceneHandler04_handTake() {
	g_vars->scene04_clock->setStatic(ST_CLK_CLOSED);

	if (g_vars->scene04_kozyawkiAni.size()) {
		if (g_vars->scene04_kozyawkiAni.size() == 1) {
			runQueue(QU_HND_TAKE1, 0);
			g_vars->scene04_objectIsTaken = false;
		} else {
			runQueue((g_vars->scene04_kozyawkiAni.size() != 2) ? QU_HND_TAKEBOTTLE : QU_HND_TAKE2, 0);
			g_vars->scene04_objectIsTaken = false;
		}
	} else {
		runQueue(QU_HND_TAKE0, 0);
		g_vars->scene04_objectIsTaken = false;
	}
}

void sceneHandler04_putKozyawkaBack(AniObject *ani) {
	debugC(2, kDebugSceneLogic, "scene04: putKozyawkaBack");

	// CSc04Controller::PutKozawToBottle
	if (g_ngi->isAndroidFullPipe()) {
		g_ngi->arcadeInterface().incCounter();
		g_vars->scene04_kozawInBottle = true;
	}

	g_vars->scene04_bottleObjList.push_back(ani);
	g_vars->scene04_kozyawkiAni.push_back(ani);

	g_vars->scene04_bottleWeight += 2;
	g_vars->scene04_walkingKozyawka = nullptr;
	g_vars->scene04_lastKozyawka = nullptr;

	if (g_vars->scene04_kozyawkiAni.size() > 1 )
		g_vars->scene04_objectIsTaken = false;

	if (g_vars->scene04_kozyawkiAni.size() <= 2 || g_vars->scene04_hand->_movement) {
		sceneHandler04_walkKozyawka();
	} else {
		sceneHandler04_handTake();
		sceneHandler04_stopSound();
	}
}

void sceneHandler04_bigBallWalkIn() {
	AniObject *ball =  g_ngi->_currentScene->findAniObjectById(ANI_BIGBALL, -1);

	if (g_vars->scene04_dudeOnLadder
		 && (!ball || !(ball->_flags & 4))
		 && g_vars->scene04_ladder->getCurrentStep(g_ngi->_aniMan) > 3) {

		if (!g_ngi->_rnd.getRandomNumber(49)) {
			if (g_vars->scene04_bigBallFromLeft)
				runQueue(QU_BALL_WALKR, 0);
			else
				runQueue(QU_BALL_WALKL, 0);

			g_vars->scene04_bigBallFromLeft = !g_vars->scene04_bigBallFromLeft;

			sceneHandler04_checkBigBallClick();

			g_vars->scene04_bigBallCounter = 0;
		}
	}
}

void sceneHandler04_doTakeBottle() {
	g_vars->scene04_bottleIsTaken = true;
	g_vars->scene04_hand->_z = 5;

	g_ngi->setState(sO_LowerPipe, g_ngi->getStateValue(sO_LowerPipe, sO_IsOpened));
}

void sceneHandler04_takeKozyawka() {
	if (g_vars->scene04_kozyawkiAni.size() > 0) {
		if (g_vars->scene04_kozyawkiAni.size() == 1)
			g_vars->scene04_objectIsTaken = true;

		AniObject *koz = g_vars->scene04_kozyawkiAni.front();
		g_vars->scene04_kozyawkiAni.pop_front();

		if (koz) {
			koz->setQueue(nullptr);
			koz->hide();

			g_vars->scene04_kozyawkiObjList.push_back(koz);

			for (Common::List<GameObject *>::iterator it = g_vars->scene04_bottleObjList.begin(); it != g_vars->scene04_bottleObjList.end(); ++it)
				if (*it == koz) {
					g_vars->scene04_bottleObjList.erase(it);
					break;
				}

			g_vars->scene04_bottleWeight -= 2;
		}
	}
}

void sceneHandler04_testPlank(Command *ex) {
	MessageQueue *mq = g_ngi->_globalMessageQueueList->getMessageQueueById(ex->_parId);

	if (!mq)
		return;

	if (g_vars->scene04_plank->_movement || !g_vars->scene04_plank->_statics || g_vars->scene04_plank->_statics->_staticsId != ST_PNK_WEIGHTLEFT) {
		mq->getCommandByIndex(0)->_messageNum = MV_KZW_TOHOLERV;
	} else {
		mq->getCommandByIndex(0)->_messageNum = MV_KZW_WALKPLANK;
	}
}

void sceneHandler04_updateBottle() {
	if (g_ngi->isAndroidFullPipe()) {
		// CSc04Controller::DoUpdateBottlePosition: the spring center is 108 px under the hand frame
		const Common::Rect hand = g_vars->scene04_hand->getBounds();
		const Common::Rect spring = g_vars->scene04_spring->getBounds();
		const int delta = hand.bottom + 108 - (spring.top + spring.height() / 2);

		sceneHandler04_bottleUpdateObjects(delta);
		g_vars->scene04_spring->setPos(g_vars->scene04_spring->_x, g_vars->scene04_spring->_y + delta);
		return;
	}

	int yoff;

	if (g_vars->scene04_hand->_movement)
		yoff = g_vars->scene04_hand->_movement->_y;
	else
		yoff = g_vars->scene04_hand->_y;

	int newy = g_vars->scene04_hand->getSomeXY().y + yoff + 140;

	sceneHandler04_bottleUpdateObjects(newy - g_vars->scene04_spring->_y);

	g_vars->scene04_spring->setPos(g_vars->scene04_spring->_x, newy);
}

void sceneHandler04_doWinArcade() {
	if (g_ngi->isAndroidFullPipe()) {
		scene04_winArcade();
		return;
	}

	if (g_ngi->getStateId(sO_LowerPipe) == g_ngi->getStateValue(sO_LowerPipe, sO_IsClosed)
		&& g_vars->scene04_soundPlaying) {
		g_vars->scene04_clock->setStatic(ST_CLK_CLOSED);
		g_vars->scene04_hand->setStatic(ST_HND_EMPTY);

		runQueue(QU_HND_TAKEBOTTLE, 1);

		if (g_vars->scene04_walkingKozyawka) {
			g_vars->scene04_kozyawkiObjList.push_back(g_vars->scene04_walkingKozyawka);

			g_vars->scene04_walkingKozyawka->setStatic(ST_KZW_EMPTY);
			g_vars->scene04_walkingKozyawka->hide();
			g_vars->scene04_walkingKozyawka = nullptr;
		}

		g_vars->scene04_objectIsTaken = false;
		g_vars->scene04_soundPlaying = false;

		getSc2MctlCompoundBySceneId(g_ngi->_currentScene->_sceneId)->activate();

		getGameLoaderInteractionController()->enable();

		g_ngi->stopSoundStream2();
	}
}

// CSc04Controller::OnMouseLKeyUp: the ladder, the plank, the hero on the ladder
static bool scene04_click(Common::Point pos) {
	Scene &scene = *g_ngi->_currentScene;
	const int x = pos.x + scene._x;
	const int y = pos.y + scene._y;
	const int picid = scene.getPictureObjectIdAtPos(x, y);

	if (g_vars->scene04_dudeInBottle) {
		sceneHandler04_animOutOfBottle(nullptr);
		return true;
	}

	if (picid == PIC_SC4_LADDER) {
		if (!g_vars->scene04_kozyawkaOnLadder) {
			g_vars->scene04_sceneClickX = x;
			g_vars->scene04_sceneClickY = y;
			sceneHandler04_clickLadder();
		} else {
			sceneHandler04_gotoLadder(nullptr);
		}
		return true;
	}

	AniObject *ani = scene.findAniObjectAtPos(x, y);
	if ((ani && ani->_id == ANI_PLANK) || picid == PIC_SC4_PLANK) {
		sceneHandler04_clickPlank();
		return true;
	}

	if (g_vars->scene04_dudeOnLadder) {
		Command click(0, kCmdMessage, kMsgLButtonDown, pos.x, pos.y, 0, 1, x, y, 0);
		sceneHandler04_leaveLadder(&click);
		return click._cmd == kCmdNone;
	}

	return false;
}

// ---- The arcade of the Android game (CSc04Controller) ----

static bool scene04_isPlaying(int soundId) {
	const Sound *sound = g_ngi->findSound(soundId);
	return sound && sound->isPlaying();
}

static void scene04_stopSoundById(int soundId) {
	if (Sound *sound = g_ngi->findSound(soundId))
		sound->stop();
}

static void scene04_setMovementDelay(AniObject *ani, int movementId, int delay) {
	if (!ani)
		return;
	if (Movement *movement = ani->getMovement(movementId))
		movement->_loopDelay = delay;
}

// CMessageQueue::Stop of the running copies of a queue
static void scene04_stopQueue(int queueId) {
	GlobalMessageQueueList &queues = *g_ngi->_globalMessageQueueList;
	for (uint i = 0; i < queues.size(); i++) {
		if (queues[i]->_queueId == queueId)
			queues.disableQueueById(queues[i]->_id);
	}
}

// CSc04Controller::StartKozawka: the last waiting kozawka walks to the plank, the first at once
static void scene04_startKozawka(bool first) {
	if (g_vars->scene04_kozyawkiObjList.empty())
		return;

	AniObject *koz = g_vars->scene04_kozyawkiObjList.back();
	g_vars->scene04_kozyawkiObjList.pop_back();
	g_vars->scene04_walkingKozyawka = koz;

	MessageQueue *mq = new MessageQueue(g_ngi->_currentScene->findMessageQueue(QU_KOZAW_WALK), 0, 1);
	mq->setObjectCopy(-1, koz->_copyId);
	if (!first && mq->getCount())
		mq->getCommandByIndex(0)->_messageNum = static_cast<int>(g_vars->scene04_kozawStartDelay * 1000);
	mq->run(nullptr);

	const int delay = static_cast<int>(g_vars->scene04_kozawDelayK * 83);
	scene04_setMovementDelay(koz, kMovKozawToPlank, delay);
	scene04_setMovementDelay(koz, MV_KZW_WALKPLANK, delay);
	scene04_setMovementDelay(koz, MV_KZW_TOHOLERV, delay);
	scene04_setMovementDelay(g_vars->scene04_plank, MV_PNK_WEIGHTRIGHT, delay);
}

// CSc04Controller::DoStartArcade: the clock starts. Not ported: the analytics event and the
// catalog item ANI_KOZAWKA
static void scene04_startArcade() {
	scene04_startKozawka(true);

	const int clockDelay = static_cast<int>(g_vars->scene04_clockDelayK * 83);
	scene04_setMovementDelay(g_vars->scene04_clock, MV_CLK_GO, clockDelay);
	runQueue(QU_SC4_GOCLOCK, 0);
	scene04_setMovementDelay(g_vars->scene04_lamps, kMovLampsToRed, clockDelay);
	runQueue(kQueueGoLamps, 0);

	g_vars->scene04_soundPlaying = true;
	g_vars->scene04_coinPut = false;
	g_vars->scene04_kozawInBottle = false;
	g_vars->scene04_hintPending = true;
	g_vars->scene04_ladderActed = false;

	if (g_ngi->_currentScene->_behaviorController)
		g_ngi->_currentScene->_behaviorController->disableAllMusic();
	g_ngi->playSound(kSoundStart, 0);

	g_ngi->setState(SC4_HINT_STATE, g_ngi->getStateValue(SC4_HINT_STATE, SC4_HINT_ON));
	g_vars->scene04_bigBallCounter = 0;
}

// CSc04Controller::DoStopArcade. Not ported: a kozawka in mid-walk on the plank is not finished
static void scene04_stopArcade() {
	g_ngi->arcadeInterface().scrollOut();

	if (g_vars->scene04_walkingKozyawka && g_vars->scene04_walkingKozyawka != g_vars->scene04_lastKozyawka)
		warning("STUB/untested: CSc04Controller::DoStopArcade: the kozawka on the plank is not stopped");

	g_vars->scene04_soundPlaying = false;
	g_vars->scene04_cameraLocked = false;
	g_vars->scene04_hintPending = false;
	g_ngi->setState(SC4_HINT_STATE, 0);
	g_vars->scene04_musicStopped = false;
	if (g_vars->scene04_lamps)
		g_vars->scene04_lamps->_flags &= ~4;
}

// the task and the interaction of the bottle are done with the arcade (DoWinArcade and SkipArcade)
static void scene04_finishArcadeTask() {
	g_ngi->_taskManager->deactivateTask("FIND_EXIT_BOTLE_SC4");
	if (Interact *interaction = getGameLoaderInteractionController()->findInteraction(PIC_SC4_MASK, 0, 0))
		interaction->_activity = 0;
}

// CSc04Controller::DoWinArcade
static void scene04_winArcade() {
	if (g_ngi->getStateId(sO_LowerPipe) != g_ngi->getStateValue(sO_LowerPipe, sO_IsClosed) || !g_vars->scene04_soundPlaying)
		return;

	g_vars->scene04_clock->setStatic(ST_CLK_CLOSED);
	g_vars->scene04_hand->setStatic(ST_HND_EMPTY);
	runQueue(QU_HND_TAKEBOTTLE, 0);

	if (g_vars->scene04_walkingKozyawka) {
		g_vars->scene04_kozyawkiObjList.push_back(g_vars->scene04_walkingKozyawka);
		g_vars->scene04_walkingKozyawka->setStatic(ST_KZW_EMPTY);
		g_vars->scene04_walkingKozyawka->hide();
		g_vars->scene04_walkingKozyawka = nullptr;
	}

	g_vars->scene04_objectIsTaken = false;
	g_vars->scene04_soundPlaying = false;
	g_vars->scene04_cameraLocked = false;
	getGameLoaderInteractionController()->enable();
	scene04_finishArcadeTask();
}

// CSc04Controller::SkipArcade (the skip button): the clock closes, the hand takes the bottle and the arcade stops
void Sc04Controller::skipArcade() {
	g_ngi->arcadeInterface().scrollOut();
	g_vars->scene04_clock->setStatic(ST_CLK_CLOSED);
	scene04_stopQueue(QU_SC4_GOCLOCK);

	// MSG_STOP_MUS
	g_vars->scene04_musicStopped = true;
	scene04_stopSoundById(kSoundLoop);
	g_ngi->playSound(kSoundStop2, 0);
	if (g_vars->scene04_lamps)
		g_vars->scene04_lamps->_flags &= ~4;

	scene04_finishArcadeTask();
	runQueue(QU_HND_TAKEBOTTLE, 0);
	scene04_stopArcade();
}

// CSc04Controller::SlowDownBall / SpeedUpBall: frame delay of 73 ms for the big ball movements
static void scene04_slowDownBall() {
	if (AniObject *ball = g_ngi->_currentScene->findAniObjectById(kAniBigBall, 0)) {
		for (Movement *movement : ball->_movements)
			movement->_loopDelay = 73;
	}
	g_vars->scene04_ballSlow = true;
}

static void scene04_speedUpBall() {
	if (!g_vars->scene04_ballSlow)
		return;
	if (AniObject *ball = g_ngi->_currentScene->findAniObjectById(kAniBigBall, 0)) {
		for (Movement *movement : ball->_movements)
			movement->_loopDelay = 0;
	}
	g_vars->scene04_ballSlow = false;
}

// CSc04Controller::TryBall: a big ball rolls in now and then while the hero is on the ladder
static void scene04_tryBall() {
	AniObject *ball = g_ngi->_currentScene->findAniObjectById(kAniBigBall, 0);
	if (!g_vars->scene04_dudeOnLadder || (ball && (ball->_flags & 4)) || !g_vars->scene04_ladder)
		return;
	if (g_vars->scene04_ladder->getCurrentStep(g_ngi->_aniMan) <= 3 || g_ngi->_rnd.getRandomNumber(49) != 0)
		return;

	runQueue(g_vars->scene04_ballFromRight ? kQueueBallWalkRight : kQueueBallWalkLeft, 0);
	g_vars->scene04_ballFromRight = !g_vars->scene04_ballFromRight;
	scene04_slowDownBall();
	g_vars->scene04_bigBallCounter = 0;
}

// CSc04Controller::OnUpdate: the arcade music (start, loop until MSG_STOP_MUS, stop) and the balls
static void scene04_updateArcade(uint32 elapsed) {
	if (g_vars->scene04_soundPlaying) {
		if (!scene04_isPlaying(kSoundStart) && !scene04_isPlaying(kSoundLoop) && !scene04_isPlaying(kSoundStop1) &&
				!scene04_isPlaying(kSoundStop2) && !g_vars->scene04_musicStopped)
			g_ngi->playSound(kSoundLoop, 1);
	} else if (!scene04_isPlaying(kSoundStop2) && !scene04_isPlaying(kSoundLoop) && g_ngi->_currentScene->_behaviorController) {
		g_ngi->_currentScene->_behaviorController->enableAllMusic();
	}

	if (g_vars->scene04_dudeOnLadder && g_vars->scene04_soundPlaying) {
		g_vars->scene04_bigBallCounter += elapsed;
		if (g_vars->scene04_bigBallCounter > 24600)
			scene04_tryBall();
	}

	// the arrow of the ladder: shown after 5 seconds, then it wiggles every 174 ms
	if (g_vars->scene04_ladderTimer != -1) {
		g_vars->scene04_ladderTimer += elapsed;
		if (g_vars->scene04_ladderTimer > 4999) {
			g_vars->scene04_ladderTimer = -1;
			if (g_vars->scene04_ladderArrow)
				g_vars->scene04_ladderArrow->_flags |= 4;
			g_vars->scene04_blinkTimer = 0;
		}
	}
	if (g_vars->scene04_blinkTimer != -1 && g_vars->scene04_ladderArrow) {
		g_vars->scene04_blinkTimer += elapsed;
		if (g_vars->scene04_blinkTimer > 174) {
			g_vars->scene04_blinkTimer = 0;
			g_vars->scene04_blinkToggle = !g_vars->scene04_blinkToggle;
			const int dir = g_vars->scene04_blinkToggle ? 1 : -1;
			g_vars->scene04_ladderArrow->_x -= dir;
			g_vars->scene04_ladderArrow->_y += 2 * dir;
		}
	}
}

// The messages that the Android scene 4 identifies by name (CSc04Controller::OnMessage)
static bool sceneHandler04_namedMessage(const Common::String &name, Command *ex) {
	if (name == "MSG_STOP_MUS") {
		g_vars->scene04_musicStopped = true;
		scene04_stopSoundById(kSoundLoop);
		g_ngi->playSound(kSoundStop2, 0);
		if (g_vars->scene04_lamps)
			g_vars->scene04_lamps->_flags &= ~4;
		return true;
	}
	if (name == "MSG_DO_START_ARCADE") {
		if (g_vars->scene04_soundPlaying)
			scene04_stopArcade();
		scene04_startArcade();
		return true;
	}
	if (name == "MSG_SC4_NEXT_LAMP") {
		// the lamps light up one by one while the red movement runs
		AniObject *lamps = g_vars->scene04_lamps;
		if (lamps && lamps->_movement && lamps->_movement->_id == kMovLampsToRed &&
				lamps->_movement->_curFrame < (int)lamps->_movement->_phases.size() - 1)
			lamps->_movement->setCurFrame(lamps->_movement->_curFrame + 1);
		return true;
	}
	if (name == "MSG_SC4_DEMO_SCROLL") {
		// end of QU_SC4_ENTER: on the first visit the camera shows the scene, right end and back
		MessageQueue *queue = g_ngi->_globalMessageQueueList->getMessageQueueById(ex->_parId);
		if (g_ngi->getStateId(SC4_DEMO_SCROLL_STATE) == g_ngi->getStateValue(SC4_DEMO_SCROLL_STATE, SC4_DEMO_SCROLL_DONE)) {
			g_vars->scene04_demoScroll = false;
			scene04_followHero(true);
			while (queue && queue->getCount())
				queue->removeCommand(queue->getCount() - 1, true);
		} else {
			g_vars->scene04_demoScroll = true;
			scene04_followHero(false);
			g_ngi->setState(SC4_DEMO_SCROLL_STATE, g_ngi->getStateValue(SC4_DEMO_SCROLL_STATE, SC4_DEMO_SCROLL_DONE));
			if (queue) {
				for (const char *x : { "800", "0" }) {
					Command *scroll = new Command();
					scroll->_cmd = kCmdUser;
					scroll->_messageName = "SET_SCROLL";
					scroll->_args["x"] = x;
					scroll->_args["y"] = "0";
					scroll->_args["scroll"] = "1";
					scroll->_wait = 1;
					scroll->_excFlags = 2;
					queue->addCommandToEnd(scroll);
				}
				Command *end = new Command();
				end->_cmd = kCmdMessage;
				end->_messageName = "MSG_SC4_DEMO_SCROLL_END";
				end->_excFlags = 2;
				queue->addCommandToEnd(end);
			}
		}
		return true;
	}
	if (name == "MSG_SC4_START_LADDER_TIMER") {
		// the arrow of the ladder shows up when the hero stays on it for 5 seconds while the arcade runs
		if (g_vars->scene04_ladderTimer == -1 && g_vars->scene04_dudeOnLadder && g_vars->scene04_soundPlaying && !g_vars->scene04_ladderActed)
			g_vars->scene04_ladderTimer = 0;
		return true;
	}
	if (name == "MSG_SC4_DEMO_SCROLL_END") {
		g_vars->scene04_demoScroll = false;
		scene04_followHero(true);
		return true;
	}
	if (name == "MSG_SC4_SHOW_HINT") {
		// the three icons of the arcade; the hint of the hint manager is not ported
		g_vars->scene04_hintPending = false;
		warning("STUB/untested: CHintManager::ShowHint (MSG_SC4_SHOW_HINT)");
		g_ngi->arcadeInterface().init(400, -100, -64, 0, 3, 0, true);
		g_ngi->arcadeInterface().scrollIn();
		return true;
	}
	return false;
}

int sceneHandler04(Command *ex) {
	if (ex->_cmd != kCmdMessage)
		return 0;

	if (g_ngi->isAndroidFullPipe() && !ex->_messageName.empty() && sceneHandler04_namedMessage(ex->_messageName, ex))
		return 0;

	switch (ex->_messageNum) {
	case MSG_UPDATEBOTTLE:
		sceneHandler04_updateBottle();
		break;

	case MSG_CLICKBOTTLE:
		sceneHandler04_clickBottle();
		break;

	case MSG_SHOOTKOZAW:
		sceneHandler04_shootKozyawka();
		break;

	case MSG_SHAKEBOTTLE:
		if (!g_vars->scene04_bottleIsTaken)
			++g_vars->scene04_springOffset;
		break;

	case MSG_STARTHAND:
		g_vars->scene04_handIsDown = true;
		g_vars->scene04_coinPut = false;

		if (g_ngi->isAndroidFullPipe() && g_vars->scene04_ladderArrow) {
			// CSc04Controller::DoStartHand: the arrow of the ladder is not needed any more
			g_vars->scene04_ladderArrow->_flags &= ~4;
			g_vars->scene04_ladderTimer = -1;
			g_vars->scene04_blinkTimer = -1;
			g_vars->scene04_ladderActed = true;
		}

		if (g_vars->scene04_dudeInBottle)
			sceneHandler04_animOutOfBottle(nullptr);

		sceneHandler04_handTake();
		sceneHandler04_stopSound();
		break;

	case MSG_TAKEKOZAW:
		sceneHandler04_takeKozyawka();
		break;

	case MSG_CLICKBUTTON:
		sceneHandler04_clickButton();
		break;

	case MSG_CLICKPLANK:
		sceneHandler04_clickPlank();
		break;

	case MSG_RAISEPLANK:
		sceneHandler04_raisePlank();
		break;

	case MSG_KOZAWRESTART:
		debugC(1, kDebugSceneLogic, "scene04: kozawRestart");

		if (g_vars->scene04_walkingKozyawka) {
			g_vars->scene04_kozyawkiObjList.push_back(g_vars->scene04_walkingKozyawka);
			g_vars->scene04_walkingKozyawka->hide();
			g_vars->scene04_walkingKozyawka = nullptr;
		}

		if (g_vars->scene04_soundPlaying) {
			if (g_ngi->isAndroidFullPipe())
				scene04_startKozawka(false);
			else
				sceneHandler04_walkKozyawka();
		}

		break;

	case MSG_LOWERPLANK:
		sceneHandler04_lowerPlank();
		break;

	case MSG_TESTPLANK:
		sceneHandler04_testPlank(ex);
		break;

	case kMsgUpdate:
		{
			g_vars->scene04_dudePosX = g_ngi->_aniMan->_x;
			g_vars->scene04_dudePosY = g_ngi->_aniMan->_y;

			int res = 0;

			// Android: CFPController scrolls (UpdateScroll for the ladder), Scene::update drives behaviors
			if (g_ngi->isAndroidFullPipe()) {
				scene04_updateArcade(ex->_param);

				// CSc04Controller::RecalcSpring: one tick per update when 83 ms have passed, jar on the spring
				g_vars->scene04_tickTime += ex->_param;
				if (g_vars->scene04_tickTime > 83) {
					g_vars->scene04_tickTime -= 83;
					if (!g_vars->scene04_bottleIsDropped && g_ngi->getStateId(sO_Jar_4) == g_ngi->getStateValue(sO_Jar_4, sO_OnTheSpring))
						sceneHandler04_springWobble();
				}

				if (g_vars->scene04_var07 && !g_vars->scene04_handIsDown)
					sceneHandler04_leaveScene();

				if (g_vars->scene04_bottleIsDropped)
					sceneHandler04_liftBottle();

				if (g_vars->scene04_dudeInBottle && g_vars->scene04_hand->_movement)
					sceneHandler04_animOutOfBottle(nullptr);

				if (g_vars->scene04_coinPut && g_vars->scene04_clockCanGo && !g_vars->scene04_handIsDown && !g_vars->scene04_soundPlaying)
					sceneHandler04_goClock();

				break;
			}

			if (g_ngi->_aniMan2) {
				if (g_ngi->_aniMan->_x < g_ngi->_sceneRect.left + 200) {
					g_ngi->_currentScene->_x = g_ngi->_aniMan->_x - g_ngi->_sceneRect.left - 300;
					g_ngi->_aniMan->_x = g_vars->scene04_dudePosX;
				}
				if (g_ngi->_aniMan->_x > g_ngi->_sceneRect.right - 200) {
					g_ngi->_currentScene->_x = g_ngi->_aniMan->_x - g_ngi->_sceneRect.right + 300;
				}

				res = 1;
			}

			g_ngi->sceneAutoScrolling();

			if (g_ngi->_aniMan2) {
				if (g_vars->scene04_soundPlaying) {
					if (g_ngi->_aniMan->_movement) {
						if (g_ngi->_aniMan->_movement->_id == MV_MAN_TOLADDER) {
							g_ngi->_aniMan2 = nullptr;

							if (g_ngi->_sceneRect.left > 380)
								g_ngi->_currentScene->_x = 380 - g_ngi->_sceneRect.left;
						}
					}
				}
			} else {
				if (g_ngi->_aniMan->_movement && g_ngi->_aniMan->_movement->_id == MV_MAN_GOD)
					g_ngi->_aniMan2 = g_ngi->_aniMan;
			}

			sceneHandler04_springWobble();

			if (g_vars->scene04_var07 && !g_vars->scene04_handIsDown)
				sceneHandler04_leaveScene();

			if (g_vars->scene04_bottleIsDropped)
				sceneHandler04_liftBottle();

			if (g_vars->scene04_ladderClickable)
				sceneHandler04_clickLadder();

			if (g_vars->scene04_dudeInBottle && g_vars->scene04_hand->_movement)
				sceneHandler04_animOutOfBottle(nullptr);

			if (g_vars->scene04_coinPut && g_vars->scene04_clockCanGo && !g_vars->scene04_handIsDown && !g_vars->scene04_soundPlaying)
				sceneHandler04_goClock();

			if (g_vars->scene04_dudeOnLadder) {
				if (!g_vars->scene04_soundPlaying) {
					g_ngi->startSceneTrack();

					g_ngi->_behaviorManager->update();
					return res;
				}

				g_vars->scene04_bigBallCounter++;

				if (g_vars->scene04_bigBallCounter > 600)
					sceneHandler04_bigBallWalkIn();
			}

			if (g_vars->scene04_soundPlaying) {
				g_ngi->_behaviorManager->update();

				return res;
			}

			g_ngi->startSceneTrack();

			g_ngi->_behaviorManager->update();

			return res;
		}
		break;

	case kMsgLButtonDown:
		{
			int picid = g_ngi->_currentScene->getPictureObjectIdAtPos(ex->_sceneClickX, ex->_sceneClickY);

			if (g_vars->scene04_dudeInBottle) {
				sceneHandler04_animOutOfBottle(ex);

				break;
			}

			if (picid == PIC_SC4_LADDER) {
				if (!g_vars->scene04_kozyawkaOnLadder) {
					g_vars->scene04_sceneClickX = ex->_sceneClickX;
					g_vars->scene04_sceneClickY = ex->_sceneClickY;

					sceneHandler04_clickLadder();

					ex->_cmd = kCmdNone;

					break;
				}

				sceneHandler04_gotoLadder(nullptr);

				break;
			}

			AniObject *ani = g_ngi->_currentScene->findAniObjectAtPos(ex->_sceneClickX, ex->_sceneClickY);

			if ((ani && ani->_id == ANI_PLANK) || picid == PIC_SC4_PLANK) {
				sceneHandler04_clickPlank();

				ex->_cmd = kCmdNone;
			} else if (g_vars->scene04_dudeOnLadder) {
				sceneHandler04_leaveLadder(ex);
			} else if (!ani || !canInteractAny(g_ngi->_aniMan, ani, ex->_param)) {
				PictureObject *pic = g_ngi->_currentScene->findPictureObjectById(picid, 0);

				if (!pic || !canInteractAny(g_ngi->_aniMan, pic,ex->_param)) {
					if ((g_ngi->_sceneRect.right - ex->_sceneClickX < 47 && g_ngi->_sceneRect.right < g_ngi->_sceneWidth - 1)
						|| (ex->_sceneClickX - g_ngi->_sceneRect.left < 47 && g_ngi->_sceneRect.left > 0))
						g_ngi->processArcade(ex);
				}
			}
		}
		break;

	case MSG_SC4_HIDEBOOT:
		g_vars->scene04_boot->_flags &= 0xfffb;
		break;

	case MSG_CMN_WINARCADE:
		sceneHandler04_doWinArcade();
		break;

	case MSG_SC4_HANDOVER:
		g_vars->scene04_handIsDown = false;
		g_vars->scene04_objectIsTaken = true;
		break;

	case MSG_SC4_DROPBOTTLE:
		sceneHandler04_doDropBottle();
		break;

	case MSG_SC4_COINOUT:
		g_vars->scene04_clock->setStatic(ST_CLK_CLOSED);
		g_vars->scene04_coinPut = false;
		sceneHandler04_stopSound();

		if (g_vars->scene04_kozyawkiAni.size() && !g_vars->scene04_bottleIsTaken) {
			g_vars->scene04_handIsDown = true;

			if (g_vars->scene04_dudeInBottle)
				sceneHandler04_animOutOfBottle(nullptr);

			sceneHandler04_handTake();
		}
		break;

	case MSG_SC4_KOZAWFALL:
		{
			Command *exnew;

			if (g_vars->scene04_kozHeadRaised) {
				sceneHandler04_putKozyawkaBack(g_vars->scene04_lastKozyawka);

				g_vars->scene04_kozHeadRaised = 0;

				exnew = new Command(0, kCmdSound, SND_4_010, 0, 0, 0, 1, 0, 0, 0);
			} else {
				exnew = new Command(0, kCmdSound, SND_4_012, 0, 0, 0, 1, 0, 0, 0);
			}

			exnew->_z = 5;
			exnew->_excFlags |= 2;
			exnew->postMessage();
		}
		break;

	case MSG_SC4_MANFROMBOTTLE:
		sceneHandler04_manFromBottle();
		break;

	case MSG_SC4_CLICKLADDER:
		sceneHandler04_clickLadder();
		break;

	case MSG_SC4_MANTOBOTTLE:
		sceneHandler04_manToBottle();
		break;

	case MSG_SHOWCOIN:
		sceneHandler04_doShowCoin();
		break;

	case MSG_TAKEBOTTLE:
		sceneHandler04_doTakeBottle();
		break;

	case MSG_GOTOLADDER:
		sceneHandler04_gotoLadder(nullptr);
		break;

	case MSG_SC4_COINPUT:
		g_vars->scene04_coinPut = true;
		break;

	default:
		break;
	}

	updateSound();

	return 0;
}

} // End of namespace NGI
