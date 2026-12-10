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

#include "common/scummsys.h"
#include "common/system.h"
#include "common/rect.h"
#include "common/textconsole.h"
#include "common/translation.h"
#include "graphics/pixelformat.h"
#include "gui/widget.h"
#include "gui/gui-manager.h"

#include "gui/ThemeEval.h"

#include "gui/dialog.h"
#include "gui/widgets/popup.h"
#include "gui/widgets/scrollcontainer.h"

namespace GUI {

Widget::Widget(GuiObject *boss, int x, int y, int w, int h, bool scale, const Common::U32String &tooltip)
	: GuiObject(x, y, w, h, scale), _type(0), _boss(boss), _tooltip(tooltip),
	  _flags(0), _hasFocus(false), _state(ThemeEngine::kStateEnabled) {
	init();
}

Widget::Widget(GuiObject *boss, int x, int y, int w, int h, const Common::U32String &tooltip)
	: Widget(boss, x, y, w, h, false, tooltip) {
}

Widget::Widget(GuiObject *boss, const Common::String &name, const Common::U32String &tooltip)
	: GuiObject(name), _type(0), _boss(boss), _tooltip(tooltip),
	  _flags(0), _hasFocus(false), _state(ThemeEngine::kStateDisabled) {
	init();
}

void Widget::init() {
	_next = _boss->addChild(this);
	_needsRedraw = true;
}

Widget::~Widget() {
	delete _next;
	_next = nullptr;
}

void Widget::setFlags(int flags) {
	updateState(_flags, _flags | flags);
	_flags |= flags;
}

void Widget::clearFlags(int flags) {
	updateState(_flags, _flags & ~flags);
	_flags &= ~flags;
}

bool Widget::hasKeyboardFocusableChild() {
	for (Widget *w = _firstWidget; w; w = w->_next) {
		if (!w->isVisible())
			continue;
		if ((w->wantsKeyboardFocus() && w->isEnabled()) || w->hasKeyboardFocusableChild())
			return true;
	}
	return false;
}

void Widget::receivedFocus() {
	_hasFocus = true;
	if (showsFocusAsHighlight()) {
		updateState(_flags, _flags);
		markAsDirty();
	}
	receivedFocusWidget();
}

void Widget::lostFocus() {
	_hasFocus = false;
	if (showsFocusAsHighlight()) {
		updateState(_flags, _flags);
		markAsDirty();
	}
	lostFocusWidget();
}

void Widget::updateState(int oldFlags, int newFlags) {
	if (newFlags & WIDGET_ENABLED) {
		_state = ThemeEngine::kStateEnabled;
		if ((newFlags & WIDGET_HILITED) || (_hasFocus && showsFocusAsHighlight()))
			_state = ThemeEngine::kStateHighlight;
		if (newFlags & WIDGET_PRESSED)
			_state = ThemeEngine::kStatePressed;
	} else {
		_state = ThemeEngine::kStateDisabled;
	}
}

void Widget::markAsDirty() {
	_needsRedraw = true;

	Widget *w = _firstWidget;
	while (w) {
		w->markAsDirty();
		w = w->next();
	}
}

void Widget::draw() {
	Common::Rect oldClip;
	if (!isVisible() || !_boss->isVisible())
		return;

	bool needsRedraw = _needsRedraw;
	if (needsRedraw) {
		int oldX = _x, oldY = _y;

		// Account for our relative position in the dialog
		_x = getAbsX();
		_y = getAbsY();

		Common::Rect activeRect = g_gui.theme()->getClipRect();
		Common::Rect clip = _boss->getClipRect().findIntersectingRect(activeRect);
		if (g_gui.useRTL()) {
			_x = g_system->getOverlayWidth() - _x - _w;
			clip.moveTo(_x, clip.top);
		}
		oldClip = g_gui.theme()->swapClipRect(clip);

		// Now perform the actual widget draw
		drawWidget();
		if (_flags & WIDGET_INVALID_FRAME)
			g_gui.theme()->drawInvalidFrame(Common::Rect(_x, _y, _x + _w, _y + _h));

		_x = oldX;
		_y = oldY;

		_needsRedraw = false;
	}

	// Draw all children
	Widget *w = _firstWidget;
	while (w) {
		w->draw();
		w = w->_next;
	}
	if (needsRedraw) {
		g_gui.theme()->swapClipRect(oldClip);
	}
}

Widget *Widget::findWidgetInChain(Widget *w, int x, int y) {
	while (w) {
		// Stop as soon as we find a widget that contains the point (x,y)
		if (x >= w->_x && x < w->_x + w->getWidth() && y >= w->_y && y < w->_y + w->getHeight())
			break;
		w = w->_next;
	}
	if (w)
		w = w->findWidget(x - w->_x, y - w->_y);
	return w;
}

Widget *Widget::findWidgetInChain(Widget *w, const char *name) {
	while (w) {
		if (w->_name == name) {
			return w;
		}
		w = w->_next;
	}
	return nullptr;
}

Widget *Widget::findWidgetInChain(Widget *w, uint32 type) {
	while (w) {
		if (w->_type == type) {
			return w;
		}
		w = w->_next;
	}
	return nullptr;
}

bool Widget::containsWidgetInChain(Widget *w, Widget *search) {
	while (w) {
		if (w == search || w->containsWidget(search))
			return true;
		w = w->_next;
	}
	return false;
}

void Widget::setInvalidMark(bool show) {
	if (((_flags & WIDGET_INVALID_FRAME) != 0) == show)
		return;
	if (show)
		setFlags(WIDGET_INVALID_FRAME);
	else
		clearFlags(WIDGET_INVALID_FRAME);
	markAsDirty();
	// Optional theme indications may extend beyond the control's background.
	g_gui.scheduleTopDialogRedraw();
}

void Widget::setEnabled(bool e) {
	if ((_flags & WIDGET_ENABLED) != e) {
		if (e)
			setFlags(WIDGET_ENABLED);
		else
			clearFlags(WIDGET_ENABLED);

		markAsDirty();
	}
}

bool Widget::isEnabled() const {
	return ((_flags & WIDGET_ENABLED) != 0);
}

void Widget::setVisible(bool e) {
	bool currentlyVisible = !(_flags & WIDGET_INVISIBLE);
	if (currentlyVisible != e) {
		if (e) {
			clearFlags(WIDGET_INVISIBLE);
			markAsDirty();
		} else {
			setFlags(WIDGET_INVISIBLE);
			// When becoming invisible the whole dialog must be redrawn
			// to hide the widgets
			g_gui.scheduleTopDialogRedraw();
		}
	}
}

bool Widget::isVisible() const {
	return !(_flags & WIDGET_INVISIBLE);
}

bool Widget::useRTL() const {
	return _useRTL;
}

uint8 Widget::parseHotkey(const Common::U32String &label) {
	if (!label.contains('~'))
		return 0;

	int state = 0;
	uint8 hotkey = 0;

	for (uint i = 0; i < label.size() && state != 3; i++) {
		switch (state) {
		case 0:
			if (label[i] == '~')
				state = 1;
			break;
		case 1:
			if (label[i] != '~') {
				state = 2;
				hotkey = label[i];
			} else
				state = 0;
			break;
		case 2:
			if (label[i] == '~')
				state = 3;
			else
				state = 0;
			break;
		default:
			break;
		}
	}

	if (state == 3)
		return hotkey;

	return 0;
}

Common::U32String Widget::cleanupHotkey(const Common::U32String &label) {
	Common::U32String res("");

	for (const auto &itr : label) {
		if (itr != '~') {
			res += itr;
		}
	}

	return res;
}

void Widget::read(const Common::U32String &str) {
	if (ConfMan.hasKey("tts_enabled", "scummvm") &&
			ConfMan.getBool("tts_enabled", "scummvm")) {
		Common::TextToSpeechManager *ttsMan = g_system->getTextToSpeechManager();
		if (ttsMan == nullptr)
			return;
		ttsMan->say(str);
	}
}

void Widget::readDescription() {
	Common::U32String description = getSpokenDescription();
	if (!description.empty())
		read(description);
}

Common::U32String Widget::findTextBeside(bool before) const {
	// Find the nearest sibling text on the wanted side whose height spans
	// this widget's vertical centre
	const int centre = _y + _h / 2;
	const Widget *best = nullptr;
	Common::U32String bestText;

	for (const Widget *w = _boss->_firstWidget; w; w = w->_next) {
		if (w == this || !w->isVisible())
			continue;
		if (centre < w->_y || centre >= w->_y + w->_h)
			continue;
		if (before ? (w->_x >= _x) : (w->_x <= _x))
			continue;
		if (best && (before ? (w->_x <= best->_x) : (w->_x >= best->_x)))
			continue;

		Common::U32String text;
		if (w->_type == kStaticTextWidget)
			text = static_cast<const StaticTextWidget *>(w)->getLabel();
		else if (w->_type == kGraphicsWidget)
			text = w->_tooltip;
		else
			continue;

		if (text.empty())
			continue;
		best = w;
		bestText = text;
	}

	return bestText;
}

Common::U32String Widget::findSpokenLabel() const {
	return findTextBeside(true);
}

Common::U32String Widget::findSpokenValue() const {
	return findTextBeside(false);
}

Common::U32String Widget::composeSpokenDescription(const Common::U32String &label, const Common::U32String &kind,
                                                   const Common::U32String &value) const {
	Common::U32String description;
	if (!label.empty())
		description = label;
	else if (!_tooltip.empty())
		description = _tooltip;

	// The kind of control alone names a widget without label or tooltip
	if (!kind.empty()) {
		if (!description.empty())
			description += Common::U32String(", ");
		description += kind;
	}

	if (!value.empty())
		description += Common::U32String(", ") + value;

	// The tooltip says what the widget is for, unless it already named it
	if (!label.empty() && !_tooltip.empty() && _tooltip != label)
		description += Common::U32String(", ") + _tooltip;

	return description;
}

#pragma mark -

StaticTextWidget::StaticTextWidget(GuiObject *boss, int x, int y, int w, int h, bool scale, const Common::U32String &text, Graphics::TextAlign align, const Common::U32String &tooltip, ThemeEngine::FontStyle font, Common::Language lang, bool useEllipsis)
	: Widget(boss, x, y, w, h, scale, tooltip) {
	setFlags(WIDGET_ENABLED);
	_type = kStaticTextWidget;
	_label = text;
	_align = Graphics::convertTextAlignH(align, g_gui.useRTL() && _useRTL);
	setFont(font, lang);
	_fontColor = ThemeEngine::FontColor::kFontColorNormal;
	_useEllipsis = useEllipsis;
}

StaticTextWidget::StaticTextWidget(GuiObject *boss, int x, int y, int w, int h, const Common::U32String &text, Graphics::TextAlign align, const Common::U32String &tooltip, ThemeEngine::FontStyle font, Common::Language lang, bool useEllipsis)
	: StaticTextWidget(boss, x, y, w, h, false, text, align, tooltip, font, lang, useEllipsis) {
}

StaticTextWidget::StaticTextWidget(GuiObject *boss, const Common::String &name, const Common::U32String &text, const Common::U32String &tooltip, ThemeEngine::FontStyle font, Common::Language lang, bool useEllipsis)
	: Widget(boss, name, tooltip) {
	setFlags(WIDGET_ENABLED | WIDGET_CLEARBG);
	_type = kStaticTextWidget;
	_label = text;
	_align = Graphics::kTextAlignInvalid;
	setFont(font, lang);
	_fontColor = ThemeEngine::FontColor::kFontColorNormal;
	_useEllipsis = useEllipsis;
}

void StaticTextWidget::setValue(int value) {
	_label = Common::String::format("%d", value);
}

void StaticTextWidget::setLabel(const Common::U32String &label) {
	if (_label != label) {
		_label = label;

		markAsDirty();
	}
}

void StaticTextWidget::setAlign(Graphics::TextAlign align) {
	align = Graphics::convertTextAlignH(align, g_gui.useRTL() && _useRTL);
	if (_align != align){
		_align = align;

		markAsDirty();
	}
}

void StaticTextWidget::setFontColor(const ThemeEngine::FontColor color) {
	_fontColor = color;
}

void StaticTextWidget::reflowLayout() {
	Widget::reflowLayout();

	if (_align == Graphics::kTextAlignInvalid) {
		setAlign(g_gui.xmlEval()->getWidgetTextHAlign(_name));
	}
}

void StaticTextWidget::drawWidget() {
	g_gui.theme()->drawText(
			Common::Rect(_x, _y, _x + _w, _y + _h),
			_label, _state, _align, ThemeEngine::kTextInversionNone, 0, _useEllipsis, _font, _fontColor
	);
}

void StaticTextWidget::setFont(ThemeEngine::FontStyle font, Common::Language lang) {
	_font = font;

	if (lang == Common::UNK_LANG)
		return;

	if (g_gui.theme()->loadExtraFont(font, lang))
		_font = GUI::ThemeEngine::kFontStyleLangExtra;
}

#pragma mark -

ButtonWidget::ButtonWidget(GuiObject *boss, int x, int y, int w, int h, bool scale, const Common::U32String &label, const Common::U32String &tooltip, uint32 cmd, uint8 hotkey, const Common::U32String &lowresLabel)
	: StaticTextWidget(boss, x, y, w, h, scale, cleanupHotkey(label), Graphics::kTextAlignCenter, tooltip), CommandSender(boss),
	  _cmd(cmd), _hotkey(hotkey), _duringPress(false) {
	_lowresLabel = cleanupHotkey(lowresLabel);

	if (hotkey == 0) {
		_highresHotkey = parseHotkey(label);
		_hotkey = _highresHotkey;
		_lowresHotkey = parseHotkey(lowresLabel);
	} else {
		_highresHotkey = hotkey;
		_lowresHotkey = hotkey;
	}

	setFlags(WIDGET_ENABLED | WIDGET_CLEARBG);
	_type = kButtonWidget;
}

ButtonWidget::ButtonWidget(GuiObject *boss, int x, int y, int w, int h, const Common::U32String &label, const Common::U32String &tooltip, uint32 cmd, uint8 hotkey, const Common::U32String &lowresLabel)
	: ButtonWidget(boss, x, y, w, h, false, label, tooltip, cmd, hotkey, lowresLabel) {
}

ButtonWidget::ButtonWidget(GuiObject *boss, const Common::String &name, const Common::U32String &label, const Common::U32String &tooltip, uint32 cmd, uint8 hotkey, const Common::U32String &lowresLabel)
	: StaticTextWidget(boss, name, cleanupHotkey(label), tooltip), CommandSender(boss),
	  _cmd(cmd), _hotkey(hotkey), _duringPress(false) {
	_lowresLabel = cleanupHotkey(lowresLabel);

	if (hotkey == 0) {
		_highresHotkey = parseHotkey(label);
		_hotkey = _highresHotkey;
		_lowresHotkey = parseHotkey(lowresLabel);
	} else {
		_highresHotkey = hotkey;
		_lowresHotkey = hotkey;
	}

	setFlags(WIDGET_ENABLED | WIDGET_CLEARBG);
	_type = kButtonWidget;
}

void ButtonWidget::getMinSize(int &minWidth, int &minHeight) {
	const Graphics::Font &font = g_gui.getFont(_font);

	minWidth  = font.getStringWidth(_label);
	minHeight = font.getFontHeight();
}

void ButtonWidget::handleMouseUp(int x, int y, int button, int clickCount) {
	if (isEnabled() && _duringPress && x >= 0 && x < _w && y >= 0 && y < _h) {
		setUnpressedState();
		sendCommand(_cmd, 0);
	}
	_duringPress = false;
}

void ButtonWidget::handleMouseDown(int x, int y, int button, int clickCount) {
	_duringPress = true;
	setPressedState();
}

static bool isActivationKey(const Common::KeyState &state, bool allowReturn) {
	if (state.flags & (Common::KBD_CTRL | Common::KBD_ALT | Common::KBD_META))
		return false;
	if (state.keycode == Common::KEYCODE_SPACE)
		return true;
	return allowReturn && (state.keycode == Common::KEYCODE_RETURN || state.keycode == Common::KEYCODE_KP_ENTER);
}

bool ButtonWidget::handleKeyDown(Common::KeyState state) {
	// The command may close the dialog, so nothing is touched afterwards
	if (isEnabled() && isActivationKey(state, true)) {
		sendCommand(_cmd, 0);
		return true;
	}
	return false;
}

void ButtonWidget::drawWidget() {
	g_gui.theme()->drawButton(Common::Rect(_x, _y, _x + _w, _y + _h), getLabel(), _state, getFlags());
}

Common::U32String ButtonWidget::getSpokenDescription() const {
	// I18N: Spoken by text-to-speech for the kind of control a button is
	return composeSpokenDescription(_label, _c("button", "text-to-speech"));
}

void ButtonWidget::setLabel(const Common::U32String &label) {
	StaticTextWidget::setLabel(cleanupHotkey(label));
}

void ButtonWidget::setLabel(const Common::String &label) {
	ButtonWidget::setLabel(Common::U32String(label));
}

void ButtonWidget::setLowresLabel(const Common::U32String &label) {
	_lowresLabel = cleanupHotkey(label);
}

const Common::U32String &ButtonWidget::getLabel() {
	bool useLowres = false;
	if (!_lowresLabel.empty())
		useLowres = g_gui.useLowResGUI();
	_hotkey = useLowres ? _lowresHotkey : _highresHotkey;
	return useLowres ? _lowresLabel : _label;
}

ButtonWidget *addClearButton(GuiObject *boss, const Common::String &name, uint32 cmd, int x, int y, int w, int h, bool scale) {
	ButtonWidget *button;

#ifndef DISABLE_FANCY_THEMES
	if (g_gui.xmlEval()->getVar("Globals.ShowSearchPic") == 1 && g_gui.theme()->supportsImages()) {
		if (!name.empty())
			button = new PicButtonWidget(boss, name, _("Clear value"), cmd);
		else
			button = new PicButtonWidget(boss, x, y, w, h, scale, _("Clear value"), cmd);
		((PicButtonWidget *)button)->setGfxFromTheme(ThemeEngine::kImageEraser);
	} else
#endif
		if (!name.empty())
			button = new ButtonWidget(boss, name, Common::U32String("C"), _("Clear value"), cmd);
		else
			button = new ButtonWidget(boss, x, y, w, h, scale, Common::U32String("C"), _("Clear value"), cmd);

	return button;
}

void ButtonWidget::setHighLighted(bool enable) {
	(enable) ? setFlags(WIDGET_HILITED) : clearFlags(WIDGET_HILITED);
	markAsDirty();
}

void ButtonWidget::setPressedState() {
	setFlags(WIDGET_PRESSED);
	clearFlags(WIDGET_HILITED);
	markAsDirty();
}

void ButtonWidget::setUnpressedState() {
	clearFlags(WIDGET_PRESSED);
	markAsDirty();
}

#pragma mark -

DropdownButtonWidget::DropdownButtonWidget(GuiObject *boss, int x, int y, int w, int h, bool scale, const Common::U32String &label, const Common::U32String &tooltip, uint32 cmd, uint8 hotkey, const Common::U32String &lowresLabel) :
		ButtonWidget(boss, x, y, w, h, scale, label, tooltip, cmd, hotkey, lowresLabel) {
	setFlags(getFlags() | WIDGET_TRACK_MOUSE);

	reset();
}

DropdownButtonWidget::DropdownButtonWidget(GuiObject *boss, int x, int y, int w, int h, const Common::U32String &label, const Common::U32String &tooltip, uint32 cmd, uint8 hotkey, const Common::U32String &lowresLabel) :
		DropdownButtonWidget(boss, x, y, w, h, false, label, tooltip, cmd, hotkey, lowresLabel) {
}

DropdownButtonWidget::DropdownButtonWidget(GuiObject *boss, const Common::String &name, const Common::U32String &label, const Common::U32String &tooltip, uint32 cmd, uint8 hotkey, const Common::U32String &lowresLabel) :
		ButtonWidget(boss, name, label, tooltip, cmd, hotkey, lowresLabel) {
	setFlags(getFlags() | WIDGET_TRACK_MOUSE);

	reset();
}

void DropdownButtonWidget::reset() {
	_inDropdown = false;
	_inButton   = false;
	_dropdownWidth = g_gui.xmlEval()->getVar("Globals.DropdownButton.Width", 13);
}

bool DropdownButtonWidget::isInDropDown(int x, int y) const {
	Common::Rect dropdownRect(_w - _dropdownWidth, 0, _w, _h);
	return dropdownRect.contains(x, y);
}

void DropdownButtonWidget::handleMouseMoved(int x, int y, int button) {
	if (_entries.empty()) {
		return;
	}

	// Detect which part of the button the cursor is over
	bool inDropdown = isInDropDown(x, y);
	bool inButton   = Common::Rect(_w, _h).contains(x, y) && !inDropdown;

	if (inDropdown != _inDropdown) {
		_inDropdown = inDropdown;
		markAsDirty();
	}

	if (inButton != _inButton) {
		_inButton = inButton;
		markAsDirty();
	}
}

void DropdownButtonWidget::handleMouseUp(int x, int y, int button, int clickCount) {
	if (isEnabled() && !_entries.empty() && _duringPress && isInDropDown(x, y)) {
		openDropdown(x + getAbsX(), y + getAbsY());

		setUnpressedState();
		_duringPress = false;
	} else {
		ButtonWidget::handleMouseUp(x, y, button, clickCount);
	}
}

void DropdownButtonWidget::openDropdown(int clickX, int clickY) {
	PopUpDialog popupDialog(this, "DropdownDialog", clickX, clickY);
	popupDialog.setPosition(getAbsX(), getAbsY() + _h);
	popupDialog.setLineHeight(_h);
	popupDialog.setPadding(_dropdownWidth, _dropdownWidth);

	for (uint i = 0; i < _entries.size(); i++) {
		popupDialog.appendEntry(_entries[i].label);
	}

	int newSel = popupDialog.runModal();
	if (newSel != -1) {
		sendCommand(_entries[newSel].cmd, 0);
	}
}

bool DropdownButtonWidget::handleKeyDown(Common::KeyState state) {
	// Down opens the list of entries, Space and Return press the button
	if (isEnabled() && !_entries.empty() && state.keycode == Common::KEYCODE_DOWN &&
			!(state.flags & (Common::KBD_CTRL | Common::KBD_META))) {
		openDropdown(-1, -1);
		return true;
	}
	return ButtonWidget::handleKeyDown(state);
}

void DropdownButtonWidget::reflowLayout() {
	ButtonWidget::reflowLayout();

	reset();
}

void DropdownButtonWidget::getMinSize(int &minWidth, int &minHeight) {
	ButtonWidget::getMinSize(minWidth, minHeight);

	if (minWidth >= 0) {
		minWidth += _dropdownWidth * 2;
	}
}

void DropdownButtonWidget::appendEntry(const Common::U32String &label, uint32 cmd) {
	Entry e;
	e.label = label;
	e.cmd = cmd;
	_entries.push_back(e);
}

void DropdownButtonWidget::clearEntries() {
	_entries.clear();
}

void DropdownButtonWidget::drawWidget() {
	if (_entries.empty()) {
		// Degrade to a regular button
		g_gui.theme()->drawButton(Common::Rect(_x, _y, _x + _w, _y + _h), getLabel(), _state);
	} else {
		// The theme only highlights the part under the mouse
		const bool inButton = _inButton || (_hasFocus && !_inDropdown);
		g_gui.theme()->drawDropDownButton(Common::Rect(_x, _y, _x + _w, _y + _h), _dropdownWidth, getLabel(),
										  _state, inButton, _inDropdown, (g_gui.useRTL() && _useRTL));
	}
}

#pragma mark -

PicButtonWidget::PicButtonWidget(GuiObject *boss, int x, int y, int w, int h, bool scale, const Common::U32String &tooltip, uint32 cmd, uint8 hotkey)
	: ButtonWidget(boss, x, y, w, h, scale, Common::U32String(), tooltip, cmd, hotkey),
	  _showButton(true) {
	Common::fill(_alphaType, _alphaType + ARRAYSIZE(_alphaType), Graphics::ALPHA_OPAQUE);
	setFlags(WIDGET_ENABLED | WIDGET_CLEARBG);
	_type = kButtonWidget;
}

PicButtonWidget::PicButtonWidget(GuiObject *boss, int x, int y, int w, int h, const Common::U32String &tooltip, uint32 cmd, uint8 hotkey)
	: PicButtonWidget(boss, x, y, w, h, false, tooltip, cmd, hotkey) {
}

PicButtonWidget::PicButtonWidget(GuiObject *boss, const Common::String &name, const Common::U32String &tooltip, uint32 cmd, uint8 hotkey)
	: ButtonWidget(boss, name, Common::U32String(), tooltip, cmd, hotkey),
	  _showButton(true) {
	Common::fill(_alphaType, _alphaType + ARRAYSIZE(_alphaType), Graphics::ALPHA_OPAQUE);
	setFlags(WIDGET_ENABLED | WIDGET_CLEARBG);
	_type = kButtonWidget;
}

PicButtonWidget::~PicButtonWidget() {
}

void PicButtonWidget::setGfx(Common::SharedPtr<Graphics::ManagedSurface> &gfx, int statenum) {
	_gfx[statenum].reset();

	if (!gfx || !gfx->getPixels())
		return;

	if (!isVisible() || !_boss->isVisible())
		return;

	_alphaType[statenum] = gfx->detectAlpha();
	_gfx[statenum] = gfx;
}

void PicButtonWidget::setGfx(const Graphics::Surface *gfx, int statenum, bool scale) {
	if (gfx->format.isCLUT8()) {
		warning("PicButtonWidget::setGfx got paletted surface passed");
		return;
	}

	Common::SharedPtr<Graphics::ManagedSurface> tmpGfx(new Graphics::ManagedSurface());

	float sf = g_gui.getScaleFactor();
	if (scale && sf != 1.0) {
		Graphics::Surface *scaled = gfx->scale(gfx->w * sf, gfx->h * sf, false);
		tmpGfx->copyFrom(*scaled);
		scaled->free();
		delete scaled;
	} else {
		tmpGfx->copyFrom(*gfx);
	}

	setGfx(tmpGfx, statenum);
}

void PicButtonWidget::setGfxFromTheme(const char *name, int statenum) {
	Common::SharedPtr<Graphics::ManagedSurface> gfx = g_gui.theme()->getImageSurface(name);

	setGfx(gfx, statenum);

	return;
}

void PicButtonWidget::setGfx(int w, int h, int r, int g, int b, int statenum) {
	_gfx[statenum].reset();

	if (!isVisible() || !_boss->isVisible())
		return;

	if (w == -1)
		w = _w;
	if (h == -1)
		h = _h;

	const Graphics::PixelFormat &requiredFormat = g_gui.theme()->getPixelFormat();

	_gfx[statenum].reset(new Graphics::ManagedSurface());
	_gfx[statenum]->create(w, h, requiredFormat);
	_gfx[statenum]->fillRect(Common::Rect(0, 0, w, h), _gfx[statenum]->format.RGBToColor(r, g, b));
	_alphaType[statenum] = Graphics::ALPHA_OPAQUE;
}

void PicButtonWidget::drawWidget() {
	if (_showButton)
		g_gui.theme()->drawButton(Common::Rect(_x, _y, _x + _w, _y + _h), Common::U32String(), _state, getFlags());

	Common::SharedPtr<Graphics::ManagedSurface> gfx;
	Graphics::AlphaType alphaType;

	if (_state == ThemeEngine::kStateHighlight) {
		gfx = _gfx[kPicButtonHighlight];
		alphaType = _alphaType[kPicButtonHighlight];
	} else if (_state == ThemeEngine::kStateDisabled) {
		gfx = _gfx[kPicButtonStateDisabled];
		alphaType = _alphaType[kPicButtonStateDisabled];
	} else if (_state == ThemeEngine::kStatePressed) {
		gfx = _gfx[kPicButtonStatePressed];
		alphaType = _alphaType[kPicButtonStatePressed];
	} else {
		gfx = _gfx[kPicButtonStateEnabled];
		alphaType = _alphaType[kPicButtonStateEnabled];
	}
	if (!gfx) {
		gfx = _gfx[kPicButtonStateEnabled];
		alphaType = _alphaType[kPicButtonStateEnabled];
	}

	if (gfx) {
		const int x = _x + (_w - gfx->w) / 2;
		const int y = _y + (_h - gfx->h) / 2;

		g_gui.theme()->drawManagedSurface(Common::Point(x, y), *gfx, alphaType);
	}
}

#pragma mark -

CheckboxWidget::CheckboxWidget(GuiObject *boss, int x, int y, int w, int h, bool scale, const Common::U32String &label, const Common::U32String &tooltip, uint32 cmd, uint8 hotkey)
	: ButtonWidget(boss, x, y, w, h, scale, label, tooltip, cmd, hotkey), _state(false), _overrideText(false) {
	setFlags(WIDGET_ENABLED);
	_type = kCheckboxWidget;
	_spacing = g_gui.xmlEval()->getVar("Globals.Checkbox.Spacing", 15);
}

CheckboxWidget::CheckboxWidget(GuiObject *boss, int x, int y, int w, int h, const Common::U32String &label, const Common::U32String &tooltip, uint32 cmd, uint8 hotkey)
	: CheckboxWidget(boss, x, y, w, h, false, label, tooltip, cmd, hotkey) {
}

CheckboxWidget::CheckboxWidget(GuiObject *boss, const Common::String &name, const Common::U32String &label, const Common::U32String &tooltip, uint32 cmd, uint8 hotkey)
	: ButtonWidget(boss, name, label, tooltip, cmd, hotkey), _state(false), _overrideText(false) {
	setFlags(WIDGET_ENABLED);
	_type = kCheckboxWidget;
	_spacing = g_gui.xmlEval()->getVar("Globals.Checkbox.Spacing", 15);
}

void CheckboxWidget::handleMouseUp(int x, int y, int button, int clickCount) {
	if (isEnabled() && _duringPress && x >= 0 && x < _w && y >= 0 && y < _h) {
		toggleState();
	}
	setUnpressedState();
	_duringPress = false;
}

bool CheckboxWidget::handleKeyDown(Common::KeyState state) {
	// Return is left to the dialog, which usually confirms with it
	if (isEnabled() && isActivationKey(state, false)) {
		// Read first, as the command may rebuild the dialog
		const bool newState = !_state;
		// I18N: Spoken by text-to-speech for the state of a checkbox
		read(newState ? _c("checked", "text-to-speech") : _c("not checked", "text-to-speech"));
		toggleState();
		return true;
	}
	return false;
}

void CheckboxWidget::setState(bool state) {
	if (_state != state) {
		_state = state;
		markAsDirty();
	}
	sendCommand(_cmd, _state);
}

void CheckboxWidget::setOverride(bool enable) {
	_overrideText = enable;
}

void CheckboxWidget::drawWidget() {
	g_gui.theme()->drawCheckbox(Common::Rect(_x, _y, _x + _w, _y + _h), _spacing, getLabel(), _state, Widget::_state, _overrideText, (g_gui.useRTL() && _useRTL), _hasFocus);
}

Common::U32String CheckboxWidget::getSpokenDescription() const {
	// I18N: Spoken by text-to-speech for the state of a checkbox
	const Common::U32String state = _state ? _c("checked", "text-to-speech") : _c("not checked", "text-to-speech");
	// I18N: Spoken by text-to-speech for the kind of control a checkbox is
	return composeSpokenDescription(_label, _c("checkbox", "text-to-speech"), state);
}

#pragma mark -
RadiobuttonGroup::RadiobuttonGroup(GuiObject *boss, uint32 cmd) : CommandSender(boss) {
	_value = -1;
	_cmd = cmd;
}

void RadiobuttonGroup::setValue(int value) {
	Common::Array<RadiobuttonWidget *>::iterator button = _buttons.begin();
	while (button != _buttons.end()) {
		(*button)->setState((*button)->getValue() == value, false);

		button++;
	}

	_value = value;

	sendCommand(_cmd, _value);
}

void RadiobuttonGroup::setEnabled(bool ena) {
	Common::Array<RadiobuttonWidget *>::iterator button = _buttons.begin();
	while (button != _buttons.end()) {
		(*button)->setEnabled(ena);

		button++;
	}
}

#pragma mark -

RadiobuttonWidget::RadiobuttonWidget(GuiObject *boss, int x, int y, int w, int h, bool scale, RadiobuttonGroup *group, int value, const Common::U32String &label, const Common::U32String &tooltip, uint8 hotkey)
	: ButtonWidget(boss, x, y, w, h, scale, label, tooltip, 0, hotkey), _state(false), _value(value), _group(group) {
	setFlags(WIDGET_ENABLED);
	_type = kRadiobuttonWidget;
	_group->addButton(this);
	_spacing = g_gui.xmlEval()->getVar("Globals.Radiobutton.Spacing", 15);
}

RadiobuttonWidget::RadiobuttonWidget(GuiObject *boss, int x, int y, int w, int h, RadiobuttonGroup *group, int value, const Common::U32String &label, const Common::U32String &tooltip, uint8 hotkey)
	: RadiobuttonWidget(boss, x, y, w, h, false, group, value, label, tooltip, hotkey) {
}

RadiobuttonWidget::RadiobuttonWidget(GuiObject *boss, const Common::String &name, RadiobuttonGroup *group, int value, const Common::U32String &label, const Common::U32String &tooltip, uint8 hotkey)
	: ButtonWidget(boss, name, label, tooltip, 0, hotkey), _state(false), _value(value), _group(group) {
	setFlags(WIDGET_ENABLED);
	_type = kRadiobuttonWidget;
	_group->addButton(this);
	_spacing = g_gui.xmlEval()->getVar("Globals.Radiobutton.Spacing", 15);
}

void RadiobuttonWidget::handleMouseUp(int x, int y, int button, int clickCount) {
	if (isEnabled() && _duringPress && x >= 0 && x < _w && y >= 0 && y < _h) {
		toggleState();
	}
	setUnpressedState();
	_duringPress = false;
}

bool RadiobuttonWidget::handleKeyDown(Common::KeyState state) {
	// Space selects the radio button, as a click would
	if (isEnabled() && isActivationKey(state, false)) {
		// I18N: Spoken by text-to-speech for the state of a radio button
		read(_c("selected", "text-to-speech"));
		setState(true);
		return true;
	}
	return false;
}

void RadiobuttonWidget::setState(bool state, bool setGroup) {
	if (setGroup) {
		_group->setValue(_value);
		return;
	}

	if (_state != state) {
		_state = state;
		markAsDirty();
	}
	sendCommand(_cmd, _state);
}

void RadiobuttonWidget::drawWidget() {
	g_gui.theme()->drawRadiobutton(Common::Rect(_x, _y, _x + _w, _y + _h), _spacing, getLabel(), _state, Widget::_state, (g_gui.useRTL() && _useRTL), _hasFocus);
}

Common::U32String RadiobuttonWidget::getSpokenDescription() const {
	// I18N: Spoken by text-to-speech for the state of a radio button
	const Common::U32String state = _state ? _c("selected", "text-to-speech") : _c("not selected", "text-to-speech");
	// I18N: Spoken by text-to-speech for the kind of control a radio button is
	return composeSpokenDescription(_label, _c("radio button", "text-to-speech"), state);
}

#pragma mark -

SliderWidget::SliderWidget(GuiObject *boss, int x, int y, int w, int h, bool scale, const Common::U32String &tooltip, uint32 cmd)
	: Widget(boss, x, y, w, h, scale, tooltip), CommandSender(boss),
	  _cmd(cmd), _value(0), _oldValue(0), _valueMin(0), _valueMax(100), _isDragging(false), _labelWidth(0) {
	// WIDGET_HOOK_DRAG: prevent hooking by a container as we need drag for ourselves
	setFlags(WIDGET_ENABLED | WIDGET_TRACK_MOUSE | WIDGET_CLEARBG | WIDGET_HOOK_DRAG);
	_type = kSliderWidget;
}

SliderWidget::SliderWidget(GuiObject *boss, int x, int y, int w, int h, const Common::U32String &tooltip, uint32 cmd)
	: SliderWidget(boss, x, y, w, h, false, tooltip, cmd) {
}

SliderWidget::SliderWidget(GuiObject *boss, const Common::String &name, const Common::U32String &tooltip, uint32 cmd)
	: Widget(boss, name, tooltip), CommandSender(boss),
	  _cmd(cmd), _value(0), _oldValue(0), _valueMin(0), _valueMax(100), _isDragging(false), _labelWidth(0) {
	// WIDGET_HOOK_DRAG: prevent hooking by a container as we need drag for ourselves
	setFlags(WIDGET_ENABLED | WIDGET_TRACK_MOUSE | WIDGET_CLEARBG | WIDGET_HOOK_DRAG);
	_type = kSliderWidget;
}

void SliderWidget::handleMouseMoved(int x, int y, int button) {
	if (g_gui.useRTL() && _useRTL == false) {
		x = _w - x;		// If internal flipping is off, adjust the mouse to behave as if it were LTR.
	}
	if (isEnabled() && _isDragging) {
		int newValue = posToValue(x);
		if (newValue < _valueMin)
			newValue = _valueMin;
		else if (newValue > _valueMax)
			newValue = _valueMax;

		if (newValue != _value) {
			_value = newValue;
			markAsDirty();
			sendCommand(_cmd, _value);	// FIXME - hack to allow for "live update" in sound dialog
		}
	}
}

void SliderWidget::handleMouseDown(int x, int y, int button, int clickCount) {
	if (isEnabled()) {
		_isDragging = true;
		handleMouseMoved(x, y, button);
	}
}

void SliderWidget::handleMouseUp(int x, int y, int button, int clickCount) {
	if (isEnabled() && _isDragging) {
		sendCommand(_cmd, _value);
	}
	_isDragging = false;
}

void SliderWidget::handleMouseWheel(int x, int y, int direction) {
	if (isEnabled() && !_isDragging) {
		// Increment or decrement by one
		int newValue = _value - direction;

		if (newValue < _valueMin)
			newValue = _valueMin;
		else if (newValue > _valueMax)
			newValue = _valueMax;

		if (newValue != _value) {
			_value = newValue;
			markAsDirty();
			sendCommand(_cmd, _value);	// FIXME - hack to allow for "live update" in sound dialog
		}
	}
}

bool SliderWidget::handleKeyDown(Common::KeyState state) {
	if (!isEnabled() || _isDragging || (state.flags & (Common::KBD_CTRL | Common::KBD_ALT | Common::KBD_META)))
		return false;

	// Left and Right follow the direction the slider fills in, reversed in RTL
	const int pageStep = MAX(1, (_valueMax - _valueMin) / 10);
	const bool rtl = g_gui.useRTL() && _useRTL;
	int newValue;

	switch (state.keycode) {
	case Common::KEYCODE_LEFT:
		newValue = rtl ? _value + 1 : _value - 1;
		break;
	case Common::KEYCODE_RIGHT:
		newValue = rtl ? _value - 1 : _value + 1;
		break;
	case Common::KEYCODE_DOWN:
		newValue = _value - 1;
		break;
	case Common::KEYCODE_UP:
		newValue = _value + 1;
		break;
	case Common::KEYCODE_PAGEDOWN:
		newValue = _value - pageStep;
		break;
	case Common::KEYCODE_PAGEUP:
		newValue = _value + pageStep;
		break;
	case Common::KEYCODE_HOME:
		newValue = _valueMin;
		break;
	case Common::KEYCODE_END:
		newValue = _valueMax;
		break;
	default:
		return false;
	}

	newValue = CLIP(newValue, _valueMin, _valueMax);
	if (newValue != _value) {
		_value = newValue;
		markAsDirty();
		read(Common::U32String(Common::String::format("%d", _value)));
		sendCommand(_cmd, _value);
	}
	return true;
}

void SliderWidget::drawWidget() {
	Common::Rect r1(_x, _y, _x + _w, _y + _h);
	g_gui.theme()->drawSlider(r1, valueToBarWidth(_value), _state, (g_gui.useRTL() && _useRTL));
}

Common::U32String SliderWidget::getSpokenDescription() const {
	// Prefer the value shown after the slider, such as a percentage
	Common::U32String value = findSpokenValue();
	if (value.empty())
		value = Common::U32String(Common::String::format("%d", _value));
	// I18N: Spoken by text-to-speech for the kind of control a slider is
	return composeSpokenDescription(findSpokenLabel(), _c("slider", "text-to-speech"), value);
}

int SliderWidget::valueToBarWidth(int value) {
	value = CLIP(value, _valueMin, _valueMax);
	return (_w * (value - _valueMin) / (_valueMax - _valueMin));
}

int SliderWidget::valueToPos(int value) {
	value = CLIP(value, _valueMin, _valueMax);
	return ((_w - 1) * (value - _valueMin + 1) / (_valueMax - _valueMin));
}

int SliderWidget::posToValue(int pos) {
	return (((pos) * 2 * (_valueMax - _valueMin) / (_w - 1) + 1) / 2 + _valueMin);
}

#pragma mark -

GraphicsWidget::GraphicsWidget(GuiObject *boss, int x, int y, int w, int h, bool scale, const Common::U32String &tooltip)
	: Widget(boss, x, y, w, h, scale, tooltip), _alphaType(Graphics::ALPHA_OPAQUE) {
	setFlags(WIDGET_ENABLED | WIDGET_CLEARBG);
	_type = kGraphicsWidget;
}

GraphicsWidget::GraphicsWidget(GuiObject *boss, int x, int y, int w, int h, const Common::U32String &tooltip)
	: GraphicsWidget(boss, x, y, w, h, false, tooltip) {
}

GraphicsWidget::GraphicsWidget(GuiObject *boss, const Common::String &name, const Common::U32String &tooltip)
	: Widget(boss, name, tooltip), _alphaType(Graphics::ALPHA_OPAQUE) {
	setFlags(WIDGET_ENABLED | WIDGET_CLEARBG);
	_type = kGraphicsWidget;
}

GraphicsWidget::~GraphicsWidget() {
}

void GraphicsWidget::setGfx(Common::SharedPtr<Graphics::ManagedSurface> &gfx) {
	_gfx.reset();

	if (!gfx || !gfx->getPixels())
		return;

	if (!isVisible())
		return;

	_w = gfx->w;
	_h = gfx->h;

	_alphaType = gfx->detectAlpha();
	_gfx = gfx;
}

void GraphicsWidget::setGfx(const Graphics::Surface *gfx, bool scale) {
	if (gfx->format.isCLUT8()) {
		warning("GraphicsWidget::setGfx got paletted surface passed");
		return;
	}

	Common::SharedPtr<Graphics::ManagedSurface> tmpGfx(new Graphics::ManagedSurface());

	float sf = g_gui.getScaleFactor();
	if (scale && sf != 1.0) {
		Graphics::Surface *scaled = gfx->scale(gfx->w * sf, gfx->h * sf, false);
		tmpGfx->copyFrom(*scaled);
		scaled->free();
		delete scaled;
	} else {
		tmpGfx->copyFrom(*gfx);
	}

	setGfx(tmpGfx);
}

void GraphicsWidget::setGfx(int w, int h, int r, int g, int b) {
	_gfx.reset();

	if (!isVisible())
		return;

	if (w == -1)
		w = _w;
	if (h == -1)
		h = _h;

	const Graphics::PixelFormat &requiredFormat = g_gui.theme()->getPixelFormat();

	_gfx.reset(new Graphics::ManagedSurface());
	_gfx->create(w, h, requiredFormat);
	_gfx->fillRect(Common::Rect(0, 0, w, h), _gfx->format.RGBToColor(r, g, b));
	_alphaType = Graphics::ALPHA_OPAQUE;
}

void GraphicsWidget::setGfxFromTheme(const char *name) {
	Common::SharedPtr<Graphics::ManagedSurface> gfx = g_gui.theme()->getImageSurface(name);

	setGfx(gfx);
}

void GraphicsWidget::drawWidget() {
	if (_gfx) {
		const int x = _x + (_w - _gfx->w) / 2;
		const int y = _y + (_h - _gfx->h) / 2;

		g_gui.theme()->drawManagedSurface(Common::Point(x, y), *_gfx, _alphaType);
	}
}

#pragma mark -

ContainerWidget::ContainerWidget(GuiObject *boss, int x, int y, int w, int h, bool scale) :
		Widget(boss, x, y, w, h, scale),
		_backgroundType(ThemeEngine::kWidgetBackgroundBorder) {
	setFlags(WIDGET_ENABLED | WIDGET_CLEARBG);
	_type = kContainerWidget;
}

ContainerWidget::ContainerWidget(GuiObject *boss, const Common::String &name) :
		Widget(boss, name),
		_backgroundType(ThemeEngine::kWidgetBackgroundBorder) {
	setFlags(WIDGET_ENABLED | WIDGET_CLEARBG);
	_type = kContainerWidget;
}

ContainerWidget::~ContainerWidget() {
	// We also remove the widget from the boss to avoid segfaults, when the
	// deleted widget is an active widget in the boss.
	for (Widget *w = _firstWidget; w; w = w->next()) {
		_boss->removeWidget(w);
	}
}

bool ContainerWidget::containsWidget(Widget *w) const {
	return containsWidgetInChain(_firstWidget, w);
}

Widget *ContainerWidget::findWidget(int x, int y) {
	Widget *w = findWidgetInChain(_firstWidget, x, y);
	if (w)
		return w;
	return this;
}

void ContainerWidget::removeWidget(Widget *widget) {
	// We also remove the widget from the boss to avoid a reference to a
	// widget not in the widget chain anymore.
	_boss->removeWidget(widget);

	Widget::removeWidget(widget);
}

void ContainerWidget::setBackgroundType(ThemeEngine::WidgetBackground backgroundType) {
	_backgroundType = backgroundType;
}

void ContainerWidget::drawWidget() {
	g_gui.theme()->drawWidgetBackground(Common::Rect(_x, _y, _x + _w, _y + _h), _backgroundType);
}

#pragma mark -

OptionsContainerWidget::OptionsContainerWidget(GuiObject *boss, const Common::String &name, const Common::String &dialogLayout,
											   const Common::String &domain) :
		Widget(boss, name),
		_domain(domain),
		_dialogLayout(dialogLayout),
		_parentDialog(nullptr), _contentSized(false) {
}

OptionsContainerWidget::~OptionsContainerWidget() {
}

void OptionsContainerWidget::reflowLayout() {
	Widget::reflowLayout();

	if (!_dialogLayout.empty()) {
		// Since different engines have different number of options,
		// we have to create it every time.
		defineLayout(*g_gui.xmlEval(), _dialogLayout, _name);

		g_gui.xmlEval()->reflowDialogLayout(_dialogLayout, _firstWidget);
	}

	Widget *w = _firstWidget;
	int16 minY = getAbsY();
	int maxY = minY + (_contentSized ? 0 : _h);
	while (w) {
		w->reflowLayout();
		if (!_contentSized)
			minY = MIN(minY, w->getAbsY());
		if (!_contentSized || w->isVisible())
			maxY = MAX(maxY, w->getAbsY() + w->getHeight());
		w = w->next();
	}
	_h = maxY - minY;
}

Common::Rect OptionsContainerWidget::getClipRect() const {
	// Use boss clipping rectangle to avoid drawing issues on checkboxes
	// which stick out of their rectangle due to their bevel.
	return _boss->getClipRect();
}

bool OptionsContainerWidget::containsWidget(Widget *widget) const {
	return containsWidgetInChain(_firstWidget, widget);
}

Widget *OptionsContainerWidget::findWidget(int x, int y) {
	// Iterate over all child widgets and find the one which was clicked
	return Widget::findWidgetInChain(_firstWidget, x, y);
}

void OptionsContainerWidget::removeWidget(Widget *widget) {
	_boss->removeWidget(widget);
	Widget::removeWidget(widget);
}

} // End of namespace GUI
