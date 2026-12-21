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
#include "ngi/adv/barmalei/motion.h"
#include "ngi/adv/anigames/core.h"
#include "ngi/adv/anigames/client/gamesystem.h"
#include "ngi/adv/anigames/client/office.h"
#include "ngi/adv/anigames/client/processor.h"

namespace NGI {

namespace AniGames {

namespace {

// the scene of the pictures that are shared by all scenes
const uint16 kCommonScene = 77;

// the data scenes of the offices
const uint16 kFinOffice = 55;
const uint16 kLeoOffice = 1;

// dword_10099198, dword_1009919C (10014200): where a picture waits out of sight
const int kHiddenX = -10000;
const int kHiddenY = -10000;

// dword_10099508 .. dword_10099544 (10016E20): where an employee stands
const Common::Point kHomes[kEmployeeCount] = {
	Common::Point(694, 559), Common::Point(393, 298), Common::Point(612, 337), Common::Point(141, 541),
	Common::Point(931, 436), Common::Point(233, 476), Common::Point(747, 381), Common::Point(599, 340)
};

struct Area {
	int _left;
	int _top;
	int _right;
	int _bottom;

	Common::Rect rect() const {
		return Common::Rect(_left, _top, _right, _bottom);
	}
};

// dword_10099488 .. dword_10099504 (10016F00): the boxes of the windows
const Area kBoxes[kEmployeeCount] = {
	{ 100, 100, 624, 574 }, { 450, 250, 974, 724 }, { 450, 250, 974, 724 }, { 250, 150, 774, 624 },
	{ 250, 150, 774, 624 }, { 450, 150, 974, 624 }, { 150, 150, 674, 624 }, { 450, 250, 974, 724 }
};

// stru_10099478 (10017040) and stru_10099468 (10017080): the click that leaves the office
const Area kFinExit = { 5, 91, 81, 416 };
const Area kLeoExit = { 332, 102, 452, 384 };

// word_1007FC10: the pictures of the blank of scene 77, and their z (dword_1007FC1C)
const uint16 kBlankPictures[6] = { 110, 111, 113, 112, 116, 115 };
const int kBlankZ[6] = { 50, 50, 40, 40, 50, 50 };
const uint16 kMarkerPicture = 114;
const uint16 kCursorPicture = 561;
// the card that folds the blank and the one that opens it
const int kFoldCard = 113;
const int kOpenCard = 111;

// dword_100991D0 (10012FC0), dword_100991A0 (10013040): the pictures of the open or folded blank
const Common::Point kOpenPlaces[6] = {
	Common::Point(1, 594), Common::Point(-1000, -1000), Common::Point(322, 593), Common::Point(177, 658),
	Common::Point(-1000, -1000), Common::Point(-1000, -1000)
};
const Common::Point kFoldedPlaces[6] = {
	Common::Point(-1000, -1000), Common::Point(1, 748), Common::Point(-1000, -1000), Common::Point(-1000, -1000),
	Common::Point(-1000, -1000), Common::Point(-1000, -1000)
};

// dword_10099268 (10012E10), dword_10099220 (10012F00): the selected card and the other three
const Common::Point kSelectedPlace(3, 594);
const Common::Point kOtherPlaces[3] = { Common::Point(340, 591), Common::Point(340, 650), Common::Point(340, 709) };
// flt_10099200 (10012F50): the buttons of the ways to work
const Common::Point kModeButtons[4] = { Common::Point(145, 695), Common::Point(195, 695), Common::Point(246, 695), Common::Point(296, 695) };
// dword_10099238 (10012EC0), dword_10099248 (10012E80), dword_10099258 (10012E40): pay, text, way
const Area kNumberArea = { 200, 665, 240, 680 };
const Area kDescriptionArea = { 121, 597, 320, 653 };
const Area kModeArea = { 23, 736, 316, 753 };

// byte_100903D4, byte_100903C0, byte_100903AC, byte_10090394: the texts of the ways to work
const char *const kModeTexts[4] = { "employee_fired", "employee_solver", "employee_adviser", "employee_informer" };

// the colours of the windows of the office and the talks (+24, +28)
const uint32 kWindowLines = 8866561;
const uint32 kWindowFill = 16769471;
const uint kSpeakFrames = 48;
const uint kAnswers = 5;

const char *const kAmbient[6] = { "of_1.wav", "of_2.wav", "of_3.wav", "of_4.wav", "of_5.wav", "of_6.wav" };

}

// Employee_ctor (10012970)
Employee::Employee(GameSystem *system, const EmployeeRow &row, int x, int y, const Common::Rect &box)
	: AutoObject(system->aniObject(row._ani, row._scene)), _system(system), _adviserIndex(row._adviser), _x(x), _y(y), _z(row._z),
	  _speechPicture(row._speechPicture), _name(row._name), _box(box) {
	for (int i = 0; i < 4; i++)
		_blank[i] = row._blank[i];

	setException(row._exceptionMovement, row._exceptionStatics);
}

IAdviser *Employee::adviser() const {
	IAdviser *adviser = _system->server()->adviser(_adviserIndex);

	// the original reads the object without a test
	if (!adviser)
		error("The server has no adviser %d", _adviserIndex);

	return adviser;
}

// Employee_getWorkMode (10012B50)
int Employee::workMode() const {
	return adviser()->mode();
}

// the animation goes out of sight (the way of the pulse and of the switch off)
void Employee::hideAnimation() {
	AniObject *ani = this->ani();

	Barmalei::Ani::hide(ani);
	Barmalei::Ani::deleteQueue(ani);
	Barmalei::Ani::deleteQueue(ani);
	Barmalei::Ani::stopAnim(ani);
	Barmalei::Ani::stopAnimPlain(ani);
}

// Employee_setWorkMode (10012B90)
void Employee::setWorkMode(int mode) {
	if (!adviser()->mode()) {
		setPosition(_x, _y, _z);
		start(first());
	}

	switch (mode) {
	case 0:
		hideAnimation();
		break;

	case 1:
	case 2:
	case 3:
		break;

	default:
		error("Unknown work mode detected");
	}

	adviser()->setMode(mode);
}

// Employee_pulse (10012CB0)
void Employee::pulse() {
	if (workMode())
		AutoObject::pulse();
	else
		hideAnimation();
}

// Employee_refresh (10012D90)
void Employee::refresh() {
	if (workMode()) {
		setPosition(_x, _y, _z);
		start(first());
	}
}

// OfficeBlank_ctor (100130B0)
OfficeBlank::OfficeBlank(GameSystem *system, uint count) : _system(system), _count(count) {
	for (int i = 0; i < 6; i++)
		_background[i] = nullptr;
}

// OfficeBlank_attach (100131C0)
void OfficeBlank::attach(Employee *const *employees) {
	if (_attached)
		error("Must detach old employes");

	_employees = employees;
	_attached = true;

	for (int i = 0; i < 6; i++) {
		_background[i] = new PictureObject(_system->pictureObject(kBlankPictures[i], kCommonScene));
		_system->addPicture(_background[i]);
	}

	_marker = _system->pictureObject(kMarkerPicture, kCommonScene);

	_pictures.clear();

	for (uint i = 0; i < _count; i++) {
		for (int j = 0; j < 4; j++) {
			PictureObject *picture = new PictureObject(_system->pictureObject(_employees[i]->blank(j), kCommonScene));

			_system->addPicture(picture);
			_pictures.push_back(picture);
		}
	}
}

// OfficeBlank_detach (10013560)
void OfficeBlank::detach() {
	if (!_attached)
		return;

	for (int i = 0; i < 6; i++)
		_system->removePicture(_background[i]);

	for (uint i = 0; i < _pictures.size(); i++)
		_system->removePicture(_pictures[i]);

	_pictures.clear();
	_employees = nullptr;
	_attached = false;
}

// OfficeBlank_show (10013690)
void OfficeBlank::show() {
	if (!_attached)
		error("Can't work with NULL employes array");

	Core *core = _system->core();
	const Common::Point *places = _open ? kOpenPlaces : kFoldedPlaces;

	for (int i = 0; i < 6; i++) {
		core->drawPicture(_background[i], places[i].x, places[i].y);
		_background[i]->setPos(places[i].x, places[i].y);
		_background[i]->_z = kBlankZ[i];
	}

	for (uint i = 0; i < _pictures.size(); i++)
		_pictures[i]->setPos(kHiddenX, kHiddenY);

	if (!_open) {
		_marker->setPos(kHiddenX, kHiddenY);

		return;
	}

	const uint selected = _selected;
	const bool fired = _employees[selected]->workMode() == 0;
	PictureObject *picture = _pictures[4 * selected + (fired ? 1 : 0)];

	core->drawPicture(picture, kSelectedPlace.x, kSelectedPlace.y);
	picture->setPos(kSelectedPlace.x, kSelectedPlace.y);
	picture->_z = 20;

	uint place = 0;

	for (uint i = 0; i < _count; i++) {
		if (i == selected)
			continue;

		picture = _pictures[4 * i + 3 - (_employees[i]->workMode() != 0 ? 1 : 0)];

		core->drawPicture(picture, kOtherPlaces[place].x, kOtherPlaces[place].y);
		picture->setPos(kOtherPlaces[place].x, kOtherPlaces[place].y);
		picture->_z = 20;
		place++;
	}

	const int mode = _employees[selected]->workMode();

	if (mode < 0 || mode > 3)
		error("Unknown employee mode");

	core->drawPicture(_marker, kModeButtons[mode].x, kModeButtons[mode].y);

	TextFont *font = _system->font(kFontComic);
	IAdviser *adviser = _employees[selected]->adviser();

	font->_info._color = 0;
	drawTextBox(core, *font, kModeArea.rect(), _system->server()->text(kModeTexts[mode]).c_str());

	Common::Array<Common::String> lines;

	wrapText(*font, adviser->description().c_str(), kDescriptionArea._right - kDescriptionArea._left, lines);

	font->_info._color = 0;
	drawTextLines(core, *font, lines, kDescriptionArea.rect(), 0, 0);

	drawTextBox(core, *font, kNumberArea.rect(), Common::String::format("%d", adviser->salary()).c_str());
}

// OfficeBlank_checkModeSwitch (10013E20)
void OfficeBlank::checkModeSwitch(int x, int y) {
	for (int i = 0; i < 4; i++) {
		const int dx = kModeButtons[i].x - x;
		const int dy = kModeButtons[i].y - y;

		if (static_cast<uint>(dy * dy + dx * dx) < 900) {
			_employees[_selected]->setWorkMode(i);
			show();
		}
	}
}

// OfficeBlank_processPress (10013CF0)
void OfficeBlank::processPress(int x, int y) {
	if (!_attached)
		error("Can't work with NULL employes array");

	const int id = _system->objectAtPoint(x, y);

	for (uint i = 0; i < _count; i++) {
		if (id == _employees[i]->blank(3) || id == _employees[i]->blank(2)) {
			_selected = i;
			show();
		}
	}

	checkModeSwitch(x, y);

	const int hit = _system->objectAtPoint(x, y);

	if (hit == kFoldCard)
		_open = false;
	else if (hit == kOpenCard)
		_open = true;
}

// OfficeBlank_pointInSelectedPicture (10014010): the edges themselves are outside
bool OfficeBlank::pointInSelectedPicture(int x, int y) const {
	const PictureObject *picture = _pictures[4 * _selected];
	const int left = static_cast<int>(picture->_x);
	const int top = static_cast<int>(picture->_y);
	const Dims size = picture->getFullSize();

	return left < x && left + size.x > x && top < y && top + size.y > y;
}

// Office_ctor (100170C0)
Office::Office(GameSystem *system) : MScene(system, sceneDataScenes(kSlotOffice)) {
	for (int i = 0; i < 4; i++)
		_current[i] = nullptr;

	_blank.reset(new OfficeBlank(system, 4));
	_window.reset(new SpeechWin(system));
	_window->setColors(kWindowLines, kWindowFill);

	for (int i = 0; i < kEmployeeCount; i++) {
		Employee *employee = new Employee(system, kEmployeeRows[i], kHomes[i].x, kHomes[i].y, kBoxes[i].rect());

		_employees[i].reset(employee);

		for (int j = 0; j < kOfficeMoveCount; j++) {
			const AutoMoveRow &row = kOfficeMoves[i][j];

			employee->add(new AutoMove(employee->ani(), row._from, row._id, row._minDelay, row._maxDelay, row._weight));
		}
	}

	for (int i = 0; i < 6; i++)
		ambient().add(kAmbient[i]);

	ambient().setInterval(6, 30);
	ambient().enable(true);
}

// Office_dtor (10017510)
Office::~Office() {
}

bool Office::isExit(const Common::Point &point) const {
	return (dataScene() == kFinOffice && kFinExit.rect().contains(point)) || (dataScene() == kLeoOffice && kLeoExit.rect().contains(point));
}

// Office_start (10017A30)
void Office::start() {
	acceptEscape(false);
	startBackSound("of_bkg.wav");

	int first = 0;

	if (dataScene() == kLeoOffice)
		first = 4;
	else if (dataScene() != kFinOffice)
		error("Can't start unknown office");

	for (int i = 0; i < 4; i++)
		_current[i] = _employees[first + i].get();

	for (int i = 0; i < 4; i++)
		_current[i]->refresh();

	_speaker = 0;
}

// the common part of the two ways to open the window of an employee
void Office::openWindow(uint index, const Common::String &text, bool withAnswers) {
	Employee *employee = _current[index];

	employee->startException();
	_blank->select(index);
	_window->setMaxBox(employee->box().left, employee->box().top, employee->box().right, employee->box().bottom);
	_window->loadText(text.c_str());
	_window->setPicture(employee->speechPicture(), employee->adviser()->description().c_str());

	if (withAnswers) {
		for (uint i = 0; i < kAnswers; i++) {
			if (employee->adviser()->isAnswerAvailable(i))
				_window->addVariant(employee->adviser()->answerText(i).c_str());
		}
	}

	_window->layout();
	_speaker = index + 1;
	_countdown = kSpeakFrames;
}

// Office_processClick (10017B10)
void Office::processClick(const Common::Point &point) {
	if (_window->isShown())
		_window->processPress(point);

	if (_window->isShown() && _window->hovered()) {
		uint count = 0;
		uint answer;
		IAdviser *adviser = _current[_speaker - 1]->adviser();

		for (answer = 0; answer < kAnswers; answer++) {
			if (adviser->isAnswerAvailable(answer) && ++count == _window->hovered())
				break;
		}

		// the adviser and the answer share the word of the result
		setResult(((_current[_speaker - 1]->adviserIndex() & 0xFF) << 8) | (answer & 0xFF));
		setFinish(1);

		return;
	}

	if (_speaker)
		return;

	const int hit = _system->objectAtPoint(point.x, point.y);

	if (_blank->pointInSelectedPicture(point.x, point.y)) {
		const uint index = _blank->selected();

		openWindow(index, _current[index]->adviser()->greeting(), false);

		return;
	}

	int found = -1;

	for (int i = 0; i < 4; i++) {
		if (hit == _current[i]->ani()->_id)
			found = i;
	}

	if (found >= 0) {
		openWindow(found, _current[found]->adviser()->text(), true);

		return;
	}

	if (isExit(point)) {
		setResult(-1);
		setFinish(1);
	}
}

// Office_processRelease (10017F10)
void Office::processRelease(const Common::Point &point) {
	if (!_window->processRelease(point))
		return;

	uint speaker = 0;

	for (uint i = 0; i < 4; i++) {
		const AutoObject::State state = _current[i]->state();

		if (state == AutoObject::kException || state == AutoObject::kExceptionStart)
			speaker = i + 1;
	}

	if (speaker) {
		_current[speaker - 1]->stopException();
		_window->hide();
		_speaker = 0;
	}
}

// Office_processMessage (10017640)
void Office::handleMessage(const Message *message) {
	const Common::Point point(message->_x, message->_y);

	switch (message->_cmd) {
	case kMsgLoop: {
		if (_countdown)
			_countdown--;

		if (_speaker && _countdown == 1) {
			AniObject *ani = _current[_speaker - 1]->ani();

			Barmalei::Ani::stopAnimPlain(ani);
			Barmalei::Ani::gotoMovementEnd(ani);
		}

		for (int i = 0; i < 4; i++) {
			if (!_current[i])
				continue;

			_current[i]->pulse();

			// the original draws the window of an employee left in the exception state by an earlier visit
			if (_current[i]->state() == AutoObject::kException && _window->isConstructed())
				_window->pulse();
		}

		_blank->show();

		const Common::Point mouse(mouseX(), mouseY());
		const bool inExit = isExit(mouse);

		if (inExit && !_system->objectAtPoint(mouse.x, mouse.y) && !_speaker) {
			_system->hideCursor();

			PictureObject *picture = _system->pictureObject(kCursorPicture, kCommonScene);
			const Dims size = picture->getFullSize();

			_system->core()->drawPicture(picture, mouse.x - size.x / 2, mouse.y - size.y / 2);
		} else {
			_system->restoreCursor();
		}

		break;
	}

	case kMsgSceneStart:
		_countdown = 0;
		start();
		_blank->attach(_current);
		_blank->show();
		_window->attachObjects();
		break;

	case kMsgSceneStop:
		_blank->detach();
		_window->detachObjects();
		break;

	case kMsgLeftDown:
		if (!_speaker)
			_blank->processPress(point.x, point.y);

		processClick(point);
		break;

	case kMsgMouseMove:
		_window->processCursor(point);
		break;

	case kMsgEscape:
		if (_speaker) {
			_current[_speaker - 1]->stopException();
			_window->hide();
			_speaker = 0;
		} else {
			setResult(-1);
			setFinish(1);
		}

		break;

	case kMsgLeftUp:
		processRelease(point);
		break;

	default:
		break;
	}
}

} // End of namespace AniGames

} // End of namespace NGI
