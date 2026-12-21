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



#ifndef NGI_ANIGAMES_CLIENT_TALKS_H
#define NGI_ANIGAMES_CLIENT_TALKS_H

#include "common/array.h"
#include "common/ptr.h"
#include "common/str.h"

#include "ngi/adv/anigames/interface.h"
#include "ngi/adv/anigames/client/automove.h"
#include "ngi/adv/anigames/client/scene.h"
#include "ngi/adv/anigames/client/speechwin.h"
#include "ngi/adv/anigames/client/tables.h"

namespace NGI {

namespace AniGames {

/** TalkNode (0x10C bytes, ctor 10015230): a question and the answers that lead on */
class TalkNode {
public:
	enum {
		kMaxAnswers = 10
	};

	/** TalkNode_addQuestion (10015370): one to a node; the name is the section of the file */
	void addQuestion(const Common::String &text, const Common::String &name);
	/** TalkNode_addAnswer (10015440): the target is the name of a node, or what ends the talk */
	void addAnswer(const Common::String &text, const Common::String &target);

	/** +240, +244, +248 */
	const Common::String &question() const { return _question; }
	const Common::String &name() const { return _name; }
	uint answerCount() const { return _answers.size(); }
	/** TalkNode_getAnswerText (10015530), TalkNode_getAnswerTarget (10015580) */
	const Common::String &answerText(uint index) const;
	const Common::String &answerTarget(uint index) const;

private:
	struct Answer {
		Common::String _text;
		Common::String _target;
	};

	Common::String _question;
	Common::String _name;
	bool _hasQuestion = false;
	Common::Array<Answer> _answers;
};

/** TalkWin (0x328 bytes, ctor 100163A0): a speech window with the nodes of a talk file */
class TalkWin : public SpeechWin {
public:
	enum {
		kMaxNodes = 49
	};

	explicit TalkWin(GameSystem *system);
	~TalkWin() override;

	/** TalkWin_load (100165D0): every section of the file is a node, the first one starts the talk */
	void load(const Common::String &path);
	/** TalkWin_startNode (10016CC0): nodes are 1 based */
	void startNode(uint index);
	/** TalkWin_processPress (10016B00): the answer under the cursor goes to a node or ends the talk */
	bool pressAnswer();

	/** TalkWin_isFinished (10016C60), TalkWin_getResult (10016C90): the target that ended the talk */
	bool isFinished() const { return _finished; }
	const Common::String &result() const { return _result; }
	/** +588, +592 */
	uint currentNode() const { return _current; }
	uint nodeCount() const { return _nodes.size(); }
	const TalkNode &node(uint index) const { return _nodes[index - 1]; }

private:
	GameSystem *_system;
	bool _finished = false;
	Common::Array<TalkNode> _nodes;
	uint _current = 1;
	Common::String _result;
	Common::ScopedPtr<ISound> _winSound;
};

/** Talks (0x54 bytes, ctor 100159D0): the talks of Gates (168), Berezovsky (448), Madonna (468) */
class Talks : public MScene {
public:
	explicit Talks(GameSystem *system);
	~Talks() override;

	void handleMessage(const Message *message) override;

	TalkWin *window() const { return _win.get(); }
	AutoObject *person(uint index) const { return _people[index].get(); }
	/** +80: the mark of the win is shown */
	bool hasWinMark() const { return _winMark; }

private:
	Common::ScopedPtr<TalkWin> _win;
	AutoObject *_current = nullptr;
	Common::ScopedPtr<AutoObject> _people[kTalkCount];
	uint _countdown = 0;
	bool _winMark = false;
};

} // End of namespace AniGames

} // End of namespace NGI

#endif
