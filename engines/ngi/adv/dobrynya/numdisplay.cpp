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
#include "ngi/ngi32.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/adv/popovich/framework.h"
#include "ngi/adv/dobrynya/framework.h"

namespace NGI {

namespace Dobrynya {

// ring_getCurrent (408280)
int Ring::getCurrent() const {
	return _items[_current];
}

// ring_next (408290)
void Ring::next() {
	if (_current >= _items.size() - 1)
		_current = 0;
	else
		_current++;
}

// ring_prev (4082B0)
void Ring::prev() {
	if (!_current)
		_current = _items.size();

	_current--;
}

// digit_init (408310)
void Digit::init(byte value, int x, int y, int field16) {
	_value = clamp(value);
	_x = x;
	_y = y;
	_ani = nullptr;
	_field16 = field16;
}

// digit_clamp (408350)
byte Digit::clamp(uint value) {
	if (value >= 10)
		return 0;

	return value;
}

// digit_draw (408370)
void Digit::draw() {
	if (_ani) {
		Movement *movement = _ani->currMovement();

		// guard: the original sets the frame without a test
		if (movement)
			movement->setCurFrame(_value - 1);

		_ani->show1(_x, _y, -1, 0);
		_ani->render();
		_ani->hide();
	} else {
		// guard: the original does not test the font
		if (!Popovich::g_debugFont._file)
			return;

		const Common::String text = Common::String::format("%i", _value);

		vrtPutText(&Popovich::g_debugFont, text.c_str(), _x, _y);
	}
}

// digit_setPos (408400)
void Digit::setPos(int x, int y) {
	_x = x;
	_y = y;
}

// digit_setValue (408420)
void Digit::setValue(byte value) {
	_value = clamp(value);
}

// digit_getValue (408440)
byte Digit::getValue() const {
	return _value;
}

// numDigits (408A70)
byte numDigits(int number) {
	byte digits = 1;
	int divisor = 10;

	// guard: the divisor goes round for the numbers over 10 to the power of 9
	while (divisor && number / divisor) {
		divisor = static_cast<int>(static_cast<uint>(divisor) * 10);
		digits++;
	}

	return digits;
}

// numDisplay_ctor (408450)
NumDisplay::NumDisplay() {
	init(0, 0, 0, 0, 1);
}

// numDisplay_dtor (4084B0)
NumDisplay::~NumDisplay() {
	_digits.clear();
	_ani = nullptr;
}

// numDisplay_init (408530)
void NumDisplay::init(int x, int y, int aniId, int number, int minDigits) {
	_x = x;
	_y = y;
	_aniId = aniId;
	_spacing = 10;
	_ani = nullptr;
	setNumber(number);

	if (minDigits != -1)
		setMinDigits(minDigits);
}

// numDisplay_draw (408580)
void NumDisplay::draw() {
	for (int i = 0; i < getDigitCount(); i++)
		_digits[i].draw();
}

// numDisplay_drawWrapper (408930)
void NumDisplay::drawWrapper() {
	draw();
}

// numDisplay_updatePositions (408610)
void NumDisplay::updatePositions() {
	int x = _x;

	for (int i = 0; i < getDigitCount(); i++) {
		_digits[i].setPos(x, _y);
		x += _spacing;
	}
}

// numDisplay_updateDigits (408670)
void NumDisplay::updateDigits() {
	int divisor = _divisor;

	for (int i = 0; i < getDigitCount(); i++) {
		int sum = 0;
		int weight = 10;

		for (int j = i - 1; j >= 0; j--) {
			sum += weight * _digits[j].getValue();
			weight *= 10;
		}

		_digits[i].setValue(static_cast<byte>(_number / divisor - sum));
		divisor /= 10;
	}
}

// numDisplay_setDigitCount (408750)
void NumDisplay::setDigitCount(byte count) {
	_digits.resize(count);

	_divisor = 1;

	for (int i = 1; i < getDigitCount(); i++)
		_divisor *= 10;

	updatePositions();
}

// numDisplay_bindAni (408900)
bool NumDisplay::bindAni(Scene *scene) {
	if (scene)
		_ani = scene->findAniObjectById(_aniId, -1);

	updatePositions();

	return true;
}

// numDisplay_setPos (408940)
void NumDisplay::setPos(int x, int y) {
	_x = x;
	_y = y;
	updatePositions();
}

// numDisplay_setNumber (408960)
void NumDisplay::setNumber(int number) {
	const byte digits = numDigits(number);

	if (getDigitCount() < digits)
		setDigitCount(digits);

	_number = number;
	updateDigits();
}

// numDisplay_setNumber2 (408A00)
void NumDisplay::setNumber2(int number) {
	setNumber(number);
}

// numDisplay_setMinDigits (4089A0)
bool NumDisplay::setMinDigits(byte count) {
	bool result = true;
	const byte digits = numDigits(_number);

	if (digits > count) {
		result = false;
		count = digits;
	}

	if (count != getDigitCount()) {
		setDigitCount(count);
		updateDigits();
	}

	return result;
}

// numDisplay_isAtLeast (408A10)
bool NumDisplay::isAtLeast(int number) const {
	return getNumber() >= number;
}

// numDisplay_isLess (408A30)
bool NumDisplay::isLess(int number) const {
	return getNumber() < number;
}

// numDisplay_getNumber (408A50)
int NumDisplay::getNumber() const {
	return _number;
}

// numDisplay_getDigitCount (408A60)
byte NumDisplay::getDigitCount() const {
	return _digits.size();
}

// numDisplay_getPos (408AB0)
Common::Point NumDisplay::getPos() const {
	return Common::Point(_x, _y);
}

// countdown_ctor (408AD0)
Countdown::Countdown() {
	init(0, 0, 0);
}

// countdown_init (408B20)
void Countdown::init(int time, int x, int y) {
	_time = time;
	_display.setNumber2(time / 1000);
	_display.setPos(x, y);
	_visible = 1;
}

// countdown_tick (408B80)
bool Countdown::tick(int ms) {
	if (_time <= 0) {
		_time = 0;
		_visible = _visible == 0;
		return false;
	}

	_time -= ms;
	_display.setNumber2(_time / 1000);

	if (_time < 10000)
		_visible = _visible == 0;

	return true;
}

// countdown_draw (408BF0)
void Countdown::draw() {
	if (!_visible)
		return;

	const Common::Point pos = _display.getPos();

	// guard: the original does not test the font
	if (Popovich::g_debugFont._file)
		vrtPutText(&Popovich::g_debugFont, "TIME LEFT", pos.x - 80, pos.y);

	_display.drawWrapper();
}

// countdown_bindAni (408C50)
bool Countdown::bindAni(Scene *scene) {
	return _display.bindAni(scene);
}

// countdown_isFinished (408C60)
bool Countdown::isFinished() const {
	return _time == 0;
}

// countdown_setTime (408C70)
void Countdown::setTime(int time) {
	if (time > 0) {
		_time = time;
		_visible = 1;
	}
}

// countdown_setPos (408C90)
void Countdown::setPos(int x, int y) {
	_display.setPos(x, y);
}

} // End of namespace Dobrynya

} // End of namespace NGI
