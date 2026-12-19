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

#ifndef NGI_ADV_NEWBARMALEI_QUIZ_H
#define NGI_ADV_NEWBARMALEI_QUIZ_H

#include "common/array.h"

#include "ngi/adv/newbarmalei/newbarmalei.h"

namespace NGI {

namespace Newbarmalei {

/** The riddle of a scene (the functions Quiz_* of 45F8D0 to 460830 and their variables) */
class Quiz {
public:
	enum {
		kMaxOptions = 17,
		kReactions = 2
	};

	/** The cursor of Quiz_getCursor: the exe loads IDC_POINTER, IDC_CURSOR_QST and IDC_CURSOR_EXCL */
	enum Cursor {
		kCursorPointer,
		kCursorQuestion,
		kCursorExclamation
	};

	explicit Quiz(Game &game);
	~Quiz();

	/** Quiz_init (460720): the objects and queues of the scene, the slot of the right answer or -1 */
	void init(int flag, int count, int askerStatics, int askerAni, int queueRight, int queueWrong, int askerEnd,
		int queueAsk, int correctSlot);
	/** Quiz_setQueues (460830): the queue for asking is kept when it is 0 */
	void setQueues(int queueRight, int queueWrong, int askerEnd, int queueAsk);
	/** Quiz_setAnswerAni (460700) */
	void setAnswerAni(int id);
	/** Quiz_cancel (4606C0) */
	void cancel();
	/** Quiz_start (460180): the id of the text of the question */
	int start();
	/** Quiz_pickOptions (45FB00): the question from the pool and the texts of the options */
	void pickOptions();
	/** Quiz_startOption (45FF30): the option of the message is shown, the answer of it is known */
	int startOption(const Message *message);
	/** Quiz_onOptionClicked (460040): 1 when the riddle is done */
	int onOptionClicked(const Message *message);
	/** Quiz_showAnswerResult (45F8D0) */
	void showAnswerResult(bool right, int option);
	/** Quiz_startReaction (45FD50) */
	void startReaction(int copyId);
	/** The second part of 4602E0: the reaction of the next listener; -1 when there is none */
	int nextReaction(const Message *message);
	/** Quiz_getOptionQueue (45FF10): the word of the first option of the slot */
	int optionQueue(int slot) const;
	/** Quiz_playQuestion (460350): 1 when the asker asks */
	int playQuestion();
	/** Quiz_postCorrectAnswer (4604E0) and Quiz_postWrongAnswer (4605D0) */
	void postCorrectAnswer();
	void postWrongAnswer();
	/** Quiz_getCursor (4601F0) */
	Cursor cursorOf(int id) const;

	/** g_quizOpen (4E14E8): -1 while no riddle is open */
	int _open = -1;
	/** g_quizOptionState (4E8B90): the shown option of a slot */
	int _optionState[kMaxOptions] = {};
	/** g_quizOptions (4E8AA0): the three options of a slot */
	int _options[kMaxOptions][3] = {};
	/** g_quizQuestion (4E14F0), g_quizAnswer (4E14F4): the ids of the texts */
	int _question = 620;
	int _answer = 651;
	/** g_quizOptionCount (4E1504) */
	int _count = 3;
	/** g_quizNeedsOptions (4E8B7C): the next start picks the riddle */
	int _needsOptions = 0;
	/** g_quizLastRight (4E8B84) */
	int _lastRight = 0;
	/** g_quizDone (4E8B74) */
	int _done = 0;
	/** g_quizFlag (4E8B70) */
	int _flag = 0;
	/** dword_4E1500: the listener that reacts last */
	int _reaction = -1;

private:
	Game &_game;
	/** g_quizAskerStatics, g_quizAskerAni, g_quizAskerEnd, g_quizAnswerAni
	    (4E8BD4, 4E8BD8, 4E8BE4, 4E8B78) */
	uint16 _askerStatics = 0;
	uint16 _askerAni = 0;
	uint16 _askerEnd = 0;
	uint16 _answerAni = 0;
	/** g_quizQueueRight, g_quizQueueWrong, g_quizQueueAsk (4E8BDC, 4E8BE0, 4E8BE8) */
	uint16 _queueRight = 0;
	uint16 _queueWrong = 0;
	uint16 _queueAsk = 0;
	/** g_quizReactions (4E8B6C) */
	uint16 _reactions[kReactions] = {};
	/** g_quizAnswered (4E8B80) */
	int _answered = 0;
	/** g_quizCorrectSlot (4E14EC) */
	int _correctSlot = -1;
	/** g_quizMessage (4E8B88): the message of the option that is shown */
	Message *_message = nullptr;
	/** g_quizPool (4E8BEC): the riddles that were not asked yet */
	Common::ScopedPtr<RandomPicker> _pool;
};

} // End of namespace Newbarmalei

} // End of namespace NGI

#endif
