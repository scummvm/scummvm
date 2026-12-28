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

/*************************************
 *
 * USED IN:
 * starshipcreator2
 *
 *************************************/

/*
The interface of a #PopMenu cast member. A menuSpec is the number of an item after those of the
menus which contain it: "3;1". Functions without another result return 0 or an error code.

menu, menuField, menuDisplayText, menuFont, menuFontSize, selectedSpec, selectedText, trapEvents,
menuAutoMark, menuAutoText, menuAutoAlign, menuIndicator, menuLook, menuMarkType, menuLoc,
menuForecolor, menuBackcolor, autoRedrawWindow, version, language, help, propertyNames, functionNames

setMenu member, text				getMenu member
setMenuField member, member			getMenuField member
clearMenu member					refreshMenu member
appendItem member, text, spec		insertItem member, text, spec
deleteItem member, spec
enableItem member, spec				disableItem member, spec
setItem member, spec, text			getItem member, spec
setItemMark member, spec, type		getItemMark member, spec
setItemStyle member, spec, style	getItemStyle member, spec
setMarkType member, type			getMarkType member
clearMarks member					redraw member
selectedSpec member					selectedText member
setAutoMark, setAutoText, setAutoAlign, setIndicator, setLook, setMenuLocation, setFont, setFontSize,
setDisplayText member, value		and the same with get
setForecolor, setBackcolor member, index | red, green, blue		getForecolor, getBackcolor member
activate member, x, y | point

Events: on menuItemSelected me, spec, text, member (3.1)
*/

#include "common/events.h"
#include "common/memstream.h"
#include "common/system.h"

#include "graphics/macgui/macfontmanager.h"
#include "graphics/macgui/macpopupmenu.h"
#include "graphics/macgui/macwindowmanager.h"

#include "director/director.h"
#include "director/cast.h"
#include "director/channel.h"
#include "director/movie.h"
#include "director/score.h"
#include "director/sprite.h"
#include "director/window.h"
#include "director/castmember/text.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-builtins.h"
#include "director/lingo/xtras-cast/popmenuxtra.h"

namespace Director {

namespace PopMenuXtra {

enum {
	kResultOk = 0,
	kErrorField = -8024,
	kErrorRange = -8022,
	kErrorMarkType = -8505,
	kErrorItem = -8506
};

enum {
	kLookInvisible = 1,
	kLookMac = 2
};

static const char *const properties[] = {
	"menu", "menuField", "menuDisplayText", "menuFont", "menuFontSize", "selectedSpec", "selectedText",
	"trapEvents", "menuAutoMark", "menuAutoText", "menuAutoAlign", "menuIndicator", "menuLook",
	"menuMarkType", "menuLoc", "menuForecolor", "menuBackcolor", "autoRedrawWindow",
	"version", "language", "help", "propertyNames", "functionNames"
};

static const uint kFirstReadOnly = 18;

// The functions which just get and set a property
static const struct {
	const char *function, *property;
} propertyFunctions[] = {
	{ "Menu", "menu" },
	{ "MenuField", "menuField" },
	{ "DisplayText", "menuDisplayText" },
	{ "Font", "menuFont" },
	{ "FontSize", "menuFontSize" },
	{ "AutoMark", "menuAutoMark" },
	{ "AutoText", "menuAutoText" },
	{ "AutoAlign", "menuAutoAlign" },
	{ "Indicator", "menuIndicator" },
	{ "Look", "menuLook" },
	{ "MarkType", "menuMarkType" },
	{ "MenuLocation", "menuLoc" },
	{ "Forecolor", "menuForecolor" },
	{ "Backcolor", "menuBackcolor" }
};

static const struct {
	const char *name;
	int argCount;	// Without the member
	int maxArgs;
} functions[] = {
	{ "clearMenu", 0, 0 },
	{ "refreshMenu", 0, 0 },
	{ "appendItem", 2, 2 },
	{ "insertItem", 2, 2 },
	{ "deleteItem", 1, 1 },
	{ "enableItem", 1, 1 },
	{ "disableItem", 1, 1 },
	{ "setItem", 2, 2 },
	{ "getItem", 1, 1 },
	{ "setItemMark", 2, 2 },
	{ "getItemMark", 1, 1 },
	{ "setItemStyle", 2, 2 },
	{ "getItemStyle", 1, 1 },
	{ "clearMarks", 0, 0 },
	{ "redraw", 0, 0 },
	{ "selectedSpec", 0, 0 },
	{ "selectedText", 0, 0 },
	{ "activate", 1, 2 }
};

static int findProperty(const Common::String &name) {
	for (uint i = 0; i < ARRAYSIZE(properties); i++)
		if (name.equalsIgnoreCase(properties[i]))
			return i;
	return -1;
}

// Returns nullptr if the function is not one of those which set or get a property
static const char *findPropertyFunction(const Common::String &name) {
	if (!name.hasPrefixIgnoreCase("set") && !name.hasPrefixIgnoreCase("get"))
		return nullptr;
	for (const auto &it : propertyFunctions)
		if (name.substr(3).equalsIgnoreCase(it.function))
			return it.property;
	return nullptr;
}

CastMember *createCastMember(Cast *cast, uint16 castId, XtraCastMember *xtra) {
	return new PopMenuXtraCastMember(cast, castId, *xtra);
}

static void callMethod(int nargs) {
	Common::Array<Datum> args(nargs);
	for (int i = nargs - 1; i >= 0; i--)
		args[i] = g_lingo->pop();
	g_lingo->push(static_cast<PopMenuXtraCastMember *>(g_lingo->_state->me.u.obj)->callMethod(args));
}

} // End of namespace PopMenuXtra

using namespace PopMenuXtra;

PopMenuXtraCastMember::PopMenuXtraCastMember(Cast *cast, uint16 castId, XtraCastMember &source)
		: XtraCastMember(cast, castId, source) {
	readData();
	const CastMemberInfo *info = getInfo();
	if (info && !info->xtraRect.isEmpty())
		_initialRect = Common::Rect(info->xtraRect.width(), info->xtraRect.height());
	else
		fitToText();
}

CastMember *PopMenuXtraCastMember::duplicate(Cast *cast, uint16 castId) {
	updateXtraData();
	PopMenuXtraCastMember *member = new PopMenuXtraCastMember(cast, castId, *this);
	member->_initialRect = _initialRect;
	return member;
}

static Common::String readString(Common::SeekableReadStream &stream) {
	Common::String text;
	for (char c = stream.readByte(); c && !stream.eos(); c = stream.readByte())
		text += c;
	return text;
}

void PopMenuXtraCastMember::readData() {
	if (_xtraData.empty()) {	// A new member
		_isVersion31 = g_director->getVersion() >= 700;
		return;
	}

	Common::MemoryReadStream stream(_xtraData.data(), _xtraData.size());

	// 0x030000c1 is version 3.0
	_isVersion31 = stream.readUint32LE() > 0x030000c1;
	setMenu(readString(stream));
	_isAutoMark = stream.readUint32LE() != 0;

	_foreColor = stream.readUint32LE();
	_backColor = stream.readUint32LE();
	_displayText = readString(stream);
	_isAutoText = stream.readUint32LE() != 0;
	_indicator = stream.readUint32LE();

	const uint32 castLib = stream.readUint32LE();
	_menuField = CastMemberID(stream.readUint32LE(), castLib);
	_look = stream.readUint32LE();
	_windowsFont = readString(stream);
	_macFont = readString(stream);

	_macFontSize = stream.readUint32LE();
	_windowsFontHeight = stream.readUint32LE();
	_markType = stream.readUint32LE();
	_location = stream.readUint32LE();
	_isAutoAlign = stream.readUint32LE() != 0;

	if (stream.eos() || stream.err())
		warning("PopMenuXtraCastMember: The data of cast member %d have only %d bytes", _castId, _xtraData.size());
	if (stream.size() - stream.pos() >= 8) {
		_trapsEvents = stream.readUint32LE() != 0;
		_isAutoRedraw = stream.readUint32LE() != 0;
	}

	_markType = MIN<uint32>(_markType, 7);
	_macFontSize = CLIP<uint32>(_macFontSize, 3, 96);
	_windowsFontHeight = CLIP<uint32>(_windowsFontHeight, 3, 96);
}

void PopMenuXtraCastMember::updateXtraData() {
	Common::MemoryWriteStreamDynamic stream(DisposeAfterUse::YES);
	stream.writeUint32LE(_isVersion31 ? 0x030200c1 : 0x030000c1);
	stream.writeString(getMenu());
	stream.writeByte(0);
	stream.writeUint32LE(_isAutoMark);
	stream.writeUint32LE(_foreColor);
	stream.writeUint32LE(_backColor);
	stream.writeString(_displayText);
	stream.writeByte(0);
	stream.writeUint32LE(_isAutoText);
	stream.writeUint32LE(_indicator);
	stream.writeUint32LE(_menuField.member ? _menuField.castLib : 0);
	stream.writeUint32LE(_menuField.member);
	stream.writeUint32LE(_look);
	stream.writeString(_windowsFont);
	stream.writeByte(0);
	stream.writeString(_macFont);
	stream.writeByte(0);
	stream.writeUint32LE(_macFontSize);
	stream.writeUint32LE(_windowsFontHeight);
	stream.writeUint32LE(_markType);
	stream.writeUint32LE(_location);
	stream.writeUint32LE(_isAutoAlign);

	if (_isVersion31) {
		stream.writeUint32LE(_trapsEvents);
		stream.writeUint32LE(_isAutoRedraw);
	}

	_xtraData = Common::Array<byte>(stream.getData(), stream.size());
}

// Characters at the beginning set the style, in 3.0 for the Macintosh there are more of them
static MenuItem parseItem(const Common::String &text, bool hasMoreMarks) {
	static const char styles[] = "BIUOS";
	MenuItem item;
	uint i = 0;
	while (i + 1 < text.size() && text[i] == '<') {
		if (text[++i] == '<')	// This is just the character
			break;
		for (const char *style; i < text.size() && (style = strchr(styles, text[i])); i++)
			item.style |= 1 << (style - styles);
	}

	for (; i < text.size(); i++) {
		if (hasMoreMarks && text[i] == '(') {
			item.isEnabled = false;
		} else if (hasMoreMarks && text[i] == '!' && i + 1 < text.size()) {
			item.markType = 1;
			i++;
		} else if (hasMoreMarks && text[i] == '/' && i + 1 < text.size()) {
			item.shortcut = text[++i];
		} else {
			item.text += text[i];
		}
	}

	if (item.style)
		item.text.trim();
	if (item.text.hasPrefix("-")) {
		item.text = "-";
		item.isEnabled = false;
	}

	return item;
}

MenuItems PopMenuXtraCastMember::parseMenu(const Common::String &menu) const {
	const bool hasMoreMarks = !_isVersion31 && g_director->getPlatform() != Common::kPlatformWindows;
	MenuItems result;
	Common::Array<MenuItem> parents;	// Each has got its place when its submenu ends
	Common::String text;
	for (uint i = 0; i <= menu.size(); i++) {
		const char c = i < menu.size() ? menu[i] : ';';
		if (c == '\n' || !strchr(";\r[]", c)) {
			if (c != '\n')
				text += c;
			continue;
		}

		MenuItems &items = parents.empty() ? result : parents.back().items;
		if (c == '[') {
			parents.push_back(parseItem(text, hasMoreMarks));
		} else {
			if (!text.empty())
				items.push_back(parseItem(text, hasMoreMarks));

			if (c == ']' && !parents.empty()) {
				const MenuItem item = parents.back();
				parents.pop_back();
				(parents.empty() ? result : parents.back().items).push_back(item);
			}
		}

		text.clear();
	}

	for (; !parents.empty();) {		// The last brackets are missing
		const MenuItem item = parents.back();
		parents.pop_back();
		(parents.empty() ? result : parents.back().items).push_back(item);
	}

	return result;
}

static Common::String joinItems(const MenuItems &items) {
	Common::String text;
	for (const MenuItem &item : items) {
		if (&item != &items[0])
			text += ';';
		text += item.text;
		if (!item.items.empty())
			text += "[" + joinItems(item.items) + "]";
	}

	return text;
}

Common::String PopMenuXtraCastMember::getMenu() const {
	return joinItems(_items);
}

bool PopMenuXtraCastMember::refreshMenu() {
	Movie *movie = g_director->getCurrentMovie();
	TextCastMember *field = dynamic_cast<TextCastMember *>(movie ? movie->getCastMember(_menuField) : nullptr);
	if (!field)
		return false;
	field->load();
	setMenu(field->getRawText());
	return true;
}

// The index can be the one after the last item. Then, and if there is no such menu, the result is nullptr.
MenuItem *PopMenuXtraCastMember::findItem(const Common::String &spec, MenuItems *&menu, uint &index) {
	menu = &_items;

	for (uint start = 0;;) {
		const size_t end = spec.findFirstOf(';', start);
		const int number = atoi(spec.substr(start, end == Common::String::npos ? end : end - start).c_str());
		const bool isLast = end == Common::String::npos;
		if (number < 1 || number > (int)menu->size() + (isLast ? 1 : 0)) {
			menu = nullptr;
			return nullptr;
		}

		index = number - 1;
		MenuItem *item = index < menu->size() ? &(*menu)[index] : nullptr;
		if (isLast)
			return item;

		menu = &item->items;
		start = end + 1;
	}
}

Common::String &PopMenuXtraCastMember::getFontName() {
	return g_director->getPlatform() == Common::kPlatformWindows ? _windowsFont : _macFont;
}

uint32 &PopMenuXtraCastMember::getFontHeight() {
	return g_director->getPlatform() == Common::kPlatformWindows ? _windowsFontHeight : _macFontSize;
}

// In Windows the member has the height of the lines
uint16 PopMenuXtraCastMember::getFontSize(uint16 fontId) const {
	if (g_director->getPlatform() != Common::kPlatformWindows)
		return _macFontSize;
	uint16 size = _windowsFontHeight;
	while (size > 4 && g_director->_wm->_fontMan->getFont(Graphics::MacFont(fontId, size))->getFontHeight() > (int)_windowsFontHeight)
		size--;
	return size;
}

void PopMenuXtraCastMember::fitToText() {
	const uint16 fontId = getTextFontId(_cast, getFontName());
	const int height = g_director->_wm->_fontMan->getFont(Graphics::MacFont(fontId, getFontSize(fontId)))->getFontHeight();
	const int arrow = height / 3;
	_initialRect = Common::Rect(10 * height + (_indicator == 1 ? 2 * arrow - 1 + 15 : _indicator == 2 ? arrow + 11 : 0), height + 3);
}

static uint32 getColor(uint32 color) {
	return g_director->_wm->findBestColor(color & 0xff, (color >> 8) & 0xff, (color >> 16) & 0xff);
}

Graphics::MacWidget *PopMenuXtraCastMember::createWidget(Common::Rect &bbox, Channel *channel, SpriteType spriteType) {
	if (bbox.isEmpty())
		return nullptr;

	XtraWidget *widget = new XtraWidget(bbox);
	widget->createMask();
	widget->_usesInk = g_director->getVersion() < 700;	// Later the sprite is direct to stage
	if (channel)
		widget->_ink = channel->_sprite->_ink;
	const Common::Rect rect(bbox.width() - 1, bbox.height() - 1);
	if (_look == kLookInvisible || rect.isEmpty())
		return widget;

	// The shadow is one pixel to the right and below
	Graphics::ManagedSurface *surface = widget->getSurface();
	const uint32 foreColor = getColor(_foreColor);
	Common::Rect shadow(rect);
	shadow.translate(1, 1);

	surface->fillRect(shadow, foreColor);
	widget->_mask->fillRect(shadow, 255);
	surface->fillRect(rect, getColor(_backColor));
	widget->_mask->fillRect(rect, 255);
	surface->frameRect(rect, foreColor);

	const uint16 fontId = getTextFontId(_cast, getFontName());
	const Graphics::Font *font = g_director->_wm->_fontMan->getFont(Graphics::MacFont(fontId, getFontSize(fontId)));
	const int height = font->getFontHeight(), arrow = MAX(height / 3, 1);
	int right = rect.right - 11;
	if (_indicator == 1) {
		right = rect.right - 6;
		const int top = (rect.height() - arrow) / 2;
		for (int i = 0; i < arrow; i++)
			surface->hLine(right - 2 * arrow + 1 + i, top + i, right - 1 - i, foreColor);
		right -= 2 * arrow - 1 + 10;
	} else if (_indicator == 2) {
		right = rect.right - 3;
		for (int i = 0; i < arrow; i++)
			surface->hLine(right - 1 - i, rect.bottom - 3 - arrow + 1 + i, right - 1, foreColor);
		right -= arrow + 10;
	}

	const int left = 11;
	Common::String text = _displayText;
	while (!text.empty() && font->getStringWidth(text) > right - left)
		text.deleteLastChar();
	font->drawString(surface, text, left, (rect.height() - height) / 2, MAX(right - left, 0) + 1, foreColor);
	return widget;
}

void PopMenuXtraCastMember::addToMenu(Graphics::MacPopUp &popUp, Graphics::MacMenuSubMenu *menu, const MenuItems &items) const {
	const bool isWindows = g_director->getPlatform() == Common::kPlatformWindows;
	static const byte marks[] = { 0, 18, 19, 17, 165, 195, 200, 215 };
	for (const MenuItem &item : items) {
		const bool isLine = item.text == "-";

		// In Windows all marks have the type of the menu, and there are no styles
		const int markType = isWindows && item.markType ? _markType : item.markType;
		const int id = popUp.addMenuItem(menu, isLine ? Common::String() : item.text, 0, isWindows ? 0 : item.style, item.shortcut, item.isEnabled, markType != 0);
		menu->items[id]->checkSymbol = isWindows && markType == 4 ? 0x95 : marks[markType];

		if (!item.items.empty()) {
			popUp.addSubMenu(menu, id);
			addToMenu(popUp, menu->items[id]->submenu, item.items);
		}
	}
}

// Without a choice nothing is selected afterwards
bool PopMenuXtraCastMember::open(const Common::Point &pos) {
	_selectedText.clear();
	const int lastItem = MAX(atoi(_selectedSpec.c_str()), 1);
	_selectedSpec.clear();
	if (_items.empty())
		return false;

	Graphics::MacPopUp popUp(g_director->_wm, "");
	addToMenu(popUp, popUp.getMenu(), _items);
	const uint16 fontId = getTextFontId(_cast, getFontName());
	popUp.setStyle(Graphics::MacFont(fontId, getFontSize(fontId)), getColor(_foreColor), getColor(_backColor));
	popUp.setStaysOpen(g_director->getPlatform() == Common::kPlatformWindows);

	const Common::Rect windowRect = g_director->getCurrentWindow()->getMacWindow()->getInnerDimensions();
	popUp.run(pos.x + windowRect.left, pos.y + windowRect.top, _isAutoAlign ? lastItem : 0);

	Common::EventManager *events = g_system->getEventManager();
	if (events->shouldQuit()) {
		g_director->processEventQUIT();
		return false;
	}

	// The menu has got the release of the button, the scripts get it as well
	Common::Event event;
	event.type = Common::EVENT_LBUTTONUP;
	event.mouse = events->getMousePos();
	events->pushEvent(event);

	Common::String spec;
	for (int item : popUp.getSelection())
		spec += Common::String::format(spec.empty() ? "%d" : ";%d", item);
	return !spec.empty() && selectItem(spec);
}

static void clearMarks(MenuItems &items) {
	for (MenuItem &item : items) {
		item.markType = 0;
		clearMarks(item.items);
	}
}

bool PopMenuXtraCastMember::selectItem(const Common::String &spec) {
	if (spec.empty()) {
		_selectedSpec.clear();
		_selectedText.clear();
		if (_isAutoText)
			_displayText.clear();
		if (_isAutoMark)
			clearMarks(_items);
	} else {
		MenuItems *menu;
		uint index = 0;
		const MenuItem *item = findItem(spec, menu, index);
		if (!item)
			return false;

		_selectedSpec = spec;
		_selectedText = item->text;
		if (_isAutoText)
			_displayText = item->text;
		if (_isAutoMark) {
			for (uint i = 0; i < menu->size(); i++)
				(*menu)[i].markType = i == index ? _markType : 0;
		}
	}

	setModified(true);

	return true;
}

void PopMenuXtraCastMember::sendSelection(int spriteId) {
	if (!_isVersion31 || _selectedSpec.empty())
		return;
	Common::Array<Datum> args;
	args.push_back(Datum(_selectedSpec));
	args.push_back(Datum(_selectedText));
	args.push_back(Datum(CastMemberID(_castId, _cast->_castLibID)));
	LB::sendXtraMessage(spriteId, CastMemberID(_castId, _cast->_castLibID), "menuItemSelected", args);
}

bool PopMenuXtraCastMember::handleMouse(Channel *channel, const Common::Point &pos, bool isDown) {
	if (!isDown || !_trapsEvents)
		return true;

	const Common::Rect bbox = channel->getBbox();
	Common::Point menuPos = pos;
	if (_location == 1)
		menuPos = Common::Point(bbox.left + bbox.width() / 2, bbox.top + bbox.height() / 2);
	else if (_location >= 2)
		menuPos = Common::Point(_location & 1 ? bbox.right : bbox.left, _location >= 4 ? bbox.bottom : bbox.top);
	if (open(menuPos)) {
		const Common::Array<Channel *> &channels = g_director->getCurrentMovie()->getScore()->_channels;
		sendSelection(Common::find(channels.begin(), channels.end(), channel) - channels.begin());
	}

	return true;
}

bool PopMenuXtraCastMember::hasProp(const Common::String &propName) {
	return findProperty(propName) >= 0 || propName.equalsIgnoreCase("regPoint") || XtraCastMember::hasProp(propName);
}

Datum PopMenuXtraCastMember::getProp(const Common::String &propName) {
	if (propName.equalsIgnoreCase("menu"))
		return Datum(getMenu());
	if (propName.equalsIgnoreCase("menuField"))
		return Datum(_menuField);
	if (propName.equalsIgnoreCase("menuDisplayText"))
		return Datum(_displayText);
	if (propName.equalsIgnoreCase("menuFont"))
		return Datum(getFontName());
	if (propName.equalsIgnoreCase("menuFontSize"))
		return Datum((int)getFontHeight());
	if (propName.equalsIgnoreCase("selectedSpec"))
		return Datum(_selectedSpec);
	if (propName.equalsIgnoreCase("selectedText"))
		return Datum(_selectedText);
	if (propName.equalsIgnoreCase("trapEvents"))
		return Datum((int)_trapsEvents);
	if (propName.equalsIgnoreCase("menuAutoMark"))
		return Datum((int)_isAutoMark);
	if (propName.equalsIgnoreCase("menuAutoText"))
		return Datum((int)_isAutoText);
	if (propName.equalsIgnoreCase("menuAutoAlign"))
		return Datum((int)_isAutoAlign);
	if (propName.equalsIgnoreCase("menuIndicator"))
		return Datum((int)_indicator);
	if (propName.equalsIgnoreCase("menuLook"))
		return Datum((int)_look);
	if (propName.equalsIgnoreCase("menuMarkType"))
		return Datum((int)_markType);
	if (propName.equalsIgnoreCase("menuLoc"))
		return Datum((int)_location);
	if (propName.equalsIgnoreCase("menuForecolor"))
		return Datum(g_director->getColorIndex(getColor(_foreColor)));
	if (propName.equalsIgnoreCase("menuBackcolor"))
		return Datum(g_director->getColorIndex(getColor(_backColor)));
	if (propName.equalsIgnoreCase("autoRedrawWindow"))
		return Datum((int)_isAutoRedraw);
	if (propName.equalsIgnoreCase("version"))
		return Datum(_isVersion31 ? "3.1.3" : "3.0");

	if (propName.equalsIgnoreCase("language")) {
		Datum language("English");
		language.type = SYMBOL;
		return language;
	}

	if (propName.equalsIgnoreCase("propertyNames") || propName.equalsIgnoreCase("help")) {
		Common::String names;
		for (const char *name : properties)
			names += Common::String(name) + "\r";
		return Datum(names);
	}

	if (propName.equalsIgnoreCase("functionNames")) {
		Common::String names;
		for (const auto &it : functions)
			names += Common::String(it.name) + "\r";
		for (const auto &it : propertyFunctions)
			names += Common::String::format("set%s\rget%s\r", it.function, it.function);
		return Datum(names);
	}

	if (propName.equalsIgnoreCase("regPoint"))
		return Datum(getRegistrationOffset());

	return XtraCastMember::getProp(propName);
}

// Returns an error code
static int setNumber(uint32 &target, const Datum &value, uint32 minValue, uint32 maxValue) {
	const int number = value.asInt();
	if (number < (int)minValue || number > (int)maxValue)
		return kErrorRange;
	target = number;
	return kResultOk;
}

static void setColor(uint32 &target, int index) {
	const byte *color = g_director->getPalette() + (index & 0xff) * 3;
	target = color[0] | color[1] << 8 | color[2] << 16;
}

void PopMenuXtraCastMember::setProp(const Common::String &propName, const Datum &value, bool force) {
	const int property = findProperty(propName);
	if (property < 0) {
		XtraCastMember::setProp(propName, value, force);
		return;
	}

	if (property >= (int)kFirstReadOnly || propName.equalsIgnoreCase("selectedText") || (propName.equalsIgnoreCase("selectedSpec") && !_isVersion31)) {
		g_lingo->lingoError("Property cannot be set: %s", propName.c_str());
		return;
	}

	int result = kResultOk;
	if (propName.equalsIgnoreCase("menu")) {
		setMenu(value.asString());
	} else if (propName.equalsIgnoreCase("menuField")) {
		const CastMemberID oldField = _menuField;
		_menuField = value.asMemberID();
		if (!refreshMenu()) {
			_menuField = oldField;
			result = kErrorField;
		}
	} else if (propName.equalsIgnoreCase("menuDisplayText")) {
		_displayText = value.asString();
	} else if (propName.equalsIgnoreCase("menuFont")) {
		getFontName() = value.asString();
	} else if (propName.equalsIgnoreCase("menuFontSize")) {
		result = setNumber(getFontHeight(), value, 3, 96);
	} else if (propName.equalsIgnoreCase("selectedSpec")) {
		if (!selectItem(value.asString()))
			result = kErrorItem;
	} else if (propName.equalsIgnoreCase("trapEvents")) {
		_trapsEvents = value.asInt() != 0;
	} else if (propName.equalsIgnoreCase("menuAutoMark")) {
		_isAutoMark = value.asInt() != 0;
	} else if (propName.equalsIgnoreCase("menuAutoText")) {
		_isAutoText = value.asInt() != 0;
	} else if (propName.equalsIgnoreCase("menuAutoAlign")) {
		_isAutoAlign = value.asInt() != 0;
	} else if (propName.equalsIgnoreCase("menuIndicator")) {
		result = setNumber(_indicator, value, 0, 2);
	} else if (propName.equalsIgnoreCase("menuLook")) {
		result = setNumber(_look, value, kLookInvisible, kLookMac);
	} else if (propName.equalsIgnoreCase("menuMarkType")) {
		result = setNumber(_markType, value, 0, 7);
	} else if (propName.equalsIgnoreCase("menuLoc")) {
		result = setNumber(_location, value, 0, 5);
	} else if (propName.equalsIgnoreCase("menuForecolor")) {
		setColor(_foreColor, value.asInt());
	} else if (propName.equalsIgnoreCase("menuBackcolor")) {
		setColor(_backColor, value.asInt());
	} else {
		_isAutoRedraw = value.asInt() != 0;	// The window is always up to date
	}

	if (result != kResultOk)
		g_lingo->lingoError("Error %d for the property %s", result, propName.c_str());
	else
		setModified(true);
}

bool PopMenuXtraCastMember::hasField(int field) {
	return findProperty(g_lingo->field2str(field)) >= 0 || XtraCastMember::hasField(field);
}

Datum PopMenuXtraCastMember::getField(int field) {
	const char *propName = g_lingo->field2str(field);
	return findProperty(propName) >= 0 ? getProp(propName) : XtraCastMember::getField(field);
}

void PopMenuXtraCastMember::setField(int field, const Datum &value) {
	const char *propName = g_lingo->field2str(field);
	if (findProperty(propName) >= 0)
		setProp(propName, value);
	else
		XtraCastMember::setField(field, value);
}

Symbol PopMenuXtraCastMember::getMethod(const Common::String &methodName) {
	int argCount = -1, maxArgs = 0;
	const char *property = findPropertyFunction(methodName);
	if (property) {
		argCount = maxArgs = methodName.hasPrefixIgnoreCase("set") ? 1 : 0;
		if (argCount && Common::String(property).hasSuffixIgnoreCase("color"))
			maxArgs = 3;
	}

	for (const auto &it : functions)
		if (methodName.equalsIgnoreCase(it.name))
			argCount = it.argCount, maxArgs = it.maxArgs;
	if (argCount < 0)
		return XtraCastMember::getMethod(methodName);

	Symbol sym;
	sym.name = new Common::String(methodName);
	sym.type = HBLTIN;
	sym.nargs = argCount;
	sym.maxArgs = maxArgs;
	sym.u.bltin = PopMenuXtra::callMethod;
	sym.target = this;
	_method = methodName;	// It is looked up right before the call

	return sym;
}

Datum PopMenuXtraCastMember::callMethod(const Common::Array<Datum> &args) {
	const Common::String name = _method;
	const char *property = findPropertyFunction(name);
	if (property && args.empty())
		return getProp(property);

	if (property && args.size() == 3) {
		uint32 &color = Common::String(property).equalsIgnoreCase("menuForecolor") ? _foreColor : _backColor;
		color = (args[0].asInt() & 0xff) | (args[1].asInt() & 0xff) << 8 | (args[2].asInt() & 0xff) << 16;
		setModified(true);
		return Datum(kResultOk);
	}

	if (property) {
		setProp(property, args[0]);
		return Datum(kResultOk);
	}

	if (name.equalsIgnoreCase("selectedSpec"))
		return Datum(_selectedSpec);
	if (name.equalsIgnoreCase("selectedText"))
		return Datum(_selectedText);

	if (name.equalsIgnoreCase("clearMenu")) {
		_items.clear();
		return Datum(kResultOk);
	}

	if (name.equalsIgnoreCase("refreshMenu"))
		return Datum(refreshMenu() ? kResultOk : kErrorField);

	if (name.equalsIgnoreCase("clearMarks")) {
		clearMarks(_items);
		return Datum(kResultOk);
	}

	if (name.equalsIgnoreCase("redraw")) {
		setModified(true);
		return Datum(kResultOk);
	}

	if (name.equalsIgnoreCase("activate")) {
		if (open(args.size() == 1 ? args[0].asPoint() : Common::Point(args[0].asInt(), args[1].asInt())))
			sendSelection(0);
		return Datum(kResultOk);
	}

	const bool isAppend = name.equalsIgnoreCase("appendItem");
	if ((isAppend || name.equalsIgnoreCase("insertItem")) && _items.empty()) {
		setMenu(args[0].asString());
		return Datum(kResultOk);
	}

	const bool isNew = isAppend || name.equalsIgnoreCase("insertItem");
	MenuItems *menu;
	uint index = 0;
	MenuItem *item = findItem(args[isNew ? 1 : 0].asString(), menu, index);
	if (!menu || (!isNew && !item))
		return Datum(kErrorItem);

	if (isNew) {
		menu->insert_at(isAppend ? menu->size() : index, parseMenu(args[0].asString()));
	} else if (name.equalsIgnoreCase("deleteItem")) {
		menu->remove_at(index);
	} else if (name.equalsIgnoreCase("enableItem")) {
		item->isEnabled = true;
	} else if (name.equalsIgnoreCase("disableItem")) {
		item->isEnabled = false;
	} else if (name.equalsIgnoreCase("setItem")) {
		item->text = args[1].asString();
	} else if (name.equalsIgnoreCase("getItem")) {
		return Datum(item->text);
	} else if (name.equalsIgnoreCase("setItemMark")) {
		const int markType = args[1].asInt();
		if (markType < 0 || markType > 7)
			return Datum(kErrorMarkType);

		item->markType = markType;
	} else if (name.equalsIgnoreCase("getItemMark")) {
		return Datum(item->markType);
	} else if (name.equalsIgnoreCase("setItemStyle")) {
		item->style = args[1].asInt();
	} else {
		return Datum(item->style);
	}

	return Datum(kResultOk);
}

Common::Point PopMenuXtraCastMember::getRegistrationOffset() {
	return Common::Point(_initialRect.width() / 2, _initialRect.height() / 2);
}

Common::String PopMenuXtraCastMember::formatInfo() {
	return Common::String::format("popup menu Xtra: menu: \"%s\", text: \"%s\", field: %s, look: %d, indicator: %d",
		getMenu().c_str(), _displayText.c_str(), _menuField.asString().c_str(), _look, _indicator);
}

} // End of namespace Director
