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

#include "common/ptr.h"

#include "director/director.h"
#include "director/cast.h"
#include "director/movie.h"
#include "director/window.h"
#include "director/castmember/castmember.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-object.h"
#include "director/lingo/lingo-utils.h"
#include "director/lingo/lingo-values.h"
#include "director/lingo/xtras/f/funcolorbucket.h"
#include "director/lingo/xtras/s/scrnxtra.h"

/**************************************************
 *
 * USED IN:
 * Starship Creator Warp II
 *
 **************************************************/

/*
-- xtra ScrnXtra
-- ScrnXtra v2.0.4 of 17-Feb-98 by Kent Kersten
-- Copyright (c) 1996,97,98 Little Planet Publishing.  All rights reserved.
-- For updates see http://www.littleplanet.com/kent/kent.html
-- Contact the author at kent@littleplanet.com
-- This no-charge Xtra may be freely distributed as long as it is
-- accompanied by its documentation and sample movie.
--
-- Stage Capture Functions --
* StageToMember int left, int top, int right, int bottom, any memberNumOrName, *
* StageResizeToMember int left, int top, int right, int bottom, int newWidth, int newHeight, any memberNumOrName, *
* StageToClipboard int left, int top, int right, int bottom
* StageResizeToClipboard int left, int top, int right, int bottom, int newWidth, int newHeight
* StageToFile int left, int top, int right, int bottom, string filename
* StageResizeToFile int left, int top, int right, int bottom, int newWidth, int newHeight, string filename
--
-- Screen Capture Functions --
* ScreenToMember int left, int top, int right, int bottom, any memberNumOrName, *
* ScreenResizeToMember int left, int top, int right, int bottom, int newWidth, int newHeight, any memberNumOrName, *
* ScreenToClipboard int left, int top, int right, int bottom
* ScreenResizeToClipboard int left, int top, int right, int bottom, int newWidth, int newHeight
* ScreenToFile int left, int top, int right, int bottom, string filename
* ScreenResizeToFile int left, int top, int right, int bottom, int newWidth, int newHeight, string filename
 */

namespace Director {

const char *const ScrnXtraXtra::xlibName = "ScrnXtra";
const XlibFileDesc ScrnXtraXtra::fileNames[] = {
	{ "scrnxtra",	nullptr },
	{ nullptr,		nullptr },
};

static const MethodProto xlibMethods[] = {
	{ nullptr, nullptr, 0, 0, 0 }
};

static const BuiltinProto xlibBuiltins[] = {
	{ "StageToMember", ScrnXtraXtra::m_StageToMember, -1, 0, 500, HBLTIN },
	{ "StageResizeToMember", ScrnXtraXtra::m_StageResizeToMember, -1, 0, 500, HBLTIN },
	{ "StageToClipboard", ScrnXtraXtra::m_StageToClipboard, 4, 4, 500, HBLTIN },
	{ "StageResizeToClipboard", ScrnXtraXtra::m_StageResizeToClipboard, 6, 6, 500, HBLTIN },
	{ "StageToFile", ScrnXtraXtra::m_StageToFile, 5, 5, 500, HBLTIN },
	{ "StageResizeToFile", ScrnXtraXtra::m_StageResizeToFile, 7, 7, 500, HBLTIN },
	{ "ScreenToMember", ScrnXtraXtra::m_ScreenToMember, -1, 0, 500, HBLTIN },
	{ "ScreenResizeToMember", ScrnXtraXtra::m_ScreenResizeToMember, -1, 0, 500, HBLTIN },
	{ "ScreenToClipboard", ScrnXtraXtra::m_ScreenToClipboard, 4, 4, 500, HBLTIN },
	{ "ScreenResizeToClipboard", ScrnXtraXtra::m_ScreenResizeToClipboard, 6, 6, 500, HBLTIN },
	{ "ScreenToFile", ScrnXtraXtra::m_ScreenToFile, 5, 5, 500, HBLTIN },
	{ "ScreenResizeToFile", ScrnXtraXtra::m_ScreenResizeToFile, 7, 7, 500, HBLTIN },
	{ nullptr, nullptr, 0, 0, 0, VOIDSYM }
};

enum {
	kNoError = 0,
	kCannotOpenFile = -10,
	kNoSuchCastName = -21,
	kBadCastArgument = -22,
	kNoSuchCast = -23,
	kNoSuchMemberName = -31,
	kBadMemberArgument = -32,
	kCannotCreateMember = -41,
	kNoBitmap = -203,
	kNoClipboard = -204,

	kMaxMember = 32000
};

ScrnXtraXtraObject::ScrnXtraXtraObject(ObjectType objType) : Object<ScrnXtraXtraObject>("ScrnXtra") {
	_objType = objType;
}

bool ScrnXtraXtraObject::hasProp(const Common::String &propName) {
	return propName == "name";
}

Datum ScrnXtraXtraObject::getProp(const Common::String &propName) {
	if (propName == "name")
		return Datum(ScrnXtraXtra::xlibName);
	warning("ScrnXtraXtra::getProp: unknown property '%s'", propName.c_str());
	return Datum();
}

void ScrnXtraXtra::open(ObjectType type, const Common::Path &path) {
	ScrnXtraXtraObject::initMethods(xlibMethods);
	ScrnXtraXtraObject *xobj = new ScrnXtraXtraObject(type);
	if (type == kXtraObj) {
		g_lingo->_openXtras.push_back(xlibName);
		g_lingo->_openXtraObjects.push_back(xobj);
	}

	g_lingo->exposeXObject(xlibName, xobj);
	g_lingo->initBuiltIns(xlibBuiltins);
}

void ScrnXtraXtra::close(ObjectType type) {
	ScrnXtraXtraObject::cleanupMethods();
	g_lingo->_globalvars[xlibName] = Datum();
}

// The arguments are left, top, right, bottom and maybe a new width and height
static ImageObject *grab(const Common::Array<Datum> &args, bool isScreen, bool isResized) {
	int rect[4];
	for (int i = 0; i < 4; i++)
		rect[i] = args[i].asInt();

	if (isScreen) {
		// shortcut: other windows and what is around the stage are not in the picture, no known movie uses these handlers
		const Common::Rect stage = g_director->getStage()->_window->getInnerDimensions();
		for (int i = 0; i < 4; i++)
			rect[i] -= i & 1 ? stage.top : stage.left;
	}

	if (rect[0] > rect[2])
		SWAP(rect[0], rect[2]);
	if (rect[1] > rect[3])
		SWAP(rect[1], rect[3]);

	// The smallest bitmap of Windows
	if (rect[0] == rect[2] || rect[1] == rect[3]) {
		ImageObject *image = new ImageObject(1, 1, 1, false, CastMemberID());
		image->fill(0, 0, 1, 1, 255);
		return image;
	}

	int width = isResized ? args[4].asInt() : 0, height = isResized ? args[5].asInt() : 0;
	if (width <= 0 || height <= 0) {
		width = rect[2] - rect[0];
		height = rect[3] - rect[1];
	}

	return FunColorBucketXtra::grabStage(rect, width, height);
}

static Common::Array<Datum> popArgs(int nargs) {
	Common::Array<Datum> args(nargs);
	while (nargs--)
		args[nargs] = g_lingo->pop();
	return args;
}

static int findTarget(const Datum &member, const Datum *castLib, CastMemberID &id) {
	Movie *movie = g_director->getCurrentMovie();
	id = CastMemberID(0, DEFAULT_CAST_LIB);

	if (castLib) {
		if (castLib->type == STRING)
			id.castLib = movie->getCastLibIDByName(castLib->asString());
		else if (castLib->type == INT)
			id.castLib = castLib->asInt();
		else
			return kBadCastArgument;
		if (!movie->getCasts()->contains(id.castLib))
			return castLib->type == STRING ? kNoSuchCastName : kNoSuchCast;
	}

	if (member.type == INT) {
		id.member = member.asInt();
	} else if (member.type == STRING) {
		CastMember *found = member.asString().empty() ? nullptr : movie->getCast(id)->getCastMemberByNameAndType(member.asString(), kCastTypeAny);
		if (!found)
			return kNoSuchMemberName;

		id.member = found->getID();
	} else {
		return kBadMemberArgument;
	}

	return kNoError;
}

static void grabToMember(int nargs, bool isScreen, bool isResized) {
	const int target = isResized ? 6 : 4;
	const Common::Array<Datum> args = popArgs(nargs);

	if (nargs <= target) {
		g_lingo->lingoError("Wrong number of parameters");
		g_lingo->pushVoid();
		return;
	}

	// The cast is ignored when more arguments follow
	CastMemberID id;
	int error = findTarget(args[target], nargs == target + 2 ? &args[target + 1] : nullptr, id);
	if (!error) {
		Common::ScopedPtr<ImageObject> image(grab(args, isScreen, isResized));
		error = !image ? kNoBitmap : id.member > kMaxMember || !FunColorBucketXtra::putPicture(id, *image) ? kCannotCreateMember : kNoError;
	}

	g_lingo->push(error);
}

static void grabToFile(int nargs, bool isScreen, bool isResized) {
	const Common::Array<Datum> args = popArgs(nargs);
	const Common::String path = args.back().asString();
	Common::ScopedPtr<ImageObject> image(grab(args, isScreen, isResized));
	g_lingo->push(!image ? kNoBitmap : path.empty() || !FunColorBucketXtra::writePicture(path, *image) ? kCannotOpenFile : kNoError);
}

static void grabToClipboard(int nargs) {
	warning("STUB: ScrnXtraXtra: Pictures cannot be put into the clipboard");
	g_lingo->dropStack(nargs);
	g_lingo->push(kNoClipboard);
}

void ScrnXtraXtra::m_StageToMember(int nargs) {
	grabToMember(nargs, false, false);
}

void ScrnXtraXtra::m_StageResizeToMember(int nargs) {
	grabToMember(nargs, false, true);
}

void ScrnXtraXtra::m_StageToClipboard(int nargs) {
	grabToClipboard(nargs);
}

void ScrnXtraXtra::m_StageResizeToClipboard(int nargs) {
	grabToClipboard(nargs);
}

void ScrnXtraXtra::m_StageToFile(int nargs) {
	grabToFile(nargs, false, false);
}

void ScrnXtraXtra::m_StageResizeToFile(int nargs) {
	grabToFile(nargs, false, true);
}

void ScrnXtraXtra::m_ScreenToMember(int nargs) {
	grabToMember(nargs, true, false);
}

void ScrnXtraXtra::m_ScreenResizeToMember(int nargs) {
	grabToMember(nargs, true, true);
}

void ScrnXtraXtra::m_ScreenToClipboard(int nargs) {
	grabToClipboard(nargs);
}

void ScrnXtraXtra::m_ScreenResizeToClipboard(int nargs) {
	grabToClipboard(nargs);
}

void ScrnXtraXtra::m_ScreenToFile(int nargs) {
	grabToFile(nargs, true, false);
}

void ScrnXtraXtra::m_ScreenResizeToFile(int nargs) {
	grabToFile(nargs, true, true);
}

} // End of namespace Director
