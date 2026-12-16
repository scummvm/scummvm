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
#include "ngi/objects.h"
#include "ngi/statics.h"
#include "ngi/ngi32.h"
#include "ngi/aw/lostpilots/framework.h"
#include "ngi/adv/popovich/framework.h"

namespace NGI {

namespace Lostpilots {

// the CString functions of MFC that HintScreen_setText uses: Delete and Insert clamp the index
static void stringDelete(Common::String &str, int index, int count) {
	if (index < 0 || index >= (int)str.size())
		return;

	str.erase(index, count);
}

static void stringInsert(Common::String &str, int index, const Common::String &insert) {
	if (index < 0)
		index = 0;

	if (index > (int)str.size())
		index = str.size();

	str.insertString(insert, index);
}

// HintScreen_ctorDefault (44EC30)
CHintScreen::CHintScreen() : _owner(nullptr), _x(0), _y(0), _font(nullptr), _delay(0) {
}

// HintScreen_ctor (44ECE0)
CHintScreen::CHintScreen(const Common::String &text, CAwButtonHint *owner, int x, int y, const FontInfo *font, int delay) :
		_text(text), _owner(owner), _x(x), _y(y), _font(font), _delay(delay) {
}

// HintScreen_update (44EE50)
int CHintScreen::update(int ms) {
	if (_delay > 0)
		_delay -= ms;

	return 0;
}

// HintScreen_handleMessage (44EE70)
int CHintScreen::handleMessage(Command *cmd, int parId) {
	if (_delay > 0 || cmd->_cmd != kCmdMessage || cmd->_messageNum != kMsgKeyDown)
		return 0;

	close();

	return 1;
}

// HintScreen_close (44EEA0)
void CHintScreen::close() {
	if (_owner)
		_owner->activate(0);

	getProject()->removeModal(this, 1);
}

// HintScreen_draw (44EED0)
int CHintScreen::draw(void *screen) {
	if (_font)
		Popovich::dialog_drawTextBox(_font, _lines.data(), _lines.size(), _x, _y, _x + 300, 0, 7, 3);

	return 0;
}

// HintScreen_setText (44EF10): the placeholder % takes the name of the key of the message
void CHintScreen::setText(int idMessage) {
	if (_text.empty() || !idMessage)
		return;

	CInputController *input = &getProject()->_inpCtl;
	const int index = input->findByMessage(idMessage);
	const Common::String keyName = input->getKeyName(index);
	int pos = -1;

	for (uint i = 0; i < _text.size(); i++) {
		if (_text[i] == '%') {
			pos = i;
			break;
		}
	}

	if (pos < 0)
		pos = keyName.size() + 1;

	stringDelete(_text, pos, 1);
	stringInsert(_text, pos, keyName);
}

// HintScreen_wrapText (44EFD0): the lines are NUL terminated parts of the text
void CHintScreen::wrapText() {
	const uint length = _text.size();

	if (!length)
		return;

	// the buffer of CString::GetBuffer: the separators are written into the text
	char *buffer = _text.begin();
	char *lineStart = buffer;
	char *candidate = buffer;
	char *space;

	buffer[length] = '\0';

	while (true) {
		space = strchr(candidate + 1, ' ');

		if (space)
			*space = '\0';

		if (ngiGetTextWidth(_font, lineStart) <= 286) {
			candidate = space;
		} else {
			_lines.push_back(lineStart);

			if (candidate == lineStart) {
				if (!space)
					break;

				*space = '\0';
				lineStart = space + 1;
				candidate = space + 1;
			} else {
				*candidate = '\0';
				lineStart = ++candidate;
			}
		}

		if (!space)
			break;

		*space = ' ';
	}

	if (*lineStart)
		_lines.push_back(lineStart);
}

// Logo_ctorDefault (44FFF0)
CLogo::CLogo() : _image1(nullptr), _image2(nullptr), _timeMs(0), _finished(0) {
}

// Logo_dtor (450040)
CLogo::~CLogo() {
	delete _image2;
	delete _image1;
}

// Logo_setImages (450190)
void CLogo::setImages(CAwPicture *image1, CFader *image2) {
	_image1 = image1;
	_image2 = image2;
}

// Logo_update (4500D0)
void CLogo::updateFrame(int ms) {
	if (!_image2)
		return;

	if (CFader_isFinished(_image2)) {
		if (_timeMs >= 0)
			_timeMs -= ms;
		else
			_finished = 1;
	} else {
		_image2->update(ms);
	}
}

// Logo_onFinish (450120)
int CLogo::update(int ms) {
	if (_finished)
		getProject()->removeModal(this, 1);

	return _finished;
}

// Logo_draw (450140)
int CLogo::draw(void *screen) {
	WinPoint origin;

	origin.x = 0;
	origin.y = 0;

	_image1->draw(screen, &origin);

	origin.x = 0;
	origin.y = 0;

	return _image2->draw(screen, &origin);
}

// Logo_handleMessage (4501B0)
int CLogo::handleMessage(Command *cmd, int parId) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	if (cmd->_messageNum != kMsgLButtonDown) {
		if (cmd->_messageNum == kMsgKeyDown) {
			if (cmd->_param != 8 && cmd->_param != 10)
				return 0;
		} else if (cmd->_messageNum != kMsgRButtonDown2004) {
			return 0;
		}
	}

	_finished = 1;

	return 1;
}

// Logo_unload (450210)
int CLogo::unload() {
	int result = 0;

	if (_image1)
		result = _image1->unload();

	if (_image2)
		result = _image2->unload();

	return result;
}

// Logo_load (450240)
int CLogo::load() {
	int result = 0;

	if (_image1)
		result = _image1->load();

	if (_image2)
		result = _image2->unload();

	return result;
}

// FpsIndicator_ctorDefault (489BB0)
CFpsIndicator::CFpsIndicator() : _delay(1000), _lastTime(g_system->getMillis()), _putCount(0), _loopCount(0) {
	VisibleObject_setVisibleFlag(this, 0);
	Common::strlcpy(_text, "fps=??", sizeof(_text));
}

// FpsIndicator_serialize (489D60)
int CFpsIndicator::serialize(GameVar *node, int save, int flag) {
	CVisibleObject::serialize(node, save, flag);

	Serializable_int(node, save, "dwDelay", _delay);

	return _delay;
}

// FpsIndicator_update (489CB0)
int CFpsIndicator::update(int ms) {
	if (!VisibleObject_getVisible(this))
		return 0;

	++_loopCount;

	if (g_system->getMillis() - _lastTime >= _delay) {
		const uint32 elapsed = g_system->getMillis() - _lastTime;

		if (elapsed) {
			Common::sprintf_s(_text, "fps: put=%i,loop=%i", 1000 * _putCount / elapsed, 1000 * _loopCount / elapsed);
		}

		_lastTime = g_system->getMillis();
		_putCount = 0;
		_loopCount = 0;
	}

	return 1;
}

// FpsIndicator_draw (489C50)
int CFpsIndicator::draw(void *screen, const WinPoint *offset) {
	if (!VisibleObject_getVisible(this))
		return 0;

	const WinPoint topLeft = Region_getTopLeft(this);

	drawText(_text, topLeft.x, topLeft.y);

	return ++_putCount;
}

// AwButtonHint_ctorDefault (485C00)
CAwButtonHint::CAwButtonHint() : _delay(0) {
}

// AwButtonHint_ctorCopy (485D10): the action ids are not copied
CAwButtonHint::CAwButtonHint(const CAwButtonHint &src) : CAwButton(src), _delay(src._delay), _hintText(src._hintText) {
}

// AwButtonHint_clone (485C90)
CGameObject *CAwButtonHint::clone() {
	return new CAwButtonHint(*this);
}

// AwButtonHint_serialize (485FB0)
int CAwButtonHint::serialize(GameVar *node, int save, int flag) {
	CAwButton::serialize(node, save, flag);

	if (save) {
		Serializable_setString(node, "sHintText", _hintText.c_str());
		Serializable_saveIntArray(node, "m_aActionIds", _actionIds);
		_delay = 0;

		return _delay;
	}

	const char *text = node->getAttrAsString("sHintText");

	_hintText = text ? text : "";

	GameVar *ids = node->getChildByAttrString("sName", "aActionIds");

	if (ids) {
		for (GameVar *child = ids->_subVars; child; child = child->_nextVarObj)
			_actionIds.push_back(child->getAttrAsInt("nId"));
	}

	_delay = 0;

	return _delay;
}

// AwButtonHint_update (485E30): a pressed hint button opens the hint screen
int CAwButtonHint::update(int ms) {
	if ((_btnFlags & 8) && !hasMovement()) {
		CScene *scene = getCurrentScene();
		WinPoint scroll;

		scene->getScrollPos(&scroll);

		WinPoint pos;

		getPosition(&pos);

		const int y = pos.y - scroll.y;
		int x = pos.x - scroll.x - 150;

		if (x + 300 > getProject()->getScreenSize().x)
			x = getProject()->getScreenSize().x - 300;

		CHintScreen *hint = new CHintScreen(_hintText, this, x, y, getProject()->getFontInfo2(), _delay);

		for (uint i = 0; i < _actionIds.size(); i++)
			hint->setText(_actionIds[i]);

		hint->wrapText();
		getProject()->pushModal(hint, 1);

		_delay = 0;
		_btnFlags &= ~8;
	}

	return CPhysicalObject::update(ms);
}

// AwButtonHint_postLoad (486120)
int CAwButtonHint::postLoad() {
	if (_idVis) {
		if (!_ani)
			load();

		if (_ani) {
			const int id = _curStateId == 0 ? _idAnimto0 : _idAnimto1;
			Movement *movement = id ? _ani->getMovement((int16)id) : nullptr;

			if ((_curStateId == 0 || _curStateId == 1) && movement && _ani->currStatics() != movement->_nextStatic)
				startMovement(id);
		}
	}

	return 1;
}

// AwButtonHint_press (4861D0)
int CAwButtonHint::activate(int invId) {
	if (!CAwButton::activate(invId))
		return 0;

	resetToStatics();

	if (_curStateId == 1)
		_btnFlags |= 8;
	else
		startMovement(_idAnimto0);

	return 1;
}

// AwButtonHint_onMessage (486230): the message 100 presses the button and a hero talks the hint
int CAwButtonHint::handleMessage(Command *cmd, int parId) {
	if (cmd->_cmd != kCmdMessage || cmd->_messageNum != 100 || !activate(cmd->_auxParam))
		return 0;

	_delay = cmd->_invId;

	CScene *scene = getCurrentScene();
	CGameObject *object = scene->findActiveObjectById(cmd->_param);

	if (object && object->getId() == cmd->_param)
		static_cast<CHeroBase *>(object)->goIdle();
	else
		static_cast<CHeroBase *>(scene->getCurrentHero())->goIdle();

	return 1;
}

} // End of namespace Lostpilots

} // End of namespace NGI
