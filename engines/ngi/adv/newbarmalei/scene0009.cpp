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

// the animations of the flight
const int kPlaneId = 22;
const int kLeaderId = 101;
const int kCloudId = 59;
const int kExplosionId = 103;
const int kCanisterId = 961;
const int kBulletId = 962;
const int kBigCloudId = 996;
const int kBoyId = 84;
const int kFallScene = 83;

// the movements
const int kMovementLevel = 54;
const int kMovementClimb = 47;
const int kMovementDive = 57;
const int kMovementLoop = 131;
const int kMovementCloud = 62;
const int kMovementCanisterCloud = 959;
const int kStaticsCanisterCloud = 960;
const int kMovementBullet = 866;

// the tables of the exe by the difficulty (4CE3A4, 4CE3B4, 4CE394, 4CE384, 4CE364, 4CE374)
const int kFuelIcons[4] = {0, 8, 7, 6};
const int kFuelTicks[4] = {0, 200, 200, 200};
const int kIconsPerHit[4] = {0, 1, 2, 3};
const int kCanisterParam[4] = {0, 48, 48, 12};
const int kCloudsPerWave[4] = {99, 2, 2, 2};
const int kCloudsLeft[4] = {0, 0, 1, 1};
// the movement of the clouds in every stage (word_4CE350)
const int kStageCloud[10] = {62, 68, 65, 64, 67, 79, 98, 80, 96, 100};
// the fractions of the recoil (dbl_4CE3C8)
const double kRecoilShare[8] = {7.0 / 24.0, 5.0 / 24.0, 1.0 / 12.0, 1.0 / 12.0, 1.0 / 12.0, 1.0 / 12.0, 1.0 / 24.0, 1.0 / 24.0};

// what the leader says: the sounds, their movements and how many (data 4E0334, 4E03B8, 4E0428)
struct Speech {
	uint16 _sounds[4];
	uint16 _movements[3];
	int _count;
};

Speech g_speech[9] = {
	{{1274, 1275, 313, 0}, {313, 313, 0}, 2},
	{{1276, 0, 0, 0}, {313, 0, 0}, 1},
	{{1277, 1278, 1279, 0}, {313, 313, 313}, 3},
	{{1280, 1281, 313, 0}, {313, 313, 0}, 2},
	{{1285, 0, 0, 0}, {313, 0, 0}, 1},
	{{1287, 0, 0, 0}, {313, 0, 0}, 1},
	{{1290, 0, 0, 0}, {1146, 0, 0}, 1},
	{{1300, 1301, 0, 0}, {313, 313, 54}, 3},
	{{1272, 0, 0, 0}, {313, 0, 0}, 1}
};

// the state of the flight that the scene 83 does not use
struct Plane {
	int _flightSpeed = 8;
	int _leaderDown = 1;
	int _cloudLoopsLeft = 30;
	uint16 _leaderMovement = 54;
	uint16 _leaderEntryQueue = 1267;
	int _weaponsEnabled = 1;
	int _unused = -1;
	int _speechEvent = -1;
	int _speechStep = -1;
	int _leaderStepX = 0;
	int _leaderStepY = 0;
	int _fuelSnapshot = 0;
	int _cloudTargetVx = 0;
	int _cloudTargetVy = 0;
	int _fuelUseLimit = 0;
	int _musicBasePitch = 0;
	int _planeVx = 0;
	int _planeVy = 0;
	TimedCommand *_cloudTimer = nullptr;
	int _cloudVx = 0;
	int _cloudVy = 0;
	TimedCommand *_leaderTimer = nullptr;
	// the 8 pairs of the push back; the two values after it are the scroll of the scene
	int _recoilOffset[16] = {};
	int _mouseX = 0;
	int _mouseY = 0;
	bool _levelFinished = false;
	bool _atTop = false;
	int _atTopWait = 0;
	int _steerBias = 0;
	bool _atBottom = false;
	bool _chaseStarted = false;
	bool _crashed = false;
	bool _leaderStopped = false;
	bool _speechRunning = false;
	int _progressStage = 0;
	int _speechCountdown = 0;
	bool _speechLock = false;
	bool _canisterCloudActive = false;
	bool _canisterCloud = false;
	bool _leaderLanded = false;
	bool _boyLeft = false;
	bool _cloudHitOnce = false;
	bool _recoilActive = false;
	bool _leaderRecoil = false;
	int _recoilIndex = 0;
	int _leaderRecoilTicks = 0;
	int _steerKey = 0;
	int _loopKey = 0;
	int _frameCounter = 0;
};

Plane g_plane;

void handleMessage(Game &game, Message *message);

// the sounds of the third event and of the fifth one change while the game runs
uint16 &soundOfEvent(int event, int index) {
	return g_speech[event]._sounds[index];
}

// the push back table of the plane: the pair 8 is the scroll that follows the table in the data
int recoilValue(int index, int part) {
	if (index < 8)
		return g_plane._recoilOffset[2 * index + part];

	// crash guard: the table has eight pairs, the data after it is the scroll of the scene
	if (index == 8)
		return part ? flight()._scrollDy : flight()._scrollDx;

	return 0;
}

// the fuel in ticks (the tail of the 1008 and 1012 of the original)
int fuelTicks(Game &game) {
	StatusBar *bar = game._statusBar.get();

	if (!bar->_icons[0])
		return 0;

	return static_cast<uint16>(static_cast<uint16>(bar->_timers[0]) + static_cast<uint16>(bar->_icons[0]->_copyId) * static_cast<uint16>(bar->_ticks));
}

// Scene0009_startEngineSound (40A560): the loop of the engine starts with the scene
void startEngineSound(Game &game) {
	if (game._engineSound)
		return;

	SoundList *sounds = game._sound.list(game._scene->_sceneId);

	if (!sounds)
		return;

	game._engineSound = sounds->byId(1107);

	Sound *engine = game._engineSound;

	if (engine && !engine->buffer()) {
		engine->load();

		// crash guard: the sound has a buffer after it is loaded
		if (engine->buffer()) {
			engine->buffer()->play(SoundBuffer::kPlayLooping);
			g_plane._musicBasePitch = engine->buffer()->frequency();
		}
	}
}

// Scene0009_steerPlane (40A5F0): the plane flies at the angle (in degrees) the clouds pass it by
void steerPlane(Game &game, int angle) {
	Plane &plane = g_plane;
	AniObject *hero = game._hero;

	if (!hero->currMovement())
		return;

	if (game._engineSound && game._engineSound->buffer())
		game._engineSound->buffer()->setFrequency(plane._musicBasePitch + 150 * angle);

	int degrees = angle % 360;

	if (degrees < -35)
		degrees = -35;

	if (degrees > 35)
		degrees = 35;

	if (degrees >= 0)
		hero->_encodedRotation = degrees | 0x4000;
	else
		hero->_encodedRotation = (-degrees) | 0x8000;

	if (static_cast<uint16>(hero->currMovement()->_id) != kMovementLevel && !plane._loopKey) {
		Ani::setStaticsAt(hero, hero->pivotX(), hero->pivotY(), kMovementLevel, 0);
		Ani::update(hero);
		Ani::startAnimEx(hero, kMovementLevel, 0);
	}

	double speed;

	if (plane._atTop)
		speed = 4.0;
	else
		speed = degrees * static_cast<double>(0.09f) + static_cast<double>(2 * plane._flightSpeed);

	if (degrees > 0)
		speed = speed + static_cast<double>(degrees / 3);

	const double radians = degrees * kDegrees;
	const double cosine = cos(radians);
	const double sine = sin(radians);

	plane._planeVx = roundAway(speed * cosine);
	plane._planeVy = roundAway(speed * sine);
	plane._cloudTargetVx = g_ngi->_scrollSpeed - plane._planeVx;
	plane._cloudTargetVy = -plane._planeVy;

	if (!plane._levelFinished)
		plane._planeVx = g_ngi->_scrollSpeed;

	const double length = sqrt(static_cast<double>(plane._cloudVy * plane._cloudVy + plane._cloudVx * plane._cloudVx));

	plane._cloudVx = -roundAway(length * cosine);
	plane._cloudVy = -roundAway(sine * length);

	if (degrees && !plane._levelFinished) {
		if (degrees <= 0)
			plane._planeVy = roundAway(-2.0 - (degrees - 7.0) * -0.14285714285714285) - g_ngi->_scrollSpeed;
		else
			plane._planeVy = (degrees + 18) / 6;
	}

	Ani::setStepMove(hero, 0, 0, plane._planeVx, plane._planeVy);

	if (degrees <= 0)
		flight()._scrollDy = degrees >= 0 ? 0 : -10;
	else
		flight()._scrollDy = 10;
}

// Scene0009_getPlaneAngle (40AA50): the angle of the plane in degrees
int planeAngle(Game &game) {
	AniObject *hero = game._hero;
	Movement *movement = hero->currMovement();

	// crash guard: the plane is in a movement
	if (!movement)
		return 0;

	const uint16 rotation = static_cast<uint16>(hero->_encodedRotation);

	switch (static_cast<uint16>(movement->_id)) {
	case 47:
		return 36;

	case 54:
	case 131:
	case 132:
	case 154:
	case 156:
		if (rotation & 0x8000)
			return (-static_cast<int>(rotation)) ^ 0x8000;

		if (rotation & 0x4000)
			return rotation ^ 0x4000;

		return 0;

	case 57:
		return -36;

	default:
		return 0;
	}
}

// Scene0009_applySteerKey (40AB80)
void applySteerKey(Game &game) {
	if (!g_plane._steerKey)
		return;

	const int angle = planeAngle(game);

	steerPlane(game, g_plane._steerKey == 1 ? angle - 1 : angle + 1);
}

// Scene0009_hitTest30 (40ACE0): the cloud box at 30 percent meets the lower part of the plane
bool hitTest30(Game &game, AniObject *cloud, AniObject *hero) {
	Common::Point cloudSize = Ani::currentSize(cloud);

	cloudSize.x = roundAway(cloudSize.x * static_cast<double>(0.3f));
	cloudSize.y = roundAway(cloudSize.y * static_cast<double>(0.3f));

	Common::Rect cloudRect(cloud->pivotX(), cloud->pivotY(), cloudSize.x + cloud->pivotX(), cloudSize.y + cloud->pivotY());

	cloudRect.translate(cloudSize.x / -2, cloudSize.y / -2);

	const Common::Point heroSize = Ani::currentSize(hero);
	Common::Rect heroRect(hero->pivotX(), hero->pivotY(), heroSize.x + hero->pivotX(), heroSize.y + hero->pivotY());

	heroRect.translate(heroSize.x / -2, heroSize.y / -2);

	Movement *movement = game._hero->currMovement();

	if (movement && static_cast<uint16>(movement->_id) == kMovementLoop)
		heroRect.top += heroSize.y / 3;
	else
		heroRect.top += heroSize.y / 5;

	heroRect.bottom += heroSize.y / -4;

	return intersectRect(cloudRect, heroRect);
}

// Scene0009_spawnEnemy (40AEC0): the cloud blows up, a canister may fall out of it
void spawnEnemy(Game &game, AniObject *cloud) {
	Scene *scene = game._scene;
	MessageQueue *explosion = new MessageQueue(scene->queueById(105), 0, 1);
	AniObject *spark = new AniObject(scene->aniById(kExplosionId, 0));

	scene->enterAni(spark, true);
	Ani::setQueueObject(explosion, kExplosionId, spark->_copyId);

	Command *command = explosion->getCommandByIndex(0);

	command->_x = cloud->pivotX();
	command->_y = cloud->pivotY();
	explosion->next();

	Movement *movement = cloud->currMovement();
	bool canister;

	if (movement) {
		canister = static_cast<uint16>(movement->_id) == kMovementCanisterCloud;
	} else {
		// crash guard: a cloud that stands has a statics
		canister = cloud->currStatics() && static_cast<uint16>(cloud->currStatics()->_id) == kStaticsCanisterCloud;
	}

	if (!canister) {
		cloud->setPos(cloud->pivotX() - 1000, cloud->pivotY());
		return;
	}

	AniObject *pickup = scene->aniById(kCanisterId, 0);

	if (pickup->_flags & 4) {
		pickup = new AniObject(pickup);
		scene->enterAni(pickup, true);
	}

	MessageQueue *fall = new MessageQueue(scene->queueById(963), 0, 1);

	Ani::setQueueObject(fall, kCanisterId, pickup->_copyId);

	command = fall->getCommandByIndex(0);
	command->_x = cloud->pivotX();
	command->_y = cloud->pivotY();
	fall->getCommandByIndex(1)->_messageNum = kCanisterParam[game._difficulty];

	if (!pickup->_copyId)
		fall->removeCommand(4, true);

	fall->next();
	cloud->setPos(cloud->pivotX() - 1000, cloud->pivotY());
}

// Scene0009_pickupCollision (40B190): the canisters that fall are taken or drift with the clouds
void pickupCollision(Game &game) {
	Plane &plane = g_plane;

	if (plane._levelFinished || plane._crashed)
		return;

	for (int i = 0; i < 10; i++) {
		AniObject *canister = game._scene->aniById(kCanisterId, i);

		if (!canister || !(canister->_flags & 4))
			continue;

		if (Ani::pixelOverlap(canister, game._hero)) {
			Ani::queueMessageQueue(canister, nullptr);
			Ani::hide(canister);

			if (canister->_copyId)
				game._tempAnis.push_back(canister);

			game._statusBar->placeIcon(0);

			Message sound(0, 1502, 0, 0, 0, 1, 0, 0, 0);

			Game::globalHandler(game, &sound);
		} else {
			canister->setPos(plane._cloudVx + canister->pivotX(), canister->pivotY());
		}
	}
}

}

Flight &flight() {
	static Flight state;

	return state;
}

// Scene0009_spawnClouds (40EC80)
void spawnClouds(Game &game, int mode) {
	Plane &plane = g_plane;
	Flight &state = flight();
	Scene *scene = game._scene;
	Common::Rect &view = g_ngi->_sceneRect;
	int count;

	if (mode == 1) {
		plane._cloudLoopsLeft = 5 * kCloudsPerWave[game._difficulty];
		count = kCloudsPerWave[game._difficulty];
	} else {
		count = kCloudsLeft[game._difficulty];
	}

	int step = 0;
	int y = 30;

	for (int i = 0; i < count; i++) {
		AniObject *cloud = nullptr;

		if (mode == 1)
			cloud = scene->aniById(kCloudId, i + 1);

		if (!cloud) {
			cloud = new AniObject(scene->aniById(kCloudId, 0));
			scene->enterAni(cloud, true);
		}

		cloud->_z = 10;

		Ani::setStaticsAt(cloud, mode == 1 ? view.right + step : view.left - step, y, kMovementCloud, 0);
		Ani::update(cloud);
		Ani::startAnim(cloud, kMovementCloud, 0);

		for (int phase = randomNumber() % 4; phase > 0; phase--)
			Ani::update(cloud);

		state._clouds.push_back(cloud);
		step += 370;
		y += 200;
	}
}

namespace {

// Scene0009_toParachute (40EEA0): the flight is over, the boy falls
void toParachute(Game &game) {
	Plane &plane = g_plane;
	Flight &state = flight();
	Common::Rect &view = g_ngi->_sceneRect;
	AniObject *hero = game._hero;
	const int left = view.left;
	const int top = view.top;

	hero->setPos(hero->pivotX() - left, hero->pivotY() - top);

	Scene *flightScene = game._scene;
	AniObject *leader = flightScene->aniById(kLeaderId, 0);

	leader->setPos(leader->pivotX() - left, leader->pivotY() - top);
	Ani::setStepMove(leader, 0, 0, 0, 0);
	spawnClouds(game, 2);

	Scene *scene = game.sceneById(kFallScene);

	game._scene = scene;
	game.dropMenu();
	scene->reset();

	// crash guard: the scene has a picture
	if (!scene->_pictureObjects.empty())
		setObjectFlags(scene->_pictureObjects[0], true, true);

	if (!scene->aniById(hero->_id, 0)) {
		const int x = hero->pivotX();
		const int y = hero->pivotY();
		const float z = hero->_z;

		scene->enterAni(hero, true);
		Ani::setStaticsAt(hero, x, y, kMovementLevel, 0);
		Ani::startAnimEx(hero, kMovementLevel, 0);
		hero->_z = z;
	}

	if (!scene->aniById(leader->_id, 0)) {
		const int x = leader->pivotX();
		const int y = leader->pivotY();
		const float z = leader->_z;

		scene->enterAni(leader, true);
		Ani::setStaticsAt(leader, x, y, 1031, 0);
		leader->_z = z;
	}

	Ani::stopAnimPlain(leader);

	// crash guard: the leader has the movement
	if (leader->getMovement(1031))
		setPhaseDelays(leader->getMovement(1031), 0);

	Ani::startAnim(leader, 1031, 0);
	game.post(new Message(0, 1295, 0, 0, 0, 1, 0, 0, 0));

	plane._planeVy = -1;
	plane._planeVx = 0;
	Ani::setStepMove(hero, 0, 0, 0, -1);

	for (Common::List<AniObject *>::iterator it = state._clouds.begin(); it != state._clouds.end(); ++it) {
		AniObject *cloud = *it;

		cloud->setPos(cloud->pivotX() - left, cloud->pivotY() - top);

		if (!scene->aniById(cloud->_id, cloud->_copyId))
			scene->enterAni(cloud, true);
	}

	if (state._clouds.empty()) {
		AniObject *cloud = game.sceneById(9)->aniById(kCloudId, 0);

		cloud->setPos(cloud->pivotX() - left, cloud->pivotY() - top);

		if (!scene->aniById(cloud->_id, cloud->_copyId))
			scene->enterAni(cloud, true);
	}

	state._scrollDy = 0;
	g_ngi->_scrollSpeed = 2;

	AniObject *big = scene->aniById(kBigCloudId, 0);

	// crash guard: the scene has the big cloud
	if (big)
		Ani::setStaticsAt(big, view.left + 660, view.top + 740, kMovementBullet, 0);
}

// Scene0009_boyLeavesPlane (40F300)
void boyLeavesPlane(Game &game) {
	Plane &plane = g_plane;
	AniObject *hero = game._hero;

	steerPlane(game, 0);

	AniObject *boy = game._scene->aniById(kBoyId, 0);
	Scene *flightScene = game.sceneById(9);
	MessageQueue *queue = new MessageQueue(flightScene->queueById(129), 0, 0);
	Command *command = queue->getCommandByIndex(1);

	command->_x = hero->pivotX();
	command->_y = hero->pivotY() - 55;
	Ani::setQueueObject(queue, kBoyId, 0);

	// crash guard: the boy is in the scene
	if (boy)
		Ani::queueMessageQueue(boy, queue);

	Ani::queueMessageQueue(hero, new MessageQueue(flightScene->queueById(126), 0, 0));

	plane._planeVy = 0;
	flight()._scrollDy = 0;
	flight()._scrollDx = 0;
	Ani::setStepMove(hero, 0, 0, plane._planeVx, 0);

	AniObject *leader = game._scene->aniById(kLeaderId, 0);

	leader->setPos(g_ngi->_sceneRect.left + 400, leader->pivotY());
}

// the speech of the leader: the message of the sound, then the movement as long as the sound
void speak(Game &game, AniObject *leader) {
	Plane &plane = g_plane;

	if (!plane._leaderDown && plane._chaseStarted && !plane._crashed)
		return;

	if (--plane._speechCountdown <= 0) {
		if (plane._speechEvent > -1) {
			Speech &speech = g_speech[plane._speechEvent];

			game._groups->fadeOut(560);
			game.post(new Message(0, speech._sounds[plane._speechStep], 0, 0, 0, 1, 0, 0, 0));

			if (plane._speechStep < speech._count) {
				plane._leaderMovement = speech._movements[plane._speechStep];

				Sound *sound = game._sound.findSound(speech._sounds[plane._speechStep]);

				if (sound) {
					const double duration = static_cast<double>(sound->durationTicks());
					Movement *movement = leader->getMovement(plane._leaderMovement);
					const double length = movement ? static_cast<double>(movement->calcDuration()) : 1.0;
					const double rounding = duration / length < 0.0 ? -0.5 : 0.5;

					plane._speechCountdown = static_cast<int>(static_cast<int64>(duration / length + rounding)) / (leader->_queueReleaseMode + 1) + 1;
				} else {
					plane._speechCountdown = 0;
				}

				plane._speechStep++;
				Ani::startAnim(leader, plane._leaderMovement, 0);
				return;
			}

			if (plane._speechEvent == 7)
				game.post(new Message(0, 130, 0, 0, 3, 1, 0, 0, 0));

			plane._speechEvent = -1;
			plane._speechRunning = false;
		}

		plane._leaderMovement = 54;
	}

	Ani::startAnim(leader, plane._leaderMovement, 0);
}

// Scene0009_handleMessage (40B300), the message 1012 of the leader
void leaderMovementEnded(Game &game, Message *message, AniObject *leader) {
	Plane &plane = g_plane;
	const int movementId = message->_z;

	if (movementId > 253) {
		if (movementId <= 591) {
			if (movementId == 591) {
				if (plane._levelFinished && plane._leaderMovement == 591) {
					if (--plane._speechCountdown <= 0) {
						game.post(new Message(0, 1296, 0, 0, 0, 1, 0, 0, 0));
						Ani::startAnim(leader, 591, 0);
						plane._leaderMovement = 0;
					} else {
						Ani::startAnim(leader, 591, 0);
					}

					return;
				}

				Ani::startAnimEx(leader, 23, 0);
				return;
			}

			if (movementId == 259) {
				Ani::startAnimEx(leader, 23, 0);
				return;
			}
		} else {
			if (movementId == 998) {
				Ani::startAnimEx(leader, 116, 0);
				Ani::setStepMove(leader, 0, 0, 0, 0);
				game._hero->setPos(g_ngi->_sceneRect.left - 50, g_ngi->_sceneRect.top - 50);
				plane._atTop = false;
				plane._flightSpeed = 1;
				flight()._scrollDx = 0;
				steerPlane(game, 24);
				plane._planeVy += 4;

				const int stepX = 3 * plane._planeVx / 4;
				const int stepY = plane._planeVy / 2;

				steerPlane(game, 0);
				plane._planeVx = stepX;
				plane._planeVy = stepY;
				Ani::setStepMove(game._hero, 0, 0, stepX, stepY);
				game.post(new Message(0, 1304, 0, 0, 0, 1, 0, 0, 0));
				return;
			}

			if (movementId == 1031 && plane._leaderMovement != 1 && !plane._crashed) {
				Ani::startAnimEx(leader, 23, 0);

				if (plane._levelFinished) {
					Ani::stopAnimPlain(leader);
					Ani::startAnim(leader, 591, 0);
					plane._leaderMovement = 591;

					Sound *sound = game._sound.findSound(1295);

					if (sound) {
						const double duration = static_cast<double>(sound->durationTicks());
						Movement *movement = leader->getMovement(plane._leaderMovement);
						const double length = movement ? static_cast<double>(movement->calcDuration()) : 1.0;
						const double rounding = duration / length < 0.0 ? -0.5 : 0.5;

						plane._speechCountdown = static_cast<int>(static_cast<int64>(duration / length + rounding)) / (leader->_queueReleaseMode + 1) - 6;
					} else {
						plane._speechCountdown = 0;
					}
				}

				return;
			}
		}
	} else {
		if (movementId == 253) {
			Ani::startAnimEx(leader, 562, 0);
			return;
		}

		if (movementId == 1) {
			plane._leaderMovement = 1146;
			plane._speechEvent = 6;
			plane._speechStep = 0;

			if (soundOfEvent(6, 0) < 1294)
				soundOfEvent(6, 0)++;

			plane._speechRunning = true;
		}
	}

	speak(game, leader);
}

// Scene0009_handleMessage (40B300), the message 1012 of a cloud: the next movement and the stages
void cloudMovementEnded(Game &game, AniObject *cloud) {
	Plane &plane = g_plane;
	const int difficulty = game._difficulty;
	Common::Rect &view = g_ngi->_sceneRect;

	// crash guard: a cloud that ends a movement has a statics
	if (plane._canisterCloud && cloud->currStatics() && static_cast<uint16>(cloud->currStatics()->_id) == kStaticsCanisterCloud) {
		Ani::startAnim(cloud, kMovementCanisterCloud, 0);
		return;
	}

	Ani::startAnim(cloud, kStageCloud[plane._progressStage], 0);
	plane._cloudLoopsLeft--;

	if (!plane._levelFinished) {
		game._statusBar->setMarker(340 * (5 * kCloudsPerWave[difficulty] * (plane._progressStage + 1) - plane._cloudLoopsLeft)
			/ (50 * kCloudsPerWave[difficulty]) + 400, 0);
	}

	if (plane._cloudLoopsLeft > 0)
		return;

	plane._progressStage++;
	plane._cloudLoopsLeft = 5 * kCloudsPerWave[difficulty];

	const int fuel = fuelTicks(game);

	if (plane._progressStage == 10) {
		plane._progressStage = 9;

		if (!plane._levelFinished) {
			plane._levelFinished = true;
			steerPlane(game, 0);
			plane._weaponsEnabled = 0;

			AniObject *leader = game._scene->aniById(kLeaderId, 0);

			// crash guard: the leader is in the scene
			if (leader) {
				Ani::stopAnimPlain(leader);
				leader->_queueReleaseMode = 1;
				Ani::startAnimEx(leader, 23, 0);
				Ani::setStepMove(leader, 0, 0, 0, 0);
			}

			g_ngi->_scrollSpeed = 2;
			plane._leaderRecoil = false;
			plane._recoilActive = false;
			plane._planeVx = 0;
			plane._planeVy = 0;
			Ani::setStepMove(game._hero, 0, 0, 0, 0);
		}

		plane._fuelSnapshot = fuel;
		return;
	}

	AniObject *leader = game._scene->aniById(kLeaderId, 0);

	// crash guard: the leader is in the scene
	if (leader && leader->pivotX() < view.right && leader->pivotY() > view.top && leader->pivotY() < view.bottom
			&& !plane._crashed && !plane._levelFinished) {
		switch (plane._progressStage) {
		case 2:
			plane._speechStep = 0;
			plane._speechEvent = 0;
			plane._speechRunning = true;
			plane._fuelSnapshot = fuel;
			return;

		case 1:
			plane._speechEvent = 8;
			plane._speechStep = 0;
			plane._speechRunning = true;
			break;

		case 5:
			plane._speechEvent = 1;
			plane._speechStep = 0;
			plane._speechRunning = true;
			break;

		case 6:
			plane._speechEvent = 2;
			plane._speechStep = 0;
			plane._speechRunning = true;
			break;

		default:
			if (plane._progressStage > 0) {
				if (fuel - plane._fuelSnapshot <= plane._fuelUseLimit) {
					plane._speechEvent = 5;
					soundOfEvent(5, 0) = randomNumber() % 3 + 1287;
				} else {
					plane._speechEvent = 4;
				}

				plane._speechStep = 0;
				plane._speechRunning = true;
			}

			break;
		}
	}

	plane._fuelSnapshot = fuel;
}

// Scene0009_handleMessage (40B300), the message 2000 of the player: a shot
void shoot(Game &game) {
	Plane &plane = g_plane;
	AniObject *bullet = game._scene->aniById(kBulletId, 0);

	if (!bullet || (bullet->_flags & 4) || plane._levelFinished || plane._crashed || !plane._chaseStarted)
		return;

	AniObject *hero = game._hero;
	const int x = hero->pivotX();
	const int y = hero->pivotY();
	int angle = 0;

	// crash guard: the plane is in a movement
	if (!hero->currMovement())
		return;

	switch (static_cast<int16>(hero->currMovement()->_id)) {
	case 47:
		angle = 36;
		break;

	case 54:
	case 131:
	case 132:
	case 154:
	case 156:
		if (hero->_encodedRotation & 0x8000)
			angle = (-static_cast<int>(static_cast<uint16>(hero->_encodedRotation))) ^ 0x8000;
		else if (hero->_encodedRotation & 0x4000)
			angle = static_cast<uint16>(hero->_encodedRotation) ^ 0x4000;
		else
			angle = 0;

		break;

	case 57:
		angle = -36;
		break;

	default:
		break;
	}

	const double radians = angle * kDegrees;
	const double cosine = cos(radians);
	const double sine = sin(radians);

	Ani::setStaticsAt(bullet, static_cast<int>(static_cast<int64>(x - cosine * -80.0)), static_cast<int>(static_cast<int64>(y - sine * -80.0)), kMovementBullet, 0);
	Ani::update(bullet);
	game.post(new Message(0, 1514, 0, 0, 0, 1, 0, 0, 0));
	Ani::startAnimEx(bullet, kMovementBullet, 0);
	Ani::setStepMove(bullet, 0, 0, static_cast<int>(static_cast<int64>(cosine * 30.0)), static_cast<int>(static_cast<int64>(sine * 30.0)));

	if (angle >= 0)
		bullet->_encodedRotation = static_cast<int16>(angle | 0x4000);
	else
		bullet->_encodedRotation = static_cast<int16>((-angle) | 0x8000);

	game._statusBar->stepIcon(1, 0);
}

// Scene0009_handleMessage (40B300), the message 130 with 3: the flight starts over
void restart(Game &game) {
	Plane &plane = g_plane;
	Scene *scene = game._scene;
	AniObject *hero = game._hero;

	game.fadePalette(0, 256, -1, false);
	plane._mouseX = 0;
	game._engineSound = nullptr;
	plane._frameCounter = 0;
	plane._leaderDown = 0;
	plane._atTop = false;
	plane._canisterCloudActive = false;
	plane._canisterCloud = false;
	plane._levelFinished = false;
	plane._speechRunning = false;
	plane._loopKey = 0;
	plane._leaderLanded = false;
	plane._speechLock = false;
	plane._boyLeft = false;
	plane._progressStage = 0;
	plane._cloudHitOnce = false;
	plane._weaponsEnabled = 1;
	plane._unused = -1;
	plane._recoilActive = false;
	plane._leaderRecoil = false;
	plane._recoilIndex = 0;
	plane._leaderRecoilTicks = 0;
	plane._mouseY = 0;
	plane._chaseStarted = false;
	plane._crashed = false;
	plane._leaderStopped = false;
	soundOfEvent(6, 0) = 1290;
	plane._speechEvent = -1;
	plane._speechStep = -1;
	plane._steerBias = 0;
	plane._atTopWait = 0;
	plane._atBottom = false;
	plane._steerKey = 0;
	plane._speechCountdown = 0;
	plane._leaderEntryQueue = 1084;

	game.dropMenu();
	scene->reset();

	MessageQueue *queue = new MessageQueue(game._startQueue, 0, 0);

	queue->next();
	scene->update(0);
	scene->update(0);

	plane._planeVx = g_ngi->_scrollSpeed;
	plane._planeVy = 0;
	plane._cloudVy = 0;
	plane._cloudTargetVy = 0;
	plane._cloudVx = g_ngi->_scrollSpeed - 2 * plane._flightSpeed;
	plane._cloudTargetVx = g_ngi->_scrollSpeed - 2 * plane._flightSpeed;
	flight()._clouds.clear();

	Ani::startAnimEx(hero, kMovementLevel, 0);
	Ani::setStepMove(hero, 0, 0, plane._planeVx, plane._planeVy);
	steerPlane(game, -12);
	flight()._scrollDy = 0;

	AniObject *leader = scene->aniById(kLeaderId, 0);

	// crash guard: the leader is in the scene
	if (leader) {
		Ani::startAnim(leader, kMovementLevel, 0);
		Ani::setStepMove(leader, 0, 0, plane._planeVx, plane._planeVy);
	}

	plane._leaderStepY = plane._planeVy;
	plane._leaderStepX = plane._planeVx;
	plane._cloudTimer->startAt(-1);

	for (int i = 0; i < kFuelIcons[game._difficulty]; i++)
		game._statusBar->placeIcon(0);

	game._statusBar->setMarker(400, 0);
	game.drawStatusBar(false);
	plane._cloudTimer->start();
	game.setScenePalette(true, true);
}

// Scene0009_handleMessage (40B300), the message 130 with 0: the boy is on his way down
void enterFall(Game &game) {
	Scene *scene = game._scene;
	MessageQueue *queue = scene->queueById(121);
	AniObject *boy = scene->aniById(kBoyId, 0);

	// crash guard: the scene has the queue and the boy
	if (queue && boy) {
		Command *command = queue->getCommandByIndex(0);

		command->_x = boy->pivotX();
		command->_y = boy->pivotY();
	}

	SoundList *sounds = game._sound.list(scene->_sceneId);

	if (sounds)
		game._sound._lists.push_back(sounds);

	initFall(game);

	AniObject *leader = scene->aniById(kLeaderId, 0);

	// crash guard: the scene has the leader
	if (leader) {
		leader->_queueReleaseMode = 0;
		Ani::setStepMove(leader, 0, 0, 0, 0);
	}
}

// the bird of the flight after the plane: the bullet hits the leader or a cloud
bool bulletHits(AniObject *bullet, AniObject *other) {
	return bullet && bullet->currMovement() && other->currMovement() && Ani::pixelOverlap(bullet, other);
}

// Scene0009_handleMessage (40B300), 1008: the push back of the plane and the planes in view
void keepPlanesInView(Game &game) {
	Plane &plane = g_plane;
	Common::Rect &view = g_ngi->_sceneRect;
	AniObject *hero = game._hero;

	if (!plane._recoilActive) {
		if (!plane._levelFinished) {
			if (hero->pivotX() < view.left + 300)
				hero->setPos(hero->pivotX() + g_ngi->_scrollSpeed, hero->pivotY());

			AniObject *leader = game._scene->aniById(kLeaderId, 0);

			// crash guard: the leader is in the scene
			if (leader && leader->pivotX() > view.left + 600 && !plane._leaderRecoil)
				leader->setPos(leader->pivotX() - g_ngi->_scrollSpeed, leader->pivotY());
		}

		return;
	}

	hero->setPos(hero->pivotX() - recoilValue(plane._recoilIndex, 0), hero->pivotY() - recoilValue(plane._recoilIndex, 1));

	if (plane._cloudVx < 0)
		plane._cloudVx += 3;

	if (plane._planeVy > 0 && plane._cloudVy < -2)
		plane._cloudVy += 3;
	else if (plane._planeVy < 0 && plane._cloudVy > 2)
		plane._cloudVy -= 3;

	plane._recoilIndex++;
}

// the push back after a cloud hit: the distance to the border of the view and the step table
void startRecoil(Game &game) {
	Plane &plane = g_plane;
	Common::Rect &view = g_ngi->_sceneRect;
	AniObject *hero = game._hero;

	plane._recoilActive = true;
	plane._leaderRecoil = true;

	int angle = planeAngle(game);

	if (angle == 36)
		angle = 60;
	else if (angle == -36)
		angle = -60;

	const double tangent = tan(angle * kDegrees);
	double distance;

	if (plane._planeVy >= 0) {
		const int x = hero->pivotX();

		if (plane._planeVy <= 0) {
			distance = x - view.left;
		} else {
			const int dy = hero->pivotY() - view.top;

			if (dy / tangent <= static_cast<double>(x - view.left))
				distance = dy / tangent;
			else
				distance = x - view.left;
		}
	} else {
		const int dy = hero->pivotY() - view.bottom;
		const int x = hero->pivotX();

		if (dy / tangent <= static_cast<double>(x - view.left))
			distance = dy / tangent;
		else
			distance = x - view.left;
	}

	if (distance <= 150.0) {
		if (distance < 0.0)
			distance = -distance;
	} else {
		distance = 150.0;
	}

	for (int i = 0; i < 8; i++)
		plane._recoilOffset[2 * i] = static_cast<int>(static_cast<int64>(kRecoilShare[i] * distance));

	for (int i = 0; i < 8; i++) {
		const double value = plane._recoilOffset[2 * i] * tangent;

		plane._recoilOffset[2 * i + 1] = roundAway(value);
	}
}

// Scene0009_handleMessage (40B300), the message 1008: the shots, the clouds and the push back
void collisions(Game &game) {
	Plane &plane = g_plane;
	Flight &state = flight();
	AniObject *hero = game._hero;
	Scene *scene = game._scene;
	AniObject *bullet = scene->aniById(kBulletId, 0);

	pickupCollision(game);

	AniObject *leader = scene->aniById(kLeaderId, 0);

	// crash guard: the leader is in the scene
	if (leader && bulletHits(bullet, leader)) {
		Ani::stopAnimPlain(bullet);
		Ani::hide(bullet);
		Ani::gotoMovementEnd(leader);
		plane._leaderMovement = 1;
		plane._leaderDown = 1;
		Ani::queueMessageQueue(leader, nullptr);
		plane._speechCountdown = 2;
	}

	for (Common::List<AniObject *>::iterator it = state._clouds.begin(); it != state._clouds.end(); ++it) {
		AniObject *cloud = *it;

		if (!cloud->currMovement())
			continue;

		if (bulletHits(bullet, cloud)) {
			Ani::stopAnimPlain(bullet);
			Ani::hide(bullet);
			spawnEnemy(game, cloud);
		} else if (hitTest30(game, cloud, hero)) {
			if (!game._statusBar->stepIcon(kIconsPerHit[game._difficulty], 0)) {
				startRecoil(game);
				spawnEnemy(game, cloud);
				plane._recoilIndex = 0;
				plane._leaderRecoilTicks = 0;
				plane._leaderStepX = 5 * g_ngi->_scrollSpeed;

				// crash guard: the leader is in the scene
				if (leader)
					Ani::setStepMove(leader, 0, 0, plane._leaderStepX, plane._leaderStepY);

				plane._cloudHitOnce = true;
				break;
			}

			// the tank is empty: the view and the steering go on without the end of the push back
			return;
		}
	}

	if (plane._recoilActive) {
		if (plane._recoilIndex >= 8) {
			plane._planeVx = g_ngi->_scrollSpeed;
			Ani::setStepMove(hero, 0, 0, g_ngi->_scrollSpeed, plane._planeVy);
			plane._recoilActive = false;
		}
	} else if (plane._leaderRecoil && plane._leaderRecoilTicks > 12) {
		plane._leaderRecoil = false;
		plane._leaderStepX = g_ngi->_scrollSpeed;

		// crash guard: the leader is in the scene
		if (leader)
			Ani::setStepMove(leader, 0, 0, plane._leaderStepX, plane._leaderStepY);
	}
}

// Scene0009_handleMessage (40B300), 1008: the view follows the plane, the plane steers itself
void followPlane(Game &game) {
	Plane &plane = g_plane;
	Common::Rect &view = g_ngi->_sceneRect;
	AniObject *hero = game._hero;
	const int angle = planeAngle(game);

	if (angle <= 0 || hero->pivotY() <= view.top + 150) {
		if (hero->pivotY() < view.bottom - 110) {
			if (angle < -15)
				view.translate(0, -2);
			else if (angle < 0)
				view.translate(0, -1);
		}
	} else if (angle <= 15) {
		view.translate(0, 2);
	} else {
		view.translate(0, 4);
	}

	if (plane._atTop) {
		if (plane._atTopWait) {
			plane._atTopWait--;
			return;
		}

		plane._atTopWait = 1;
	}

	int want;

	if (plane._atBottom && angle <= -6) {
		want = 0;
		plane._atBottom = false;
		plane._steerBias = 0;
	} else {
		want = plane._steerBias;
	}

	if (hero->pivotY() >= 110) {
		if (hero->pivotY() > 650 && angle > 0) {
			want = -1;
			plane._atBottom = true;
			plane._steerBias = -1;
		}
	} else {
		want = 1;
		plane._atTop = true;
		plane._steerBias = 1;
	}

	if (want > 0) {
		steerPlane(game, angle + 1);
	} else if (want < 0) {
		int next;

		if (angle <= 0) {
			next = angle - 1;
		} else {
			double share = (static_cast<double>(ABS(plane._cloudVx)) + static_cast<double>(ABS(plane._cloudVy))
				+ static_cast<double>(ABS(plane._planeVy)) - 17.0) * 0.125;

			if (share < 1.0)
				share = 1.0;

			if (share > 4.0)
				share = 4.0;

			if (share <= static_cast<double>(angle))
				next = static_cast<int>(static_cast<int64>(angle - share));
			else
				next = 0;
		}

		steerPlane(game, next);
	}

	if (angle > 0)
		plane._atTop = false;
}

// Scene0009_handleMessage (40B300), the message 1008: the plane stays in the view
void limitPlane(Game &game) {
	Plane &plane = g_plane;
	Common::Rect &view = g_ngi->_sceneRect;
	AniObject *hero = game._hero;
	const int x = hero->pivotX();
	int y = hero->pivotY();
	int fixedX = x;

	if (plane._leaderRecoil || plane._crashed || !plane._chaseStarted || y <= view.bottom - 50) {
		if (!plane._levelFinished && !plane._leaderRecoil) {
			const int limit = view.top + 100;

			if (y < limit) {
				y += 6;

				if (y >= limit)
					y = limit;

				hero->setPos(x, y);
			}
		}
	} else {
		y -= 8;

		if (y <= view.bottom - 50)
			y = view.bottom - 50;

		hero->setPos(x, y);
	}

	if (fixedX < view.left - 20 && !plane._levelFinished) {
		fixedX = view.left - 20;
		hero->setPos(fixedX, y);
	}

	if (y <= view.bottom || plane._crashed || !plane._chaseStarted) {
		if (y < view.top && !plane._levelFinished)
			hero->setPos(fixedX, view.top);
	} else {
		hero->setPos(fixedX, view.bottom);
	}
}

// Scene0009_handleMessage (40B300), 1008: the clouds move with the parallax, leave and return
void moveClouds(Game &game) {
	Plane &plane = g_plane;
	Flight &state = flight();
	Common::Rect &view = g_ngi->_sceneRect;
	AniObject *hero = game._hero;
	float factor = 0.5f;

	for (Common::List<AniObject *>::iterator it = state._clouds.begin(); it != state._clouds.end(); ++it) {
		AniObject *cloud = *it;
		const double scaled = static_cast<double>(plane._cloudVx) * factor;

		cloud->setPos(roundAway(scaled) + cloud->pivotX(), plane._cloudVy + cloud->pivotY());
		factor = static_cast<float>(factor + 0.25);

		if (!((cloud->pivotX() < view.left - 100 || cloud->pivotY() < view.top - 100 || cloud->pivotY() > view.bottom + 100)
				&& !plane._levelFinished && !plane._crashed))
			continue;

		int stepX = plane._planeVx - plane._cloudVx;
		int stepY = plane._planeVy - plane._cloudVy;
		const int spanX = view.right - hero->pivotX() + 100;
		const int spanY = stepY <= 0 ? view.top - hero->pivotY() - 100 : view.bottom - hero->pivotY() + 100;
		int times;

		if (stepY) {
			if (stepX) {
				const int byX = spanX / stepX;
				const int byY = spanY / stepY;

				times = byX < byY ? byX + 1 : byY + 1;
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

		int newX = hero->pivotX() + stepX;
		int newY = hero->pivotY() + stepY;

		if (newX < view.left + 300)
			newX = view.left + 300;

		for (Common::List<AniObject *>::iterator other = state._clouds.begin(); other != state._clouds.end(); ++other) {
			AniObject *neighbour = *other;

			if (neighbour == cloud)
				continue;

			const int otherY = neighbour->pivotY();

			if (ABS(otherY - newY) + ABS(neighbour->pivotX() - newX) < 200) {
				if (newX <= view.right)
					newX += 150;
				else if (otherY >= 240)
					newY = otherY - 240;
				else
					newY = otherY + 240;
			}
		}

		cloud->setPos(newX, newY);

		if (randomNumber() % 3 || plane._canisterCloudActive || plane._levelFinished) {
			// crash guard: the cloud is in a movement
			if (cloud->currMovement() && static_cast<uint16>(cloud->currMovement()->_id) == kMovementCanisterCloud) {
				plane._canisterCloud = false;
				Ani::stopAnim(cloud);
				plane._canisterCloudActive = false;
			}
		} else {
			plane._canisterCloudActive = true;
			plane._canisterCloud = true;
			Ani::startAnim(cloud, kMovementCanisterCloud, 0);
		}
	}
}

// Scene0009_handleMessage (40B300), the message 1008: the speed of the clouds goes to its goal
void easeClouds(Game &game) {
	Plane &plane = g_plane;

	if (!((!plane._leaderRecoil && !(plane._frameCounter % 3)) || !(plane._frameCounter % 6)))
		return;

	int vx = plane._cloudVx;
	int vy = plane._cloudVy;

	if ((plane._cloudVx != plane._cloudTargetVx || plane._cloudVy != plane._cloudTargetVy) && !plane._recoilActive) {
		if (plane._cloudVx > plane._cloudTargetVx) {
			vx = plane._cloudVx - 1;
			plane._cloudVx = vx;
		} else if (plane._cloudVx < plane._cloudTargetVx) {
			vx = plane._cloudVx + 1;
			plane._cloudVx = vx;
		}

		if (plane._cloudVy > plane._cloudTargetVy) {
			vy = plane._cloudVy - 1;
			plane._cloudVy = vy;
		} else if (plane._cloudVy < plane._cloudTargetVy) {
			vy = plane._cloudVy + 1;
			plane._cloudVy = vy;
		}

		if (plane._planeVy < 0) {
			const double value = -1.0 - sqrt(static_cast<double>(vy * vy + vx * vx)) * static_cast<double>(0.05f);

			plane._planeVy = roundAway(value);

			if (g_ngi->_sceneRect.top > 0)
				plane._planeVy -= g_ngi->_scrollSpeed;

			Ani::setStepMove(game._hero, 0, 0, plane._planeVx, plane._planeVy);
		}
	}
}

// Scene0009_handleMessage (40B300), 1008: the leader and the big cloud, or the end of the flight
void landing(Game &game) {
	Plane &plane = g_plane;
	Common::Rect &view = g_ngi->_sceneRect;
	AniObject *hero = game._hero;
	AniObject *big = game._scene->aniById(kBigCloudId, 0);
	AniObject *leader = game._scene->aniById(kLeaderId, 0);

	// crash guard: the leader is in the scene
	if (!leader)
		return;

	if (big) {
		if (plane._leaderLanded) {
			if (big->_flags & 4) {
				big->setPos(big->pivotX(), big->pivotY() - 1);
				leader->setPos(leader->pivotX(), leader->pivotY() + (plane._leaderStopped ? 2 : 4));

				if (big->pivotY() - leader->pivotY() < 150 && !plane._leaderStopped) {
					game.post(new Message(0, 1297, 0, 0, 0, 1, 0, 0, 0));
					plane._leaderStopped = true;
					Ani::stopAnimPlain(leader);
					Ani::startAnim(leader, 591, 0);
				}
			}

			const int16 flags = big->_flags;

			if (flags & 4) {
				if ((flags & 1) || big->pivotY() - leader->pivotY() >= 100) {
					if ((flags & 4) && (flags & 1)) {
						Movement *movement = leader->currMovement();

						if (movement && static_cast<uint16>(movement->_id) != 998 && Ani::pixelOverlap(big, leader)) {
							Ani::stopAnimPlain(leader);
							Ani::stopAnimPlain(leader);
							Ani::startAnim(leader, 998, 0);
						}
					}
				} else {
					Ani::startAnim(big, kMovementBullet, 0);
				}
			}

			if (hero->pivotX() > view.left + 390 && !plane._boyLeft) {
				plane._boyLeft = true;
				boyLeavesPlane(game);
			}
		} else {
			leader->setPos(leader->pivotX() - 3, leader->pivotY() + 2);

			if (leader->pivotY() >= view.bottom - 70) {
				plane._leaderLanded = true;
				flight()._scrollDx = 40;
				flight()._scrollDy = 40;
			}
		}

		return;
	}

	if (!plane._levelFinished)
		return;

	const int step = g_ngi->_scrollSpeed;
	bool arrived = true;

	if (leader->pivotY() > view.top + 2 * step + 240) {
		leader->setPos(leader->pivotX(), leader->pivotY() - step);
		arrived = false;
	} else if (leader->pivotY() < view.top + 2 * (120 - step)) {
		leader->setPos(leader->pivotX(), leader->pivotY() + step);
		arrived = false;
	}

	const int stepNow = g_ngi->_scrollSpeed;

	if (leader->pivotX() > view.left + 2 * stepNow + 660) {
		leader->setPos(leader->pivotX() - stepNow, leader->pivotY());
		arrived = false;
	} else if (leader->pivotX() >= view.left + 2 * (330 - stepNow)) {
		leader->setPos(leader->pivotX() + stepNow, leader->pivotY());
	} else {
		leader->setPos(leader->pivotX() + 2 * stepNow, leader->pivotY());
		arrived = false;
	}

	if (view.top > 50) {
		view.translate(0, -g_ngi->_scrollSpeed);
		hero->setPos(hero->pivotX(), hero->pivotY() - g_ngi->_scrollSpeed);
		leader->setPos(leader->pivotX(), leader->pivotY() - g_ngi->_scrollSpeed);
		arrived = false;
	}

	if (hero->pivotX() > view.left + 2 * g_ngi->_scrollSpeed + 300) {
		hero->setPos(hero->pivotX() - g_ngi->_scrollSpeed, hero->pivotY());
		arrived = false;
	} else if (hero->pivotX() >= view.left + 2 * (150 - g_ngi->_scrollSpeed)) {
		hero->setPos(hero->pivotX() + g_ngi->_scrollSpeed, hero->pivotY());
	} else {
		hero->setPos(hero->pivotX() + 2 * g_ngi->_scrollSpeed, hero->pivotY());
		arrived = false;
	}

	if (hero->pivotY() > view.top + 2 * g_ngi->_scrollSpeed + 240) {
		hero->setPos(hero->pivotX(), hero->pivotY() - g_ngi->_scrollSpeed);
		arrived = false;
	} else if (hero->pivotY() < view.top + 2 * (120 - g_ngi->_scrollSpeed)) {
		hero->setPos(hero->pivotX(), hero->pivotY() + g_ngi->_scrollSpeed);
		arrived = false;
	}

	if (arrived)
		toParachute(game);
}

// Scene0009_handleMessage (40B300), end of 1008 and 2001: the fall of the scene 83
void followFall(Game &game) {
	Plane &plane = g_plane;
	AniObject *hero = game._hero;

	if (game._scene->_sceneId != kFallScene)
		return;

	AniObject *leader = game._scene->aniById(kLeaderId, 0);
	AniObject *big = game._scene->aniById(kBigCloudId, 0);

	// crash guard: the scene has the leader and the big cloud
	if (flight()._scrollDx > 0) {
		if (leader)
			leader->setPos(leader->pivotX() + g_ngi->_scrollSpeed, leader->pivotY());

		if (big)
			big->setPos(big->pivotX() + g_ngi->_scrollSpeed, big->pivotY());

		hero->setPos(hero->pivotX() + g_ngi->_scrollSpeed, hero->pivotY());
	}

	leader = game._scene->aniById(kLeaderId, 0);

	if (!leader)
		return;

	if (plane._flightSpeed == 1) {
		leader->setPos(leader->pivotX(), leader->pivotY() + 1);
	} else if (leader->currMovement() && static_cast<uint16>(leader->currMovement()->_id) == 998) {
		leader->setPos(leader->pivotX(), leader->pivotY() + 4);
	}
}

// Scene0009_handleMessage (40B300), the message 1008
void tick(Game &game) {
	Plane &plane = g_plane;
	Common::Rect &view = g_ngi->_sceneRect;
	Scene *scene = game._scene;
	AniObject *hero = game._hero;

	startEngineSound(game);
	game.clearTempList();

	if (!plane._levelFinished && !plane._crashed) {
		AniObject *bullet = scene->aniById(kBulletId, 0);

		if (bullet && (bullet->_flags & 4)) {
			const int scrollY = static_cast<int>(scene->_y);

			if (scrollY > 0)
				bullet->setPos(bullet->pivotX(), bullet->pivotY() + g_ngi->_scrollSpeed);
			else if (scrollY < 0)
				bullet->setPos(bullet->pivotX(), bullet->pivotY() - g_ngi->_scrollSpeed);

			if (bullet->pivotX() > view.right + 20 || bullet->pivotY() > view.bottom + 20 || bullet->pivotY() < view.top - 20) {
				Ani::hide(bullet);
				Ani::stopAnimPlain(bullet);
			}
		}

		game._statusBar->tick(0);
	}

	if (!plane._chaseStarted && hero->pivotY() - view.top < 380) {
		plane._chaseStarted = true;

		MessageQueue *entry = new MessageQueue(scene->queueById(plane._leaderEntryQueue), 0, 0);
		AniObject *leader = scene->aniById(kLeaderId, 0);

		// crash guard: the leader is in the scene
		if (leader)
			Ani::queueMessageQueue(leader, entry);
	}

	keepPlanesInView(game);

	if (plane._leaderRecoil)
		plane._leaderRecoilTicks++;

	scene->_x = flight()._scrollDx;
	scene->_y = flight()._scrollDy;

	if (!plane._levelFinished && !plane._crashed) {
		if (plane._weaponsEnabled && !(hero->pivotX() < view.left && !plane._recoilActive))
			collisions(game);

		followPlane(game);
	}

	if (!plane._levelFinished)
		applySteerKey(game);

	limitPlane(game);
	moveClouds(game);
	easeClouds(game);
	landing(game);

	if (plane._crashed) {
		if (hero->pivotY() > view.bottom && plane._speechEvent != 7) {
			AniObject *leader = scene->aniById(kLeaderId, 0);

			// crash guard: the leader is in the scene
			if (leader)
				Ani::startAnim(leader, 1031, 0);

			plane._speechEvent = 7;
			plane._speechRunning = true;
			plane._speechStep = 0;
			plane._speechLock = true;
		}
	}

	if (fuelTicks(game) <= kFuelTicks[game._difficulty] && !plane._speechLock && !plane._crashed) {
		AniObject *leader = scene->aniById(kLeaderId, 0);

		// crash guard: the leader is in the scene
		if (leader && leader->pivotX() < view.right && leader->pivotY() > view.top && leader->pivotY() < view.bottom) {
			plane._speechRunning = true;
			plane._speechEvent = 3;
			plane._speechStep = 0;
			soundOfEvent(3, 1) = randomNumber() % 4 + 1281;
			plane._speechLock = true;
		}
	}

	plane._frameCounter++;
	followFall(game);
}

// Scene0009_handleMessage (40B300), the message 2102 of the leader: a new step of the leader
void leaderStep(Game &game, Message *message) {
	Plane &plane = g_plane;
	Common::Rect &view = g_ngi->_sceneRect;
	AniObject *leader = game._scene->aniById(message->_parentId & 0xFFFF, message->_param);

	// crash guard: the leader is in the scene
	if (!leader || plane._levelFinished)
		return;

	int sign;

	if (leader->pivotY() >= 100) {
		if (leader->pivotY() <= 500)
			sign = (randomNumber() & 1) ? 1 : -1;
		else
			sign = -1;
	} else {
		sign = 1;
	}

	int step;

	if (plane._speechRunning)
		step = leader->pivotY() <= view.top + 240 ? 4 : -4;
	else
		step = sign * (randomNumber() % 8);

	plane._leaderStepY = step;
	Ani::setStepMove(leader, 0, 0, plane._leaderStepX, step);
}

// Scene0009_handleMessage (40B300)
void handleMessage(Game &game, Message *message) {
	Game::globalHandler(game, message);

	Plane &plane = g_plane;
	AniObject *hero = game._hero;

	switch (message->_cmd) {
	case 130:
		if (message->_z == 0) {
			enterFall(game);
		} else if (message->_z == 2) {
			plane._leaderDown = 0;
			plane._speechLock = true;
			plane._weaponsEnabled = 0;
			plane._recoilActive = false;
			plane._leaderRecoil = false;
			plane._crashed = true;
			plane._steerKey = -1;
			game.post(new Message(0, 1299, 0, 0, 0, 1, 0, 0, 0));
		} else if (message->_z == 3) {
			restart(game);
		}

		break;

	case 158:
		plane._loopKey = message->_z;

		if (plane._loopKey && hero->currMovement()) {
			const int movementId = static_cast<uint16>(hero->currMovement()->_id);

			if (movementId == kMovementClimb)
				steerPlane(game, 33);
			else if (movementId == kMovementDive)
				steerPlane(game, -33);
		} else if (!plane._loopKey) {
			Ani::startAnimEx(hero, kMovementLevel, 0);
		}

		break;

	case 285:
		plane._flightSpeed = 2;
		break;

	case 1001:
		// Hook_returnZero (45B630) is the test of a hook that never takes the click
		game.post(new Message(0, 2000, 0, 0, 0, 1, 0, 0, 0));
		break;

	case 1002:
		if (plane._planeVy <= 0)
			Ani::setStepMove(hero, 0, 0, plane._planeVx, plane._planeVy - 3);

		break;

	case 1003:
		if (plane._planeVy >= 0)
			Ani::setStepMove(hero, 0, 0, plane._planeVx, plane._planeVy + 3);

		break;

	case 1004:
		plane._steerKey = 1;
		break;

	case 1005:
		plane._steerKey = -1;
		break;

	case 1006:
		if (plane._chaseStarted) {
			if (message->_y < plane._mouseY)
				plane._steerBias = -1;
			else if (message->_y > plane._mouseY)
				plane._steerBias = 1;

			plane._mouseX = message->_x;
			plane._mouseY = message->_y;
		}

		break;

	case 1008:
		tick(game);
		break;

	case 1011: {
		const int id = message->_parentId & 0xFFFF;

		if (id == kLeaderId) {
			if (message->_z == 1) {
				game._groups->fadeOut(560);
				game.post(new Message(0, 1290, 0, 0, 0, 1, 0, 0, 0));
			}
		} else if (id == kBigCloudId && message->_z == kMovementBullet) {
			game.post(new Message(0, 1298, 0, 0, 0, 1, 0, 0, 0));
		}

		break;
	}

	case 1012: {
		AniObject *ani = game._scene->aniById(message->_parentId & 0xFFFF, message->_param);

		// crash guard: the object is in the scene
		if (!ani)
			break;

		const int id = message->_parentId & 0xFFFF;

		if (id == kCloudId)
			cloudMovementEnded(game, ani);
		else if (id == kLeaderId)
			leaderMovementEnded(game, message, ani);
		else if (id == kBigCloudId)
			Ani::hide(ani);

		break;
	}

	case 2000:
		if (message->_parentId & 0xFFFF) {
			if ((message->_parentId & 0xFFFF) == kLeaderId && !plane._levelFinished) {
				plane._leaderMovement = 313;
				plane._speechCountdown = 3;
			}
		} else {
			shoot(game);
		}

		break;

	case 2001:
		followFall(game);
		break;

	case 2021:
		if (message->_param) {
			AniObject *ani = game._scene->aniById(message->_parentId & 0xFFFF, message->_param);

			// crash guard: the object is in the scene
			if (ani)
				game._tempAnis.push_back(ani);
		}

		break;

	case 2100:
		plane._leaderDown = message->_z;

		if (message->_z) {
			AniObject *leader = game._scene->aniById(kLeaderId, 0);

			// crash guard: the leader is in the scene
			if (leader) {
				Ani::queueMessageQueue(leader, nullptr);
				Ani::startAnim(leader, kMovementLevel, 0);
			}
		}

		break;

	case 2101: {
		AniObject *ani = game._scene->aniById(message->_parentId & 0xFFFF, 0);

		if (ani)
			ani->_shadowsOn = 1;

		break;
	}

	case 2102: {
		const int id = message->_parentId & 0xFFFF;

		if (id == kCloudId) {
			if (!plane._levelFinished)
				spawnClouds(game, 1);
		} else if (id == kLeaderId) {
			leaderStep(game, message);
		}

		break;
	}

	case 3012:
	case 3013:
		Ani::setStepMove(hero, 0, 0, plane._planeVx, plane._planeVy);
		break;

	case 3014:
	case 3015:
		plane._steerKey = 0;
		break;

	case 3338:
		Ani::setStaticsAt(hero, 200, 240, kMovementLevel, 0);
		Ani::update(hero);
		Ani::startAnimEx(hero, kMovementLevel, 0);
		break;

	default:
		break;
	}
}

// Scene0009_init (40F4E0)
void init(Game &game) {
	Plane &plane = g_plane;
	Scene *scene = game._scene;

	plane._mouseX = 0;
	game._engineSound = nullptr;
	plane._frameCounter = 0;
	plane._leaderEntryQueue = 1267;
	plane._leaderDown = 0;
	plane._atTop = false;
	plane._canisterCloudActive = false;
	plane._canisterCloud = false;
	plane._levelFinished = false;
	plane._speechRunning = false;
	plane._loopKey = 0;
	plane._leaderLanded = false;
	plane._speechLock = false;
	plane._boyLeft = false;
	plane._progressStage = 0;
	plane._cloudHitOnce = false;
	plane._weaponsEnabled = 1;
	plane._unused = -1;
	plane._recoilActive = false;
	plane._leaderRecoil = false;
	plane._recoilIndex = 0;
	plane._leaderRecoilTicks = 0;
	plane._mouseY = 0;
	plane._chaseStarted = false;
	plane._crashed = false;
	plane._leaderStopped = false;
	soundOfEvent(6, 0) = 1290;
	plane._speechEvent = -1;
	plane._speechStep = -1;
	plane._steerBias = 0;
	plane._atTopWait = 0;
	plane._atBottom = false;
	plane._steerKey = 0;
	plane._speechCountdown = 0;
	plane._leaderMovement = 54;
	g_ngi->_scrollSpeed = 1;
	flight()._clouds.clear();
	game._handler = handleMessage;

	game._startQueue = new MessageQueue(scene->queueById(46), 0, 0);
	game._hero = scene->aniById(kPlaneId, 0);
	plane._planeVx = g_ngi->_scrollSpeed;
	plane._flightSpeed = 8;
	plane._planeVy = 0;
	plane._cloudVx = g_ngi->_scrollSpeed - 16;
	plane._cloudVy = 0;
	plane._cloudTargetVx = g_ngi->_scrollSpeed - 16;
	plane._cloudTargetVy = 0;

	MessageQueue *queue = new MessageQueue(game._startQueue, 0, 0);

	queue->next();
	scene->update(0);
	scene->update(0);
	Ani::startAnimEx(game._hero, kMovementLevel, 0);
	Ani::setStepMove(game._hero, 0, 0, plane._planeVx, plane._planeVy);
	steerPlane(game, -12);
	flight()._scrollDy = 0;
	flight()._scrollDx = 20;

	AniObject *leader = scene->aniById(kLeaderId, 0);

	Ani::startAnim(leader, kMovementLevel, 0);
	Ani::setStepMove(leader, 0, 0, plane._planeVx, plane._planeVy);

	// crash guard: the leader has the movement
	if (leader->getMovement(1031))
		setPhaseDelays(leader->getMovement(1031), 1);

	plane._leaderStepX = plane._planeVx;
	plane._leaderStepY = plane._planeVy;

	// crash guard: the scene has a picture
	if (!scene->_pictureObjects.empty())
		setObjectFlags(scene->_pictureObjects[0], true, false);

	plane._leaderTimer = game.addTimedCommand(new Message(kLeaderId, 2102, 0, 0, 0, 1, 0, 0, 0), 30, 1008, false, 0);
	plane._leaderTimer->startAt(-1);
	plane._cloudTimer = game.addTimedCommand(new Message(kCloudId, 2102, 0, 0, 0, 1, 0, 0, 0), 330, 1008, true, 0);
	plane._cloudTimer->startAt(-1);

	SoundList *sounds = game._sound.list(scene->_sceneId);

	if (sounds) {
		Sound *engine = sounds->byId(1107);

		if (engine)
			engine->setAniId(kPlaneId);

		Sound *shot = sounds->byId(1519);

		if (shot)
			shot->setAniId(kCanisterId);
	}

	const int difficulty = game._difficulty;

	game._statusBar->setup(969, kFuelIcons[difficulty], kFuelTicks[difficulty], 968, 966, 967, 0, 0, 0);
	plane._leaderDown = 0;
	plane._speechRunning = true;
	plane._fuelUseLimit = kFuelIcons[difficulty] * kFuelTicks[difficulty] / -10;

	if (sounds)
		game._sound._music = sounds->byId(1500);

	game.showCursor(false);
	plane._fuelSnapshot = 0;
}

// the stage 1: the flight, then the fall when the game starts from there
void enterStage(Game &game) {
	init(game);

	if (game._altStart)
		initFallFromFlight(game);
}

}

void registerScene0009(Game &game) {
	game.registerStage(1, enterStage);
}

} // End of namespace Newbarmalei

} // End of namespace NGI
