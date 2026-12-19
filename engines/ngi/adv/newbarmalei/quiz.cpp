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
#include "ngi/adv/newbarmalei/motion.h"
#include "ngi/adv/newbarmalei/quiz.h"
#include "ngi/adv/newbarmalei/scene.h"
#include "ngi/adv/newbarmalei/sound.h"
#include "ngi/adv/newbarmalei/statusbar.h"

namespace NGI {

namespace Newbarmalei {

namespace {

// dword_4CF1FC: the icons that a wrong answer takes from the first row, by the difficulty
const int kWrongIcons[4] = {0, 1, 2, 13};

// the scene of the heroes that speak, the animations that react and the queues of them
const int kReactionScene = 135;
const int kReactionAni[2] = {136, 388};

// the queues that the last right answer of the stages 8 and 20 plays
const int kQueueStage8 = 656;
const int kQueueStage20 = 2290;

// the asker of the scene that has the exclamation cursor on the object 730
const int kAskerWithExclamation = 703;

// the middle of the screen: the mouse goes there when a riddle opens
const int kMouseX = 400;
const int kMouseY = 300;

// array_hasDuplicateAt (464760)
bool hasDuplicateAt(const int *array, int index, int count) {
	for (int i = 0; i < count; i++) {
		if (i != index && array[i] == array[index])
			return true;
	}

	return false;
}

int randomNumber() {
	return g_ngi->_rnd.getRandomNumber(32767);
}

}

Quiz::Quiz(Game &game) : _game(game) {
}

Quiz::~Quiz() {
	delete _message;
}

// Quiz_init (460720)
void Quiz::init(int flag, int count, int askerStatics, int askerAni, int queueRight, int queueWrong, int askerEnd,
		int queueAsk, int correctSlot) {
	_flag = flag;
	_count = count;
	_askerAni = askerAni;
	_askerStatics = askerStatics;
	_queueWrong = queueWrong;
	_queueRight = queueRight;
	_queueAsk = queueAsk;
	_open = -1;
	_askerEnd = askerEnd;

	if (_askerStatics == 227) {
		_reactions[0] = 2030;
		_reactions[1] = 2031;
	} else if (_askerStatics == 16611) {
		_reactions[0] = 632;
		_reactions[1] = 633;
	} else {
		_reactions[0] = 0;
		_reactions[1] = 0;
	}

	_reaction = -1;
	_correctSlot = correctSlot;
	_done = 0;
}

// Quiz_setQueues (460830)
void Quiz::setQueues(int queueRight, int queueWrong, int askerEnd, int queueAsk) {
	_queueRight = queueRight;
	_askerEnd = askerEnd;
	_queueWrong = queueWrong;

	if (static_cast<uint16>(queueAsk))
		_queueAsk = queueAsk;
}

// Quiz_setAnswerAni (460700)
void Quiz::setAnswerAni(int id) {
	_answerAni = id;
}

// Quiz_cancel (4606C0)
void Quiz::cancel() {
	_open = -1;
	delete _message;
	_message = nullptr;
}

// Quiz_start (460180)
int Quiz::start() {
	if (_needsOptions) {
		_open = 0;
		_answered = 0;
		pickOptions();
		_game.setCursorPos(kMouseX, kMouseY);
	}

	_needsOptions = 0;
	_reaction = 0;

	return static_cast<uint16>(_question);
}

// Quiz_pickOptions (45FB00)
void Quiz::pickOptions() {
	const ProjectTexts &texts = _game._texts;
	const int riddles = texts.riddleCount();

	// crash guard: without the riddle texts the original divides by zero
	if (riddles < 2 || _count <= 0 || _count > kMaxOptions) {
		warning("Quiz::pickOptions: no riddles to ask");

		return;
	}

	if (!_pool)
		_pool.reset(new RandomPicker(riddles / 2));

	const int pick = _pool->pick();

	_question = texts.riddleBase() + pick * 2;
	_answer = _question + 1;

	const Common::Array<TextEntry> &entries = texts.entries();
	const uint answerIndex = texts.fixedCount() + pick * 2 + 1;

	// crash guard: the original takes the text of the answer without a test
	const Common::String answerText = answerIndex < entries.size() ? entries[answerIndex]._text : Common::String();

	int options[kMaxOptions] = {};
	const int slot = _correctSlot == -1 ? randomNumber() % _count : _correctSlot;

	// crash guard: the slot of the right answer is a slot of the list
	options[CLIP(slot, 0, _count - 1)] = _answer;

	for (int i = 0; i < _count; i++) {
		if (options[i])
			continue;

		int index;

		do {
			do {
				index = 2 * ((randomNumber() % riddles) / 2) + 1;
				options[i] = texts.riddleBase() + index;
			} while (hasDuplicateAt(options, i, _count));

			const uint textIndex = texts.fixedCount() + index;
			// crash guard: the original takes the text of the option without a test
			const Common::String optionText = textIndex < entries.size() ? entries[textIndex]._text : Common::String();

			if (optionText != answerText)
				break;
		} while (true);
	}

	for (int i = 0; i < _count; i++)
		_options[i][0] = options[i];
}

// Quiz_startOption (45FF30)
int Quiz::startOption(const Message *message) {
	const int slot = CLIP(message->_param, 0, kMaxOptions - 1);

	_optionState[slot] = 0;
	delete _message;
	_message = new Message(0, _options[slot][_optionState[slot]], 0, 0, 0, 1, 0, 0, 0);
	_game.post(_message, false);
	_lastRight = _options[slot][_optionState[slot]] == _answer;

	return _answer;
}

// Quiz_onOptionClicked (460040)
int Quiz::onOptionClicked(const Message *message) {
	const int slot = CLIP(message->_param, 0, kMaxOptions - 1);

	_answered = 1;

	if (_open == -1)
		return _done;

	if (_game._groups)
		_game._groups->fadeOut(_askerAni);

	delete _message;
	_message = new Message(0, _options[slot][0], 0, 0, 0, 1, 0, 0, 0);
	_lastRight = _options[slot][_optionState[slot]] == _answer;
	showAnswerResult(_lastRight != 0, slot);
	_open = -1;

	return _done;
}

// Quiz_showAnswerResult (45F8D0)
void Quiz::showAnswerResult(bool right, int option) {
	Scene *scene = _game._scene;
	AniObject *ani = scene ? scene->aniById(_askerAni, 0) : nullptr;
	int queueId;

	_open = -1;

	if (right) {
		queueId = _queueRight;

		// crash guard: the original takes the animation of the asker without a test
		if (ani)
			Ani::moveToStaticWait(ani, _askerEnd);

		if (_game._status && _game._statusBar->addCells(1)) {
			_done = 1;

			if (_flag) {
				if (_game._step == 8) {
					queueId = kQueueStage8;
				} else if (_game._step == 20) {
					queueId = kQueueStage20;

					if (ani)
						ani->_z = 17;
				}
			}
		}
	} else {
		queueId = _queueWrong;

		if (ani)
			Ani::moveToStaticWait(ani, _askerEnd);

		if (_game._status)
			_game._statusBar->removeCells(1);
	}

	MessageQueue *source = scene ? scene->queueById(static_cast<uint16>(queueId)) : nullptr;

	if (source && ani) {
		MessageQueue *queue = new MessageQueue(source, 0, 0);

		if (option > -1) {
			Command *command = queue->getCommandByIndex(7);

			if (command && command->_cmd == 17)
				command->_y = option;
		}

		Ani::queueMessageQueue(ani, queue);
	}

	if (!right && _flag && _game._statusBar)
		_game._statusBar->stepIcon(kWrongIcons[CLIP(_game._difficulty, 0, 3)], 0);

	_open = -1;
	delete _message;
	_message = nullptr;
}

// Quiz_startReaction (45FD50)
void Quiz::startReaction(int copyId) {
	if (_open <= -1)
		return;

	_answered = 0;

	const uint16 id = _reactions[randomNumber() & 1];

	if (!id)
		return;

	Scene *source = _game.sceneById(kReactionScene);
	Scene *scene = _game._scene;
	MessageQueue *queue = source ? source->queueById(id) : nullptr;

	if (!queue || !scene)
		return;

	for (int i = 0; i < 2; i++) {
		MessageQueue *copy = new MessageQueue(i == 0 ? queue : source->queueById(id), 0, 1);
		AniObject *ani = scene->aniById(kReactionAni[i], copyId);

		// crash guard: the original takes the animation of the listener without a test
		if (!ani) {
			delete copy;

			continue;
		}

		if (i == 0)
			Ani::moveToStaticWait(ani, _askerStatics);

		Ani::setQueueObject(copy, kReactionAni[i], copyId);
		Ani::queueMessageQueue(ani, copy);
	}
}

// sub_4602E0
int Quiz::nextReaction(const Message *message) {
	if (_answered)
		return -1;

	const int index = message->_param;

	if (_reaction != index)
		return -1;

	if (index >= _count - 1) {
		_answered = 1;

		return -1;
	}

	startReaction(index + 1);
	_reaction++;

	return _reaction;
}

// Quiz_getOptionQueue (45FF10)
int Quiz::optionQueue(int slot) const {
	return static_cast<uint16>(_options[CLIP(slot, 0, kMaxOptions - 1)][0]);
}

// Quiz_playQuestion (460350)
int Quiz::playQuestion() {
	if (_open == -1)
		return 0;

	Scene *scene = _game._scene;
	AniObject *ani = scene ? scene->aniById(_askerAni, 0) : nullptr;
	const int open = _open;

	// crash guard: the original takes the animation of the asker without a test
	if (!ani)
		return 0;

	_answered = 1;
	_open = -1;
	Ani::moveToStaticWait(ani, _askerEnd);
	_open = open;

	MessageQueue *source = scene ? scene->queueById(_queueAsk) : nullptr;
	MessageQueue *queue = source ? new MessageQueue(source, 0, 0) : nullptr;

	if (_needsOptions) {
		_open = 0;
		_answered = 0;
		pickOptions();
		_game.setCursorPos(kMouseX, kMouseY);
	}

	_needsOptions = 0;
	_reaction = 0;

	// crash guard: the original takes the queue of the question and its command without a test
	Command *command = queue ? queue->getCommandByIndex(1) : nullptr;

	if (command)
		command->_z = static_cast<uint16>(_question);

	if (_game._groups)
		_game._groups->fadeOut(593);

	Ani::queueMessageQueue(ani, queue);
	_reaction = 0;

	return 1;
}

// Quiz_postCorrectAnswer (4604E0)
void Quiz::postCorrectAnswer() {
	if (_open <= -1)
		return;

	Message *message = new Message(_answerAni, 2103, 0, 0, 0, 1, 0, 0, 0);

	for (int i = 0; i < _count; i++) {
		if (_options[i][_optionState[i]] == _answer) {
			message->_param = i;

			break;
		}
	}

	_game.post(message);
}

// Quiz_postWrongAnswer (4605D0)
void Quiz::postWrongAnswer() {
	if (_open <= -1)
		return;

	Message *message = new Message(_answerAni, 2103, 0, 0, 0, 1, 0, 0, 0);

	for (int i = 0; i < _count; i++) {
		if (_options[i][_optionState[i]] != _answer) {
			message->_param = i;

			break;
		}
	}

	_game.post(message);
}

// Quiz_getCursor (4601F0)
Quiz::Cursor Quiz::cursorOf(int id) const {
	bool question = false;
	bool exclamation = false;

	switch (static_cast<uint16>(id)) {
	case 136:
	case 388:
	case 2145:
		exclamation = true;
		break;

	case 730:
		exclamation = _askerAni == kAskerWithExclamation;
		break;

	case 570:
	case 703:
	case 2160:
	case 4014:
		question = true;
		break;

	default:
		break;
	}

	if (_open == -1)
		return kCursorPointer;

	if (exclamation)
		return kCursorExclamation;

	return question ? kCursorQuestion : kCursorPointer;
}

}

}
