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

#include "ngi/ngi.h"
#include "ngi/messages.h"
#include "ngi/statics.h"
#include "ngi/adv/newbarmalei/newbarmalei.h"
#include "ngi/adv/newbarmalei/motion.h"
#include "ngi/adv/newbarmalei/scene.h"
#include "ngi/adv/newbarmalei/scene0009.h"
#include "ngi/adv/newbarmalei/scenes.h"
#include "ngi/adv/newbarmalei/scenetools.h"
#include "ngi/adv/newbarmalei/sound.h"
#include "ngi/adv/newbarmalei/statusbar.h"

namespace NGI {

namespace Newbarmalei {

namespace {

// the boy, the parrot, the plane, the ground and the bird that the fall copies
const int kBoyId = 84;
const int kParrotId = 101;
const int kPlaneId = 22;
const int kGroundId = 85;
const int kBirdId = 59;
const int kFlightScene = 9;

// the movements of the fall
const int kMovementFall = 54;
const int kMovementChute = 91;
const int kMovementChuteOpening = 119;
const int kMovementBird = 99;
const int kMovementBirdChute = 62;
const int kMovementGround = 866;

const int kSteerPlaces = 5;

// the tables of the exe by the difficulty (4CE8FC, 4CE90C, 4CE91C) and the turn mirror (4CE930)
const int kLives[4] = {0, 8, 7, 5};
const int kGauge[4] = {0, 100, 100, 100};
const int kBirdChance[4] = {0, 2, 3, 4};
const int kTurnFlip[6] = {1, 1, 0, 0, 0, 0};

// the state of the fall (the globals 4E80E8 to 4E81B8 and 4E1110 to 4E1150)
struct Fall {
	// the movement of the boy for every steering place; the third is the mode: 54 fall, 91 parachute
	int _steerMovement[kSteerPlaces] = {57, 47, 54, 18, 19};
	int _steerAngle[kSteerPlaces] = {-25, -15, 0, 15, 25};
	int _turnEnd[4] = {88, 87, 90, 89};
	int _steerIndex = 2;
	int _heroStepX = 0;
	int _heroStepY = 0;
	int _savedStepX = 0;
	int _savedStepY = 0;
	int _driftX = 0;
	int _driftY = 0;
	int _driftTargetX = 0;
	int _driftTargetY = 0;
	int _heroMinY = 320;
	int _glideTimer = 150;
	int _knockX[6] = {};
	int _knockY[6] = {};
	// Scene0083_staticInit_point1 (43F080): the scroll of the scene at the start
	int _scrollSpeedX = 0;
	int _scrollSpeedY = 20;
	// Scene0083_staticInit_point2 (43F110)
	int _lastMouseX = 0;
	int _lastMouseY = 0;
	int _restartParrotX = 0;
	bool _birdWarned = false;
	int _hitCount = 0;
	int _chuteFlag = 0;
	bool _knocked = false;
	bool _hitRecover = false;
	int _knockStep = 0;
	int _recoverTicks = 0;
	int _liftSteps = 0;
	int _tickCount = 0;
	bool _inputEnabled = true;
	bool _turnAnimEnabled = true;
	bool _collisionEnabled = true;
	bool _controlActive = true;
	bool _groundSeen = false;
	TimedCommand *_openTimer = nullptr;
};

Fall g_fall;

int heroMode() {
	return g_fall._steerMovement[2];
}

void handleMessage(Game &game, Message *message);

// Scene0083_hitTest (43F170): the bird hits the boy, the box of the bird small and the boy one cut
bool hitTest(AniObject *bird, AniObject *hero, bool parachute) {
	Common::Point birdSize = Ani::currentSize(bird);

	birdSize.x = roundAway(birdSize.x * static_cast<double>(0.3f));
	birdSize.y = roundAway(birdSize.y * static_cast<double>(0.3f));

	Common::Rect birdRect(bird->pivotX(), bird->pivotY(), birdSize.x + bird->pivotX(), birdSize.y + bird->pivotY());

	birdRect.translate(birdSize.x / -2, birdSize.y / -2);

	const Common::Point heroSize = Ani::currentSize(hero);
	Common::Rect heroRect(hero->pivotX(), hero->pivotY(), heroSize.x + hero->pivotX(), heroSize.y + hero->pivotY());

	heroRect.translate(heroSize.x / -2, heroSize.y / -2);

	if (parachute) {
		heroRect.top += (heroRect.bottom - heroRect.top) / 2;
		heroRect.left += (heroRect.right - heroRect.left) / 3;
		heroRect.right += (heroRect.right - heroRect.left) / -2;
	} else {
		heroRect.top += (heroRect.bottom - heroRect.top) / 6;
		heroRect.left += (heroRect.right - heroRect.left) / 6;
		heroRect.right += (heroRect.right - heroRect.left) / -6;
		heroRect.bottom += (heroRect.bottom - heroRect.top) / -6;
	}

	return intersectRect(birdRect, heroRect);
}

// Scene0083_setSteering (4417B0)
void setSteering(Game &game, int index) {
	AniObject *hero = game._hero;
	Movement *movement = hero->currMovement();

	if (!movement)
		return;

	Fall &fall = g_fall;

	if (index != fall._steerIndex) {
		// crash guard: a movement without a statics at its end
		if (movement->_nextStatic)
			Ani::moveToStaticWait(hero, static_cast<uint16>(movement->_nextStatic->_id));

		fall._inputEnabled = false;

		if (index < fall._steerIndex) {
			Ani::setFlags40(hero, kTurnFlip[index] == 0);
			Ani::startAnim(hero, fall._turnEnd[index], 0);
		} else if (index > fall._steerIndex) {
			Ani::setFlags40(hero, kTurnFlip[fall._steerIndex] != 0);
			Ani::startAnim(hero, fall._turnEnd[fall._steerIndex], 0);
		}
	}

	const double angle = fall._steerAngle[index] * kDegrees;
	const int cosine = roundAway(cos(angle) * 4.0);
	int sine = roundAway(sin(angle) * 4.0);

	fall._heroStepX = sine;

	if (heroMode() == kMovementChute) {
		sine = 3 * sine;
		fall._heroStepX = sine;
	}

	int driftX = -sine;
	int driftY = 1 - cosine;

	fall._driftTargetX = driftX;
	fall._driftTargetY = driftY;

	if (heroMode() == kMovementFall) {
		driftX = -6 * sine;
		driftY *= 6;
		fall._driftTargetX = driftX;
		fall._driftTargetY = driftY;
	}

	fall._heroStepY = 0;
	fall._driftX = driftX;
	fall._driftY = driftY;

	if (heroMode() == kMovementFall) {
		sine = 2 * sine;
		fall._heroStepX = sine;
	}

	Ani::setStepMove(hero, 0, 0, sine, 0);
}

// the end of the tick, and the message 2001 (43F3E0): the boy and the view follow the fall
void followFall(Game &game) {
	Fall &fall = g_fall;
	Common::Rect &view = g_ngi->_sceneRect;
	AniObject *hero = game._hero;
	int heroX = hero->pivotX();
	const int heroY = hero->pivotY();

	if (!fall._knocked && !fall._hitRecover && fall._controlActive && heroY > view.bottom - 160)
		view.translate(0, 2);

	if (heroX < view.left + 50) {
		heroX = view.left - fall._heroStepX + 50;
		hero->setPos(heroX, heroY);
		fall._heroStepX = 0;
		Ani::setStepMove(hero, 0, 0, 0, fall._heroStepY);
	}

	if (heroX > view.right - 50) {
		hero->setPos(view.right - fall._heroStepX - 50, heroY);
		fall._heroStepX = 0;
		Ani::setStepMove(hero, 0, 0, 0, fall._heroStepY);
	}

	if (!fall._knocked && heroMode() != kMovementFall) {
		if (hero->pivotY() < view.top + fall._heroMinY)
			hero->setPos(hero->pivotX(), hero->pivotY() + 1);
	}

	if (fall._knocked) {
		// crash guard: the knock table has six places
		if (fall._knockStep < 6)
			hero->setPos(hero->pivotX() - fall._knockX[fall._knockStep], hero->pivotY() - fall._knockY[fall._knockStep]);

		fall._knockStep++;
	}

	if (fall._hitRecover)
		fall._recoverTicks++;

	hero->setPos(hero->pivotX(), hero->pivotY() + g_ngi->_scrollSpeed);

	if (!fall._knocked && heroMode() == kMovementFall)
		hero->setPos(hero->pivotX(), hero->pivotY() + g_ngi->_scrollSpeed);

	AniObject *parrot = game._scene->aniById(kParrotId, 0);

	// crash guard: the parrot is in the scene
	if (!parrot)
		return;

	parrot->setPos(parrot->pivotX(), parrot->pivotY() + g_ngi->_scrollSpeed);

	if (hero->pivotY() >= view.top + 50 && fall._controlActive) {
		if (hero->pivotY() <= view.bottom - 160) {
			if (fall._controlActive && parrot->pivotY() > view.top + 420) {
				view.translate(0, 1);
				hero->setPos(hero->pivotX(), hero->pivotY() + 1);
			}
		} else {
			view.translate(0, 1);
		}
	}
}

// the sparks of a hit: the queue and the animation of the scene 9
void startSparks(Game &game, AniObject *bird) {
	Scene *flightScene = game.sceneById(kFlightScene);
	MessageQueue *sparks = new MessageQueue(flightScene->queueById(105), 0, 1);
	AniObject *spark = new AniObject(flightScene->aniById(103, 0));

	game._scene->enterAni(spark, true);

	Movement *movement = spark->getMovement(23);

	if (movement && movement->getPhase(0))
		movement->getPhase(0)->_secondMessage = bird->currMovement() && bird->currMovement()->_id == kMovementBird ? 1548 : 1517;

	Ani::setQueueObject(sparks, 103, spark->_copyId);

	Command *command = sparks->getCommandByIndex(0);

	command->_x = bird->pivotX();
	command->_y = bird->pivotY();
	sparks->next();
}

// the birds drift in the view and come back below it (the part of the tick of 1008 after the hits)
void moveBirds(Game &game) {
	Fall &fall = g_fall;
	Flight &flightState = flight();
	Common::Rect &view = g_ngi->_sceneRect;
	AniObject *hero = game._hero;
	float factor = 0.5f;

	for (Common::List<AniObject *>::iterator it = flightState._clouds.begin(); it != flightState._clouds.end(); ++it) {
		AniObject *bird = *it;
		const double scaled = static_cast<double>(fall._driftY) * factor;
		const int deltaY = roundAway(scaled);

		factor = static_cast<float>(factor + 0.25);
		bird->setPos(fall._driftX + bird->pivotX(), bird->pivotY() + deltaY);

		const int x = bird->pivotX();
		const int y = bird->pivotY();
		AniObject *plane = game._scene->aniById(kPlaneId, 0);

		// crash guard: the plane is in the scene
		if (!((x < view.left - 100 || y < view.top - 50 || x > view.right + 100) && plane && !(plane->_flags & 4)))
			continue;

		int stepX = fall._heroStepX - fall._driftX;
		int stepY = fall._heroStepY - fall._driftY;

		if (!fall._controlActive) {
			Ani::hide(bird);
			continue;
		}

		int newX;
		int newY;

		if (heroMode() == kMovementFall && hero->pivotY() < view.top + 340) {
			const int heroX = hero->pivotX();
			const int heroY = hero->pivotY();
			const int spanY = view.bottom - heroY + 100;
			const int spanX = stepX <= 0 ? view.left - heroX - 100 : view.right - heroX + 100;
			int times;

			if (stepY) {
				if (stepX) {
					const int byX = spanX / stepX;

					times = spanY / stepY;

					if (byX < times)
						times = byX;

					times++;
				} else {
					times = spanY / stepY + 1;
				}
			} else if (stepX) {
				times = spanX / stepX + 1;
			} else {
				times = 0;
			}

			stepX *= times;
			stepY *= times;
			newX = heroX + stepX;
			newY = heroY + stepY;
		} else if (heroMode() == kMovementFall) {
			AniObject *parrot = game._scene->aniById(kParrotId, 0);
			const int parrotX = parrot ? parrot->pivotX() : 0;

			if (randomNumber() % kBirdChance[game._difficulty]) {
				newX = randomNumber() % 250 + parrotX - 125;
				newY = view.bottom + 180;
			} else {
				newY = view.bottom + 180;
				newX = randomNumber() % 700 + view.left + 50;
			}
		} else {
			newX = randomNumber() % 700 + view.left + 50;
			newY = view.bottom + 100;
		}

		for (Common::List<AniObject *>::iterator other = flightState._clouds.begin(); other != flightState._clouds.end(); ++other) {
			AniObject *neighbour = *other;

			if (neighbour == bird)
				continue;

			const int otherX = neighbour->pivotX();
			const int otherY = neighbour->pivotY();

			if (ABS(otherY - newY) + ABS(otherX - newX) < 200) {
				if (otherX > view.right || otherX < view.left)
					newY = otherY >= 240 ? otherY - 240 : otherY + 340;
				else
					newX += 150;
			}
		}

		bird->setPos(newX, newY);
	}
}

// Scene0083_handleMessage (43F3E0), the message 1008
void tick(Game &game) {
	Fall &fall = g_fall;
	Common::Rect &view = g_ngi->_sceneRect;
	AniObject *hero = game._hero;
	Scene *scene = game._scene;
	Flight &flightState = flight();

	game.clearTempList();

	if (heroMode() == kMovementFall) {
		if (game._statusBar->tick(0))
			return;

		if (heroMode() == kMovementFall) {
			AniObject *parrot = scene->aniById(kParrotId, 0);

			// crash guard: the parrot is in the scene
			if (parrot) {
				const int parrotX = parrot->pivotX();
				const int parrotY = parrot->pivotY();
				const int dx = hero->pivotX() - parrotX;
				const int dy = hero->pivotY() - parrotY;
				const int absX = ABS(dx);
				int distance = absX + 10 * (ABS(dy) - 14);

				if (distance > 6000) {
					distance = 6000;
					parrot->setPos(parrotX, hero->pivotY() + (6140 - absX) / 10);
				}

				game._statusBar->setMarker(770 - 37 * distance / 600, 0);
			}
		}
	}

	AniObject *plane = scene->aniById(kPlaneId, 0);

	// crash guard: the plane is in the scene
	if (plane) {
		if ((plane->_flags & 4) && plane->pivotY() < view.top - 270) {
			Ani::queueMessageQueue(plane, nullptr);
			Ani::hide(plane);

			if (game._engineSound && game._engineSound->buffer())
				game._engineSound->buffer()->stop();
		} else if (plane->pivotY() < view.top - 100 && fall._scrollSpeedY >= 0) {
			g_ngi->_scrollSpeed = 1;
		}
	}

	AniObject *parrot = scene->aniById(kParrotId, 0);

	// crash guard: the parrot is in the scene
	if (parrot) {
		Movement *movement = parrot->currMovement();
		const int movementId = movement ? static_cast<uint16>(movement->_id) : 0;

		if (movementId == 23) {
			if (parrot->pivotX() > hero->pivotX()) {
				Ani::stopAnimPlain(parrot);
				Ani::startAnim(parrot, 253, 0);
			}
		} else if (movementId == 562) {
			if (parrot->pivotX() < hero->pivotX()) {
				Ani::stopAnimPlain(parrot);
				Ani::startAnim(parrot, 259, 0);
			}
		}
	}

	if (!fall._birdWarned) {
		for (Common::List<AniObject *>::iterator it = flightState._clouds.begin(); it != flightState._clouds.end(); ++it) {
			AniObject *bird = *it;
			const int x = bird->pivotX();
			const int y = bird->pivotY();
			const Common::Point size = bird->getSomeXY();

			if (y - size.y < view.bottom && size.y + y > view.top && x - size.x < view.right && size.x + x > view.left) {
				fall._birdWarned = true;
				game.post(new Message(0, 1305, 0, 0, 0, 1, 0, 0, 0));
				break;
			}
		}
	}

	if (!fall._knocked && heroMode() == kMovementChute) {
		if (hero->pivotY() >= view.top + fall._heroMinY) {
			if (fall._controlActive && !fall._liftSteps) {
				Movement *movement = hero->currMovement();

				if (movement && static_cast<uint16>(movement->_id) != kMovementChuteOpening) {
					if (fall._glideTimer > 0) {
						fall._glideTimer--;
					} else {
						fall._controlActive = false;
						Ani::gotoMovementEnd(hero);
						Ani::update(hero);

						if (!hero->currMovement())
							Ani::update(hero);

						setSteering(game, 2);
						fall._turnAnimEnabled = true;

						if (hero->pivotX() > view.left + 600) {
							fall._heroStepX = -4;
							Ani::setStepMove(hero, 0, 0, -4, fall._heroStepY);
						}

						AniObject *ground = scene->aniById(kGroundId, 0);

						// crash guard: the ground is in the scene
						if (ground)
							Ani::setStaticsAt(ground, view.left + 700, view.bottom + 400, kMovementGround, 0);

						game.post(new Message(0, 1311, 0, 0, 0, 1, 0, 0, 0));

						if (parrot) {
							Ani::startAnimEx(parrot, 591, 0);
							Ani::setStepMove(parrot, 0, 0, 0, 4);
						}

						g_ngi->_scrollSpeed = 6;
						fall._inputEnabled = false;
					}
				}
			}
		} else {
			hero->setPos(hero->pivotX(), hero->pivotY() + g_ngi->_scrollSpeed);
		}
	}

	if (fall._liftSteps) {
		fall._liftSteps--;
		hero->setPos(hero->pivotX(), hero->pivotY() - 17);
	}

	scene->_x = fall._scrollSpeedX;
	scene->_y = fall._scrollSpeedY;

	AniObject *ground = scene->aniById(kGroundId, 0);
	bool ended = false;

	// crash guard: the ground is in the scene
	if (ground && (ground->_flags & 4)) {
		fall._scrollSpeedY = 40;
		g_ngi->_scrollSpeed = 4;

		if (ground->pivotY() + ground->getSomeXY().y < view.bottom + 5) {
			scene->_y = 0;
			scene->_x = 0;
			fall._scrollSpeedY = 0;
			fall._scrollSpeedX = 0;
			Ani::setStepMove(hero, 0, 0, 0, 2 * g_ngi->_scrollSpeed);
			Ani::setStepMove(ground, 0, 0, 0, 0);
		}

		if (hero->pivotY() >= ground->pivotY() - ground->getSomeXY().y && !fall._groundSeen) {
			Ani::startAnim(ground, kMovementGround, 0);
			fall._groundSeen = true;
		}

		if (hero->pivotY() >= view.bottom + 150) {
			game.sceneEnd();
			ended = true;
		}
	}

	if (ended)
		return;

	bool skipRecovery = false;

	if (fall._controlActive && fall._collisionEnabled) {
		if (hero->pivotY() >= view.top || fall._knocked) {
			AniObject *hit = nullptr;

			if (hero->pivotY() >= view.top) {
				for (Common::List<AniObject *>::iterator it = flightState._clouds.begin(); it != flightState._clouds.end(); ++it) {
					AniObject *bird = *it;

					if (bird->currMovement() && hitTest(bird, hero, heroMode() == kMovementChute)) {
						hit = bird;
						break;
					}
				}
			}

			if (hit) {
				fall._hitCount++;
				game.post(new Message(0, randomNumber() % 2 + 1307, 0, 0, 0, 1, 0, 0, 0));

				if (fall._hitCount == 3 && heroMode() == kMovementFall)
					game.post(new Message(0, 1306, 0, 0, 0, 1, 0, 0, 0));

				fall._knocked = true;
				fall._hitRecover = true;

				if (hero->pivotY() < view.top + 240) {
					fall._scrollSpeedY = -20;
					g_ngi->_scrollSpeed = hero->pivotY() >= view.top + 120 ? 8 : 16;
				}

				if (heroMode() != kMovementFall || !game._statusBar->stepIcon(5, 0)) {
					fall._knockY[0] = 80;
					fall._knockY[1] = 60;

					for (int i = 2; i < 6; i++)
						fall._knockY[i] = 20;

					for (int i = 0; i < 6; i++)
						fall._knockX[i] = 0;

					startSparks(game, hit);
					hit->setPos(hit->pivotX(), hit->pivotY() - 1000);
					fall._knockStep = 0;
					fall._recoverTicks = 0;
				} else {
					skipRecovery = true;
				}
			}

			if (!skipRecovery) {
				if (fall._knocked) {
					if (fall._knockStep >= 6) {
						Ani::setStepMove(hero, 0, 0, fall._heroStepX, fall._heroStepY);
						fall._knocked = false;
						fall._scrollSpeedY = 20;
						g_ngi->_scrollSpeed = 1;
					}
				} else if (fall._hitRecover && fall._recoverTicks > 12) {
					fall._hitRecover = false;
				}
			}
		}
	}

	moveBirds(game);

	parrot = scene->aniById(kParrotId, 0);

	// crash guard: the parrot is in the scene
	if (parrot) {
		int mirror = 2 * view.left + 800 - hero->pivotX();

		if (mirror < view.left - 60)
			mirror = view.left - 60;
		else if (mirror > view.right + 60)
			mirror = view.right + 60;

		parrot->setPos(mirror, parrot->pivotY());

		if (ABS(parrot->pivotY() - hero->pivotY()) + ABS(parrot->pivotX() - hero->pivotX()) < 70)
			game.post(new Message(151, 2000, 0, 0, 0, 1, 0, 0, 0));
	}

	if (!((fall._tickCount % 3 != 0 && fall._tickCount % 6 != 0)
			|| (fall._driftX == fall._driftTargetX && fall._driftY == fall._driftTargetY) || fall._knocked)) {
		if (fall._driftX > fall._driftTargetX)
			fall._driftX--;
		else if (fall._driftX < fall._driftTargetX)
			fall._driftX++;

		if (fall._driftY > fall._driftTargetY)
			fall._driftY--;
		else if (fall._driftY < fall._driftTargetY)
			fall._driftY++;
	}

	fall._tickCount++;
	followFall(game);
}

// Scene0083_handleMessage (43F3E0), the message 130: the fall starts again
void restart(Game &game) {
	Fall &fall = g_fall;

	game.fadePalette(0, 256, -1, false);
	fall._lastMouseY = 0;
	fall._controlActive = true;
	fall._hitCount = 0;
	fall._turnAnimEnabled = true;
	fall._groundSeen = false;
	fall._inputEnabled = true;
	fall._collisionEnabled = true;
	fall._knocked = false;
	fall._hitRecover = false;
	fall._knockStep = 0;
	fall._recoverTicks = 0;
	fall._lastMouseX = 0;
	fall._heroStepX = 0;
	fall._heroStepY = 0;
	fall._driftX = 0;
	fall._driftY = -8;
	fall._driftTargetX = fall._driftX;
	fall._driftTargetY = fall._driftY;
	g_ngi->_scrollSpeed = 1;
	fall._steerIndex = 2;
	fall._glideTimer = 150;

	game.dropMenu();
	game._scene->reset();

	MessageQueue *queue = new MessageQueue(game._startQueue, 0, 0);

	queue->next();
	game._scene->update(0);
	game._scene->update(0);
	game._hero->setPos(400, 80);
	Ani::startAnimEx(game._hero, kMovementFall, 0);

	AniObject *parrot = game._scene->aniById(kParrotId, 0);

	// crash guard: the parrot is in the scene
	if (parrot) {
		Ani::setStaticsAt(parrot, 400, 630, 116, 0);
		Ani::stopAnimPlain(parrot);
		Ani::startAnimEx(parrot, 116, 0);
		Ani::setStepMove(parrot, 0, 0, 0, 0);
		fall._restartParrotX = parrot->pivotX();
	}

	fall._savedStepX = fall._heroStepX;
	fall._savedStepY = fall._heroStepY;

	Flight &flightState = flight();

	for (Common::List<AniObject *>::iterator it = flightState._clouds.begin(); it != flightState._clouds.end(); ++it) {
		AniObject *bird = *it;
		const int x = randomNumber() % 600 + 100;
		const int y = randomNumber() % 200 + 500;

		Ani::setStaticsAt(bird, x, y, kMovementBird, 0);
		Ani::update(bird);
		Ani::startAnim(bird, kMovementBird, 0);

		for (int count = randomNumber() % 7; count > 0; count--)
			Ani::update(bird);
	}

	fall._inputEnabled = true;

	for (int i = 0; i < kLives[game._difficulty]; i++)
		game._statusBar->placeIcon(0);

	game._statusBar->setMarker(400, 0);
	game.drawStatusBar(false);
	game.setScenePalette(true, true);
}

// Scene0083_handleMessage (43F3E0), the message 2000: the parachute opens
void openParachute(Game &game) {
	Fall &fall = g_fall;
	AniObject *hero = game._hero;
	Scene *scene = game._scene;

	fall._turnAnimEnabled = false;

	// crash guard: the boy is in a movement that ends in a statics
	if (hero->currMovement() && hero->currMovement()->_nextStatic)
		Ani::moveToStaticWait(hero, static_cast<uint16>(hero->currMovement()->_nextStatic->_id));

	const int heroX = hero->pivotX();
	const int heroY = hero->pivotY();

	fall._turnAnimEnabled = true;
	fall._heroMinY -= 50;

	AniObject *parrot = scene->aniById(kParrotId, 0);

	// crash guard: the parrot is in the scene
	if (parrot) {
		Ani::stopAnimPlain(parrot);
		Ani::startAnim(parrot, 1000, 0);
	}

	game.post(new Message(0, 1309, 0, 0, 0, 1, 0, 0, 0));

	if (fall._openTimer)
		fall._openTimer->startAt(-1);

	fall._heroStepY = 0;
	fall._heroStepX = 0;
	Ani::setStepMove(hero, 0, 0, 0, 0);

	MessageQueue *queue = new MessageQueue(scene->queueById(125), 0, 0);
	Command *command = queue->getCommandByIndex(1);

	// crash guard: the queue has the command
	if (command) {
		command->_x = heroX;
		command->_y = heroY;
	}

	Ani::queueMessageQueue(hero, queue);

	fall._steerMovement[1] = 93;
	fall._steerMovement[0] = 93;
	fall._steerMovement[3] = 95;
	fall._steerMovement[4] = 95;
	fall._steerAngle[0] = -30;
	fall._steerAngle[1] = -30;
	fall._steerAngle[2] = 0;
	fall._steerAngle[3] = 30;
	fall._steerAngle[4] = 30;
	fall._steerMovement[2] = kMovementChute;
	fall._turnEnd[0] = 0;
	fall._turnEnd[1] = 110;
	fall._turnEnd[2] = 118;
	fall._turnEnd[3] = 0;
	fall._chuteFlag = 1;
	fall._collisionEnabled = false;
	fall._knocked = false;
	fall._hitRecover = false;
	fall._steerIndex = 2;

	Flight &flightState = flight();
	AniObject *first = flightState._clouds.empty() ? nullptr : flightState._clouds.front();

	// crash guard: the list of the birds has a first one
	if (!first)
		return;

	for (int i = 0; i < 4; i++) {
		AniObject *bird = new AniObject(first);

		game.sceneById(kFlightScene)->enterAni(bird, true);
		scene->enterAni(bird, true);
		Ani::setStaticsAt(bird, g_ngi->_sceneRect.left, g_ngi->_sceneRect.top - 200, kMovementBirdChute, 0);
		Ani::update(bird);
		Ani::startAnim(bird, kMovementBirdChute, 0);
		flightState._clouds.push_back(bird);
	}
}

// Scene0083_handleMessage (43F3E0), the message 1012 of the boy: the next movement of the steering
void turnEnded(Game &game, Message *message, AniObject *hero) {
	Fall &fall = g_fall;

	if (!fall._turnAnimEnabled)
		return;

	int found = -1;

	for (int i = 0; i < 4; i++) {
		if (static_cast<uint16>(message->_z) == static_cast<uint32>(fall._turnEnd[i]))
			found = i;
	}

	if (found == -1)
		return;

	if (((hero->_flags >> 6) & 1) == kTurnFlip[found])
		found++;

	Ani::setFlags40(hero, false);
	fall._steerIndex = found;
	fall._inputEnabled = true;
	Ani::startAnimEx(hero, fall._steerMovement[found], 0);
}

// Scene0083_handleMessage (43F3E0), the message 1001: the mouse steers
void steer(Game &game, Message *message) {
	Fall &fall = g_fall;

	// Hook_returnZero (45B630) is the test of a hook that never takes the click
	if (!fall._inputEnabled)
		return;

	const int x = message->_x;
	int wanted;

	if (x < 200 && heroMode() == kMovementFall)
		wanted = 0;
	else if (x > 600 && heroMode() == kMovementFall)
		wanted = 4;
	else if (x >= 350)
		wanted = (x > 450) + 2;
	else
		wanted = 1;

	if (wanted < fall._steerIndex)
		setSteering(game, fall._steerIndex - 1);
	else if (wanted > fall._steerIndex)
		setSteering(game, fall._steerIndex + 1);
}

// Scene0083_handleMessage (43F3E0)
void handleMessage(Game &game, Message *message) {
	Game::globalHandler(game, message);

	Fall &fall = g_fall;
	AniObject *hero = game._hero;

	switch (message->_cmd) {
	case 130:
		restart(game);
		break;

	case 1001:
		steer(game, message);
		break;

	case 1002:
		if (fall._heroStepY <= 0)
			Ani::setStepMove(hero, 0, 0, fall._heroStepX, fall._heroStepY - 3);

		break;

	case 1003:
		if (fall._heroStepY >= 0)
			Ani::setStepMove(hero, 0, 0, fall._heroStepX, fall._heroStepY + 3);

		break;

	case 1006:
		if (fall._inputEnabled && fall._controlActive) {
			message->_cmd = 1001;
			handleMessage(game, message);
			fall._lastMouseX = message->_x;
			fall._lastMouseY = message->_y;
		}

		break;

	case 1008:
		tick(game);
		break;

	case 1012:
		if (fall._controlActive || (message->_parentId & 0xFFFF) == kBoyId) {
			const int id = message->_parentId & 0xFFFF;
			AniObject *ani = game._scene->aniById(id, message->_param);

			// crash guard: the animation is in the scene
			if (!ani)
				break;

			if (id == kBirdId) {
				Ani::startAnim(ani, heroMode() == kMovementChute ? kMovementBirdChute : kMovementBird, 0);
			} else if (id == kBoyId) {
				turnEnded(game, message, ani);
			} else if (id == kParrotId) {
				if (message->_z == 253)
					Ani::startAnimEx(ani, 562, 0);
				else if (message->_z == 259 || message->_z == 1000)
					Ani::startAnimEx(ani, 23, 0);
			}
		}

		break;

	case 2000:
		if (heroMode() == kMovementFall && (message->_parentId & 0xFFFF) == 151)
			openParachute(game);

		break;

	case 2001:
		followFall(game);
		break;

	case 2021:
		if (message->_param) {
			AniObject *ani = game._scene->aniById(message->_parentId & 0xFFFF, message->_param);

			// crash guard: the animation is in the scene
			if (ani)
				game._tempAnis.push_back(ani);
		}

		break;

	case 2100:
		fall._inputEnabled = message->_z != 0;

		if (fall._inputEnabled && heroMode() == kMovementChute && !hero->currMovement()) {
			Ani::startAnimEx(hero, kMovementChute, 0);
			fall._liftSteps = 17;
			fall._chuteFlag = 0;
			fall._driftY = fall._driftTargetY + 2;
			fall._collisionEnabled = true;
		}

		break;

	case 2101: {
		AniObject *ani = game._scene->aniById(message->_parentId & 0xFFFF, 0);

		if (ani)
			ani->_shadowsOn = 1;

		break;
	}

	case 2102:
		// the animation is looked up and nothing else happens: the sound of the message plays before
		break;

	case 3012:
	case 3013:
		Ani::setStepMove(hero, 0, 0, fall._heroStepX, fall._heroStepY);
		break;

	default:
		break;
	}
}

// Scene0083_init (4419D0)
void init(Game &game) {
	Fall &fall = g_fall;

	game._handler = handleMessage;

	delete game._startQueue;
	game._startQueue = new MessageQueue(game._scene->queueById(121), 0, 0);
	game._hero = game._scene->aniById(kBoyId, 0);

	fall._heroStepY = 0;
	fall._steerAngle[0] = -25;
	fall._steerAngle[1] = -15;
	fall._steerAngle[2] = 0;
	fall._steerAngle[3] = 15;
	fall._steerAngle[4] = 25;
	fall._heroStepX = 0;
	fall._driftX = 0;
	fall._driftY = -8;
	fall._driftTargetX = 0;
	fall._driftTargetY = -8;
	g_ngi->_scrollSpeed = 3;

	MessageQueue *queue = new MessageQueue(game._startQueue, 0, 0);

	queue->next();
	game._scene->update(0);
	game._scene->update(0);
	Ani::startAnimEx(game._hero, kMovementFall, 0);

	fall._lastMouseX = 0;
	fall._heroStepX = 0;
	fall._driftX = 0;
	fall._driftTargetX = 0;
	fall._lastMouseY = 0;
	fall._heroStepY = 0;
	fall._driftY = -8;
	fall._driftTargetY = -8;
	fall._heroMinY = 320;
	fall._steerMovement[2] = kMovementFall;
	fall._steerMovement[1] = 47;
	fall._steerMovement[0] = 57;
	fall._steerMovement[3] = 18;
	fall._steerMovement[4] = 19;
	fall._controlActive = true;
	fall._hitCount = 0;
	fall._turnAnimEnabled = true;
	fall._groundSeen = false;
	fall._inputEnabled = true;
	fall._collisionEnabled = true;
	fall._knocked = false;
	fall._hitRecover = false;
	fall._knockStep = 0;
	fall._recoverTicks = 0;
	g_ngi->_scrollSpeed = 1;
	fall._steerIndex = 2;
	fall._glideTimer = 150;
	fall._turnEnd[0] = 88;
	fall._turnEnd[1] = 87;
	fall._turnEnd[2] = 90;
	fall._turnEnd[3] = 89;

	game._statusBar->setup(1021, kLives[game._difficulty], kGauge[game._difficulty], 1024, 966, 1022, 0, 0, 0);

	fall._openTimer = game.addTimedCommand(new Message(85, 2102, 0, 0, 0, 1, 0, 0, 0), 50, 1008, true, 0);

	setSteering(game, 2);
	game.setCursorPos(400, 300);
	fall._inputEnabled = true;

	if (game._progress < 0)
		game._progress = 0;

	game._altStart = true;
}

}

void initFall(Game &game) {
	init(game);
}

// Scene0083_initFromFlight (40FB40)
void initFallFromFlight(Game &game) {
	Flight &flightState = flight();
	Scene *flightScene = game._scene;
	AniObject *parrot = flightScene->aniById(kParrotId, 0);

	flightState._clouds.clear();
	spawnClouds(game, 1);
	spawnClouds(game, 2);

	Scene *scene = game.sceneById(83);

	game._scene = scene;
	scene->reset();

	// crash guard: the scene has a picture
	if (!scene->_pictureObjects.empty())
		setObjectFlags(scene->_pictureObjects[0], true, true);

	AniObject *plane = game._hero;

	if (!scene->aniById(plane->_id, 0)) {
		const int x = plane->pivotX();
		const int y = plane->pivotY();
		const float z = plane->_z;

		scene->enterAni(plane, true);
		Ani::setStaticsAt(plane, x, y, kMovementFall, 0);
		Ani::startAnimEx(plane, kMovementFall, 0);
		plane->_z = z;
	}

	plane->setPos(plane->pivotX(), plane->pivotY() - 1000);

	// crash guard: the scene of the flight has the parrot
	if (parrot) {
		if (!scene->aniById(parrot->_id, 0)) {
			const int x = parrot->pivotX();
			const int y = parrot->pivotY();
			const float z = parrot->_z;

			scene->enterAni(parrot, true);
			parrot->setPos(x, y);
			parrot->_z = z;
		}

		Ani::stopAnimPlain(parrot);
	}

	for (Common::List<AniObject *>::iterator it = flightState._clouds.begin(); it != flightState._clouds.end(); ++it) {
		if (!scene->aniById((*it)->_id, 0))
			scene->enterAni(*it, true);
	}

	if (flightState._clouds.empty()) {
		AniObject *bird = flightScene->aniById(kBirdId, 0);

		// crash guard: the scene of the flight has the bird
		if (bird && !scene->aniById(bird->_id, 0))
			scene->enterAni(bird, true);
	}

	flightState._scrollDy = 0;
	g_ngi->_scrollSpeed = 2;

	SoundList *sounds = game._sound.list(scene->_sceneId);

	if (sounds)
		game._sound._lists.push_back(sounds);

	init(game);
	game._hero->setPos(game._hero->pivotX(), game._hero->pivotY() - 200);

	AniObject *fallParrot = scene->aniById(kParrotId, 0);

	// crash guard: the scene has the parrot
	if (fallParrot) {
		fallParrot->_queueReleaseMode = 0;
		Ani::setStaticsAt(fallParrot, fallParrot->pivotX(), fallParrot->pivotY() + 200, 116, 0);
		Ani::stopAnimPlain(fallParrot);
		Ani::startAnimEx(fallParrot, 116, 0);
		Ani::setStepMove(fallParrot, 0, 0, 0, 0);
	}

	for (Common::List<AniObject *>::iterator it = flightState._clouds.begin(); it != flightState._clouds.end(); ++it) {
		AniObject *bird = *it;
		const int x = randomNumber() % 600 + 100;
		const int y = randomNumber() % 200 + 500;

		Ani::setStaticsAt(bird, x, y, kMovementBird, 0);
		Ani::update(bird);
		Ani::startAnim(bird, kMovementBird, 0);

		for (int count = randomNumber() % 7; count > 0; count--)
			Ani::update(bird);
	}
}

void registerScene0083(Game &game) {
	game.registerStage(18, init);
}

} // End of namespace Newbarmalei

} // End of namespace NGI
