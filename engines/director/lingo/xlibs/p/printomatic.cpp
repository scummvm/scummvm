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

#include "common/file.h"
#include "common/macresman.h"
#include "common/printman.h"
#include "common/ptr.h"
#include "common/system.h"

#include "graphics/blit.h"
#include "graphics/fonts/macfont.h"
#include "graphics/macgui/macfontmanager.h"
#include "graphics/macgui/macwindowmanager.h"
#include "graphics/managed_surface.h"

#include "gui/gui-manager.h"

#include "image/bmp.h"
#include "image/pict.h"

#include "director/director.h"
#include "director/cast.h"
#include "director/movie.h"
#include "director/picture.h"
#include "director/sprite.h"
#include "director/channel.h"
#include "director/score.h"
#include "director/util.h"
#include "director/window.h"
#include "director/castmember/text.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-object.h"
#include "director/lingo/lingo-utils.h"
#include "director/lingo/lingo-values.h"
#include "director/lingo/xlibs/p/printomatic.h"

/**************************************************
 *
 * USED IN:
 * Plates are People Too!
 * I Spy
 * getaheadmath
 *
 **************************************************/

/*
--  PrintOMatic XObject
--  Version 1.1.4, August 8, 1995
--  ©1994-95 Electronic Ink
--
--  STANDARD METHODS
I      mNew
X      mDispose
--
--  DOCUMENT ATTRIBUTES
X      mReset
I      mNewPage
XI     mSetPage, pageNum
IIIII  mSetMargins, left, top, right, bottom
X      mSetPrintableMargins
I      mGetPageWidth
I      mGetPageHeight
--
--  GRAPHICS STATE
XIII   mSetColor, r, g, b    (scale = 0-255)
XI     mSetGray, grayLevel   (scale = 0-100)
XII    mSetPenSize, h, v
XS     mSetTextFont, fontName
XI     mSetTextSize, fontSize
XS     mSetTextStyle, styleNames
XS     mSetTextJust, [ right | left | centered ]
--
--  TEXT ELEMENTS
XIIIII mTextBox, left, top, right, bottom, linkedToPrevious
V      mSetText, textString [, autoAppend]
V      mAppendText, textString [, autoAppend]
V      mAppendTextFile, fileName [, autoAppend]
V      mAppendTextResource, id | name [, autoAppend]
ISII   mDrawText, text, startH, startV
S      mGetInsertionPoint
--
--  MASTER FLOWS
XIIII  mMasterTextBox, left, top, right, bottom
V      mAppendMasterText, textString
V      mAppendMasterTextFiles, fileName
XIIII  mMasterPictBox, left, top, right, bottom
V      mAppendMasterPict, pict | pictFile | pictFolder | pictResID
X      mStageToMasterPict
--
--  GRAPHIC ELEMENTS
XIIII  mStrokedRect, left, top, right, bottom
XIIII  mFilledRect, left, top, right, bottom
XIIIII mStrokedRoundRect, left, top, right, bottom, cornerRadius
XIIIII mFilledRoundRect, left, top, right, bottom, cornerRadius
V      mStrokedOval [, left, top, right, bottom | , centerH, centerV, radius ]
V      mFilledOval [, left, top, right, bottom | , centerH, centerV, radius ]
XIIII  mLine, startH, startV, endH, endV
V      mPicture, pict | pictFile | pictResID, left, top [ , right, bottom ]
V      mStagePicture, left, top , right, bottom [,clipLeft ,clipTop ...]
V      m1BitStagePicture, left, top , right, bottom [,clipLeft ,clipTop ...]
V      mEPSFile, fileName, left, top , right, bottom
--
--  PRINTING
II     mSetLandscapeMode, trueOrFalse
XS     mSetDocumentName, name
I      mDoPageSetup
I      mDoJobSetup
XS     mSetProgressMsg, text
V      mSetProgressPict, pict
XII    mSetProgressLoc, left, top
I      mPrintPreview
V      mPrintPicts [, folder]
X      mPrint
--
--  SAVING TO DISK
ISISS  mSavePageSetup, fileName, resID, fileType, fileCreator
ISI    mGetPageSetup, fileName, resID
--
--  MISCELLANEOUS
XI     mHideMessages, trueOrFalse
IS     mSetPageNumSymbol, symbol
IS     mRegister, serialNumber


-- xtra PrintOMatic
--
-- PrintOMatic Xtra
-- Version 1.5.3
-- Copyright 1994-97 Electronic Ink
-- Published by g/matter, inc.
--
-- Product Information: http://www.gmatter.com/
-- Technical Support & Updates: <support@gmatter.com>
--
--
-- CREATE/DESTROY/RESET A DOCUMENT
new object
forget object
reset object
--
-- DOCUMENT/JOB SETUP
doPageSetup object      -- returns TRUE or FALSE
doJobSetup object       -- returns TRUE or FALSE
--
-- DOCUMENT ATTRIBUTES
setDocumentName object, string name
setLandscapeMode object, boolean landscape
setMargins object, rect margins
setPrintableMargins object
getPageWidth object   -- returns page width
getPageHeight object  -- returns page height
getPaperWidth object  -- returns paper width
getPaperHeight object -- returns paper height
--
-- CREATE/SET PAGES
newPage object -- returns page number
setPage object, int pageNumber
--
-- TEXT/GRAPHIC ATTRIBUTES
setTextFont object, string fontName -- returns TRUE if font was set
setTextSize object, int pointSize
setTextStyle object, string styleCodes
setTextJust object, string justification
setTextLineSpacing object, int spacing
setColor object, int red, int green, int blue
setGray object, int graylevel
setLineWeight object, int pointSize
--
-- GRAPHIC ELEMENTS
drawRect object, rect bounds, boolean filled
drawLine object, point start, point end
drawRoundRect object, rect bounds, int cornerRadius, boolean filled
drawOval object, rect bounds, boolean filled
drawText object, string text, point location
drawPicture object, *      -- castmem or fileName, location (point or rect)
drawStagePicture object, * -- location (point or rect), stage portion (rect)
--
-- CREATE FRAMES AND APPEND CONTENTS
newFrame object, rect bounds, boolean linkedToPrevious
append object, * any
appendFile object, * fileName
getInsertionPoint object -- returns string "page, x, y"
--
-- CUSTOMIZE THE PROGRESS BOX
setProgressMsg object, string message
setProgressPict object, * pictCastMember
setProgressLoc object, point location
--
-- PRINT OR PREVIEW
* printPreview *
* print *
--
-- MISCELLANEOUS
hideMessages object, boolean hide
setPageNumSymbol object, string symbol
+ register object, string serialNumber -- returns TRUE or FALSE
+ setLowMemLimits object, globalHeap, localHeap

Only on the Macintosh:
* printToPictFiles *
draw1bitStagePicture object, *
loadPageSetup object, string fileName, int resourceID
savePageSetup object, string fileName, string fileType, string fileCreator, int resourceID

Version 1.6 adds:
getLandscapeMode object -- returns TRUE or FALSE
getMargins object       -- returns margins in Rect form
clearProgressLoc object
* printStage *
+ getVersion object


-- xtra PrintOMatic_Lite
--
-- PrintOMatic Lite Xtra
-- Version 1.5.3
-- Copyright 1994-96 Electronic Ink
--
-- CREATE/DESTROY/RESET A DOCUMENT
new object
forget object
reset object
--
-- DOCUMENT PRINTING SETUP
doPageSetup object
doJobSetup object
setLandscapeMode object, boolean
setMargins object, rect
setDocumentName object, string
--
-- TEXT ATTRIBUTES
setTextFont object, string
setTextSize object, int
setTextStyle object, string
--
-- APPEND TO DOCUMENT
append object, *
--
-- PRINTING
* printPreview *
* print *


A document has pages of 8.5 x 11 inches with margins of one inch. All positions are in points inside of the margins. Text
and pictures flow through a chain of frames; with autoAppend a page is added with the same frames when the last one is full.
A line is as high as the line spacing, by default 120 % of the size of the text. A word needs space for the blank after it.

shortcut: there is no way to ask the user or the backend for the size of the paper, change it once there is one.
STUB: EPS files are only a box, and the page setup is not stored in files, as there is nothing to set up.
*/

namespace Director {

const char *PrintOMaticXObj::xlibName = "PrintOMatic";
static const char *const kLiteName = "PrintOMatic_Lite";
const XlibFileDesc PrintOMaticXObj::fileNames[] = {
	{ "PrintOMatic",		nullptr },
	{ "PrintOMatic MX",		nullptr },
	{ "PrintOMatic Lite",	nullptr },
	{ "PrintOMatic_Lite",	nullptr },
	{ "PMATIC",				nullptr },
	{ "POMLITE",			nullptr },
	{ nullptr,				nullptr },
};

static MethodProto xlibMethods[] = {
	{ "new",				PrintOMaticXObj::m_new,					 0, 0,	400 },
	{ "dispose",			PrintOMaticXObj::m_dispose,				 0, 0,	400 },
	{ "forget",				PrintOMaticXObj::m_dispose,				 0, 0,	500 },
	{ "reset",				PrintOMaticXObj::m_reset,				 0, 0,	400 },
	{ "newPage",			PrintOMaticXObj::m_newPage,				 0, 0,	400 },
	{ "setPage",			PrintOMaticXObj::m_setPage,				 1, 1,	400 },
	{ "setMargins",			PrintOMaticXObj::m_setMargins,			 1, 4,	400 },	// XObject: 4 numbers
	{ "getMargins",			PrintOMaticXObj::m_getMargins,			 0, 0,	500 },
	{ "setPrintableMargins",PrintOMaticXObj::m_setPrintableMargins,	 0, 0,	400 },
	{ "getPageWidth",		PrintOMaticXObj::m_getPageWidth,		 0, 0,	400 },
	{ "getPageHeight",		PrintOMaticXObj::m_getPageHeight,		 0, 0,	400 },
	{ "getPaperWidth",		PrintOMaticXObj::m_getPaperWidth,		 0, 0,	500 },
	{ "getPaperHeight",		PrintOMaticXObj::m_getPaperHeight,		 0, 0,	500 },
	{ "setColor",			PrintOMaticXObj::m_setColor,			 3, 3,	400 },
	{ "setGray",			PrintOMaticXObj::m_setGray,				 1, 1,	400 },
	{ "setPenSize",			PrintOMaticXObj::m_setPenSize,			 2, 2,	400 },
	{ "setLineWeight",		PrintOMaticXObj::m_setLineWeight,		 1, 1,	500 },
	{ "setTextFont",		PrintOMaticXObj::m_setTextFont,			 1, 1,	400 },
	{ "setTextSize",		PrintOMaticXObj::m_setTextSize,			 1, 1,	400 },
	{ "setTextStyle",		PrintOMaticXObj::m_setTextStyle,		 1, 1,	400 },
	{ "setTextJust",		PrintOMaticXObj::m_setTextJust,			 1, 1,	400 },
	{ "setTextLineSpacing",	PrintOMaticXObj::m_setTextLineSpacing,	 1, 1,	500 },
	{ "textBox",			PrintOMaticXObj::m_textBox,				 5, 5,	400 },
	{ "setText",			PrintOMaticXObj::m_setText,				-1, 0,	400 },
	{ "appendText",			PrintOMaticXObj::m_append,				-1, 0,	400 },
	{ "appendTextFile",		PrintOMaticXObj::m_appendFile,			-1, 0,	400 },
	{ "append",				PrintOMaticXObj::m_append,				-1, 0,	500 },
	{ "appendFile",			PrintOMaticXObj::m_appendFile,			-1, 0,	500 },
	{ "appendTextResource",	PrintOMaticXObj::m_appendTextResource,	-1, 0,	400 },
	{ "newFrame",			PrintOMaticXObj::m_newFrame,			 1, 2,	500 },
	{ "drawRect",			PrintOMaticXObj::m_drawRect,			 1, 2,	500 },
	{ "drawLine",			PrintOMaticXObj::m_drawLine,			 2, 3,	500 },
	{ "drawRoundRect",		PrintOMaticXObj::m_drawRoundRect,		 2, 3,	500 },
	{ "drawOval",			PrintOMaticXObj::m_drawOval,			 1, 2,	500 },
	{ "drawText",			PrintOMaticXObj::m_drawText,			 2, 3,	400 },	// XObject: 2 numbers
	{ "drawPicture",		PrintOMaticXObj::m_drawPicture,			-1, 0,	500 },
	{ "drawStagePicture",	PrintOMaticXObj::m_drawStagePicture,	-1, 0,	500 },
	{ "draw1bitStagePicture",PrintOMaticXObj::m_draw1bitStagePicture,-1, 0,	500 },
	{ "getInsertionPoint",	PrintOMaticXObj::m_getInsertionPoint,	 0, 0,	400 },
	{ "masterTextBox",		PrintOMaticXObj::m_masterTextBox,		 4, 4,	400 },
	{ "appendMasterText",	PrintOMaticXObj::m_appendMasterText,	-1, 0,	400 },
	{ "appendMasterTextFiles",PrintOMaticXObj::m_appendMasterTextFiles,-1, 0,	400 },
	{ "masterPictBox",		PrintOMaticXObj::m_masterPictBox,		 4, 4,	400 },
	{ "appendMasterPict",	PrintOMaticXObj::m_appendMasterPict,	-1, 0,	400 },
	{ "stageToMasterPict",	PrintOMaticXObj::m_stageToMasterPict,	 0, 0,	400 },
	{ "strokedRect",		PrintOMaticXObj::m_strokedRect,			 4, 4,	400 },
	{ "filledRect",			PrintOMaticXObj::m_filledRect,			 4, 4,	400 },
	{ "strokedRoundRect",	PrintOMaticXObj::m_strokedRoundRect,	 5, 5,	400 },
	{ "filledRoundRect",	PrintOMaticXObj::m_filledRoundRect,		 5, 5,	400 },
	{ "strokedOval",		PrintOMaticXObj::m_strokedOval,			-1, 0,	400 },
	{ "filledOval",			PrintOMaticXObj::m_filledOval,			-1, 0,	400 },
	{ "line",				PrintOMaticXObj::m_line,				 4, 4,	400 },
	{ "picture",			PrintOMaticXObj::m_drawPicture,			-1, 0,	400 },
	{ "stagePicture",		PrintOMaticXObj::m_drawStagePicture,	-1, 0,	400 },
	{ "1BitStagePicture",	PrintOMaticXObj::m_draw1bitStagePicture,-1, 0,	400 },
	{ "ePSFile",			PrintOMaticXObj::m_drawPicture,			-1, 0,	400 },
	{ "setLandscapeMode",	PrintOMaticXObj::m_setLandscapeMode,	 1, 1,	400 },
	{ "getLandscapeMode",	PrintOMaticXObj::m_getLandscapeMode,	 0, 0,	500 },
	{ "setDocumentName",	PrintOMaticXObj::m_setDocumentName,		 1, 1,	400 },
	{ "doPageSetup",		PrintOMaticXObj::m_doPageSetup,			 0, 0,	400 },
	{ "doJobSetup",			PrintOMaticXObj::m_doJobSetup,			 0, 0,	400 },
	{ "setProgressMsg",		PrintOMaticXObj::m_ignore,				-1, 0,	400 },
	{ "setProgressPict",	PrintOMaticXObj::m_ignore,				-1, 0,	400 },
	{ "setProgressLoc",		PrintOMaticXObj::m_ignore,				-1, 0,	400 },
	{ "clearProgressLoc",	PrintOMaticXObj::m_ignore,				-1, 0,	500 },
	{ "printPreview",		PrintOMaticXObj::m_printPreview,		-1, 0,	400 },
	{ "printPicts",			PrintOMaticXObj::m_printToPictFiles,	-1, 0,	400 },
	{ "printToPictFiles",	PrintOMaticXObj::m_printToPictFiles,	-1, 0,	500 },
	{ "print",				PrintOMaticXObj::m_print,				-1, 0,	400 },
	{ "printStage",			PrintOMaticXObj::m_printStage,			-1, 0,	500 },
	{ "savePageSetup",		PrintOMaticXObj::m_savePageSetup,		 4, 4,	400 },
	{ "getPageSetup",		PrintOMaticXObj::m_loadPageSetup,		 2, 2,	400 },
	{ "loadPageSetup",		PrintOMaticXObj::m_loadPageSetup,		 2, 2,	500 },
	{ "hideMessages",		PrintOMaticXObj::m_ignore,				 1, 1,	400 },
	{ "setPageNumSymbol",	PrintOMaticXObj::m_setPageNumSymbol,	 1, 1,	400 },
	{ "getVersion",			PrintOMaticXObj::m_getVersion,			 0, 0,	500 },
	{ "register",			PrintOMaticXObj::m_register,			 1, 1,	400 },
	{ "setLowMemLimits",	PrintOMaticXObj::m_ignore,				-1, 0,	500 },
	{ nullptr, nullptr, 0, 0, 0 }
};

static BuiltinProto xlibBuiltins[] = {
	{ "print",				PrintOMaticXObj::m_print,				-1, 0,	500, HBLTIN },
	{ "printPreview",		PrintOMaticXObj::m_printPreview,		-1, 0,	500, HBLTIN },
	{ "printStage",			PrintOMaticXObj::m_printStage,			-1, 0,	500, HBLTIN },
	{ "printToPictFiles",	PrintOMaticXObj::m_printToPictFiles,	-1, 0,	500, HBLTIN },
	{ nullptr, nullptr, 0, 0, 0, VOIDSYM }
};

static int roundToInt(double value) {
	return (int)floor(value + 0.5);
}

namespace PrintOMatic {

typedef Common::SharedPtr<Graphics::Surface> ImagePtr;

enum {
	kScale = 3,	// Units of a point. All lengths in the document are in them, it is what gets drawn.
	kPaperWidth = 612 * kScale,
	kPaperHeight = 792 * kScale,
	kMasterPage = 0
};

enum Justification {
	kJustLeft,
	kJustRight,
	kJustCentered
};

struct TextFormat {
	uint16 fontId = 0;
	uint16 size = 12;
	uint16 slant = Graphics::kMacFontRegular;
	byte color[3] = { 0, 0, 0 };

	const Graphics::Font *getFont() const {
		return g_director->_wm->_fontMan->getFont(Graphics::MacFont(fontId, size * kScale, slant));
	}
};

struct Item {
	enum Type {
		kShape,
		kLine,	// From the left top to the right bottom
		kText,
		kPicture
	};

	Type type = kShape;
	Common::Rect rect;
	byte color[3] = { 0, 0, 0 };
	int weight = 0;		// Of the outline, 0 is filled
	int radiusX = 0;
	int radiusY = 0;
	ImagePtr image;
	Common::U32String text;
	TextFormat format;
	int baseline = 0;
};

struct PageFrame {
	int page;
	Common::Rect rect;
};

// Text and pictures flow through it
struct Flow {
	struct Line {
		PageFrame frame;
		int top = 0;
		int height = 0;
		int ascent = 0;
		Common::Array<uint> items;	// In the page

		int bottom() const { return top + height; }
	};

	Common::Array<PageFrame> frames;	// Which are linked, there is no flow without one
	uint current = 0;
	int y = 0;
	bool isLineOpen = false;
	int just = kJustLeft;
	Common::Array<Line> lines;		// Since the last picture

	const PageFrame &frame() const { return frames[current]; }
};

struct Document {
	Common::Array<Common::Array<Item>> pages;	// The first one is drawn below all the others
	int page = kMasterPage;
	int margins[4] = { 72 * kScale, 72 * kScale, 72 * kScale, 72 * kScale };	// Left, top, right, bottom
	bool isLandscape = false;
	TextFormat format;
	int just = kJustLeft;
	int lineSpacing = -120;	// Below 0 percent of the text size, else points
	int lineWeight = 1;
	byte color[3] = { 0, 0, 0 };
	Common::String name;
	Common::String pageSymbol;
	Flow flow;
	Flow masterFlow;		// Only for the XObject
	Common::Rect masterPictBox;

	Document() { reset(); }

	void reset();
	int getPaperWidth() const { return isLandscape ? kPaperHeight : kPaperWidth; }
	int getPaperHeight() const { return isLandscape ? kPaperWidth : kPaperHeight; }
	int getWidth() const { return getPaperWidth() - margins[0] - margins[2]; }
	int getHeight() const { return getPaperHeight() - margins[1] - margins[3]; }
	bool isEmpty() const { return pages.size() == 1 && pages[0].empty(); }
	int newPage();
	void addItem(const Item &item) { pages[page].push_back(item); }

	void setStyle(const Common::String &style);
	void newFrame(Flow &target, int targetPage, const Common::Rect &rect, bool isLinked);
	void appendText(Flow &target, const Common::U32String &text, const TextFormat &textFormat, bool autoAppend);
	void appendPicture(Flow &target, const ImagePtr &image, bool autoAppend);
	void appendField(TextCastMember *field, bool autoAppend);
	void appendMember(const CastMemberID &id, bool autoAppend);
	void append(const Datum &value, bool autoAppend);
	void appendFile(Flow &target, const Common::String &name, bool autoAppend);
	Datum getInsertionPoint() const;

	void addShape(const Common::Rect &rect, int radiusX, int radiusY, bool isFilled);
	void addLine(const Common::Point &from, const Common::Point &to);
	void addText(const Common::U32String &text, const Common::Point &pos);
	void addPicture(const ImagePtr &image, Common::Rect rect);

	Graphics::ManagedSurface *draw(int number) const;
	bool print() const;
	bool preview() const;

private:
	bool nextFrame(Flow &target, bool autoAppend);
	bool startLine(Flow &target, const Graphics::Font &font, int spacing, bool autoAppend);
	void addRun(Flow &target, const Common::U32String &text, const TextFormat &textFormat, const Graphics::Font &font, int spacing);
	void closeLine(Flow &target);
	void alignLine(const Flow::Line &line, int justification);
	int getLineWidth(const Flow::Line &line) const;
	Common::Point getInsertionPos(const Flow &source) const;
	int getSpacing(const TextFormat &textFormat) const { return (lineSpacing < 0 ? -lineSpacing * textFormat.size / 100 : lineSpacing) * kScale; }
};

// The original shows them in a dialog
static void showError(const char *message) {
	warning("PrintOMatic: %s", message);
}

void Document::reset() {
	const bool wasLandscape = isLandscape;
	pages.clear();
	pages.resize(1);
	page = kMasterPage;
	for (int &margin : margins)
		margin = 72 * kScale;

	format = TextFormat();
	Graphics::MacFontManager *fontMan = g_director->_wm->_fontMan;
	format.fontId = g_director->getPlatform() == Common::kPlatformWindows ? MAX(fontMan->registerWindowsFont("Arial", "System"), 0) : (int)Graphics::kMacFontGeneva;
	just = kJustLeft;
	lineSpacing = -120;
	lineWeight = 1;
	color[0] = color[1] = color[2] = 0;

	pageSymbol.clear();
	flow = masterFlow = Flow();
	masterPictBox = Common::Rect();
	isLandscape = wasLandscape;
}

int Document::newPage() {
	pages.push_back(Common::Array<Item>());
	page = pages.size() - 1;
	return page;
}

void Document::setStyle(const Common::String &style) {
	int slant = Graphics::kMacFontRegular;
	bool isStart = true;
	for (uint i = 0; i < style.size(); i++) {
		const char c = tolower(style[i]);
		if (c == ' ' || c == ',') {
			isStart = true;
			continue;
		}

		if (!isStart)
			continue;

		isStart = false;

		// Only the first letter counts
		if (c == 'b')
			slant |= Graphics::kMacFontBold;
		else if (c == 'i')
			slant |= Graphics::kMacFontItalic;
		else if (c == 'u')
			slant |= Graphics::kMacFontUnderline;
		else if (c == 'n' || c == 'p')
			slant = Graphics::kMacFontRegular;
		else if (c == 'o' && g_director->getPlatform() != Common::kPlatformWindows)
			slant |= Graphics::kMacFontOutline;
		else if (c == 's' && g_director->getPlatform() != Common::kPlatformWindows)
			slant |= Graphics::kMacFontShadow;
	}

	format.slant = slant;
}

void Document::newFrame(Flow &target, int targetPage, const Common::Rect &rect, bool isLinked) {
	PageFrame added = { targetPage, rect };
	if (isLinked && !target.frames.empty()) {
		if ((target.frames.back().page == kMasterPage) != (targetPage == kMasterPage)) {
			showError("Can't link frames between a master page and a body page. The specified frame was not added to the document.");
			return;
		}

		target.frames.push_back(added);
		return;
	}

	target = Flow();
	target.frames.push_back(added);
	target.y = rect.top;
}

// Goes to the next one of the linked frames, if needed on a new page with the frames of the last page
bool Document::nextFrame(Flow &target, bool autoAppend) {
	closeLine(target);

	if (target.current + 1 == target.frames.size()) {
		const int last = target.frames.back().page;
		if (!autoAppend || last == kMasterPage)
			return false;

		const int added = newPage();
		for (uint i = 0, count = target.frames.size(); i < count; i++) {
			if (target.frames[i].page == last) {
				PageFrame copy = { added, target.frames[i].rect };
				target.frames.push_back(copy);
			}
		}
	}

	target.current++;
	target.y = target.frame().rect.top;

	return true;
}

int Document::getLineWidth(const Flow::Line &line) const {
	int width = 0;
	for (uint item : line.items)
		width += pages[line.frame.page][item].rect.width();
	return width;
}

void Document::alignLine(const Flow::Line &line, int justification) {
	int x = line.frame.rect.left;
	const int space = line.frame.rect.width() - getLineWidth(line);
	if (justification == kJustRight)
		x += space;
	else if (justification == kJustCentered)
		x += space / 2;

	for (uint index : line.items) {
		Item &item = pages[line.frame.page][index];
		item.rect = Common::Rect(x, line.top, x + item.rect.width(), line.bottom());
		item.baseline = line.top + line.ascent;
		x = item.rect.right;
	}
}

void Document::closeLine(Flow &target) {
	if (target.isLineOpen)
		target.y = target.lines.back().bottom();
	target.isLineOpen = false;
}

bool Document::startLine(Flow &target, const Graphics::Font &font, int spacing, bool autoAppend) {
	const int needed = target.lines.empty() ? spacing : font.getFontHeight();
	while (target.y + needed > target.frame().rect.bottom) {
		if (target.y == target.frame().rect.top) {
			warning("PrintOMatic: The frame is too small for a line of text");
			return false;
		}

		if (!nextFrame(target, autoAppend))
			return false;
	}

	Flow::Line line;
	line.frame = target.frame();
	line.top = target.y;
	line.height = font.getFontHeight();
	line.ascent = font.getFontAscent();
	target.lines.push_back(line);
	target.isLineOpen = true;

	return true;
}

void Document::addRun(Flow &target, const Common::U32String &text, const TextFormat &textFormat, const Graphics::Font &font, int spacing) {
	Flow::Line &line = target.lines.back();
	Item item;
	item.type = Item::kText;
	item.rect = Common::Rect(font.getStringWidth(text), 1);
	item.text = text;
	item.format = textFormat;

	pages[line.frame.page].push_back(item);
	line.items.push_back(pages[line.frame.page].size() - 1);
	line.height = MAX(line.height, spacing);
	line.ascent = MAX(line.ascent, font.getFontAscent());
	alignLine(line, target.just);
}

static bool isBlank(Common::u32char_type_t c) {
	return c < 0x80 && Common::isSpace(c);
}

void Document::appendText(Flow &target, const Common::U32String &text, const TextFormat &textFormat, bool autoAppend) {
	if (target.frames.empty())
		return;

	if (autoAppend && target.frame().page == kMasterPage && &target == &flow) {
		showError("Can't use autoAppend when adding text to the master page.");
		autoAppend = false;
	}

	const Graphics::Font *font = textFormat.getFont();
	const int spacing = getSpacing(textFormat);

	// It is for all the text up to the last picture
	if (target.just != just) {
		target.just = just;
		for (const Flow::Line &line : target.lines)
			alignLine(line, just);
	}

	uint pos = 0;
	uint lastFrame = (uint)-1;
	while (pos < text.size()) {
		if (!target.isLineOpen && !startLine(target, *font, spacing, autoAppend))
			return;	// What does not fit is not printed

		// Empty lines at the top of a frame are left out
		if (lastFrame != target.current && target.lines.back().items.empty() && target.lines.back().top == target.frame().rect.top)
			while (pos < text.size() && (text[pos] == '\r' || text[pos] == '\n'))
				pos++;

		lastFrame = target.current;

		const int space = target.frame().rect.width() - getLineWidth(target.lines.back());
		uint end = pos;
		bool isFull = false;
		while (end < text.size() && text[end] != '\r') {
			uint next = end;
			while (next < text.size() && isBlank(text[next]) && text[next] != '\r')
				next++;
			while (next < text.size() && !isBlank(text[next]))
				next++;
			if (next < text.size() && text[next] != '\r')
				next++;
			if (font->getStringWidth(text.substr(pos, next - pos)) > space) {
				isFull = true;
				break;
			}

			end = next;
		}

		if (isFull && end == pos && target.lines.back().items.empty()) {
			// The word is longer than the line
			end++;
			while (end < text.size() && font->getStringWidth(text.substr(pos, end + 1 - pos)) <= space)
				end++;
		}

		if (end > pos)
			addRun(target, text.substr(pos, end - pos), textFormat, *font, spacing);
		pos = end;

		if (isFull) {
			closeLine(target);
		} else if (pos < text.size()) {
			pos++;	// The return
			if (pos < text.size() && text[pos] == '\n')
				pos++;
			closeLine(target);
		}
	}
}

// The picture gets smaller if it is too large, except if the next frame has more space for it
void Document::appendPicture(Flow &target, const ImagePtr &image, bool autoAppend) {
	if (target.frames.empty() || !image || !image->w || !image->h)
		return;

	if (autoAppend && target.frame().page == kMasterPage) {
		showError("Can't use autoAppend when adding text to the master page.");
		autoAppend = false;
	}

	const int width = image->w * kScale, height = image->h * kScale;
	if (!target.lines.empty())
		target.y = getInsertionPos(target).y;
	target.isLineOpen = false;
	target.lines.clear();

	double scale;
	for (;;) {
		const Common::Rect &rect = target.frame().rect;
		scale = MIN(1.0, MIN((double)rect.width() / width, (double)(rect.bottom - target.y) / height));
		if (scale == 1.0)
			break;

		uint next = target.current + 1;
		if (next == target.frames.size()) {
			for (next = 0; target.frames[next].page != target.frame().page; next++)
				;
		}

		const Common::Rect &nextRect = target.frames[next].rect;
		if (scale >= MIN((double)nextRect.width() / width, (double)nextRect.height() / height) || target.y == rect.top)
			break;
		if (!nextFrame(target, autoAppend))
			return;
	}

	if (scale <= 0)
		return;

	const Common::Rect &rect = target.frame().rect;
	const int scaledWidth = roundToInt(width * scale);
	Item item;
	item.type = Item::kPicture;
	item.image = image;
	item.rect = Common::Rect(scaledWidth, roundToInt(height * scale));
	item.rect.translate(rect.left + (just == kJustRight ? rect.width() - scaledWidth : just == kJustCentered ? (rect.width() - scaledWidth) / 2 : 0), target.y);
	pages[target.frame().page].push_back(item);
	target.y = item.rect.bottom;
}

static ImagePtr makeImage(Graphics::Surface *surface) {
	// The one for drawing with alpha
	if (surface->format != Graphics::BlendBlit::getSupportedPixelFormat())
		surface->convertToInPlace(Graphics::BlendBlit::getSupportedPixelFormat());
	return ImagePtr(surface, Graphics::SurfaceDeleter());
}

static ImagePtr getImage(const Picture &picture) {
	const bool isIndexed = picture._surface.format.isCLUT8();
	return makeImage(picture._surface.convertTo(Graphics::BlendBlit::getSupportedPixelFormat(), isIndexed ? picture._palette : nullptr, picture._paletteColors));
}

static ImagePtr getImage(const CastMemberID &id) {
	CastMember *member = g_director->getCurrentMovie()->getCastMember(id);
	if (!member)
		return ImagePtr();

	member->load();
	if (member->_type == kCastBitmap) {
		ImageObject image(id);
		return image.update() && image.getSurface().getPixels() ? makeImage(image.getRGBImage()) : ImagePtr();
	}

	Graphics::Surface *image = member->getRGBImage();

	return image ? makeImage(image) : ImagePtr();
}

static Common::SharedPtr<Common::SeekableReadStream> openFile(const Common::String &name) {
	const Common::Path path = findPath(name);
	Common::SeekableReadStream *stream = path.empty() ? nullptr : Common::MacResManager::openFileOrDataFork(path);
	if (!stream)
		showError("Can't find the specified file.");
	return Common::SharedPtr<Common::SeekableReadStream>(stream);
}

// Null if the file is a text
static ImagePtr readImage(Common::SeekableReadStream &stream) {
	byte start[0x20e];
	const uint size = stream.read(start, sizeof(start));
	stream.seek(0);

	if (size > 4 && !memcmp(start, "%!PS", 4)) {
		warning("STUB: PrintOMatic: EPS files are only drawn as a box");

		while (!stream.eos()) {
			float left, bottom, right, top;
			if (sscanf(stream.readLine().c_str(), "%%%%BoundingBox: %f %f %f %f", &left, &bottom, &right, &top) != 4)
				continue;

			const int width = (int)(right - left), height = (int)(top - bottom);
			if (width < 1 || height < 1 || width > 8192 || height > 8192)
				break;

			Graphics::Surface *box = new Graphics::Surface();
			box->create(width, height, Graphics::BlendBlit::getSupportedPixelFormat());
			box->fillRect(Common::Rect(width, height), 0xffffffff);
			box->frameRect(Common::Rect(width, height), box->format.RGBToColor(128, 128, 128));
			return makeImage(box);
		}

		showError("The specified EPS file contains no bounding box information, and can't be placed into the document.");
		return ImagePtr(new Graphics::Surface(), Graphics::SurfaceDeleter());
	}

	Common::ScopedPtr<Image::ImageDecoder> decoder;
	if (size > 2 && !memcmp(start, "BM", 2)) {
		decoder.reset(new Image::BitmapDecoder());
	} else if (size == sizeof(start) && (!memcmp(start + 0x20a, "\x00\x11\x02\xff", 4) || !memcmp(start + 0x20a, "\x11\x01", 2))) {
		Image::PICTDecoder *pict = new Image::PICTDecoder();
		pict->setFontManager(g_director->_wm->_fontMan);
		decoder.reset(pict);
	} else {
		return ImagePtr();
	}

	if (!decoder->loadStream(stream) || !decoder->getSurface()) {
		showError("The specified file is an invalid type.");
		return ImagePtr(new Graphics::Surface(), Graphics::SurfaceDeleter());
	}

	return getImage(Picture(*decoder));
}

static ImagePtr getImage(const Datum &source) {
	if (source.type == CASTREF || source.type == FIELDREF)
		return getImage(source.asMemberID());
	if (source.type == PICTUREREF && source.u.picture->_picture)
		return getImage(*source.u.picture->_picture);

	if (source.type == OBJECT && source.u.obj->getName() == "image") {
		ImageObject *image = static_cast<ImageObject *>(source.u.obj);
		return image->update() ? makeImage(image->getRGBImage()) : ImagePtr();
	}

	if (source.type == STRING) {
		Common::SharedPtr<Common::SeekableReadStream> stream = openFile(*source.u.s);
		return stream ? readImage(*stream) : ImagePtr();
	}

	return ImagePtr();
}

// The part of the window which is running the script
static ImagePtr getStageImage(Common::Rect clip, bool isOneBit) {
	const Graphics::ManagedSurface *stage = g_director->getCurrentWindow()->getSurface();
	const Common::Rect bounds(stage->w, stage->h);
	clip = clip.isEmpty() ? bounds : clip.findIntersectingRect(bounds);
	if (clip.isEmpty())
		return ImagePtr();

	Graphics::ManagedSurface part(clip.width(), clip.height(), stage->format);
	part.copyRectToSurface(*stage, 0, 0, clip);
	ImagePtr image = getImage(Picture(part));
	if (isOneBit) {
		static const byte blackAndWhite[] = { 0, 0, 0, 255, 255, 255 };
		Common::ScopedPtr<Graphics::Surface, Graphics::SurfaceDeleter> dithered(image->convertTo(Graphics::PixelFormat::createFormatCLUT8(), nullptr, 0, blackAndWhite, 2));
		image = makeImage(dithered->convertTo(Graphics::BlendBlit::getSupportedPixelFormat(), blackAndWhite, 2));
	}

	return image;
}

// Splits the text of a field at the places where its style changes
void Document::appendField(TextCastMember *field, bool autoAppend) {
	field->load();
	TextFormat style = format;
	style.fontId = field->_fontId;
	style.size = field->_fontSize ? field->_fontSize : 12;
	style.slant = field->_textSlant;

	Common::U32String part;
	const Common::U32String &source = field->_ftext.empty() ? field->_ptext : field->_ftext;
	for (uint i = 0; i < source.size(); i++) {
		if (source[i] != '\001' || i + 1 >= source.size()) {
			part += source[i] == '\n' ? '\r' : source[i];
			continue;
		}

		if (source[i + 1] != '\016' || i + 24 > source.size()) {
			part += source[i++];	// Two of them stand for the character
			continue;
		}

		if (!part.empty())
			appendText(flow, part, style, autoAppend);
		part.clear();

		uint16 color16[3];
		const Common::U32String data = source.substr(i + 2, 22);
		const Common::u32char_type_t *s = data.c_str();
		s = Graphics::readHex(&style.fontId, s, 4);
		s = Graphics::readHex(&style.slant, s, 2);
		s = Graphics::readHex(&style.size, s, 4);

		for (int j = 0; j < 3; j++) {
			s = Graphics::readHex(&color16[j], s, 4);
			style.color[j] = color16[j] >> 8;
		}

		i += 23;
	}

	if (!part.empty())
		appendText(flow, part, style, autoAppend);

	// It stays for the texts after it
	format.fontId = style.fontId;
	format.size = style.size;
	format.slant = style.slant;
}

void Document::appendMember(const CastMemberID &id, bool autoAppend) {
	CastMember *member = g_director->getCurrentMovie()->getCastMember(id);
	if (member && member->_type == kCastText) {
		appendField(static_cast<TextCastMember *>(member), autoAppend);
		return;
	}

	const ImagePtr image = getImage(id);
	if (image)
		appendPicture(flow, image, autoAppend);
	else
		showError("Can't print this type of cast member.");
}

void Document::append(const Datum &value, bool autoAppend) {
	// Without a frame there is one as large as the page
	if (flow.frames.empty()) {
		if (page == kMasterPage && pages.size() == 1)
			newPage();
		else if (page == kMasterPage)
			page = pages.size() - 1;

		newFrame(flow, page, Common::Rect(getWidth(), getHeight()), false);
	}

	Movie *movie = g_director->getCurrentMovie();
	switch (value.type) {
	case ARRAY:
		for (const Datum &it : value.u.farr->arr)
			append(it, autoAppend);
		break;

	case PARRAY:
		for (const PCell &it : value.u.parr->arr)
			append(it.v, autoAppend);
		break;

	case CASTREF:
	case FIELDREF:
		appendMember(value.asMemberID(), autoAppend);
		break;

	case SPRITEREF: {
		const Channel *channel = movie->getScore()->getChannelById(value.u.i);
		if (channel)
			appendMember(channel->_sprite->_castId, autoAppend);
		break;
	}

	case CASTLIBREF: {
		const Cast *cast = movie->getCasts()->getValOrDefault(value.u.i, nullptr);
		if (!cast)
			break;

		for (int i = cast->_castArrayStart; i <= cast->_castArrayEnd; i++) {
			const CastMemberID id(i, value.u.i);
			const CastMember *member = movie->getCastMember(id);
			if (member && (member->_type == kCastText || member->_type == kCastBitmap || member->_type == kCastRichText))
				appendMember(id, autoAppend);
		}
		break;
	}

	case PICTUREREF:
	case OBJECT: {
		const ImagePtr image = getImage(value);
		if (image)
			appendPicture(flow, image, autoAppend);
		else
			showError("Can't print this type of data.");
		break;
	}

	case STRING:
	case FLOAT:
	case INT:
	case SYMBOL:
		appendText(flow, value.asString().decode(), format, autoAppend);
		break;

	default:
		showError("Can't print this type of data.");
		break;
	}
}

void Document::appendFile(Flow &target, const Common::String &fileName, bool autoAppend) {
	Common::SharedPtr<Common::SeekableReadStream> stream = openFile(fileName);
	if (!stream)
		return;

	const ImagePtr image = readImage(*stream);
	if (image) {
		appendPicture(target, image, autoAppend);
		return;
	}

	stream->seek(0);
	const Common::CodePage page8 = g_director->getPlatform() == Common::kPlatformWindows ? Common::kWindows1252 : Common::kMacRoman;
	appendText(target, stream->readString(0, stream->size()).decode(page8), format, autoAppend);
}

Common::Point Document::getInsertionPos(const Flow &source) const {
	const Common::Rect &rect = source.frame().rect;
	const int x = just == kJustRight ? rect.right : just == kJustCentered ? rect.left + rect.width() / 2 : rect.left;
	if (source.lines.empty())
		return Common::Point(x, source.y);

	const Flow::Line &line = source.lines.back();
	const int next = source.isLineOpen ? 0 : line.height;
	if (line.items.empty())
		return Common::Point(x, line.top + next);

	return Common::Point(pages[line.frame.page][line.items.back()].rect.right, line.bottom() + next);
}

Datum Document::getInsertionPoint() const {
	if (flow.frames.empty())
		return Common::String("0, 0, 0");
	const Common::Point pos = getInsertionPos(flow);
	return Common::String::format("%d, %d, %d", flow.frame().page, pos.x / kScale, pos.y / kScale);
}

void Document::addShape(const Common::Rect &rect, int radiusX, int radiusY, bool isFilled) {
	Item item;
	item.rect = rect;
	item.radiusX = radiusX;
	item.radiusY = radiusY;
	item.weight = isFilled ? 0 : MAX(lineWeight, 1) * kScale;
	memcpy(item.color, color, sizeof(color));
	addItem(item);
}

void Document::addLine(const Common::Point &from, const Common::Point &to) {
	Item item;
	item.type = Item::kLine;
	item.rect.left = from.x;	// Can be right of the other end
	item.rect.top = from.y;
	item.rect.right = to.x;
	item.rect.bottom = to.y;
	item.weight = MAX(lineWeight, 1) * kScale;
	memcpy(item.color, color, sizeof(color));
	addItem(item);
}

void Document::addText(const Common::U32String &text, const Common::Point &pos) {
	const Graphics::Font *font = format.getFont();
	const int width = font->getStringWidth(text);
	Item item;
	item.type = Item::kText;
	item.text = text;
	item.format = format;
	item.baseline = pos.y;
	item.rect = Common::Rect(width, font->getFontHeight());
	item.rect.translate(pos.x - (just == kJustRight ? width : just == kJustCentered ? width / 2 : 0), pos.y - font->getFontAscent());
	addItem(item);
}

// An empty rectangle is the position of the picture in its own size
void Document::addPicture(const ImagePtr &image, Common::Rect rect) {
	if (!image || !image->w || !image->h)
		return;

	double scale = kScale;
	if (!rect.isEmpty())
		scale = MIN((double)rect.width() / image->w, (double)rect.height() / image->h);
	Item item;
	item.type = Item::kPicture;
	item.image = image;
	item.rect = Common::Rect(rect.left, rect.top, rect.left + roundToInt(image->w * scale), rect.top + roundToInt(image->h * scale));
	addItem(item);
}

// How far a row of a rectangle with round corners starts from its edge
static double getRowInset(const Common::Rect &rect, int radiusX, int radiusY, int y) {
	const double fromEdge = MIN(y - rect.top, rect.bottom - 1 - y) + 0.5;
	if (!radiusX || fromEdge >= radiusY)
		return 0;
	const double part = (radiusY - fromEdge) / radiusY;
	return radiusX * (1 - sqrt(1 - part * part));
}

static void drawShape(Graphics::ManagedSurface &surface, const Item &item, const Common::Point &origin, uint32 pixel) {
	Common::Rect rect = item.rect;
	rect.translate(origin.x, origin.y);
	const int radiusX = MIN<int>(item.radiusX, rect.width() / 2), radiusY = MIN<int>(item.radiusY, rect.height() / 2);
	Common::Rect inner = rect;
	const bool isFilled = !item.weight || rect.width() <= 2 * item.weight || rect.height() <= 2 * item.weight;
	if (!isFilled)
		inner.grow(-item.weight);

	for (int y = MAX<int>(rect.top, 0); y < MIN<int>(rect.bottom, surface.h); y++) {
		const int inset = roundToInt(getRowInset(rect, radiusX, radiusY, y));
		if (isFilled || y < inner.top || y >= inner.bottom) {
			surface.hLine(rect.left + inset, y, rect.right - inset - 1, pixel);
			continue;
		}

		const int innerInset = roundToInt(getRowInset(inner, MAX(radiusX - item.weight, 0), MAX(radiusY - item.weight, 0), y));
		surface.hLine(rect.left + inset, y, inner.left + innerInset - 1, pixel);
		surface.hLine(inner.right - innerInset, y, rect.right - inset - 1, pixel);
	}
}

// The caller deletes it
Graphics::ManagedSurface *Document::draw(int number) const {
	Graphics::ManagedSurface *surface = new Graphics::ManagedSurface(getPaperWidth(), getPaperHeight(), Graphics::BlendBlit::getSupportedPixelFormat());
	surface->clear(surface->format.RGBToColor(255, 255, 255));
	const Common::Point origin(margins[0], margins[1]);
	const Common::U32String symbol = pageSymbol.decode();

	const int sources[] = { kMasterPage, number };
	for (int source : sources) {
		for (const Item &item : pages[source]) {
			const uint32 pixel = surface->format.RGBToColor(item.color[0], item.color[1], item.color[2]);
			Common::Rect rect = item.rect;
			rect.translate(origin.x, origin.y);

			switch (item.type) {
			case Item::kShape:
				drawShape(*surface, item, origin, pixel);
				break;

			case Item::kLine:
				surface->drawThickLine(rect.left, rect.top, rect.right, rect.bottom, item.weight, item.weight, pixel);
				break;

			case Item::kText: {
				Common::U32String text = item.text;
				if (!symbol.empty()) {
					Common::U32String replaced;
					for (uint i = 0; i < text.size(); i++) {
						if (text[i] == symbol[0])	// Only the first letter counts
							replaced += Common::U32String(Common::String::format("%d", number));
						else
							replaced += text[i];
					}

					text = replaced;
				}

				const Graphics::Font *font = item.format.getFont();
				font->drawString(surface, text, rect.left, item.baseline + origin.y - font->getFontAscent(), surface->w - rect.left,
					surface->format.RGBToColor(item.format.color[0], item.format.color[1], item.format.color[2]));
				break;
			}

			case Item::kPicture: {
				if (rect.isEmpty())
					break;

				Common::ScopedPtr<Graphics::Surface, Graphics::SurfaceDeleter> scaled(item.image->scale(rect.width(), rect.height(), rect.width() < item.image->w));
				surface->blendBlitFrom(*scaled, Common::Point(rect.left, rect.top));
				break;
			}

			default:
				break;
			}
		}
	}

	return surface;
}

// The dialog of the system with a preview, for each of the pages
bool Document::print() const {
	if (isEmpty() || pages.size() == 1) {
		showError("Can't print an empty document.");
		return false;
	}

	if (g_director->getGameGID() == GID_TEST || debugChannelSet(-1, kDebugFewFramesOnly)) {
		warning("PrintOMatic: Not printing %d pages due to tests", pages.size() - 1);
		return true;
	}

	Movie *movie = g_director->getCurrentMovie();
	movie->_inGuiMessageBox = true;
	g_director->_wm->clearHandlingWidgets();
	g_system->getPrintingManager()->setJobName(name.empty() ? "PrintOMatic Xtra Output" : name);
	for (uint i = 1; i < pages.size() && !g_director->shouldQuit(); i++) {
		Common::ScopedPtr<Graphics::ManagedSurface> surface(draw(i));
		g_gui.printImage(*surface, true, true, isLandscape ? kPageOrientationLandscape : kPageOrientationPortrait);
	}

	movie->_inGuiMessageBox = false;

	return true;
}

// A key or a click shows the next page, Escape ends it
bool Document::preview() const {
	if (isEmpty() || pages.size() == 1) {
		showError("Can't print preview an empty document.");
		return false;
	}
	if (g_director->getGameGID() == GID_TEST || debugChannelSet(-1, kDebugFewFramesOnly))
		return true;

	const Graphics::PixelFormat screenFormat = g_system->getScreenFormat();
	const int width = g_system->getWidth(), height = g_system->getHeight();
	bool isComplete = true;
	for (uint i = 1; i < pages.size() && isComplete; i++) {
		Common::ScopedPtr<Graphics::ManagedSurface> surface(draw(i));
		const double scale = MIN((double)width / surface->w, (double)height / surface->h);
		Common::ScopedPtr<Graphics::ManagedSurface> scaled(surface->scale(MAX(1, (int)(surface->w * scale)), MAX(1, (int)(surface->h * scale)), true));
		Graphics::ManagedSurface screen(width, height, scaled->format);
		screen.clear(screen.format.RGBToColor(128, 128, 128));
		screen.blitFrom(*scaled, Common::Point((width - scaled->w) / 2, (height - scaled->h) / 2));
		Common::ScopedPtr<Graphics::Surface, Graphics::SurfaceDeleter> converted(screen.rawSurface().convertTo(screenFormat, nullptr, 0, g_director->getPalette(), 256));
		g_system->copyRectToScreen(converted->getPixels(), converted->pitch, 0, 0, width, height);

		bool isDone = false;
		while (!isDone) {
			Common::Event event;
			while (!isDone && g_system->getEventManager()->pollEvent(event)) {
				if (event.type == Common::EVENT_QUIT) {
					g_director->processEventQUIT();
					isDone = true;
					isComplete = false;
				} else if (event.type == Common::EVENT_KEYDOWN) {
					isDone = true;
					isComplete = event.kbd.keycode != Common::KEYCODE_ESCAPE;
				} else if (event.type == Common::EVENT_LBUTTONUP) {
					isDone = true;
				}
			}

			g_system->updateScreen();
			g_system->delayMillis(10);
		}
	}

	g_director->_wm->setFullRefresh(true);

	return isComplete;
}

} // End of namespace PrintOMatic

using namespace PrintOMatic;

PrintOMaticXObject::PrintOMaticXObject(ObjectType ObjectType) : Object<PrintOMaticXObject>("PrintOMatic"), _document(new Document()) {
	_objType = ObjectType;
}

PrintOMaticXObject::PrintOMaticXObject(const PrintOMaticXObject &other) : Object<PrintOMaticXObject>(other), _document(new Document()) {
}

PrintOMaticXObject::~PrintOMaticXObject() {
	delete _document;
}

bool PrintOMaticXObject::hasProp(const Common::String &propName) {
	return (propName == "name");
}

Datum PrintOMaticXObject::getProp(const Common::String &propName) {
	if (propName == "name")
		return Datum(PrintOMaticXObj::xlibName);
	warning("PrintOMaticXObject: unknown property '%s'", propName.c_str());
	return Datum();
}

// The small edition only has fewer handlers
void PrintOMaticXObj::open(ObjectType type, const Common::Path &path) {
	for (const Common::String &name : g_lingo->_openXtras) {
		if (name.equalsIgnoreCase(xlibName))
			return;
	}

	PrintOMaticXObject::initMethods(xlibMethods);
	PrintOMaticXObject *xobj = new PrintOMaticXObject(type);
	if (type == kXtraObj) {
		g_lingo->_openXtras.push_back(xlibName);
		g_lingo->_openXtraObjects.push_back(xobj);
		g_lingo->_openXtras.push_back(kLiteName);
		g_lingo->_openXtraObjects.push_back(xobj);
		g_lingo->initBuiltIns(xlibBuiltins);
	}

	g_lingo->exposeXObject(xlibName, xobj);
	g_lingo->exposeXObject(kLiteName, xobj);
}

void PrintOMaticXObj::close(ObjectType type) {
	PrintOMaticXObject::cleanupMethods();
	g_lingo->_globalvars[xlibName] = Datum();
	g_lingo->_globalvars[kLiteName] = Datum();
}

static Document &getDocument() {
	return *static_cast<PrintOMaticXObject *>(g_lingo->_state->me.u.obj)->_document;
}

static Common::Array<Datum> popArgs(int nargs) {
	Common::Array<Datum> args(nargs);
	for (int i = nargs - 1; i >= 0; i--)
		args[i] = g_lingo->pop();
	return args;
}

// The last argument tells if pages can be added, it is not needed
static bool popAutoAppend(Common::Array<Datum> &args) {
	if (args.empty() || args.back().type != INT)
		return true;
	const bool autoAppend = args.back().asInt() != 0;
	args.pop_back();
	return autoAppend;
}

static int getNumber(const Common::Array<Datum> &args, uint index) {
	return index < args.size() ? roundToInt(args[index].asFloat()) : 0;
}

// Points or rectangles, and the numbers of the XObject. Moves the index after them. Without a size the rectangle is empty.
static bool getPlace(const Common::Array<Datum> &args, uint &index, Common::Rect &rect) {
	if (index >= args.size())
		return false;

	double values[4] = { 0, 0, 0, 0 };
	const Datum &first = args[index];
	uint count = 0;
	if (first.type == POINT || first.type == RECT || first.type == ARRAY) {
		count = MIN<uint>(first.u.farr->arr.size(), 4);
		for (uint i = 0; i < count; i++)
			values[i] = first.u.farr->arr[i].asFloat();
		index++;
	} else {
		for (; count < 4 && index < args.size() && args[index].isNumeric(); count++)
			values[count] = args[index++].asFloat();
	}

	if (count < 4) {
		values[2] = values[0];
		values[3] = values[1];
	}

	int16 units[4];
	for (int i = 0; i < 4; i++)
		units[i] = CLIP<int>(roundToInt(values[i] * kScale), -16000, 16000);
	rect.left = MIN(units[0], units[2]);
	rect.top = MIN(units[1], units[3]);
	rect.right = MAX(units[0], units[2]);
	rect.bottom = MAX(units[1], units[3]);

	return count >= 2;
}

void PrintOMaticXObj::m_new(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(g_lingo->_state->me);
}

void PrintOMaticXObj::m_dispose(int nargs) {
	g_lingo->dropStack(nargs);
	getDocument().reset();
}

void PrintOMaticXObj::m_reset(int nargs) {
	g_lingo->dropStack(nargs);
	getDocument().reset();
}

void PrintOMaticXObj::m_newPage(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(getDocument().newPage());
}

void PrintOMaticXObj::m_setPage(int nargs) {
	const int page = g_lingo->pop().asInt();
	Document &document = getDocument();
	if (page > 1000) {	// Would only fill the memory
		showError("One or more parameters were invalid.");
		return;
	}

	while ((int)document.pages.size() <= page)
		document.newPage();
	document.page = MAX(page, (int)kMasterPage);
}

void PrintOMaticXObj::m_setMargins(int nargs) {
	const Common::Array<Datum> args = popArgs(nargs);
	Document &document = getDocument();

	// They need not be in order as in a rectangle
	Common::Array<Datum> values = args;
	if (args[0].type == RECT || args[0].type == ARRAY)
		values = args[0].u.farr->arr;

	if (!document.isEmpty()) {
		showError("Can't change the margins on a document that's not empty.");
	} else if (values.size() == 4) {
		for (int i = 0; i < 4; i++)
			document.margins[i] = CLIP(getNumber(values, i), 0, 300) * kScale;
	}

	if (nargs == 4)
		g_lingo->push(document.isEmpty());
}

void PrintOMaticXObj::m_getMargins(int nargs) {
	g_lingo->dropStack(nargs);
	Datum rect = newList();
	rect.type = RECT;
	for (int margin : getDocument().margins)
		rect.u.farr->arr.push_back(margin / kScale);
	g_lingo->push(rect);
}

void PrintOMaticXObj::m_setPrintableMargins(int nargs) {
	g_lingo->dropStack(nargs);
	// A quarter of an inch, as most printers have it
	for (int &margin : getDocument().margins)
		margin = 18 * kScale;
}

#define GETSIZE(method, value) \
	void PrintOMaticXObj::method(int nargs) { \
		g_lingo->dropStack(nargs); \
		g_lingo->push(getDocument().value() / kScale); \
	}

GETSIZE(m_getPageWidth, getWidth)
GETSIZE(m_getPageHeight, getHeight)
GETSIZE(m_getPaperWidth, getPaperWidth)
GETSIZE(m_getPaperHeight, getPaperHeight)

void PrintOMaticXObj::m_setColor(int nargs) {
	const Common::Array<Datum> args = popArgs(nargs);
	Document &document = getDocument();

	for (int i = 0; i < 3; i++) {
		if (getNumber(args, i) < 0 || getNumber(args, i) > 255) {
			showError("An illegal color was specified.");
			return;
		}
	}

	for (int i = 0; i < 3; i++)
		document.color[i] = document.format.color[i] = getNumber(args, i);
}

void PrintOMaticXObj::m_setGray(int nargs) {
	const int gray = CLIP(g_lingo->pop().asInt(), 0, 100);	// 100 is black
	Document &document = getDocument();
	for (int i = 0; i < 3; i++)
		document.color[i] = document.format.color[i] = 255 * (100 - gray) / 100;
}

void PrintOMaticXObj::m_setPenSize(int nargs) {
	const Common::Array<Datum> args = popArgs(nargs);
	// shortcut: pens are as wide as high, until a movie has other ones
	getDocument().lineWeight = CLIP(MAX(getNumber(args, 0), getNumber(args, 1)), 0, 300);
}

void PrintOMaticXObj::m_setLineWeight(int nargs) {
	getDocument().lineWeight = CLIP(g_lingo->pop().asInt(), 0, 300);
}

void PrintOMaticXObj::m_setTextFont(int nargs) {
	getDocument().format.fontId = getTextFontId(g_director->getCurrentMovie()->getCast(), g_lingo->pop().asString());
}

void PrintOMaticXObj::m_setTextSize(int nargs) {
	getDocument().format.size = CLIP(g_lingo->pop().asInt(), 1, 500);
}

void PrintOMaticXObj::m_setTextStyle(int nargs) {
	getDocument().setStyle(g_lingo->pop().asString());
}

void PrintOMaticXObj::m_setTextJust(int nargs) {
	const Common::String just = g_lingo->pop().asString();
	const char first = just.empty() ? 0 : tolower(just[0]);
	getDocument().just = first == 'c' ? kJustCentered : first == 'r' ? kJustRight : kJustLeft;
}

void PrintOMaticXObj::m_setTextLineSpacing(int nargs) {
	getDocument().lineSpacing = CLIP(g_lingo->pop().asInt(), -1000, 1000);
}

void PrintOMaticXObj::m_textBox(int nargs) {
	const Common::Array<Datum> args = popArgs(nargs);
	Document &document = getDocument();
	Common::Rect rect;
	uint index = 0;
	if (getPlace(args, index, rect))
		document.newFrame(document.flow, document.page, rect, getNumber(args, 4) != 0);
}

void PrintOMaticXObj::m_newFrame(int nargs) {
	const Common::Array<Datum> args = popArgs(nargs);
	Document &document = getDocument();
	Common::Rect rect;
	uint index = 0;
	if (getPlace(args, index, rect))
		document.newFrame(document.flow, document.page, rect, index < args.size() && args[index].asInt());
}

void PrintOMaticXObj::m_append(int nargs) {
	Common::Array<Datum> args = popArgs(nargs);
	const bool autoAppend = popAutoAppend(args);
	for (const Datum &arg : args)
		getDocument().append(arg, autoAppend);
	g_lingo->push(0);
}

// Replaces the text of the boxes
void PrintOMaticXObj::m_setText(int nargs) {
	Document &document = getDocument();
	for (const Flow::Line &line : document.flow.lines) {
		for (uint item : line.items)
			document.pages[line.frame.page][item].text.clear();
	}

	document.flow.lines.clear();
	document.flow.isLineOpen = false;
	document.flow.current = 0;
	if (!document.flow.frames.empty())
		document.flow.y = document.flow.frame().rect.top;
	m_append(nargs);
}

void PrintOMaticXObj::m_appendFile(int nargs) {
	Common::Array<Datum> args = popArgs(nargs);
	Document &document = getDocument();
	const bool autoAppend = popAutoAppend(args);
	if (document.flow.frames.empty())
		document.append(Common::String(), autoAppend);	// Makes a frame

	for (const Datum &arg : args) {
		if (arg.type == STRING)
			document.appendFile(document.flow, *arg.u.s, autoAppend);
		else
			showError("Can't interpret a parameter as a file name. Please use text strings to specify file names.");
	}

	g_lingo->push(0);
}

void PrintOMaticXObj::m_appendTextResource(int nargs) {
	Common::Array<Datum> args = popArgs(nargs);
	Document &document = getDocument();
	const bool autoAppend = popAutoAppend(args);

	for (const Datum &arg : args)
		warning("STUB: PrintOMatic: appendTextResource: Text resource %s is not read", arg.asString(true).c_str());
	if (args.empty())
		showError("Can't find the specified resource.");
	else
		document.append(Common::String(), autoAppend);

	g_lingo->push(0);
}

void PrintOMaticXObj::m_getInsertionPoint(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(getDocument().getInsertionPoint());
}

// Draws into the master page and returns to the other one after it
class MasterPage {
public:
	MasterPage(Document &document) : _document(document), _page(document.page) { document.page = kMasterPage; }
	~MasterPage() { _document.page = _page; }

private:
	Document &_document;
	int _page;
};

void PrintOMaticXObj::m_masterTextBox(int nargs) {
	const Common::Array<Datum> args = popArgs(nargs);
	Document &document = getDocument();
	Common::Rect rect;
	uint index = 0;
	if (getPlace(args, index, rect))
		document.newFrame(document.masterFlow, kMasterPage, rect, false);
}

void PrintOMaticXObj::m_appendMasterText(int nargs) {
	const Common::Array<Datum> args = popArgs(nargs);
	Document &document = getDocument();
	for (const Datum &arg : args)
		document.appendText(document.masterFlow, arg.asString().decode(), document.format, false);
	g_lingo->push(0);
}

void PrintOMaticXObj::m_appendMasterTextFiles(int nargs) {
	const Common::Array<Datum> args = popArgs(nargs);
	Document &document = getDocument();
	for (const Datum &arg : args)
		document.appendFile(document.masterFlow, arg.asString(), false);
	g_lingo->push(0);
}

void PrintOMaticXObj::m_masterPictBox(int nargs) {
	const Common::Array<Datum> args = popArgs(nargs);
	uint index = 0;
	getPlace(args, index, getDocument().masterPictBox);
}

void PrintOMaticXObj::m_appendMasterPict(int nargs) {
	const Common::Array<Datum> args = popArgs(nargs);
	Document &document = getDocument();
	MasterPage master(document);
	for (const Datum &arg : args)
		document.addPicture(getImage(arg), document.masterPictBox);
	g_lingo->push(0);
}

void PrintOMaticXObj::m_stageToMasterPict(int nargs) {
	g_lingo->dropStack(nargs);
	Document &document = getDocument();
	MasterPage master(document);
	document.addPicture(getStageImage(Common::Rect(), false), document.masterPictBox);
}

static void drawBox(const Common::Array<Datum> &args, bool isOval, int isFilled) {
	Common::Rect rect;
	uint index = 0;
	if (!getPlace(args, index, rect)) {
		showError("An invalid rectangle was specified.");
		return;
	}

	int radiusX = 0, radiusY = 0;
	if (isOval) {
		// Also the center and the radius
		if (args.size() == 3 && args[2].isNumeric()) {
			const int radius = getNumber(args, 2) * kScale;
			rect = Common::Rect::center(getNumber(args, 0) * kScale, getNumber(args, 1) * kScale, 2 * radius, 2 * radius);
			index = 3;
		}

		radiusX = rect.width() / 2;
		radiusY = rect.height() / 2;
	}

	if (isFilled == -1)
		isFilled = index < args.size() && args[index].asInt();
	getDocument().addShape(rect, radiusX, radiusY, isFilled);
}

static void drawRoundBox(const Common::Array<Datum> &args, int isFilled) {
	Common::Rect rect;
	uint index = 0;
	if (!getPlace(args, index, rect)) {
		showError("An invalid rectangle was specified.");
		return;
	}

	const int radius = CLIP(getNumber(args, index++), 0, 2000) * kScale;
	if (isFilled == -1)
		isFilled = index < args.size() && args[index].asInt();
	getDocument().addShape(rect, radius, radius, isFilled);
}

void PrintOMaticXObj::m_drawRect(int nargs) { drawBox(popArgs(nargs), false, -1); }
void PrintOMaticXObj::m_strokedRect(int nargs) { drawBox(popArgs(nargs), false, 0); }
void PrintOMaticXObj::m_filledRect(int nargs) { drawBox(popArgs(nargs), false, 1); }
void PrintOMaticXObj::m_drawOval(int nargs) { drawBox(popArgs(nargs), true, -1); }
void PrintOMaticXObj::m_drawRoundRect(int nargs) { drawRoundBox(popArgs(nargs), -1); }
void PrintOMaticXObj::m_strokedRoundRect(int nargs) { drawRoundBox(popArgs(nargs), 0); }
void PrintOMaticXObj::m_filledRoundRect(int nargs) { drawRoundBox(popArgs(nargs), 1); }

void PrintOMaticXObj::m_strokedOval(int nargs) {
	drawBox(popArgs(nargs), true, 0);
	g_lingo->push(0);
}

void PrintOMaticXObj::m_filledOval(int nargs) {
	drawBox(popArgs(nargs), true, 1);
	g_lingo->push(0);
}

void PrintOMaticXObj::m_drawLine(int nargs) {
	const Common::Array<Datum> args = popArgs(nargs);
	Common::Rect from, to;
	uint index = 0;
	if (getPlace(args, index, from) && getPlace(args, index, to))
		getDocument().addLine(Common::Point(from.left, from.top), Common::Point(to.left, to.top));
}

void PrintOMaticXObj::m_line(int nargs) {
	const Common::Array<Datum> args = popArgs(nargs);
	getDocument().addLine(Common::Point(getNumber(args, 0) * kScale, getNumber(args, 1) * kScale), Common::Point(getNumber(args, 2) * kScale, getNumber(args, 3) * kScale));
}

void PrintOMaticXObj::m_drawText(int nargs) {
	const Common::Array<Datum> args = popArgs(nargs);
	Common::Rect place;
	uint index = 1;
	if (getPlace(args, index, place))
		getDocument().addText(args[0].asString().decode(), Common::Point(place.left, place.top));
	if (nargs == 3)
		g_lingo->push(0);
}

void PrintOMaticXObj::m_drawPicture(int nargs) {
	const Common::Array<Datum> args = popArgs(nargs);
	Common::Rect place;
	uint index = 1;
	if (args.empty()) {
		showError("The wrong number of parameters were provided.");
	} else {
		getPlace(args, index, place);
		const ImagePtr image = getImage(args[0]);
		if (image)
			getDocument().addPicture(image, place);
		else
			showError("Can't print this type of cast member.");
	}

	g_lingo->push(0);
}

static void drawStage(int nargs, bool isOneBit) {
	const Common::Array<Datum> args = popArgs(nargs);
	Common::Rect place, clip;
	uint index = 0;
	getPlace(args, index, place);
	if (index < args.size() && (args[index].type == RECT || args.size() - index >= 4) && getPlace(args, index, clip))
		clip = Common::Rect(clip.left / kScale, clip.top / kScale, clip.right / kScale, clip.bottom / kScale);
	getDocument().addPicture(getStageImage(clip, isOneBit), place);
	g_lingo->push(0);
}

void PrintOMaticXObj::m_drawStagePicture(int nargs) { drawStage(nargs, false); }
void PrintOMaticXObj::m_draw1bitStagePicture(int nargs) { drawStage(nargs, true); }

void PrintOMaticXObj::m_setLandscapeMode(int nargs) {
	const bool isLandscape = g_lingo->pop().asInt() != 0;
	Document &document = getDocument();
	const bool isPossible = document.isEmpty();
	if (isPossible)
		document.isLandscape = isLandscape;
	else
		showError("Can't change landscape mode on a document that's not empty.");

	g_lingo->push(isPossible);
}

void PrintOMaticXObj::m_getLandscapeMode(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(getDocument().isLandscape);
}

void PrintOMaticXObj::m_setDocumentName(int nargs) {
	getDocument().name = g_lingo->pop().asString();
}

// The dialog for printing has all there is to set up
void PrintOMaticXObj::m_doPageSetup(int nargs) {
	g_lingo->dropStack(nargs);
	const bool isPossible = getDocument().isEmpty();
	if (!isPossible)
		showError("Can't change page setup on a document that's not empty.");
	g_lingo->push(isPossible);
}

void PrintOMaticXObj::m_doJobSetup(int nargs) {
	g_lingo->dropStack(nargs);
	const bool isPossible = !getDocument().isEmpty();
	if (!isPossible)
		showError("Can't do job setup on an empty document.");
	g_lingo->push(isPossible);
}

// For the window with the progress, which is not there
void PrintOMaticXObj::m_ignore(int nargs) {
	g_lingo->dropStack(nargs);
}

static PrintOMaticXObject *getPrinter(const Datum &value) {
	return value.type == OBJECT && value.u.obj->getName() == PrintOMaticXObj::xlibName ? static_cast<PrintOMaticXObject *>(value.u.obj) : nullptr;
}

// The commands are methods of a document and global handlers, which print everything that can be appended to one
static void printArgs(int nargs, bool isPreview) {
	const Common::Array<Datum> args = popArgs(nargs);
	const PrintOMaticXObject *printer = getPrinter(args.empty() ? g_lingo->_state->me : args[0]);
	Document temporary;
	if (!printer) {
		Common::Array<Datum> values = args;
		const bool autoAppend = popAutoAppend(values);
		if (values.empty())
			showError("Please specify at least one item to add to the document.");
		for (const Datum &value : values)
			temporary.append(value, autoAppend);
	}

	const Document &document = printer ? *printer->_document : temporary;
	g_lingo->push(isPreview ? document.preview() : document.print());
}

void PrintOMaticXObj::m_print(int nargs) { printArgs(nargs, false); }
void PrintOMaticXObj::m_printPreview(int nargs) { printArgs(nargs, true); }

// The stage as large as possible in the middle of the page
void PrintOMaticXObj::m_printStage(int nargs) {
	g_lingo->dropStack(nargs);
	const ImagePtr image = getStageImage(Common::Rect(), false);
	Document document;
	document.isLandscape = image && image->w > image->h;
	document.newPage();

	if (image) {
		const double scale = MIN((double)kScale, MIN((double)document.getWidth() / image->w, (double)document.getHeight() / image->h));
		document.addPicture(image, Common::Rect::center(document.getWidth() / 2, document.getHeight() / 2, roundToInt(image->w * scale), roundToInt(image->h * scale)));
	}

	g_lingo->push(document.print());
}

// Only on the Macintosh. The files are in the folder for saved games, and no PICTs.
void PrintOMaticXObj::m_printToPictFiles(int nargs) {
	const Common::Array<Datum> args = popArgs(nargs);
	const PrintOMaticXObject *printer = getPrinter(args.empty() ? g_lingo->_state->me : args[0]);
	if (g_director->getPlatform() == Common::kPlatformWindows) {
		showError("This feature is not implemented in the Windows version.");
	} else if (printer) {
		for (uint i = 1; i < printer->_document->pages.size(); i++) {
			Common::ScopedPtr<Graphics::ManagedSurface> surface(printer->_document->draw(i));
			g_system->getPrintingManager()->saveAsImage(*surface);
		}
	}

	g_lingo->push(0);
}

void PrintOMaticXObj::m_savePageSetup(int nargs) {
	g_lingo->dropStack(nargs);
	warning("STUB: PrintOMatic: The page setup is not saved");
	g_lingo->push(0);
}

// False: it needs no changes for the printer
void PrintOMaticXObj::m_loadPageSetup(int nargs) {
	g_lingo->dropStack(nargs);
	warning("STUB: PrintOMatic: The page setup is not loaded");
	g_lingo->push(0);
}

void PrintOMaticXObj::m_setPageNumSymbol(int nargs) {
	getDocument().pageSymbol = g_lingo->pop().asString();
}

void PrintOMaticXObj::m_getVersion(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(Common::String("1.6"));
}

void PrintOMaticXObj::m_register(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(1);
}

} // End of namespace Director
