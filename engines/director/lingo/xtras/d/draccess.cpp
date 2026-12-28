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

#include "director/director.h"
#include "director/cast.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-builtins.h"
#include "director/lingo/lingo-object.h"
#include "director/lingo/lingo-the.h"
#include "director/lingo/lingo-utils.h"
#include "director/lingo/xtras/d/draccess.h"
#include "director/castmember/castmember.h"
#include "director/movie.h"
#include "director/score.h"
#include "director/util.h"
#include "graphics/macgui/macwindowmanager.h"

/**************************************************
 *
 * USED IN:
 * kaptein (Game.dcr, only while it is published)
 *
 **************************************************/

/*
-- xtra DrAccess
new object me
resolveFName object me, string fileName -- resolve filename
typeCount object me -- get # cmtypes
typeName object me, string typeSymbol -- get displayname of cmtype
* dumpTypes -- dump list of cmtypes
* dumpAppInfo -- dump app info
playerProp object me, string prop -- Get player prop
setPlayerProp object me, string prop, any value -- Set player prop
rgbToIndex object me, list rgb
indexToRgb object me, integer index
castCount object me -- get # casts in active movie
movieProp object me, string prop -- Get movie prop
setMovieProp object me, string prop, any value -- Set movie prop
movieToLoop object me, integer memIndex -- New filmloop from movie score
loopToMovie object me, integer memIndex -- Set movie score from filmloop
makeLoop object me, integer destMemInd, integer runMemInd, integer chanInd, integer nFrames -- make filmloop
labelFrame object me, string labelName -- frame# from label
labelName object me, integer frameNum -- label from frame#
setLabel object me, integer frmNum, any lblstr
addXcast object me, string name, string path
castProp object me, any cast, string propName -- Get cast prop
setCastProp object me, any cast, string propName, any value -- Set cast prop
indexOfCast object me, any cast -- Get cast ind in active movie
usedMemList object me, any cast -- list used indexes in cast
memNameToInd object me, any cast, string memName -- get mem ind from name
createMem object me, any cast, integer memInd, string typeSymbol -- create mem
deleteMem object me, any cast, any mem -- delete mem from cast
dupeMem object me, any srcCast, any srcMem, any dstCast, any dstMem -- dupe mem
castMemProp object me, any castmem, string prop -- Get castmem prop (cast#1)
setCastMemProp object me, any castmem, string prop, any value -- Set mem prop (cast#1)
xferMedia object me, any srcCMem, any dstCMem, string label, string format -- xfer media (cast#1)
 */

namespace Director {

const char *DrAccessXtra::xlibName = "DrAccess";
const XlibFileDesc DrAccessXtra::fileNames[] = {
	{ "draccess", nullptr },
	{ nullptr, nullptr },
};

static MethodProto xlibMethods[] = {
	{ "new",				DrAccessXtra::m_new,		 0, 0,	500 },
	{ "resolveFName",				DrAccessXtra::m_resolveFName,		 1, 1,	500 },
	{ "typeCount",				DrAccessXtra::m_typeCount,		 0, 0,	500 },
	{ "typeName",				DrAccessXtra::m_typeName,		 1, 1,	500 },
	{ "playerProp",				DrAccessXtra::m_playerProp,		 1, 1,	500 },
	{ "setPlayerProp",				DrAccessXtra::m_setPlayerProp,		 2, 2,	500 },
	{ "rgbToIndex",				DrAccessXtra::m_rgbToIndex,		 1, 1,	500 },
	{ "indexToRgb",				DrAccessXtra::m_indexToRgb,		 1, 1,	500 },
	{ "castCount",				DrAccessXtra::m_castCount,		 0, 0,	500 },
	{ "movieProp",				DrAccessXtra::m_movieProp,		 1, 1,	500 },
	{ "setMovieProp",				DrAccessXtra::m_setMovieProp,		 2, 2,	500 },
	{ "movieToLoop",				DrAccessXtra::m_movieToLoop,		 1, 1,	500 },
	{ "loopToMovie",				DrAccessXtra::m_loopToMovie,		 1, 1,	500 },
	{ "makeLoop",				DrAccessXtra::m_makeLoop,		 4, 4,	500 },
	{ "labelFrame",				DrAccessXtra::m_labelFrame,		 1, 1,	500 },
	{ "labelName",				DrAccessXtra::m_labelName,		 1, 1,	500 },
	{ "setLabel",				DrAccessXtra::m_setLabel,		 2, 2,	500 },
	{ "addXcast",				DrAccessXtra::m_addXcast,		 2, 2,	500 },
	{ "castProp",				DrAccessXtra::m_castProp,		 2, 2,	500 },
	{ "setCastProp",				DrAccessXtra::m_setCastProp,		 3, 3,	500 },
	{ "indexOfCast",				DrAccessXtra::m_indexOfCast,		 1, 1,	500 },
	{ "usedMemList",				DrAccessXtra::m_usedMemList,		 1, 1,	500 },
	{ "memNameToInd",				DrAccessXtra::m_memNameToInd,		 2, 2,	500 },
	{ "createMem",				DrAccessXtra::m_createMem,		 3, 3,	500 },
	{ "deleteMem",				DrAccessXtra::m_deleteMem,		 2, 2,	500 },
	{ "dupeMem",				DrAccessXtra::m_dupeMem,		 4, 4,	500 },
	{ "castMemProp",				DrAccessXtra::m_castMemProp,		 2, 2,	500 },
	{ "setCastMemProp",				DrAccessXtra::m_setCastMemProp,		 3, 3,	500 },
	{ "xferMedia",				DrAccessXtra::m_xferMedia,		 4, 4,	500 },

	{ nullptr, nullptr, 0, 0, 0 }
};

static BuiltinProto xlibBuiltins[] = {
	{ "dumpTypes", DrAccessXtra::m_dumpTypes, 0, 0, 500, HBLTIN },
	{ "dumpAppInfo", DrAccessXtra::m_dumpAppInfo, 0, 0, 500, HBLTIN },
	{ nullptr, nullptr, 0, 0, 0, VOIDSYM }
};

DrAccessXtraObject::DrAccessXtraObject(ObjectType objType) : Object<DrAccessXtraObject>("DrAccess") {
	_objType = objType;
}

bool DrAccessXtraObject::hasProp(const Common::String &propName) {
	return (propName == "name");
}

Datum DrAccessXtraObject::getProp(const Common::String &propName) {
	if (propName == "name")
		return Datum(DrAccessXtra::xlibName);
	warning("DrAccessXtra::getProp: unknown property '%s'", propName.c_str());
	return Datum();
}

void DrAccessXtra::open(ObjectType type, const Common::Path &path) {
	DrAccessXtraObject::initMethods(xlibMethods);
	DrAccessXtraObject *xobj = new DrAccessXtraObject(type);
	if (type == kXtraObj) {
		g_lingo->_openXtras.push_back(xlibName);
		g_lingo->_openXtraObjects.push_back(xobj);
	}

	g_lingo->exposeXObject(xlibName, xobj);
	g_lingo->initBuiltIns(xlibBuiltins);
}

void DrAccessXtra::close(ObjectType type) {
	DrAccessXtraObject::cleanupMethods();
	g_lingo->_globalvars[xlibName] = Datum();
}

void DrAccessXtra::m_new(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(g_lingo->_state->me);
}

static const struct {
	const char *type, *name;
} memberTypes[] = {
	{ "bitmap",			"Bitmap" },
	{ "filmLoop",		"Film Loop" },
	{ "field",			"Field" },
	{ "palette",		"Palette" },
	{ "picture",		"PICT" },
	{ "sound",			"Sound" },
	{ "button",			"Button" },
	{ "shape",			"Shape" },
	{ "movie",			"Movie" },
	{ "digitalVideo",	"Digital Video" },
	{ "script",			"Script" },
	{ "richText",		"Text" },
	{ "OLE",			"OLE" },
	{ "transition",		"Transition" }
};

static Cast *getCast(const Datum &which) {
	Movie *movie = g_director->getCurrentMovie();
	const int id = which.type == STRING ? movie->getCastLibIDByName(*which.u.s) : which.asInt();
	Cast *cast = movie->getCasts()->getValOrDefault(id, nullptr);
	if (!cast)
		warning("DrAccessXtra: There is no cast %s", which.asString(true).c_str());
	return cast;
}

// 0 without a member of this name
static int getMemberIndex(Cast *cast, const Datum &which) {
	if (which.type != STRING)
		return which.asInt();
	CastMember *member = cast->getCastMemberByNameAndType(*which.u.s, kCastTypeAny);
	return member ? member->getID() : 0;
}

static CastMember *getMember(const Datum &which) {
	Cast *cast = getCast(Datum(DEFAULT_CAST_LIB));
	CastMember *member = cast ? cast->getCastMember(getMemberIndex(cast, which)) : nullptr;
	if (!member)
		warning("DrAccessXtra: There is no member %s", which.asString(true).c_str());
	return member;
}

void DrAccessXtra::m_resolveFName(int nargs) {
	const Common::String name = g_lingo->pop().asString();
	const Common::String path = getPath(name, g_director->getCurrentAbsolutePath());
	g_lingo->push(Datum(findMoviePath(path).empty() ? Common::String() : path));
}

void DrAccessXtra::m_typeCount(int nargs) {
	g_lingo->push(Datum((int)ARRAYSIZE(memberTypes)));
}

void DrAccessXtra::m_typeName(int nargs) {
	const Common::String type = g_lingo->pop().asString();
	Common::String name;
	for (auto &i : memberTypes) {
		if (type.equalsIgnoreCase(i.type))
			name = i.name;
	}
	g_lingo->push(Datum(name));
}

void DrAccessXtra::m_dumpTypes(int nargs) {
	for (auto &i : memberTypes) {
		const char *const lines[] = { i.type, i.name, "-" };
		for (const char *line : lines) {
			g_lingo->push(Datum(line));
			LB::b_put(1);
		}
	}

	g_lingo->push(Datum());
}

// It prints the registration of the program
XOBJSTUBV(DrAccessXtra::m_dumpAppInfo)

// An unknown property gives its own name for the player and the movie, as in the original

void DrAccessXtra::m_playerProp(int nargs) {
	const Datum name = g_lingo->pop();
	const Common::String program = g_director->getEXEName();
	if (name.asString().equalsIgnoreCase("name"))
		g_lingo->push(Datum(getFileName(program)));
	else if (name.asString().equalsIgnoreCase("pathName"))
		g_lingo->push(Datum(getPath(program, g_director->getCurrentAbsolutePath())));
	else
		g_lingo->push(Datum(name.asString()));
}

void DrAccessXtra::m_setPlayerProp(int nargs) {
	// Both properties are read-only
	g_lingo->dropStack(nargs);
	g_lingo->push(Datum());
}

void DrAccessXtra::m_rgbToIndex(int nargs) {
	const Datum color = g_lingo->pop();
	if (!color.isArray() || color.u.farr->arr.size() < 3) {
		warning("DrAccessXtra::m_rgbToIndex: Expected a list with 3 numbers");
		g_lingo->push(Datum());
		return;
	}

	const Datum *rgb = color.u.farr->arr.begin();
	const uint32 value = g_director->_wm->_pixelformat.RGBToColor(rgb[0].asInt(), rgb[1].asInt(), rgb[2].asInt());
	g_lingo->push(Datum((int)g_director->getColorIndex(value)));
}

void DrAccessXtra::m_indexToRgb(int nargs) {
	const byte *palette = g_director->getPalette() + (g_lingo->pop().asInt() & 0xff) * 3;
	Datum color;
	color.type = ARRAY;
	color.u.farr = new FArray;
	for (int i = 0; i < 3; i++)
		color.u.farr->arr.push_back(palette[i]);
	g_lingo->push(color);
}

void DrAccessXtra::m_castCount(int nargs) {
	g_lingo->push(Datum((int)g_director->getCurrentMovie()->getCasts()->size()));
}

void DrAccessXtra::m_movieProp(int nargs) {
	const Common::String name = g_lingo->pop().asString();
	Movie *movie = g_director->getCurrentMovie();
	Datum value(name), id;	// The names of the two people are the wrong way round in Director as well
	if (name.equalsIgnoreCase("name")) {
		value = movie->getMacName();
	} else if (name.equalsIgnoreCase("pathName")) {
		value = g_director->getCurrentAbsolutePath() + movie->getMacName();
	} else if (name.equalsIgnoreCase("createName")) {
		value = movie->_changedBy;
	} else if (name.equalsIgnoreCase("modifyName")) {
		value = movie->_createdBy;
	} else if (name.equalsIgnoreCase("playing")) {
		value = 1;
	} else if (name.equalsIgnoreCase("defaultColorDepth")) {
		value = g_director->_colorDepth;
	} else if (name.equalsIgnoreCase("defaultStageRect")) {
		value = Datum(movie->_movieRect);
	} else if (name.equalsIgnoreCase("tempo")) {
		value = movie->getScore()->_currentFrameRate;
	} else if (name.equalsIgnoreCase("defaultPalette")) {
		value = getPaletteRef(movie->_defaultPalette);
	} else if (name.equalsIgnoreCase("remapPalettes")) {
		value = movie->_remapPalettesWhenNeeded ? 1 : 0;
	} else if (name.equalsIgnoreCase("castCount")) {
		value = (int)movie->getCasts()->size();
	} else if (name.equalsIgnoreCase("stageColor")) {
		value = g_lingo->getTheEntity(kTheStageColor, id, kTheNOField);
	} else if (name.equalsIgnoreCase("frame")) {
		value = (int)movie->getScore()->getCurrentFrameNum();
	}

	g_lingo->push(value);
}

void DrAccessXtra::m_setMovieProp(int nargs) {
	Datum value = g_lingo->pop(), id, noMovie;
	const Common::String name = g_lingo->pop().asString();
	Movie *movie = g_director->getCurrentMovie();
	if (name.equalsIgnoreCase("createName")) {
		movie->_changedBy = value.asString();
	} else if (name.equalsIgnoreCase("modifyName")) {
		movie->_createdBy = value.asString();
	} else if (name.equalsIgnoreCase("tempo")) {
		movie->getScore()->setPuppetTempo(value.asInt());
	} else if (name.equalsIgnoreCase("remapPalettes")) {
		movie->_remapPalettesWhenNeeded = value.asInt() != 0;
	} else if (name.equalsIgnoreCase("stageColor")) {
		g_lingo->setTheEntity(kTheStageColor, id, kTheNOField, value);
	} else if (name.equalsIgnoreCase("frame")) {
		g_lingo->func_goto(value, noMovie);
	} else {
		warning("DrAccessXtra::m_setMovieProp: Cannot set '%s'", name.c_str());
	}

	g_lingo->push(Datum());
}

// The score of a movie and the one of a film loop have another form here
XOBJSTUBV(DrAccessXtra::m_movieToLoop)
XOBJSTUBV(DrAccessXtra::m_loopToMovie)
XOBJSTUBV(DrAccessXtra::m_makeLoop)

void DrAccessXtra::m_labelFrame(int nargs) {
	Common::String label = g_lingo->pop().asString();
	g_lingo->push(Datum((int)g_director->getCurrentMovie()->getScore()->getLabel(label)));
}

void DrAccessXtra::m_labelName(int nargs) {
	const int frame = g_lingo->pop().asInt();
	g_lingo->push(Datum(g_director->getCurrentMovie()->getScore()->getFrameLabel(frame)));
}

void DrAccessXtra::m_setLabel(int nargs) {
	const Datum label = g_lingo->pop();
	const int frame = g_lingo->pop().asInt();
	Score *score = g_director->getCurrentMovie()->getScore();
	if (label.type == STRING && !label.u.s->empty())
		score->setLabel(frame, *label.u.s);
	else
		score->removeLabel(frame);

	g_lingo->push(Datum());
}

void DrAccessXtra::m_addXcast(int nargs) {
	const Common::String path = g_lingo->pop().asString();
	const Common::String name = g_lingo->pop().asString();
	g_lingo->push(Datum(g_director->getCurrentMovie()->addExternalCast(name, path)));
}

void DrAccessXtra::m_castProp(int nargs) {
	const Common::String name = g_lingo->pop().asString();
	Cast *cast = getCast(g_lingo->pop());
	Datum value;
	if (!cast) {
		// Nothing
	} else if (name.equalsIgnoreCase("name")) {
		value = cast->getCastName();
	} else if (name.equalsIgnoreCase("preloadMode")) {
		value = cast->_preLoadMode;
	} else if (name.equalsIgnoreCase("pathName")) {
		Common::String fileName = "fileName";
		Datum id((int)cast->_castLibID);
		id.type = CASTLIBREF;
		g_lingo->getObjectProp(id, fileName);
		value = g_lingo->pop();
	} else if (name.equalsIgnoreCase("memberCount") || name.equalsIgnoreCase("minMember") || name.equalsIgnoreCase("maxMember")) {
		int first = 0, last = 0, count = 0;
		for (auto &i : *cast->_loadedCast) {
			first = count ? MIN(first, i._key) : i._key;
			last = MAX(last, i._key);
			count++;
		}

		value = name.equalsIgnoreCase("memberCount") ? count : (name.equalsIgnoreCase("minMember") ? first : last);
	} else {
		warning("DrAccessXtra::m_castProp: Unknown property '%s'", name.c_str());
	}

	g_lingo->push(value);
}

void DrAccessXtra::m_setCastProp(int nargs) {
	Datum value = g_lingo->pop();
	Common::String name = g_lingo->pop().asString();
	Cast *cast = getCast(g_lingo->pop());
	if (cast) {
		Datum id((int)cast->_castLibID);
		id.type = CASTLIBREF;
		if (name.equalsIgnoreCase("pathName"))
			name = "fileName";
		g_lingo->setObjectProp(id, name, value);
	}

	g_lingo->push(Datum());
}

void DrAccessXtra::m_indexOfCast(int nargs) {
	const Cast *cast = getCast(g_lingo->pop());
	g_lingo->push(cast ? Datum((int)cast->_castLibID) : Datum());
}

void DrAccessXtra::m_usedMemList(int nargs) {
	const Cast *cast = getCast(g_lingo->pop());
	Datum list;
	list.type = ARRAY;
	list.u.farr = new FArray;

	if (cast) {
		Common::Array<int> ids;
		for (auto &i : *cast->_loadedCast)
			ids.push_back(i._key);
		Common::sort(ids.begin(), ids.end());
		for (int id : ids)
			list.u.farr->arr.push_back(id);
	}

	g_lingo->push(list);
}

void DrAccessXtra::m_memNameToInd(int nargs) {
	const Common::String name = g_lingo->pop().asString();
	Cast *cast = getCast(g_lingo->pop());
	g_lingo->push(Datum(cast ? getMemberIndex(cast, Datum(name)) : 0));
}

void DrAccessXtra::m_createMem(int nargs) {
	const Common::String type = g_lingo->pop().asString();
	const int index = g_lingo->pop().asInt();
	Cast *cast = getCast(g_lingo->pop());
	if (cast) {
		if (index < 1 || !cast->createCastMember(index, type))
			warning("DrAccessXtra::m_createMem: Could not create member %d of type '%s'", index, type.c_str());
		else
			g_director->getCurrentMovie()->getScore()->refreshPointersForCastMemberID(CastMemberID(index, cast->_castLibID));
	}

	g_lingo->push(Datum());
}

void DrAccessXtra::m_deleteMem(int nargs) {
	const Datum member = g_lingo->pop();
	Cast *cast = getCast(g_lingo->pop());
	if (cast)
		g_director->getCurrentMovie()->eraseCastMember(CastMemberID(getMemberIndex(cast, member), cast->_castLibID));
	g_lingo->push(Datum());
}

void DrAccessXtra::m_dupeMem(int nargs) {
	const Datum toMember = g_lingo->pop();
	Cast *to = getCast(g_lingo->pop());
	const Datum fromMember = g_lingo->pop();
	Cast *from = getCast(g_lingo->pop());
	if (from && to) {
		// The original looks for the name of the target in the source as well
		const int target = getMemberIndex(from, toMember);
		if (target > 0)
			g_director->getCurrentMovie()->duplicateCastMember(CastMemberID(getMemberIndex(from, fromMember), from->_castLibID), CastMemberID(target, to->_castLibID));
	}

	g_lingo->push(Datum());
}

void DrAccessXtra::m_castMemProp(int nargs) {
	const Common::String name = g_lingo->pop().asString();
	CastMember *member = getMember(g_lingo->pop());
	Datum value;
	if (!member) {
		// Nothing
	} else if (name.equalsIgnoreCase("castType")) {
		// Director 4 had no other name for fields
		value = member->getProp("type");
		if (value.asString().equalsIgnoreCase("field"))
			value = newSymbol("text");
	} else if (name.equalsIgnoreCase("member")) {
		value = Datum(CastMemberID(member->getID(), DEFAULT_CAST_LIB));
	} else if (member->hasProp(name)) {
		value = member->getProp(name);
	} else {
		warning("DrAccessXtra::m_castMemProp: Unknown property '%s'", name.c_str());
	}

	g_lingo->push(value);
}

void DrAccessXtra::m_setCastMemProp(int nargs) {
	const Datum value = g_lingo->pop();
	const Common::String name = g_lingo->pop().asString();
	CastMember *member = getMember(g_lingo->pop());
	if (member && member->hasProp(name))
		member->setProp(name, value);
	else if (member)
		warning("DrAccessXtra::m_setCastMemProp: Unknown property '%s'", name.c_str());

	g_lingo->push(Datum());
}

void DrAccessXtra::m_xferMedia(int nargs) {
	// The label and the format say how the media are handed over, only the result counts here
	g_lingo->dropStack(2);
	CastMember *to = getMember(g_lingo->pop());
	CastMember *from = getMember(g_lingo->pop());
	if (from && to) {
		const Datum media = from->getProp("media");
		if (media.type == VOID)
			warning("STUB: DrAccessXtra::m_xferMedia: Not for members of the type %s", castType2str(from->_type));
		else
			to->setProp("media", media);
	}

	g_lingo->push(Datum());
}

} // End of namespace Director
