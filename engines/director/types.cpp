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

#include "common/array.h"
#include "common/str.h"
#include "director/types.h"

namespace Director {

const char *const scriptTypes[] = {
	"ScoreScript",
	"CastScript",
	"MovieScript",
	"EventScript",
	"TestScript",
	"ScriptType5",
	"ScriptType6",
	"ParentScript",
};

const char *scriptType2str(ScriptType scr) {
	if (scr < 0)
		return "NoneScript";

	if (scr > kMaxScriptType) {
		warning("BUILDBOT: Unknown scriptType: %d", scr);
		return "<unknown>";
	}

	return scriptTypes[scr];
}

const char *const castTypes[] = {
	"empty",
	"bitmap",
	"filmLoop",
	"text",
	"palette",
	"picture",
	"sound",
	"button",
	"shape",
	"movie",
	"digitalVideo",
	"script",
	"richText",
	"ole",
	"transition",
	"Xtra",
};

const char *castType2str(CastType type) {
	if (type == kCastTypeAny)
		return "any";

	if (type <= kCastXtra && type >= kCastTypeNull)
		return castTypes[type];

	warning("BUILDBOT: Unknown castType: %d", type);
	return "<unknown>";
}

const char *const spriteType[] = {
	"Inactive",
	"Bitmap",
	"Rectangle",
	"RoundedRectangle",
	"Oval",
	"LineTopBottom",
	"LineBottomTop",
	"Text",
	"Button",
	"Checkbox",
	"RadioButton",
	"Pict",
	"OutlinedRectangle",
	"OutlinedRoundedRectangle",
	"OutlinedOval",
	"ThickLine",
	"CastMember",
	"FilmLoop",
	"DirMovie",
};

const char *spriteType2str(SpriteType type) {
	if (type >= kInactiveSprite && type <= kDirMovieSprite)
		return spriteType[type];

	warning("BUILDBOT: Unknown spriteType: %d", type);
	return "<unknown>";
}

const char *const inkType[] = {
	"Copy",
	"Transparent",
	"Reverse",
	"Ghost",
	"NotCopy",
	"NotTrans",
	"NotReverse",
	"NotGhost",
	"Matte",
	"Mask",

	"Blend", // 32
	"AddPin",
	"Add",
	"SubPin",
	"BackgndTrans",
	"Light",
	"Sub",
	"Dark",
	"Lighten",
	"Darken"
};

const char *inkType2str(InkType type) {
	if (type >= kInkTypeCopy && type <= kInkTypeMask)
		return inkType[type];

	if (type >= kInkTypeBlend && type <= kInkTypeDarken)
		return inkType[type - 32 + 10];

	return "<unknown>";

}

const char *const symbolType[] = {
	"VOIDSYM",
	"OPCODE",
	"CBLTIN",
	"FBLTIN",
	"HBLTIN",
	"KBLTIN",
	"FBLTIN_LIST",
	"HBLTIN_LIST",
	"HANDLER",
};

const char *symbolType2str(SymbolType type) {
	if (type >= VOIDSYM && type <= HANDLER)
		return symbolType[type];

	warning("BUILDBOT: Unknown SymbolType: %d", type);
	return "<unknown>";
}

const char *const leventType[] = {
	"prepareMovie",
	"startMovie",
	"stepMovie",
	"stopMovie",

	"new",
	"beginSprite",
	"endSprite",

	"none",
	"generic",
	"enterFrame",
	"prepareFrame",
	"idle",
	"stepFrame",
	"exitFrame",
	"timeout",

	"activateWindow",
	"deactivateWindow",
	"moveWindow",
	"resizeWindow",
	"openWindow",
	"closeWindow",
	"zoomWindow",

	"keyUp",
	"keyDown",
	"mouseUp",
	"mouseDown",
	"rightMouseUp",
	"rightMouseDown",
	"mouseEnter",
	"mouseLeave",
	"mouseUpOutSide",
	"mouseWithin",

	"startUp",

	"menuCallback",

	"getBehaviorDescription",
	"getPropertyDescriptionList",
	"runPropertyDialog",

	"cuePassed",

	"activateApplication",
	"deactivateApplication",
};

const char *leventType2str(LEvent type) {
	if (type <= kEventDeactivateApplication)
		return leventType[type];

	warning("BUILDBOT: Unknown leventType: %d", type);
	return "<unknown>";
}

const char *const eventHandlerSourceType[] = {
	"NoneHandler",
	"PrimaryHandler",
	"SpriteHandler",
	"CastHandler",
	"FrameHandler",
	"MovieHandler",
	"XtraHandler",
};

const char *eventHandlerSourceType2str(EventHandlerSourceType type) {
	if (type <= kXtraHandler)
		return eventHandlerSourceType[type];

	warning("BUILDBOT: Unknown EventHandlerSourceType: %d", type);
	return "<unknown>";
}

#define defFlag(x) { x, #x }

struct FlagsList {
	int f;
	const char *s;
} static objFlagList[] = {
	defFlag(kNoneObj),
	defFlag(kFactoryObj),
	defFlag(kXObj),
	defFlag(kScriptObj),
	defFlag(kXtraObj),
	defFlag(kWindowObj),
	defFlag(kCastMemberObj),
};

Common::String objectType2str(int fl) {
	Common::String res;

	for (int i = 0; i < ARRAYSIZE(objFlagList); i++) {
		if (fl & objFlagList[i].f) {
			if (!res.empty())
				res += " | ";

			res += objFlagList[i].s;
			fl &= ~objFlagList[i].f;
		}
	}

	if (fl)
		res += Common::String::format(" | %x", fl);

	return res;
}

Common::String paletteType2str(PaletteType value) {
	switch (value) {
	case kClutSystemMac:
		return "systemMac";
		break;
	case kClutSystemWin:
		return "systemWinDir4";
		break;
	case kClutSystemWinD5:
		return "systemWin";
		break;
	case kClutGrayscale:
		return "grayscale";
		break;
	case kClutMetallic:
		return "metallic";
		break;
	case kClutNTSC:
		return "NTSC";
		break;
	case kClutPastels:
		return "pastels";
		break;
	case kClutRainbow:
		return "rainbow";
		break;
	case kClutVGA:
		return "vga";
		break;
	case kClutVivid:
		return "vivid";
		break;
	case kClutWeb216:
		return "web216";
		break;
	default:
		return "<unknown>";
		break;
	}
}

Common::String textAlignType2str(TextAlignType value) {
	switch (value) {
	case kTextAlignLeft:
		return "left";
		break;
	case kTextAlignCenter:
		return "center";
		break;
	case kTextAlignRight:
		return "right";
		break;
	default:
		return "<unknown>";
		break;
	}
}

Common::String shapeType2str(ShapeType value) {
	switch (value) {
	case kShapeRectangle:
		return "rect";
		break;
	case kShapeRoundRect:
		return "roundRect";
		break;
	case kShapeOval:
		return "oval";
		break;
	case kShapeLine:
		return "line";
		break;
	default:
		return "<unknown>";
		break;
	}
}

Common::String textType2str(TextType value) {
	switch (value) {
	case kTextTypeAdjustToFit:
		return "adjust";
		break;
	case kTextTypeScrolling:
		return "scroll";
		break;
	case kTextTypeFixed:
		return "fixed";
		break;
	default:
		return "<unknown>";
		break;
	}
}

} // End of namespace Director
