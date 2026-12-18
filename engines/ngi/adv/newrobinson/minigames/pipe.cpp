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
#include "common/textconsole.h"

#include "ngi/ngi.h"
#include "ngi/adv/newrobinson/minigames/pipe.h"

namespace NGI {

namespace Newrobinson {

namespace {

enum {
	// the members of PIPE.DAT: the tubes 0 to 7, the table, the front, the background, the palette
	kMemberTable = 8,
	kMemberFront = 12,
	kMemberBackground = 13,
	kMemberPalette = 14,
	// the scripts of MINIGAME.SDT: the ten movies of the hero, the blink and the button
	kScriptFirst = 14,
	kScriptBlink = 24,
	kScriptButton = 25,
	// the sounds of MINIGAME.WDT
	kSoundFirst = 24,
	// the commands of the hero: 1 left, 2 right, 3 to 8 put or take a tube, 9 the button
	kCommandLeft = 1,
	kCommandRight = 2,
	kCommandButton = 9
};

// where the hand is on the tube that is taken or put (1002A528): x and y
const int kHand[kPipeTubes][2] = {
	{ -2, -14 }, { 0, -5 }, { 2, 0 }, { 2, -4 }, { 2, -8 }, { 0, -5 }, { 9, -4 }, { -3, 0 }
};

// the time of a step of the melody in ms (1002A570) and the lengths of the notes (1002A57C)
const int kStep = 150;
const int kFirstLength = 2;
const int kLengths[15] = { 2, 2, 2, 2, 2, 2, 4, 2, 2, 2, 1, 1, 2, 2, 4 };

// the place of every note of the melody (1002A508): the places 0 to 7
const int kNotePlace[8] = { 0, 1, 2, 3, 4, 5, 6, 7 };

// which place gives which note of the melody (10030380): the 15 notes are made of the eight places
const int kMelody[15] = { 0, 1, 0, 1, 3, 0, 2, 4, 4, 4, 5, 6, 1, 1, 7 };

} // End of anonymous namespace

void Pipe::init() {
	for (int i = 0; i < kPipeTubes; i++)
		_tubes[i] = PipeTube();

	_held = -1;
	_position = 0;
	_target = 0;
	_phase = 0;
	_animation = 0;
	_blinkA = false;
	_blinkB = true;
	_queueWrite = 0;
	_queueRead = 0;

	for (int i = 0; i < kPipeQueue; i++)
		_queue[i] = 0;

	for (int i = 0; i < kPipeTubes; i++) {
		_tubes[i]._place = Common::Rect(75 * i - 2, 400, 75 * i - 2 + 75, 470);
		_tubes[i]._place.right++;
		_tubes[i]._place.bottom++;
	}

	NlLibrary lib(Common::Path("pipe.dat"));

	if (!lib.isOpen())
		error("Pipe: PIPE.DAT does not open");

	// the bits of the parameter: 4 the tubes 0 to 5, 2 the tube 7, 1 the tube 6
	if (_param & 4) {
		for (int i = 0; i < 6; i++)
			loadTube(lib, i);
	}

	if (_param & 2)
		loadTube(lib, 7);

	if (_param & 1)
		loadTube(lib, 6);

	_table = picture(lib, kMemberTable);
	_front = picture(lib, kMemberFront);
	_back = picture(lib, kMemberBackground);
	lib.load(kMemberPalette, _palette);

	if (_table)
		_table->setOrigin(255, 99);

	if (_front)
		_front->shiftOrigin(0, -2);

	_main.reset(new Vrt(0, 0, 640, 480, 0));

	openLibrary(_sdt, "minigame.sdt");
	openLibrary(_wdt, "minigame.wdt");

	for (int i = 0; i < 12; i++) {
		_slots[i].reset(new MovieSlot(*this));

		if (_sdt)
			_slots[i]->loadScript(*_sdt, kScriptFirst + i);
	}

	_slots[10]->tick();
	_slots[11]->tick();

	for (int i = 0; i < 9; i++)
		_pipes[i] = loadSound(kSoundFirst + i, 2);

	_dirty = true;
}

// Pipe_loadTube (1000D860): the tube lies in the row on the top
void Pipe::loadTube(const NlLibrary &lib, int index) {
	PipeTube &tube = _tubes[index];

	tube._ngb = picture(lib, index);
	tube._homeX = 80 * index;
	tube._homeY = 5;
	tube._x = tube._homeX;
	tube._y = tube._homeY;
}

void Pipe::drawTube(const PipeTube &tube) {
	if (tube._ngb) {
		tube._ngb->setOrigin(tube._x, tube._y);
		_main->putNgb(*tube._ngb);
	}
}

// Pipe_pushCommand (1000E400): the queue of 50 commands goes round
void Pipe::pushCommand(int command) {
	_queue[_queueWrite] = command;
	_queueWrite++;

	if (_queueWrite == kPipeQueue)
		_queueWrite = 0;
}

int Pipe::popCommand() {
	if (_queueWrite == _queueRead)
		return 0;

	const int command = _queue[_queueRead++];

	if (_queueRead == kPipeQueue)
		_queueRead = 0;

	return command;
}

int Pipe::placeAt(const Common::Point &point) const {
	for (int i = 0; i < kPipeTubes; i++) {
		const Common::Rect &place = _tubes[i]._place;

		if (point.x >= place.left && point.x < place.right && point.y >= place.top && point.y < place.bottom)
			return i;
	}

	return -1;
}

// Pipe_Tube_sendHome (1000E620)
void Pipe::sendHome(PipeTube &tube) {
	tube._x = tube._homeX;
	tube._y = tube._homeY;
	tube._slot = -1;
}

// Pipe_idle (1000D690): the background, the hero, the tubes and the front of the organ
void Pipe::idle() {
	if (_state || !_dirty)
		return;

	_now = _game.timeNow();

	if (_back)
		_main->putNgb(*_back);

	heroIdle();

	for (int i = 0; i < kPipeTubes; i++) {
		if (i != _held)
			drawTube(_tubes[i]);
	}

	if (_front)
		_main->putNgb(*_front);

	if (_held != -1)
		drawTube(_tubes[_held]);

	if (_phase == 2 && _blinkB) {
		playMelody();
		_phase = 0;
		_blinkB = false;
		_slots[11]->setFinished(0);
	}

	_game.flush(*_main);
}

// Pipe_Hero_idle (1000EC60): the movie of the hero goes on, a command of the queue starts the next
void Pipe::heroIdle() {
	MovieSlot &slot = *_slots[_animation];

	slot.tick();

	int animation = _animation;
	const int finished = slot.finishedCount();

	if (finished)
		slot.setFinished(finished - 1);

	if (finished) {
		if (_animation == kCommandRight) {
			if (_position < 7)
				_position++;
		} else if (_animation == kCommandLeft && _position > 0) {
			_position--;
		}

		animation = popCommand();
		_animation = animation;

		if ((_position == 0 && animation == kCommandLeft) || (_position == 7 && animation == kCommandRight))
			_animation = animation = 0;

		_slots[animation]->setOrigin(24 * _position - 16, 45);
		_slots[animation]->start(0);
	}

	_slots[animation]->draw();

	MovieSlot &blink = *_slots[10];

	if (_blinkA) {
		blink.start(0);
		blink.draw();
	} else {
		blink.draw();
		blink.tick();

		const int count = blink.finishedCount();

		if (count)
			blink.setFinished(count - 1);

		if (count)
			_blinkA = true;
	}

	MovieSlot &button = *_slots[11];

	if (_blinkB) {
		button.start(0);
		button.draw();

		if (_phase == 1)
			_phase = 2;
	} else {
		button.draw();
		button.tick();

		const int count = button.finishedCount();

		if (count)
			button.setFinished(count - 1);

		if (count)
			_blinkB = true;
	}

	if (_table)
		_main->putNgb(*_table);
}

// Pipe_onKeyDown (1000E4E0)
void Pipe::keyDown(int key) {
	if (key == 27)
		_state = kCancelled;
}

// Pipe_onMouseMove (1000E460): the tube in the hand is under the cursor
void Pipe::mouseMove(const Common::Point &point) {
	if (_held == -1)
		return;

	PipeTube &tube = _tubes[_held];

	if (tube._ngb) {
		tube._x = point.x - tube._ngb->width() / 2;
		tube._y = point.y - tube._ngb->height() / 2;
	}
}

// Pipe_onLButtonDown (1000DE30): a tube is taken, put into a place or sent back; the buttons
void Pipe::leftButtonDown(const Common::Point &point) {
	if (_held != -1) {
		const int place = placeAt(point);

		if (place < 0) {
			sendHome(_tubes[_held]);
		} else {
			for (int i = 0; i < kPipeTubes; i++) {
				if (_tubes[i]._slot == place) {
					sendHome(_tubes[i]);
					break;
				}
			}

			PipeTube &tube = _tubes[_held];

			tube._slot = place;
			tube._x = kHand[_held][0] + 75 * place - 2;
			tube._y = kHand[_held][1] + 400;

			const int distance = ABS(_target - place);

			for (int i = 0; i < distance; i++)
				pushCommand(place < _target ? kCommandLeft : kCommandRight);

			_target = place;

			if (_held == 6)
				pushCommand(5);
			else if (_held == 7)
				pushCommand(7);
			else
				pushCommand(3);
		}

		_held = -1;

		return;
	}

	int found = -1;

	for (int i = 0; i < kPipeTubes && found < 0; i++) {
		const PipeTube &tube = _tubes[i];

		if (tube._ngb && point.x >= tube._x && point.x <= tube._x + tube._ngb->width() && point.y >= tube._y && point.y <= tube._y + tube._ngb->height())
			found = i;
	}

	if (found >= 0) {
		_held = found;

		PipeTube &tube = _tubes[found];

		if (tube._ngb) {
			tube._x = point.x - tube._ngb->width() / 2;
			tube._y = point.y - tube._ngb->height() / 2;
		}

		if (tube._slot == -1)
			return;

		const int place = placeAt(point);
		const int distance = ABS(_target - place);

		for (int i = 0; i < distance; i++)
			pushCommand(place > _target ? kCommandRight : kCommandLeft);

		_target = place;

		if (_held == 6)
			pushCommand(6);
		else if (_held == 7)
			pushCommand(8);
		else
			pushCommand(4);

		return;
	}

	if (point.x <= 81 || point.x >= 159 || point.y <= 203 || point.y >= 370) {
		if (point.x > 201 && point.x < 264 && point.y > 199 && point.y < 302) {
			_target = _position;
			_blinkB = false;
			_blinkA = true;
			_phase = 1;
			_queueRead = 0;
			_queueWrite = 0;
			_queue[0] = kCommandButton;
			_queueWrite = 1;

			if (_queueWrite == kPipeQueue)
				_queueWrite = 0;
		}
	} else {
		_blinkA = false;
	}
}

void Pipe::slotsOfTubes(int *slots) const {
	for (int i = 0; i < kPipeTubes; i++)
		slots[i] = 0;

	for (int i = 0; i < kPipeTubes; i++) {
		if (_tubes[i]._slot != -1)
			slots[_tubes[i]._slot] = i + 1;
	}
}

// the two rows of tubes that win
bool Pipe::isWinning(const int *slots) {
	static const int rowA[8] = { 3, 1, 2, 4, 5, 6, 7, 8 };
	static const int rowB[8] = { 3, 8, 2, 4, 5, 6, 7, 1 };

	bool a = true;
	bool b = true;

	for (int i = 0; i < 8; i++) {
		a = a && slots[i] == rowA[i];
		b = b && slots[i] == rowB[i];
	}

	return a || b;
}

// Pipe_playMelody (1000EF30): the notes sound for the tubes that are in the places
void Pipe::playMelody() {
	if (_held != -1)
		sendHome(_tubes[_held]);

	_held = -1;

	int slots[kPipeTubes];

	slotsOfTubes(slots);

	uint32 until = _game.timeNow() + kStep * kFirstLength;

	for (int note = 0; note < 15; note++) {
		const int sound = slots[kNotePlace[kMelody[note]]];

		playSound(_pipes[sound]);

		while (until > _game.timeNow() && !g_ngi->shouldQuit()) {
			_now = _game.timeNow();

			if (_back)
				_main->putNgb(*_back);

			_slots[_animation]->draw();

			if (!_slots[11]->finishedCount())
				_slots[11]->nextFrame();

			_slots[11]->draw();
			_slots[11]->tick();
			_slots[10]->start(0);
			_slots[10]->draw();

			if (_table)
				_main->putNgb(*_table);

			for (int i = 0; i < kPipeTubes; i++)
				drawTube(_tubes[i]);

			if (_front)
				_main->putNgb(*_front);

			_game.flush(*_main);
			g_system->updateScreen();
			g_system->delayMillis(1);
			_game.pumpEvents();
		}

		until = kStep * kLengths[note] + _game.timeNow();
	}

	if (isWinning(slots))
		_state = kWon;
}

MiniGame *createPipe(Game &game, MiniGameMemory &memory, int param) {
	return new Pipe(game, memory, param);
}

} // End of namespace Newrobinson

} // End of namespace NGI
