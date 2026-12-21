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


#include "ngi/adv/anigames/model/gameclock.h"
#include "ngi/adv/anigames/resources.h"
#include "ngi/adv/anigames/ui/book.h"
#include "ngi/adv/anigames/ui/dialog.h"
#include "ngi/adv/anigames/ui/ui.h"

namespace NGI {

namespace AniGames {

namespace {

enum {
	kShadow = 4210752,
	kOuterLine = 14460520,
	kFill = 16631177,
	kInnerLine = 8866561,
	kPanel = 16769471,
	kTitleColor = 41730,
	kButtonSize = 30
};

enum {
	kIdMinimize = -5,
	kIdHelp = -4,
	kIdCancel = -3,
	kIdOk = -2
};

}

// Dialog_ctor (4089C0)
Dialog::Dialog(const Area &area, const char *textKey, int style) : Widget(nullptr, area, nullptr, textKey, true), _style(style) {
	if (ui()->gameClock())
		ui()->gameClock()->pause();

	ui()->app().redrawMain();
	ui()->frames().add(this, true);

	if (ui()->mainScreen())
		ui()->mainScreen()->addChild(this);

	_corner = ui()->resources().getImage(30);
	_plateLeft = ui()->resources().getImage(31);
	_plateRight = ui()->resources().getImage(32);
	_font = ui()->resources().getFont(0);
}

// Dialog_dtor (408C40)
Dialog::~Dialog() {
	delete _ok;
	_ok = nullptr;
	delete _cancel;
	_cancel = nullptr;
	delete _help;
	_help = nullptr;
	delete _minimize;
	_minimize = nullptr;

	ui()->frames().removeLast();

	if (ui()->gameClock())
		ui()->gameClock()->resume();
}

// Dialog_center (409130)
void Dialog::center(bool fullScreen) {
	int left = 217;
	int top = 3;
	int right = 968;
	int bottom = 724;

	if (fullScreen) {
		left = 0;
		top = 0;
		right = 1023;
		bottom = 767;
	}

	move(_area._left + (left + right + _area._left - _area._right) / 2, _area._top + (bottom + top + _area._top - _area._bottom) / 2);
}

// Dialog_layoutButtons (4093D0)
void Dialog::layoutButtons(int bottomGap, int rightGap) {
	const int y = _area._bottom - bottomGap - kButtonSize;
	int x = _area._right - rightGap - kButtonSize;

	if (_cancel) {
		_cancel->move(x, y);
		_cancel->resize(kButtonSize, kButtonSize);
	}

	if (_ok) {
		x -= 38;
		_ok->move(x, y);
		_ok->resize(kButtonSize, kButtonSize);
	}

	if (_help) {
		x -= 68;
		_help->move(x, y);
		_help->resize(kButtonSize, kButtonSize);
	}

	if (_minimize) {
		_minimize->move(x - 38, y);
		_minimize->resize(kButtonSize, kButtonSize);
	}
}

// Dialog_createButtons (4091F0)
void Dialog::createButtons() {
	if (_style & (kCenter | kCenterFull))
		center((_style & kCenterFull) != 0);

	if (_style & kCancel) {
		_cancel = new ImageButton(this, Area(), "tt_cancel", nullptr);
		_cancel->setPicture(34, 26);
		_cancel->setIndex(kIdCancel);
	}

	if (_style & kOk) {
		_ok = new ImageButton(this, Area(), "tt_ok", nullptr);
		_ok->setPicture(33, 26);
		_ok->setIndex(kIdOk);
	}

	if (_style & kHelp) {
		_help = new ImageButton(this, Area(), "tt_help", nullptr);
		_help->setPicture(35, 26);
		_help->setIndex(kIdHelp);
	}

	if (_style & kMinimize) {
		_minimize = new ImageButton(this, Area(), "tt_minim", nullptr);
		_minimize->setPicture(36, 26);
		_minimize->setIndex(kIdMinimize);
	}

	layoutButtons(21, 21);
}

// Dialog_onCommand (4091A0)
void Dialog::onCommand(Control *child, int code) {
	switch (child->index()) {
	case kIdMinimize:
		onMinimize();
		break;

	case kIdHelp:
		onHelp();
		break;

	case kIdCancel:
		onCancel();
		break;

	case kIdOk:
		onOk();
		break;

	default:
		break;
	}
}

// Dialog_onIdle (409470)
void Dialog::onHelp() {
	if (_helpText.empty())
		return;

	if (!TooltipPopup::instance())
		TooltipPopup::get();

	TooltipPopup::instance()->show(_helpText, _help ? _help->area() : _area);
}

// Dialog_close (408DA0)
void Dialog::close() {
	onClose();
	ui()->app().redrawMain();
}

// Dialog_onOk (4094A0)
void Dialog::onOk() {
	onAccepted();
	onClose();
	ui()->app().redrawMain();
}

// Dialog_onCancel (4094C0)
void Dialog::onCancel() {
	onCanceled();
	onClose();
	ui()->app().redrawMain();
}

// Dialog_onKeyDown (4090D0)
bool Dialog::onKeyDown(const KeyEvent &event) {
	if (!_active)
		return false;

	if (event._wParam != 13) {
		if (event._wParam != 27)
			return false;

		if (!_cancel || _cancel->enabled()) {
			onCancel();

			return true;
		}
	}

	if (!_ok || _ok->enabled()) {
		onOk();

		return true;
	}

	return false;
}

// Dialog_paint (408DB0)
void Dialog::paint() {
	Screen &screen = ui()->screen();
	const int left = _area._left;
	const int top = _area._top;
	const int right = _area._right;
	const int bottom = _area._bottom;

	if (_style & kFullScreen)
		screen.applyFx(0, 0, 0, 1023, 767);

	screen.rectangle(kShadow, right, top + 10, right + 10, bottom);
	screen.rectangle(kShadow, left + 10, bottom, right + 10, bottom + 10);
	screen.line(kOuterLine, left, top, right, top);
	screen.line(kOuterLine, left, bottom, right, bottom);
	screen.line(kOuterLine, left, top, left, bottom);
	screen.line(kOuterLine, right, top, right, bottom);
	screen.rectangle(kFill, left + 1, top + 1, right - 1, bottom - 1);

	for (int inset = 11; inset <= 12; inset++) {
		screen.line(kInnerLine, left + inset, top + inset, right - inset, top + inset);
		screen.line(kInnerLine, left + inset, bottom - inset, right - inset, bottom - inset);
		screen.line(kInnerLine, left + inset, top + inset, left + inset, bottom - inset);
		screen.line(kInnerLine, right - inset, top + inset, right - inset, bottom - inset);
	}

	screen.rectangle(kPanel, left + 13, top + 13, right - 13, bottom - 13);

	const int textWidth = screen.textWidth(_font, _text.c_str());
	const int fontHeight = _font->_info._height;
	const int plateX = _plateLeft->width() + left + 11;
	const int plateRight = textWidth + plateX + 20;
	const int plateY = top - 27;

	screen.line(kInnerLine, plateX, plateY, plateRight, plateY);
	screen.line(kInnerLine, plateX, plateY + 32, plateRight, plateY + 32);
	screen.rectangle(kFill, plateX, plateY + 1, plateRight, plateY + 31);

	_plateLeft->setOrigin(plateX - _plateLeft->width(), plateY);
	screen.putPicture(_plateLeft);
	_plateRight->setOrigin(plateRight, plateY);
	screen.putPicture(_plateRight);

	_font->_info._color = kTitleColor;
	screen.text(_font, _text.c_str(), plateX + 11, (2 * plateY + 32 - fontHeight) / 2 + 1);

	_corner->setOrigin(right - 83, top - 37);
	screen.putPicture(_corner);

	Control::paint();
}

} // End of namespace AniGames

} // End of namespace NGI
