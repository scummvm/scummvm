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

#include "common/tokenizer.h"

#include "gui/dialog.h"
#include "gui/gui-manager.h"
#include "gui/message.h"
#include "gui/widget.h"
#include "gui/widgets/edittext.h"
#include "gui/widgets/popup.h"

#include "director/director.h"
#include "director/movie.h"
#include "director/util.h"
#include "director/window.h"
#include "director/castmember/castmember.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-object.h"
#include "director/lingo/lingo-utils.h"
#include "director/lingo/xtras/m/mui.h"

/**************************************************
 *
 * USED IN:
 * I Spy Spooky Mansion
 * TKKG 8 / 9 / 10 / 11 / 13 / 14
 * Oscar the Balloonist Discovers the Sea
 *
 **************************************************/

/*
-- xtra Mui
-- methods are Initialize, Run, WindowOperation, ItemUpdate --
----------------------------------------------------------------------
--  Data types (prop lists required formats)
--      #widgetTypes	-- call GetWidgetList on object for complete list
--          #checkBox , #radioButton, #editText, #editTextLarge, #labelNormal, etc
--      #attributeTypes	-- varies depending on the type of widget, contains 0 or more of the following
--          #textSize	  : [#large, #tiny, #normal(default)]
--          #textStyle   : [#bold, #italic, #underline, #plain (default), #inverse (v2)
--          #textAlign   : [#left, #right, #center (defaults to system language standard)
--          #popupStyle  : [#tiny, #cramped, #normal (default)
--          #valueList   : ['one', #two, 3, 4.0] (list of mmvalues, all coerced to strings)
--          #valueRange  : [#min:0.0, #max:1000.0, #increment:1.0, #jump:10.0, #acceleration:0.5]
--          #sliderStyle : [#ticks, #value]
--          #layoutStyle : [#lockPosition, #lockSize, #minimize, #centerH, #right, #left, #centerV, #top, #bottom ]
--      according to the following breakdown of supported widgets and appropriate attributes
--      #widgetTypes                         | vs  | UT | Attributes to use, UT	= Uses Title
--          #none,                           | 1.0 | No | <layoutStyle>
--          #dividerV,                       | 1.0 | No | <layoutStyle>
--          #dividerH,                       | 1.0 | No | <layoutStyle>
--          #bitmap,                         | 1.0 | No | <layoutStyle>
--          #checkBox,                       | 1.0 | Yes| <textSize><layoutStyle>
--          #radioButton,                    | 1.0 | Yes| <textSize><layoutStyle>
--          #popupList,                      | 1.0 | No | <popupStyle><valueList><layoutStyle>
--          #editText,                       | 1.0 | No | <textSize><justification><textStyle><layoutStyle>
--          #windowBegin,                    | 1.0 | No |
--          #windowEnd,                      | 1.0 | No |
--          #groupHBegin,                    | 1.0 | No |
--          #groupHEnd,                      | 1.0 | No |
--          #groupVBegin,                    | 1.0 | No |
--          #groupVEnd,                      | 1.0 | No |
--          #label,                          | 1.0 | No | <textSize><justification><textStyle><layoutStyle>
--          #IntegerSliderH,                 | 1.0 | No | <sliderStyle><valueRange><layoutStyle>
--          #floatSliderH,                   | 1.0 | No | <sliderStyle><valueRange><layoutStyle>
--          #defaultPushButton,              | 1.0 | Yes| <textSize><layoutStyle>
--          #cancelPushButton,               | 1.0 | Yes| <textSize><layoutStyle>
--          #pushButton,                     | 1.0 | Yes| <textSize><layoutStyle>
--          #toggleButton,                   | 1.0 | Yes| <textSize><layoutStyle>
--
--     alertList    =
--        [ #buttons    : <#Ok/#OkCancel/#AbortRetryIgnore/#YesNoCancel/#YesNo/#RetryCancel>,
--          #default    : 1, -- button number to default, 0 for no default
--          #title      : 'Unsaved File Alert',
--          #message    : 'Save before quitting?',
--          #icon       : <#stop/#note/#caution/#question/#error>,
--          #movable    : <TRUE/FALSE>]
--     itemPropList    =
--        [ #value      : <1 or 1.1 or 'string'>,
--          #type       : <#widgetType>,
--          #attributes : #attributeTypes,
--          #title      : <'title'>,          -- title to display for item, '' for no title
--          #tip        : <'tooltip'>,        -- tip for item, '' for no tip
--          #locH       : <10>,               -- in pixels from upper left, 0 to accept default
--          #locV       : <10>                -- in pixels from upper left, 0 to accept default
--          #width      : <16>,               -- in pixels, 0 if don't care
--          #height     : <16>,               -- in pixels, 0 if don't care
--          #enabled    : <TRUE or FALSE>     -- whether or not the item is enabled ]
--      #windowItemList = [ itemPropList, itemPropList, ...]
--      #windowPropList =
--        [ #type       : <#alert/#normal/#palette>,
--          #name       : 'windowName',       -- name of window, '' for no name
--          #callback   : 'nothing',          -- callback interface
--          #mode       : <#data/#dialogUnit/#pixel>,  -- autolayout or your specifications
--          #XPosition  : <16>,               -- left of window, from left of dialog, -1 = Center
--          #YPosition  : <16>;               -- top  of window, from top  of dialog, -1 = Center
--          #width      : <200>;              -- pixel width of window, 0 if don't care/automatic
--          #height     : <200>,              -- pixel height of window, 0 if don't care/automatic
--          #modal      : <TRUE or FALSE>,    -- whether or not dialog is modal
--          #toolTips   : <TRUE or FALSE>,    -- whether or not to INITIALLY use tooltips
--          #closeBox   : <TRUE or FALSE>,    -- whether or not dialog has close box
--          #canZoom    : <TRUE or FALSE>;    -- whether or not window zooms
--      initPropList = [ #windowPropList : [], #windowItemList : [] ]
--      When an event occurs in dialog, the callback is called with 3 params, 1st a callback event symbol,
--      callbackEvents = #itemChanged/#itemClicked/#windowOpening/#windowClosed/#windowZoomed/#windowResized
--                       #itemEnteringFocus/#itemLosingFocus
--      second, event specific information. (e.g.item events will return item position in #windowItemList), and
--      third, the new item proplist for the item that was effected.
----------------------------------------------------------------------
New                object me -- call this first to access object methods
Initialize         object me, object initPropList -- call this to setup window items
Run                object me -- shows window
Stop               object me, integer stopItem -- stops window, stopitem will be passed to callback if specified
WindowOperation    object me, symbol operation -- #hide, #show, #center, #zoom, #tipsOn, #tipsOff
ItemUpdate         object me, integer itemNumber, object itemInputPropList -- update an item
GetWindowPropList  object me -- returns a property list in the standard format for initing window
GetItemPropList    object me -- returns a default itemPropList
GetWidgetList      object me -- returns a linear list of current supported widget symbols
Alert              object me, object alertList -- display an alert
GetUrl             object me, string url, boolean movable -- puts up url entry dialog
FileOpen           object me, string file -- puts up a system standard dialog for opening a file
FileSave           object me, string file, string prompt -- puts up system dialog for saving a file.
*MoaErrorToString  integer MoaError -- xtra returns a big neg. int, call and get a string explaining.

What the table does not tell:
- Defaults: without #modal and #enabled TRUE, without #xPosition and #yPosition the window is centered, without #width and
  #height it fits. Property names like #xPosition are not case sensitive.
- Values: #checkBox, #radioButton and #toggleButton TRUE or FALSE, #popupList the chosen string, #editText and #label a
  string, sliders a number. #bitmap a member, its number in the first cast library or its name.
- More attributes: #editStyle (#vscrollbar #hscrollbar #both) of #editText, #bitmapIcon (#stop #note #caution #question
  #error) of #bitmap instead of a member, #maxSize in #layoutStyle.
- Range of sliders: #increment is a step with the arrows, #jump one with a click beside the knob, #acceleration makes
  the arrows faster. Neighbours of the type #radioButton exclude each other.
- #editTextLarge, #labelNormal and #inverse are named in the table, but no version knows them.
- The callback gets 1 argument from a window: #windowOpening #windowClosed #windowZoomed #windowResized. From an item it
  gets 3: #itemChanged #itemClicked #itemEnteringFocus #itemLosingFocus, number of the item, list of the item.
  The name #nothing stands for no callback.
- Run returns the number of Stop. Alert returns the number of the button, FileOpen, FileSave and GetUrl return a string which
  is empty after Cancel. ItemUpdate cannot change the type.
- Errors before D11: -2147483647 failed, -2147483646 not initialized or wrong value. Since D11 the script stops.

Not implemented:
- Attributes #textSize, #textStyle, #popupStyle, #sliderStyle, #layoutStyle, #editStyle and #bitmapIcon, and of #valueRange
  #increment, #jump and #acceleration.
- Window #type, #xPosition, #yPosition, #closeBox, #canZoom and #modal: every window is a dialog in the center which stops the
  movie. The events #windowZoomed and #windowResized never come.
- WindowOperation #show, #hide and #zoom. #default, #title, #icon and #movable of Alert.

 */

namespace Director {

const char *MuiXtra::xlibName = "Mui";
const XlibFileDesc MuiXtra::fileNames[] = {
	{ "mui",   nullptr },
	{ "Mui Dialog",   nullptr },
	{ nullptr,        nullptr },
};

static MethodProto xlibMethods[] = {
	{ "new",				MuiXtra::m_new,					0, 0,	500 },
	{ "Initialize",			MuiXtra::m_Initialize,			1, 1,	500 },
	{ "Run",				MuiXtra::m_Run,					0, 0,	500 },
	{ "Stop",				MuiXtra::m_Stop,				1, 1,	500 },
	{ "WindowOperation",	MuiXtra::m_WindowOperation,		1, 1,	500 },
	{ "ItemUpdate",			MuiXtra::m_ItemUpdate,			2, 2,	500 },
	{ "GetWindowPropList",	MuiXtra::m_GetWindowPropList,	0, 0,	500 },
	{ "GetItemPropList",	MuiXtra::m_GetItemPropList,		0, 0,	500 },
	{ "GetWidgetList",		MuiXtra::m_GetWidgetList,		0, 0,	500 },
	{ "Alert",				MuiXtra::m_Alert,				1, 1,	500 },
	{ "GetUrl",				MuiXtra::m_GetUrl,				2, 2,	500 },
	{ "FileOpen",			MuiXtra::m_FileOpen,			1, 1,	500 },
	{ "FileSave",			MuiXtra::m_FileSave,			2, 2,	500 },
	{ nullptr, nullptr, 0, 0, 0 }
};

const BuiltinProto MuiXtra::builtins[] = {
	{ "MoaErrorToString",	MuiXtra::m_MoaErrorToString,	1, 1,	500, HBLTIN },
	{ nullptr, nullptr, 0, 0, 0, VOIDSYM }
};

MuiXtraObject::MuiXtraObject(ObjectType ObjectType) :Object<MuiXtraObject>("Mui") {
	_objType = ObjectType;
}

bool MuiXtraObject::hasProp(const Common::String &propName) {
	return (propName == "name");
}

Datum MuiXtraObject::getProp(const Common::String &propName) {
	if (propName == "name")
		return Datum(MuiXtra::xlibName);
	warning("MuiXtra::getProp: unknown property '%s'", propName.c_str());
	return Datum();
}

void MuiXtra::open(ObjectType type, const Common::Path &path) {
	MuiXtraObject::initMethods(xlibMethods);
	MuiXtraObject *xobj = new MuiXtraObject(type);
	if (type == kXtraObj) {
		g_lingo->_openXtras.push_back(xlibName);
		g_lingo->_openXtraObjects.push_back(xobj);
	}
	g_lingo->exposeXObject(xlibName, xobj);
	g_lingo->initBuiltIns(builtins);
}

void MuiXtra::close(ObjectType type) {
	g_lingo->cleanupBuiltIns(builtins);
	MuiXtraObject::cleanupMethods();
	g_lingo->_globalvars[xlibName] = Datum();
}

enum MuiItemType {
	kMuiNone,
	kMuiDividerV,
	kMuiDividerH,
	kMuiBitmap,
	kMuiCheckBox,
	kMuiRadioButton,
	kMuiPopupList,
	kMuiEditText,
	kMuiWindowBegin,
	kMuiWindowEnd,
	kMuiGroupHBegin,
	kMuiGroupHEnd,
	kMuiGroupVBegin,
	kMuiGroupVEnd,
	kMuiLabel,
	kMuiIntegerSliderH,
	kMuiFloatSliderH,
	kMuiDefaultPushButton,
	kMuiCancelPushButton,
	kMuiPushButton,
	kMuiToggleButton
};

// In the order of the types
static const char *const itemTypes[] = {
	"none", "dividerV", "dividerH", "bitmap", "checkBox", "radioButton", "PopupList", "editText", "WindowBegin", "WindowEnd", "GroupHBegin",
	"GroupHEnd", "GroupVBegin", "GroupVEnd", "label", "IntegerSliderH", "FloatSliderH", "defaultPushButton", "cancelPushButton", "pushButton", "toggleButton"
};

enum {
	kMuiMargin = 12,
	kMuiGap = 6,
	kMuiFloatSteps = 1000,
	kMuiItemCmd = 0x4D550000	// Plus the number of the item
};

static Datum getListProp(const Datum &list, const char *name) {
	if (list.type == PARRAY)
		for (auto &it : list.u.parr->arr)
			if (it.p.type == SYMBOL && it.p.u.s->equalsIgnoreCase(name))
				return it.v;
	return Datum();
}

static void setListProp(Datum &list, const char *name, const Datum &value) {
	for (auto &it : list.u.parr->arr) {
		if (it.p.type == SYMBOL && it.p.u.s->equalsIgnoreCase(name)) {
			it.v = value;
			return;
		}
	}
	addSymbolProp(list, name, value);
}

static Common::String getListString(const Datum &list, const char *name) {
	const Datum d = getListProp(list, name);
	return d.type == VOID ? Common::String() : d.asString();
}

static MuiItemType getItemType(const Datum &item) {
	const Common::String type = getListString(item, "type");
	for (uint i = 0; i < ARRAYSIZE(itemTypes); i++)
		if (type.equalsIgnoreCase(itemTypes[i]))
			return (MuiItemType)i;
	return kMuiNone;
}

static Datum getAttribute(const Datum &item, const char *name) {
	return getListProp(getListProp(item, "attributes"), name);
}

static Common::StringArray getLines(const Common::String &text) {
	Common::StringTokenizer tokens(text, "\r\n");
	return tokens.split();
}

static double getLimit(const Datum &item, const char *name, double other) {
	const Datum d = getListProp(getAttribute(item, "valueRange"), name);
	return d.type == VOID ? other : d.asFloat();
}

static int getLineHeight() {
	return (int)(g_gui.getFontHeight() / g_gui.getScaleFactor()) + 4;
}

class MuiDialog : public GUI::Dialog {
public:
	MuiDialog(MuiXtraObject *mui, const Common::Array<Common::Rect> &places, int width, int height);
	~MuiDialog() override;

	void open() override;
	void close() override;
	void handleCommand(GUI::CommandSender *sender, uint32 cmd, uint32 data) override;
	void handleKeyDown(Common::KeyState state) override;
	void handleTickle() override;

	void update(uint index);

private:
	void addItem(uint index, const Common::Rect &place);
	void sync(uint index);
	void setLabel(uint index);
	void setBitmap(uint index);

	MuiXtraObject *_mui;
	Common::Array<GUI::Widget *> _widgets;	// One for each item, or none
	Common::Array<Common::Array<GUI::StaticTextWidget *> > _labels;	// The lines of each item which is a label
	Common::Array<GUI::RadiobuttonGroup *> _groups;
	GUI::RadiobuttonGroup *_group = nullptr;	// Of the item before
	GUI::Widget *_lastFocus = nullptr;
	bool _isUpdating = true;	// Changes come from the movie
};

class MuiDivider : public GUI::Widget {
public:
	MuiDivider(GuiObject *boss, const Common::Rect &r) : GUI::Widget(boss, r.left, r.top, r.width(), r.height(), true) {}

protected:
	void drawWidget() override {
		if (_w >= _h)
			g_gui.theme()->drawLineSeparator(Common::Rect(_x, _y, _x + _w, _y + _h));
		else
			g_gui.theme()->drawWidgetBackground(Common::Rect(_x, _y, _x + 2, _y + _h), GUI::ThemeEngine::kWidgetBackgroundBorderSmall);
	}
};

// The value of an item is a member, its number or its name
static CastMember *getItemMember(const Datum &item) {
	const Datum value = getListProp(item, "value");
	if (!value.isCastRef() && value.type != INT && (value.type != STRING || value.asString().empty()))
		return nullptr;
	CastMember *member = g_director->getCurrentMovie()->getCastMember(value.asMemberID());
	return member && member->_type == kCastBitmap ? member : nullptr;
}

MuiDialog::MuiDialog(MuiXtraObject *mui, const Common::Array<Common::Rect> &places, int width, int height) :
		GUI::Dialog(0, 0, width, height, true), _mui(mui) {
	_x = (g_system->getOverlayWidth() - _w) / 2;
	_y = (g_system->getOverlayHeight() - _h) / 2;

	const Common::String name = getListString(mui->_window, "name");
	if (!name.empty())
		new GUI::StaticTextWidget(this, 0, kMuiGap, width, places[0].top - 2 * kMuiGap, true, name.decode(), Graphics::kTextAlignCenter);
	for (uint i = 0; i < mui->_items.size(); i++)
		addItem(i, places[i + 1]);

	_isUpdating = false;
	setDefaultFocusedWidget();
	_lastFocus = _focusedWidget;
}

MuiDialog::~MuiDialog() {
	for (auto &it : _groups)
		delete it;
}

void MuiDialog::addItem(uint index, const Common::Rect &r) {
	const Datum &item = _mui->_items[index];
	const MuiItemType type = getItemType(item);
	const Common::U32String title = getListString(item, "title").decode();
	const Common::U32String tip = getListProp(_mui->_window, "toolTips").asInt() ? getListString(item, "tip").decode() : Common::U32String();
	const uint32 cmd = kMuiItemCmd + index;
	GUI::Widget *widget = nullptr;

	if (type != kMuiRadioButton)
		_group = nullptr;
	_labels.resize(index + 1);

	switch (type) {
	case kMuiCheckBox:
	case kMuiToggleButton:
		widget = new GUI::CheckboxWidget(this, r.left, r.top, r.width(), r.height(), true, title, tip, cmd);
		break;

	case kMuiRadioButton:
		// Neighbours exclude each other
		if (!_group) {
			_group = new GUI::RadiobuttonGroup(this, cmd);
			_groups.push_back(_group);
		}
		widget = new GUI::RadiobuttonWidget(this, r.left, r.top, r.width(), r.height(), true, _group, index, title, tip);
		break;
	case kMuiPopupList: {
		const float scale = g_gui.getScaleFactor();
		widget = new GUI::PopUpWidget(this, r.left * scale, r.top * scale, r.width() * scale, r.height() * scale, tip, cmd);
		break;
	}
	case kMuiEditText:
		widget = new GUI::EditTextWidget(this, r.left, r.top, r.width(), r.height(), true, Common::U32String(), tip, cmd);
		break;
	case kMuiLabel: {
		// The movie can change the text later, so all lines for which there is space are made
		const int height = getLineHeight();
		const uint count = MAX<uint>(MAX<uint>(getLines(getListString(item, "value")).size(), r.height() / height), 1);
		const Common::String align = getAttribute(item, "textAlign").asString();
		for (uint i = 0; i < count; i++) {
			GUI::StaticTextWidget *line = new GUI::StaticTextWidget(this, r.left, r.top + i * height, r.width(), height, true, Common::U32String(),
				align.equalsIgnoreCase("right") ? Graphics::kTextAlignRight : align.equalsIgnoreCase("center") ? Graphics::kTextAlignCenter : Graphics::kTextAlignLeft, tip);
			_labels[index].push_back(line);
			widget = line;
		}
		break;
	}
	case kMuiIntegerSliderH:
	case kMuiFloatSliderH: {
		GUI::SliderWidget *slider = new GUI::SliderWidget(this, r.left, r.top, r.width(), r.height(), true, tip, cmd);
		slider->setMinValue(type == kMuiFloatSliderH ? 0 : (int)getLimit(item, "min", 0));
		slider->setMaxValue(type == kMuiFloatSliderH ? (int)kMuiFloatSteps : (int)getLimit(item, "max", 100));
		widget = slider;
		break;
	}
	case kMuiDefaultPushButton:
	case kMuiCancelPushButton:
	case kMuiPushButton:
		widget = new GUI::ButtonWidget(this, r.left, r.top, r.width(), r.height(), true, title, tip, cmd,
			type == kMuiDefaultPushButton ? Common::ASCII_RETURN : 0);
		break;
	case kMuiBitmap:
		widget = new GUI::GraphicsWidget(this, r.left, r.top, r.width(), r.height(), true, tip);
		break;
	case kMuiDividerV:
	case kMuiDividerH:
		widget = new MuiDivider(this, r);
		break;
	default:
		break;
	}
	_widgets.push_back(widget);
	update(index);
}

// Shows the values of an item
void MuiDialog::update(uint index) {
	const Datum &item = _mui->_items[index];
	const Datum value = getListProp(item, "value");
	GUI::Widget *widget = _widgets[index];
	if (!widget)
		return;

	const bool wasUpdating = _isUpdating;
	_isUpdating = true;
	const Common::U32String title = getListString(item, "title").decode();
	const Datum enabled = getListProp(item, "enabled");
	widget->setEnabled(enabled.type == VOID || enabled.asInt());

	const MuiItemType type = getItemType(item);
	switch (type) {
	case kMuiCheckBox:
	case kMuiToggleButton:
		((GUI::CheckboxWidget *)widget)->setLabel(title);
		((GUI::CheckboxWidget *)widget)->setState(value.asInt() != 0);
		break;

	case kMuiRadioButton:
		((GUI::RadiobuttonWidget *)widget)->setLabel(title);
		if (value.asInt())
			((GUI::RadiobuttonWidget *)widget)->setState(true);
		break;

	case kMuiPopupList: {
		GUI::PopUpWidget *popup = (GUI::PopUpWidget *)widget;
		const Datum list = getAttribute(item, "valueList");
		popup->clearEntries();

		if (list.type == ARRAY && !list.u.farr->arr.empty()) {
			int selected = 0;
			for (uint i = 0; i < list.u.farr->arr.size(); i++) {
				const Common::String text = list.u.farr->arr[i].asString();
				popup->appendEntry(text.decode());
				if (text == value.asString())
					selected = i;
			}

			popup->setSelected(selected);
		}
		break;
	}

	case kMuiEditText:
		((GUI::EditTextWidget *)widget)->setEditString(getListString(item, "value").decode());
		break;

	case kMuiLabel:
		setLabel(index);
		break;

	case kMuiBitmap:
		setBitmap(index);
		break;

	case kMuiIntegerSliderH:
		((GUI::SliderWidget *)widget)->setValue(value.asInt());
		break;

	case kMuiFloatSliderH: {
		const double low = getLimit(item, "min", 0.0), high = getLimit(item, "max", 1.0);
		((GUI::SliderWidget *)widget)->setValue(high > low ? (int)((value.asFloat() - low) / (high - low) * kMuiFloatSteps + 0.5) : 0);
		break;
	}

	case kMuiDefaultPushButton:
	case kMuiCancelPushButton:
	case kMuiPushButton:
		((GUI::ButtonWidget *)widget)->setLabel(title);
		break;

	default:
		break;
	}

	widget->markAsDirty();
	_isUpdating = wasUpdating;
}

// The picture fills the item
void MuiDialog::setBitmap(uint index) {
	GUI::GraphicsWidget *widget = (GUI::GraphicsWidget *)_widgets[index];
	widget->clearGfx();
	const Datum icon = getAttribute(_mui->_items[index], "bitmapIcon");
	if (icon.type != VOID)
		warning("STUB: MuiDialog::setBitmap(): the icon #%s is not drawn", icon.asString().c_str());

	CastMember *member = getItemMember(_mui->_items[index]);
	Graphics::Surface *picture = member && widget->getWidth() > 0 && widget->getHeight() > 0 ? member->getRGBImage() : nullptr;
	if (!picture)
		return;

	Graphics::Surface *scaled = picture->scale(widget->getWidth(), widget->getHeight(), true);
	widget->setGfx(scaled);
	scaled->free();
	delete scaled;
	picture->free();
	delete picture;
}

// The last line takes what does not fit
void MuiDialog::setLabel(uint index) {
	const Common::Array<GUI::StaticTextWidget *> &widgets = _labels[index];
	Common::Array<Common::U32String> lines;
	for (auto &line : getLines(getListString(_mui->_items[index], "value"))) {
		if (widgets.size() > 1 && !line.empty())
			g_gui.getFont().wordWrapText(line.decode(), widgets[0]->getWidth(), lines);
		else
			lines.push_back(line.decode());
	}

	for (uint i = 0; i < widgets.size(); i++) {
		Common::U32String text = i < lines.size() ? lines[i] : Common::U32String();
		for (uint n = widgets.size(); i + 1 == widgets.size() && n < lines.size(); n++)
			text += Common::U32String(" ") + lines[n];
		widgets[i]->setLabel(text);
		widgets[i]->markAsDirty();
	}
}

// Takes the value which the player has set, it keeps its type
void MuiDialog::sync(uint index) {
	Datum &item = _mui->_items[index];
	GUI::Widget *widget = _widgets[index];
	Datum value;
	switch (getItemType(item)) {
	case kMuiCheckBox:
	case kMuiToggleButton:
		value = ((GUI::CheckboxWidget *)widget)->getState() ? 1 : 0;
		break;

	case kMuiRadioButton:
		for (int i = index - 1; i >= 0 && getItemType(_mui->_items[i]) == kMuiRadioButton; i--)
			setListProp(_mui->_items[i], "value", 0);
		for (uint i = index + 1; i < _mui->_items.size() && getItemType(_mui->_items[i]) == kMuiRadioButton; i++)
			setListProp(_mui->_items[i], "value", 0);
		value = 1;
		break;

	case kMuiPopupList: {
		const Datum list = getAttribute(item, "valueList");
		const int selected = ((GUI::PopUpWidget *)widget)->getSelected();
		if (list.type == ARRAY && selected >= 0 && selected < (int)list.u.farr->arr.size())
			setListProp(item, "value", list.u.farr->arr[selected]);
		return;
	}

	case kMuiEditText:
		value = ((GUI::EditTextWidget *)widget)->getEditString().encode();
		break;

	case kMuiIntegerSliderH:
		value = ((GUI::SliderWidget *)widget)->getValue();
		break;

	case kMuiFloatSliderH: {
		const double low = getLimit(item, "min", 0.0), high = getLimit(item, "max", 1.0);
		value = low + (high - low) * ((GUI::SliderWidget *)widget)->getValue() / kMuiFloatSteps;
		break;
	}

	default:
		return;
	}

	if (getListProp(item, "value").type == STRING)
		value = value.asString();
	setListProp(item, "value", value);
}

void MuiDialog::open() {
	GUI::Dialog::open();
	_mui->notify("windowOpening");
}

void MuiDialog::close() {
	_mui->_dialog = nullptr;
	if (_mui->_nextLists.type != VOID)
		_mui->initialize(_mui->_nextLists);
	GUI::Dialog::close();
	_mui->notify("windowClosed");
}

void MuiDialog::handleCommand(GUI::CommandSender *sender, uint32 cmd, uint32 data) {
	if (cmd < kMuiItemCmd || cmd >= kMuiItemCmd + _mui->_items.size()) {
		GUI::Dialog::handleCommand(sender, cmd, data);
		return;
	}
	if (_isUpdating || !_mui->_dialog)
		return;

	uint index = cmd - kMuiItemCmd;
	const MuiItemType type = getItemType(_mui->_items[index]);
	if (type == kMuiRadioButton) {
		// All buttons of the group report a click on one of them
		for (auto &it : _groups)
			if (it->getCmd() == cmd)
				index = it->getValue();
		if (getListProp(_mui->_items[index], "value").asInt())
			return;
	}

	sync(index);
	_mui->notify(type == kMuiDefaultPushButton || type == kMuiCancelPushButton || type == kMuiPushButton ? "itemClicked" : "itemChanged", index);
}

void MuiDialog::handleKeyDown(Common::KeyState state) {
	if (state.keycode == Common::KEYCODE_ESCAPE) {
		for (uint i = 0; i < _mui->_items.size(); i++) {
			if (getItemType(_mui->_items[i]) == kMuiCancelPushButton) {
				_mui->notify("itemClicked", i);
				break;
			}
		}

		if (_mui->_dialog)
			close();
		return;
	}

	GUI::Dialog::handleKeyDown(state);
}

void MuiDialog::handleTickle() {
	GUI::Dialog::handleTickle();
	if (_focusedWidget == _lastFocus)
		return;

	GUI::Widget *const widgets[] = { _lastFocus, _focusedWidget };
	_lastFocus = _focusedWidget;
	for (uint n = 0; n < ARRAYSIZE(widgets); n++)
		for (uint i = 0; i < _widgets.size() && _mui->_dialog; i++)
			if (widgets[n] && _widgets[i] == widgets[n])
				_mui->notify(n ? "itemEnteringFocus" : "itemLosingFocus", i);
}

// Calls the handler of the movie
void MuiXtraObject::notify(const char *event, int index) {
	if (_callback.empty() || g_lingo->getHandler(_callback).type == VOIDSYM)
		return;

	g_lingo->push(newSymbol(event));
	if (index >= 0) {
		g_lingo->push(index + 1);
		g_lingo->push(_items[index].clone());
	}

	g_lingo->executeHandler(_callback, index >= 0 ? 3 : 1);
}

static int getTextWidth(const Common::String &text) {
	int width = 0;
	const Common::StringArray lines = getLines(text);
	for (auto &it : lines)
		width = MAX(width, (int)(g_gui.getStringWidth(it.decode()) / g_gui.getScaleFactor()) + 2);
	return width;
}

static Common::Rect getItemSize(const Datum &item) {
	const int line = getLineHeight();
	const int titleWidth = getTextWidth(getListString(item, "title"));
	const Common::String value = getListString(item, "value");

	switch (getItemType(item)) {
	case kMuiDividerV:
		return Common::Rect(4, line);

	case kMuiDividerH:
		return Common::Rect(line, 4);

	case kMuiBitmap: {
		CastMember *member = getItemMember(item);
		return member ? Common::Rect(member->_initialRect.width(), member->_initialRect.height()) : Common::Rect(32, 32);
	}

	case kMuiCheckBox:
	case kMuiRadioButton:
	case kMuiToggleButton:
		return Common::Rect(titleWidth + 28, line + 4);

	case kMuiPopupList: {
		int width = 0;
		const Datum list = getAttribute(item, "valueList");
		if (list.type == ARRAY)
			for (auto &it : list.u.farr->arr)
				width = MAX(width, getTextWidth(it.asString()));

		return Common::Rect(width + 32, line + 6);
	}

	case kMuiEditText:
		return Common::Rect(MAX(getTextWidth(value) + 16, 120), line + 6);

	case kMuiLabel:
		return Common::Rect(getTextWidth(value), line * MAX<uint>(getLines(value).size(), 1));

	case kMuiIntegerSliderH:
	case kMuiFloatSliderH:
		return Common::Rect(120, line + 2);

	case kMuiDefaultPushButton:
	case kMuiCancelPushButton:
	case kMuiPushButton:
		return Common::Rect(MAX(titleWidth + 20, 75), line + 6);

	default:
		return Common::Rect();
	}
}

// Places the items of a group one after another, those of a vertical one get the same width. Goes to the end of the group.
static Common::Rect layoutGroup(const Common::Array<Datum> &items, uint &index, int x, int y, bool isHorizontal, int width, Common::Array<Common::Rect> &places) {
	Common::Rect bounds(x, y, x, y);
	while (index < items.size()) {
		const uint i = index++;
		const MuiItemType type = getItemType(items[i]);
		Common::Rect r;

		if (type == kMuiWindowEnd || type == kMuiGroupHEnd || type == kMuiGroupVEnd)
			break;
		if (type == kMuiNone)
			continue;

		if (type == kMuiWindowBegin || type == kMuiGroupHBegin || type == kMuiGroupVBegin) {
			const uint first = index;
			r = layoutGroup(items, index, x, y, type == kMuiGroupHBegin, 0, places);
			if (type != kMuiGroupHBegin) {
				index = first;
				r = layoutGroup(items, index, x, y, false, r.width(), places);
			}
		} else {
			r = getItemSize(items[i]);
			r.moveTo(x, y);
			if (width)
				r.setWidth(width);
		}

		places[i + 1] = r;
		bounds.right = MAX(bounds.right, r.right);
		bounds.bottom = MAX(bounds.bottom, r.bottom);
		if (isHorizontal)
			x = r.right + kMuiGap;
		else
			y = r.bottom + kMuiGap;
	}

	return bounds;
}

void MuiXtraObject::run() {
	// The first place is that of the contents, below the name of the window
	Common::Array<Common::Rect> places(_items.size() + 1);
	const int top = getListString(_window, "name").empty() ? 0 : (int)(g_gui.getFontHeight() / g_gui.getScaleFactor()) + 2 * kMuiGap;
	const Common::String mode = getListString(_window, "mode");
	Common::Rect bounds;

	if (mode.equalsIgnoreCase("pixel") || mode.equalsIgnoreCase("dialogUnit")) {
		// A dialog unit is a part of the size of the font
		const bool isPixel = mode.equalsIgnoreCase("pixel");
		for (uint i = 0; i < _items.size(); i++) {
			const char *const names[] = { "locH", "locV", "width", "height" };
			int values[4];
			for (uint n = 0; n < 4; n++)
				values[n] = getListProp(_items[i], names[n]).asInt() * (isPixel ? 8 : n % 2 ? 13 : 12) / 8;

			Common::Rect r = getItemSize(_items[i]);
			r = Common::Rect(values[2] > 0 ? values[2] : r.width(), values[3] > 0 ? values[3] : r.height());
			r.moveTo(values[0], values[1] + top);
			places[i + 1] = r;
			bounds.extend(r);
		}

		bounds.right = MAX<int>(bounds.right, getListProp(_window, "width").asInt());
		bounds.bottom = MAX<int>(bounds.bottom, getListProp(_window, "height").asInt() + top);
	} else {
		uint index = 0;
		bounds = layoutGroup(_items, index, kMuiMargin, kMuiMargin + top, false, 0, places);
		bounds.right += kMuiMargin;
		bounds.bottom += kMuiMargin;
	}

	places[0] = Common::Rect(0, top, bounds.right, bounds.bottom);

	const Datum modal = getListProp(_window, "modal");
	if (modal.type != VOID && !modal.asInt())
		warning("STUB: MuiXtraObject::run(): the window is modal");

	Movie *movie = g_director->getCurrentMovie();
	movie->_inGuiMessageBox = true;
	g_director->_wm->clearHandlingWidgets();
	MuiDialog dialog(this, places, bounds.right, bounds.bottom);
	_dialog = &dialog;
	dialog.runModal();
	_dialog = nullptr;
	movie->_inGuiMessageBox = false;
}

void MuiXtraObject::initialize(const Datum &list) {
	const Datum window = getListProp(list, "windowPropList");
	const Datum items = getListProp(list, "windowItemList");
	_isReady = window.type == PARRAY && items.type == ARRAY;

	if (_isReady) {
		_window = window.clone();
		_callback = getListString(window, "callback");
		_items = items.clone().u.farr->arr;
	}

	_nextLists = Datum();
}

static MuiXtraObject *getMe() {
	return static_cast<MuiXtraObject *>(g_lingo->_state->me.u.obj);
}

// Before D11 a failed call was no error of the script, but had this result
static void failCall(int result, const char *message = "Error") {
	if (g_director->getVersion() >= 1100)
		g_lingo->lingoError("%s", message);
	else
		g_lingo->push(result);
}

static const int kMuiFailed = -2147483647;
static const int kMuiWrongState = -2147483646;

static bool popList(Datum &list) {
	list = g_lingo->pop();
	if (list.type == PARRAY || list.type == ARRAY)
		return true;
	g_lingo->lingoError("Object expected");
	return false;
}

static bool popString(Common::String &text) {
	const Datum d = g_lingo->pop();
	if (d.type != STRING) {
		g_lingo->lingoError("String expected");
		return false;
	}
	text = *d.u.s;
	return true;
}

void MuiXtra::m_new(int nargs) {
	g_lingo->push(g_lingo->_state->me);
}

void MuiXtra::m_Initialize(int nargs) {
	MuiXtraObject *me = getMe();
	Datum list;
	if (!popList(list))
		return;

	// The open window still needs its items
	if (me->_dialog)
		me->_nextLists = list.clone();
	else
		me->initialize(list);

	g_lingo->push(Datum());
}

void MuiXtra::m_Run(int nargs) {
	MuiXtraObject *me = getMe();
	if (!me->_isReady || me->_dialog) {
		failCall(kMuiFailed);
		return;
	}

	const Datum self = g_lingo->_state->me;	// The movie can forget it in its handler
	me->_stopCode = 0;
	if (g_director->getGameGID() != GID_TEST)
		me->run();
	g_lingo->push(me->_stopCode ? Datum(me->_stopCode) : Datum());
}

void MuiXtra::m_Stop(int nargs) {
	MuiXtraObject *me = getMe();
	const Datum code = g_lingo->pop();
	if (code.type != INT && code.type != FLOAT) {
		g_lingo->lingoError("Integer expected");
		return;
	}

	if (!me->_isReady) {
		failCall(kMuiWrongState);
		return;
	}

	me->_stopCode = code.asInt();
	if (me->_dialog)
		me->_dialog->close();
	g_lingo->push(Datum());
}

void MuiXtra::m_WindowOperation(int nargs) {
	MuiXtraObject *me = getMe();
	const Datum operation = g_lingo->pop();
	if (operation.type != SYMBOL) {
		g_lingo->lingoError("Symbol expected");
		return;
	}

	if (!me->_isReady) {
		failCall(kMuiWrongState);
		return;
	}

	const Common::String name = *operation.u.s;
	if (name.equalsIgnoreCase("tipsOn") || name.equalsIgnoreCase("tipsOff")) {
		setListProp(me->_window, "toolTips", name.equalsIgnoreCase("tipsOn") ? 1 : 0);
	} else if (name.equalsIgnoreCase("show") || name.equalsIgnoreCase("hide") || name.equalsIgnoreCase("zoom")) {
		warning("STUB: MuiXtra::m_WindowOperation(): #%s is missing", name.c_str());
	} else if (!name.equalsIgnoreCase("center")) {	// The window is always in the center
		failCall(kMuiWrongState, "Value out of range");
		return;
	}

	g_lingo->push(Datum());
}

void MuiXtra::m_ItemUpdate(int nargs) {
	MuiXtraObject *me = getMe();
	Datum list;
	if (!popList(list)) {
		return;
	}

	const Datum number = g_lingo->pop();
	const int index = number.asInt() - 1;
	if (list.type != PARRAY || index < 0 || index >= (int)me->_items.size() || getItemType(list) != getItemType(me->_items[index])) {
		failCall(kMuiFailed);
		return;
	}

	me->_items[index] = list.clone();
	if (me->_dialog)
		me->_dialog->update(index);
	g_lingo->push(Datum());
}

void MuiXtra::m_GetWindowPropList(int nargs) {
	Datum list = newPropList();
	addSymbolProp(list, "type", newSymbol("normal"));
	addSymbolProp(list, "name", Common::String("window"));
	addSymbolProp(list, "callback", Common::String("nothing"));
	addSymbolProp(list, "mode", newSymbol("data"));
	addSymbolProp(list, "xPosition", 100);
	addSymbolProp(list, "yPosition", 120);
	addSymbolProp(list, "width", 200);
	addSymbolProp(list, "height", 210);
	addSymbolProp(list, "modal", 1);
	addSymbolProp(list, "toolTips", 0);
	addSymbolProp(list, "closeBox", 1);
	addSymbolProp(list, "canZoom", 0);
	g_lingo->push(list);
}

void MuiXtra::m_GetItemPropList(int nargs) {
	Datum list = newPropList();
	addSymbolProp(list, "value", 0);
	addSymbolProp(list, "type", newSymbol("checkBox"));
	addSymbolProp(list, "attributes", newList());
	addSymbolProp(list, "title", Common::String("title"));
	addSymbolProp(list, "tip", Common::String("tip"));
	addSymbolProp(list, "locH", 20);
	addSymbolProp(list, "locV", 24);
	addSymbolProp(list, "width", 200);
	addSymbolProp(list, "height", 210);
	addSymbolProp(list, "enabled", 1);
	g_lingo->push(list);
}

void MuiXtra::m_GetWidgetList(int nargs) {
	Datum list = newList();
	for (uint i = kMuiNone + 1; i < ARRAYSIZE(itemTypes); i++)
		list.u.farr->arr.push_back(newSymbol(itemTypes[i]));
	g_lingo->push(list);
}

// Returns the number of the clicked button
void MuiXtra::m_Alert(int nargs) {
	Datum list;
	if (!popList(list))
		return;

	const Common::String type = getListString(list, "buttons");
	Common::U32StringArray buttons;
	if (type.equalsIgnoreCase("AbortRetryIgnore")) {
		buttons.push_back(Common::U32String("Abort"));
		buttons.push_back(Common::U32String("Retry"));
		buttons.push_back(Common::U32String("Ignore"));
	} else if (type.equalsIgnoreCase("RetryCancel")) {
		buttons.push_back(Common::U32String("Retry"));
	} else if (type.hasPrefixIgnoreCase("YesNo")) {
		buttons.push_back(Common::U32String("Yes"));
		buttons.push_back(Common::U32String("No"));
	} else {
		buttons.push_back(Common::U32String("OK"));
	}

	if (type.hasSuffixIgnoreCase("Cancel"))
		buttons.push_back(Common::U32String("Cancel"));

	if (!getListString(list, "title").empty() || getListProp(list, "icon").type != VOID)
		warning("STUB: MuiXtra::m_Alert(): the title '%s' and the icon are not shown", getListString(list, "title").c_str());

	uint clicked = 0;
	if (g_director->getGameGID() != GID_TEST) {
		Common::U32StringArray others(buttons);
		others.remove_at(0);

		Movie *movie = g_director->getCurrentMovie();
		movie->_inGuiMessageBox = true;
		g_director->_wm->clearHandlingWidgets();
		GUI::MessageDialog dialog(getListString(list, "message").decode(), buttons[0], others);
		clicked = dialog.runModal() - GUI::kMessageAlt + 1;
		movie->_inGuiMessageBox = false;
	}

	g_lingo->push(clicked < buttons.size() ? (int)clicked + 1 : 1);
}

void MuiXtra::m_GetUrl(int nargs) {
	g_lingo->pop();	// Whether the window can be moved
	Common::String url;
	if (!popString(url))
		return;

	class UrlDialog : public GUI::Dialog {
	public:
		GUI::EditTextWidget *_edit;
		UrlDialog(const Common::String &text) : GUI::Dialog(0, 0, 300, 80, true) {
			_x = (g_system->getOverlayWidth() - _w) / 2;
			_y = (g_system->getOverlayHeight() - _h) / 2;
			_edit = new GUI::EditTextWidget(this, 12, 12, 276, 22, true, text.decode());
			new GUI::ButtonWidget(this, 130, 46, 75, 22, true, Common::U32String("Cancel"), Common::U32String(), GUI::kCloseCmd);
			new GUI::ButtonWidget(this, 213, 46, 75, 22, true, Common::U32String("OK"), Common::U32String(), GUI::kOKCmd, Common::ASCII_RETURN);
		}
		void handleCommand(GUI::CommandSender *sender, uint32 cmd, uint32 data) override {
			if (cmd == GUI::kOKCmd) {
				setResult(1);
				close();
			} else {
				GUI::Dialog::handleCommand(sender, cmd, data);
			}
		}
	};

	if (g_director->getGameGID() != GID_TEST) {
		UrlDialog dialog(url);
		if (dialog.runModal() == 1)
			url = dialog._edit->getEditString().encode();
	}

	g_lingo->push(url);
}

// The name stays the same if the player cancels
static void showFileDialog(bool save, const Common::String &name, const Common::String &prompt) {
	const Common::String result = g_director->getGameGID() == GID_TEST ? Common::String() :
		getFileNameFromModal(save, save ? lastPathComponent(name, g_director->_dirSeparator) : Common::String(), prompt);
	g_lingo->push(result.empty() ? name : result);
}

void MuiXtra::m_FileOpen(int nargs) {
	Common::String name;
	if (popString(name))
		showFileDialog(false, name, Common::String());
}

void MuiXtra::m_FileSave(int nargs) {
	Common::String name, prompt;
	if (popString(prompt) && popString(name))
		showFileDialog(true, name, prompt);
}

void MuiXtra::m_MoaErrorToString(int nargs) {
	static const struct {
		int code;
		const char *text;
	} messages[] = {
		{ 1, "Invalid parameter passed" },
		{ 2, "Not enough memory available for attempted operation" },
		{ 3, "Xtra is currently busy" },
		{ 4, "Incorrect interface" },
		{ 5, "Incorrect class" },
		{ 6, "File not found" },
		{ 7, "Xtra not found" },
		{ 8, "Xtra is missing required function" },
		{ 9, "Xtra is missing class information" },
		{ 10, "Xtra isn't opened properly" },
		{ 11, "Xtra isn't compatible with hardware" },
		{ 12, "Computer dosen't have required FPU" },
		{ 13, "Minimum hardware required for operation is missing" },
		{ 14, "Required software component is missing" },
		{ 15, "Required Xtra is missing" },
		{ 16, "Not enough disk space" },
		{ 17, "MoaFreeUnused didn't free anything. All memory is in use" },
		{ 18, "Required callback missing" },
		{ 19, "Invalid key" },
		{ 20, "Internal error" },
		{ 21, "Unsupported code type" },
		{ 22, "Duplicate class IDs found" },
		{ 23, "Object has been disposed of" },
		{ 2000, "MOA core error: Interface not implemented" },
		{ 2001, "MOA core error: Interface not found" },
		{ 2002, "MOA core error: Internal error occurred" },
		{ 2003, "MOA core error: XAsset type unknown" },
		{ 2004, "MOA core error: GC type isn't supported" },
		{ 2005, "Property access error: Property not found" },
		{ 2006, "Property access error: Can't set property" },
		{ 2007, "Property access error: No memory allocated for string" },
		{ 2008, "Property access error: Argument out of valid range" },
		{ 2009, "Property access error: Integer expected" },
		{ 2010, "Property access error: Symbol expected" },
		{ 2011, "Property access error: Float expected" },
		{ 2012, "Property access error: String expected" },
		{ 2013, "Property access error: Point expected" },
		{ 2014, "Property access error: Rect expected" },
		{ 2015, "Call handler error: Function not found" },
		{ 2016, "Call handler error: No argument expected" },
		{ 2017, "Call handler error: One argument expected" },
		{ 2018, "Call handler error: Two arguments expected" },
		{ 2019, "Call handler error: Three arguments expected" },
		{ 2020, "Call handler error: Four arguments expected" },
		{ 2021, "Call handler error: Wrong number of arguments passed" },
		{ 2022, "Required Xtra or interface isn't registered" },
		{ 2023, "Stream in failed" },
		{ 2024, "Stream out failed" },
		{ 2025, "Free failed" },
		{ 2026, "Asset creation failed" },
		{ 2027, "GC not modifiable" },
		{ 2028, "GC not available" },
		{ 2029, "WinG not enabled" },
		{ 2030, "Unknown notify message code" },
		{ 2031, "Value types don't match" },
		{ 3011, "Tool Xtra error: Tool disabled" },
	};

	const Datum d = g_lingo->pop();
	if (d.type != INT && d.type != FLOAT) {
		g_lingo->lingoError("Integer expected");
		return;
	}

	const int code = d.asInt() - (-2147221504);
	for (uint i = 0; i < ARRAYSIZE(messages); i++) {
		if (messages[i].code == code) {
			g_lingo->push(Common::String(messages[i].text));
			return;
		}
	}

	g_lingo->push(Common::String(d.asInt() ? "Unknown or System specific error" : ""));
}

} // End of namespace Director
