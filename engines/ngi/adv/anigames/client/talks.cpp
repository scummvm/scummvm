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
#include "ngi/adv/anigames/core.h"
#include "ngi/adv/anigames/profile.h"
#include "ngi/adv/anigames/client/gamesystem.h"
#include "ngi/adv/anigames/client/processor.h"
#include "ngi/adv/anigames/client/talks.h"

namespace NGI {

namespace AniGames {

namespace {

const char *const kEnd = "END";
const char *const kWin = "win";
const char *const kWinMarkNode = "g9";
const uint16 kMadonna = 468;
const uint16 kWinMarkPicture = 73;
const uint kSpeakFrames = 48;

// the colours of the windows of the office and the talks (+24, +28)
const uint32 kWindowLines = 8866561;
const uint32 kWindowFill = 16769471;

// 10015F20 .. : the files, the sounds, the windows and the places of the people
struct TalkData {
	const char *_file;
	const char *_backSound;
	const char *_ambient[5];
	const char *_title;
	int _box[4];
	Common::Point _place;
};

const TalkData kTalks[kTalkCount] = {
	{
		"AniGames/talk_bil.ini", "Bil_bkg.wav", { "Bil_1.wav", "Bil_2.wav", "Bil_3.wav", nullptr, nullptr }, "sponsor_1",
		{ 730, 37, 1005, 561 }, Common::Point(518, 329)
	},
	{
		"AniGames/talk_ber.ini", "Ber_bkg.wav", { "Ber_1.wav", "Ber_2.wav", "Ber_3.wav", "Ber_4.wav", nullptr }, "sponsor_2",
		{ 19, 9, 343, 584 }, Common::Point(463, 429)
	},
	{
		"AniGames/talk_mad.ini", "Mad_bkg.wav", { "Mad_1.wav", "Mad_2.wav", "Mad_3.wav", "Mad_4.wav", "Mad_5.wav" }, "sponsor_3",
		{ 683, 89, 1007, 694 }, Common::Point(373, 398)
	}
};

const char *const kAnswerKeys = " ,";

// the value of a key of a section (case blind), ERROR when there is none
Common::String readKey(const Common::INIFile::Section &section, const char *key) {
	const Common::INIFile::KeyValue *keyValue = section.getKey(key);

	return keyValue ? keyValue->value : "ERROR";
}

// strtok with the delimiters of kAnswerKeys: the next word of the text, an empty string at its end
Common::String nextToken(const char *&text) {
	while (*text && strchr(kAnswerKeys, *text))
		text++;

	const char *start = text;

	while (*text && !strchr(kAnswerKeys, *text))
		text++;

	return Common::String(start, text);
}

}

// TalkNode_addQuestion (10015370)
void TalkNode::addQuestion(const Common::String &text, const Common::String &name) {
	if (_hasQuestion)
		error("Only one question add per node");

	_question = text;
	_name = name;
	_hasQuestion = true;
}

// TalkNode_addAnswer (10015440)
void TalkNode::addAnswer(const Common::String &text, const Common::String &target) {
	if (_answers.size() >= kMaxAnswers)
		error("Out of answer num limit");

	Answer answer;

	answer._text = text;
	answer._target = target;
	_answers.push_back(answer);
}

// TalkNode_getAnswerText (10015530)
const Common::String &TalkNode::answerText(uint index) const {
	if (index >= _answers.size())
		error("Out of answers num");

	return _answers[index]._text;
}

// TalkNode_getAnswerTarget (10015580)
const Common::String &TalkNode::answerTarget(uint index) const {
	if (index >= _answers.size())
		error("Out of answers num");

	return _answers[index]._target;
}

// TalkWin_ctor (100163A0)
TalkWin::TalkWin(GameSystem *system) : SpeechWin(system), _system(system) {
	_winSound.reset(system->server()->loadWave("Talk_win.wav", false));
}

TalkWin::~TalkWin() {
}

// TalkWin_load (100165D0)
void TalkWin::load(const Common::String &path) {
	ProfileFile file;

	file.load(Common::Path(path, '/'));
	_nodes.clear();

	const Common::INIFile::SectionList sections = file.getSections();
	uint count = 0;

	for (Common::INIFile::SectionList::const_iterator it = sections.begin(); it != sections.end(); ++it) {
		if (++count > kMaxNodes)
			error("Too many nodes");

		const Common::INIFile::Section &section = *it;
		TalkNode node;
		const Common::String question = readKey(section, "q");

		if (question != "ERROR")
			node.addQuestion(_system->server()->text(question), section.name);

		for (int number = 1;; number++) {
			const Common::String value = readKey(section, Common::String::format("a%d", number).c_str());

			if (value == "ERROR")
				break;

			const char *rest = value.c_str();
			const Common::String key = nextToken(rest);
			const Common::String target = value.contains(',') ? nextToken(rest) : Common::String();

			node.addAnswer(_system->server()->text(key), target.empty() ? Common::String(kEnd) : target);
		}

		_nodes.push_back(node);
	}

	_finished = false;
	_result.clear();
	startNode(1);
}

// TalkWin_startNode (10016CC0)
void TalkWin::startNode(uint index) {
	if (!index || index > _nodes.size())
		return;

	_current = index;

	const TalkNode &node = _nodes[index - 1];

	loadText(node.question().c_str());
	shuffleVariants(node.answerCount());

	for (uint i = 0; i < node.answerCount(); i++) {
		addVariant(node.answerText(order(i)).c_str());

		if (node.answerTarget(i) == kWin)
			_winSound->play(false);
	}

	layout();
}

// TalkWin_processPress (10016B00)
bool TalkWin::pressAnswer() {
	if (!hovered() || _nodes.empty())
		return false;

	const TalkNode &node = _nodes[_current - 1];
	const Common::String &target = node.answerTarget(order(hovered() - 1));

	for (uint k = 1; k <= _nodes.size(); k++) {
		if (_nodes[k - 1].name() == target) {
			startNode(k);

			return true;
		}
	}

	_result = target;
	_finished = true;

	return true;
}

// Talks_ctor (100159D0)
Talks::Talks(GameSystem *system) : MScene(system, sceneDataScenes(kSlotTalks)) {
	_win.reset(new TalkWin(system));
	_win->setColors(kWindowLines, kWindowFill);

	for (int i = 0; i < kTalkCount; i++) {
		const TalkRow &row = kTalkRows[i];

		if (!row._ani)
			continue;

		AutoObject *person = new AutoObject(system->aniObject(row._ani, row._scene));

		_people[i].reset(person);
		person->setException(row._exceptionMovement, row._exceptionStatics);

		for (int j = 0; j < kTalkMoveCount; j++) {
			const AutoMoveRow &move = kTalkMoves[i][j];

			person->add(new AutoMove(person->ani(), move._from, move._id, move._minDelay, move._maxDelay, move._weight));
		}
	}
}

Talks::~Talks() {
}

// Talks_processMessage (10015D90)
void Talks::handleMessage(const Message *message) {
	const Common::Point point(message->_x, message->_y);

	switch (message->_cmd) {
	case kMsgLoop:
		if (!_current)
			break;

		_current->pulse();
		_win->pulse();

		if (_countdown)
			_countdown--;

		if (_countdown == 1)
			_current->stopException();

		if (!_winMark && dataScene() == kMadonna && _win->nodeCount() && _win->node(_win->currentNode()).name() == kWinMarkNode)
			_winMark = true;

		if (_winMark) {
			PictureObject *mark = _system->pictureObject(kWinMarkPicture);

			mark->setPos(543, 489);
			mark->_z = 200;
		}

		break;

	case kMsgSceneStart: {
		int index;

		switch (dataScene()) {
		case 168:
			index = 0;
			break;

		case 448:
			index = 1;
			break;

		case 468:
			index = 2;
			break;

		default:
			error("Can't start unknown talks");
		}

		const TalkData &data = kTalks[index];

		_winMark = false;
		startBackSound(data._backSound);
		ambient().clear();

		for (int i = 0; i < 5; i++) {
			if (data._ambient[i])
				ambient().add(data._ambient[i]);
		}

		ambient().setInterval(6, 30);
		ambient().enable(true);
		_win->attachObjects();
		_win->setMaxBox(data._box[0], data._box[1], data._box[2], data._box[3]);
		_win->setPicture(kTalkRows[index]._speechPicture, _system->server()->text(data._title).c_str());
		_win->load(_system->server()->rootFolder() + data._file);

		_current = _people[index].get();
		_current->ani()->setPos(data._place.x, data._place.y);
		_current->ani()->_z = kTalkRows[index]._z;
		_current->start(_current->first());
		_current->startException();
		_countdown = kSpeakFrames;
		break;
	}

	case kMsgSceneStop:
		_win->detachObjects();
		break;

	case kMsgLeftDown:
		if (_win->pressAnswer()) {
			_current->startException();
			_countdown = kSpeakFrames;
		}

		_win->processPress(point);

		if (_win->isFinished()) {
			if (_win->result() == kWin)
				setResult(1);

			setFinish(1);
		}

		break;

	case kMsgMouseMove:
		_win->processCursor(point);
		break;

	case kMsgLeftUp:
		if (_win->processRelease(point))
			setFinish(1);

		break;

	default:
		break;
	}
}

} // End of namespace AniGames

} // End of namespace NGI
