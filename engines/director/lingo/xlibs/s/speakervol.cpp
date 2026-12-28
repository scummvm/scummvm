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

#include "director/director.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-object.h"
#include "director/lingo/lingo-the.h"
#include "director/lingo/lingo-utils.h"
#include "director/lingo/xlibs/s/speakervol.h"

/**************************************************
 *
 * USED IN:
 * Iron Helix
 *
 **************************************************/

/*
-- SpeakerVol XObject, v1.0 by David Jackson-Shields
I	mNew                   -- create new XObject in RAM, assign savedLevel
I	mGetSpeakerVol         -- test existing volume level
II	mSetSpeakerVol, newVol -- set new volume level, return rangeErr
I	mDispose			   -- restore savedLevel, return savedLevel, dispose object
 */

namespace Director {

const char *SpeakerVolXObj::xlibName = "SpeakerVol";
const XlibFileDesc SpeakerVolXObj::fileNames[] = {
	{ "SpeakerVol",   nullptr },
	{ nullptr,        nullptr },
};

static MethodProto xlibMethods[] = {
	{ "new",				SpeakerVolXObj::m_new,			0, 0,	300 },
	{ "getSpeakerVol",		SpeakerVolXObj::m_getSpeakerVol,	0, 0,	300 },
	{ "setSpeakerVol",		SpeakerVolXObj::m_setSpeakerVol,	1, 1,	300 },
	{ "dispose",			SpeakerVolXObj::m_dispose,			0, 0,	300 },

	{ nullptr, nullptr, 0, 0, 0 }
};

static BuiltinProto xlibBuiltins[] = {

	{ nullptr, nullptr, 0, 0, 0, VOIDSYM }
};

SpeakerVolXObject::SpeakerVolXObject(ObjectType ObjectType) :Object<SpeakerVolXObject>("SpeakerVol") {
	_objType = ObjectType;
}

void SpeakerVolXObj::open(ObjectType type, const Common::Path &path) {
    SpeakerVolXObject::initMethods(xlibMethods);
    SpeakerVolXObject *xobj = new SpeakerVolXObject(type);
    if (type == kXtraObj) {
        g_lingo->_openXtras.push_back(xlibName);
        g_lingo->_openXtraObjects.push_back(xobj);
    }
    g_lingo->exposeXObject(xlibName, xobj);
    g_lingo->initBuiltIns(xlibBuiltins);
}

void SpeakerVolXObj::close(ObjectType type) {
    SpeakerVolXObject::cleanupMethods();
    g_lingo->_globalvars[xlibName] = Datum();

}

// The volume of the Mac, which is also "the soundLevel": 0 to 7
static int getSpeakerVolume() {
	Datum id;
	return g_lingo->getTheEntity(kTheSoundLevel, id, 0).asInt();
}

static void setSpeakerVolume(int volume) {
	Datum id, d(volume);
	g_lingo->setTheEntity(kTheSoundLevel, id, 0, d);
}

void SpeakerVolXObj::m_new(int nargs) {
	SpeakerVolXObject *me = static_cast<SpeakerVolXObject *>(g_lingo->_state->me.u.obj);
	me->_savedVolume = getSpeakerVolume();
	g_lingo->push(g_lingo->_state->me);
}

void SpeakerVolXObj::m_getSpeakerVol(int nargs) {
	g_lingo->push(getSpeakerVolume());
}

void SpeakerVolXObj::m_setSpeakerVol(int nargs) {
	const int volume = g_lingo->pop().asInt();
	const bool isValid = volume >= 0 && volume <= 7;
	if (isValid)
		setSpeakerVolume(volume);
	g_lingo->push(isValid ? 0 : -1);
}

void SpeakerVolXObj::m_dispose(int nargs) {
	SpeakerVolXObject *me = static_cast<SpeakerVolXObject *>(g_lingo->_state->me.u.obj);
	const int volume = me->_savedVolume;
	setSpeakerVolume(volume);
	me->dispose();
	g_lingo->push(volume);
}

}
