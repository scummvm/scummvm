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
#include "ngi/gfx.h"
#include "ngi/statics.h"
#include "ngi/adv/barmalei/motion.h"
#include "ngi/adv/anigames/client/automove.h"
#include "ngi/adv/anigames/client/cutscenes.h"
#include "ngi/adv/anigames/client/gamesystem.h"
#include "ngi/adv/anigames/client/panda.h"

namespace NGI {

namespace AniGames {

namespace {

namespace Ani = Barmalei::Ani;

// dword_10099880, dword_10099884: the place that is out of the screen
const int kHidden = -10000;
const int kScreenWidth = 1024;
const int kScreenHeight = 768;

// the moves of the panda that loses (word_10083178); the three last are empty
struct LoseMove {
	uint16 _from;
	uint16 _id;
	int _minDelay;
	int _maxDelay;
	int _weight;
};

const LoseMove kLoseMoves[] = {
	{ 351, 554, 1, 6, 1 }, { 351, 555, 1, 6, 1 }, { 554, 351, 1, 6, 1 }, { 554, 554, 1, 6, 1 },
	{ 554, 555, 1, 6, 1 }, { 555, 351, 1, 6, 1 }, { 555, 554, 1, 6, 1 }, { 555, 555, 1, 6, 1 },
	{ 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0 }
};

// OutroWin_processMessage (1001FE90): the leopards walk away, the panda waves
class OutroWin : public ClientScene {
public:
	OutroWin(GameSystem *system, uint16 dataScene) : ClientScene(system, dataScene), _panda(system) {
		ambient().add("fo_1.wav");
		ambient().add("fo_2.wav");
		ambient().add("fo_3.wav");
		ambient().add("fo_4.wav");
		ambient().setInterval(6, 30);
		ambient().enable(true);
	}

	void handleMessage(const Message *message) override {
		switch (message->_cmd) {
		case kMsgLoop:
			if (frame() == params()->getFrames("EXIT_TIME"))
				setFinish(kProcessEnd);

			if (_first->pivotX() > 512)
				_system->shiftSceneRect(10, 0);

			break;

		case kMsgSceneStart: {
			_system->stepSounds()->setLoaded(false);

			const uint bye = params()->getFrames("PANDA_BYE_TIME");
			const uint start = params()->getFrames("PANDA_START_TIME");
			const uint show = params()->getFrames("PANDA_SHOW_TIME");

			_panda.create(show, start, bye);
			build();
			startBackSound("In_bkg4.wav");
			_system->scene()->_x = 10;
			_system->hideCursor();
			break;
		}

		case kMsgSceneStop:
			_system->removeAni(_first);
			_system->removeAni(_second);
			_panda.release();
			_system->stepSounds()->setLoaded(true);
			break;

		case kMsgSpace:
			setFinish(kProcessEnd);
			break;

		case kMsgPreLoop:
			if (frame() == 27) {
				Ani::setStaticsAt(_second, -170, 525, 350, 0);
				Ani::startAnimEx(_second, 350, 0);
				_second->_z = 200;
			}

			_panda.update(frame());
			break;

		default:
			break;
		}
	}

private:
	// OutroWin_build (100200E0): the two leopards of the second panorama walk in
	void build() {
		_first = new AniObject(_system->aniObject(349, 339));
		_second = new AniObject(_system->aniObject(349, 339));
		_system->addAni(_first);
		_system->addAni(_second);
		Ani::setStaticsAt(_first, -170, 500, 350, 0);
		_first->_z = 220;
		Ani::startAnimEx(_first, 350, 0);
	}

	AniObject *_first = nullptr;
	AniObject *_second = nullptr;
	Panda _panda;
};

// OutroLose_processMessage (1001F3A0): the leopards are lost, the panda waves
class OutroLose : public ClientScene {
public:
	OutroLose(GameSystem *system, uint16 dataScene) : ClientScene(system, dataScene) {}

	void handleMessage(const Message *message) override {
		switch (message->_cmd) {
		case kMsgLoop:
			drawFade();
			update();

			if (frame() == params()->getFrames("EXIT_TIME"))
				setFinish(kProcessEnd);

			break;

		case kMsgSceneStart:
			_system->stepSounds()->setLoaded(false);
			_system->pictureObject(576)->setPos(kHidden, kHidden);
			_system->pictureObject(577)->setPos(kHidden, kHidden);
			build();
			_system->hideCursor();
			break;

		case kMsgSceneStop:
			if (_auto)
				_system->removeAni(_auto->ani());

			if (_picture)
				_system->removePicture(_picture);

			_picture = nullptr;
			_auto.reset();
			_system->stepSounds()->setLoaded(true);
			break;

		case kMsgSpace:
			setFinish(kProcessEnd);
			break;

		case kMsgPreLoop:
			if (frame() >= 84)
				_system->core()->fillRect(0, kScreenWidth / 2, kScreenHeight / 2, kScreenWidth, kScreenHeight);
			else
				_system->core()->fillRect(0, 0, 0, kScreenWidth, kScreenHeight);

			break;

		default:
			break;
		}
	}

private:
	// OutroLose_build (1001F5D0)
	void build() {
		_picture = new PictureObject(_system->pictureObject(588, 77));
		_picture->setPos(kHidden, kHidden);
		_system->addPicture(_picture);

		AniObject *ani = new AniObject(_system->aniObject(157, 77));

		_system->addAni(ani);
		_auto.reset(new AutoObject(ani));

		for (uint i = 0; i < ARRAYSIZE(kLoseMoves); i++) {
			const LoseMove &move = kLoseMoves[i];

			_auto->add(new AutoMove(ani, move._from, move._id, move._minDelay, move._maxDelay, move._weight));
		}

		ani->_z = 10;
		ani->setPos(900, 591);
		_picture->_z = 20;
		_picture->setPos(kHidden, kHidden);
	}

	// OutroLose_drawFade (1001F930): the pictures fade in and out on the black screen
	void drawFade() {
		Core *core = _system->core();
		const uint frame = this->frame();

		if (frame <= 24) {
			core->drawPicture(_system->pictureObject(587), 0, 0);

			return;
		}

		if (frame <= 60) {
			core->drawPicture(_system->pictureObject(587), 0, 0);
			core->setAlphaBlend(1, static_cast<byte>((255 * frame - 6120) / 36));
			core->fillRect(0, 0, 0, kScreenWidth, kScreenHeight);
			core->setAlphaBlend(0, 0);
			core->drawPicture(_system->pictureObject(576), 174, 239);
			core->drawPicture(_system->pictureObject(577), 694, 231);

			return;
		}

		if (frame <= 84) {
			core->setAlphaBlend(1, static_cast<byte>(-1 - (255 * frame - 15300) / 24));
			core->drawPicture(_system->pictureObject(576), 174, 239);
			core->drawPicture(_system->pictureObject(577), 694, 231);
			core->setAlphaBlend(0, 0);
		}

		core->fillRect(0, 0, 0, 50, 50);
	}

	// OutroLose_update (1001FB80)
	void update() {
		if (frame() == 108) {
			Ani::setStaticsAt(_auto->ani(), 900, 591, 351, 0);
			_picture->setPos(900 - 97, 591 - 112);
		} else if (frame() == 132) {
			_auto->start(_auto->first());
		}

		if (frame() == params()->getFrames("PANDA_BYE_TIME"))
			Ani::moveToStaticOrIdle(_auto->ani(), 352);

		if (frame() > 132 && params()->getFrames("PANDA_BYE_TIME") > frame())
			_auto->pulse();
	}

	Common::ScopedPtr<AutoObject> _auto;
	PictureObject *_picture = nullptr;
};

} // End of anonymous namespace

ClientScene *createOutroWinScene(GameSystem *system) {
	return new OutroWin(system, sceneDataScenes(kSlotOutroWin)[0]);
}

ClientScene *createOutroLoseScene(GameSystem *system) {
	return new OutroLose(system, sceneDataScenes(kSlotOutroLose)[0]);
}

} // End of namespace AniGames

} // End of namespace NGI
