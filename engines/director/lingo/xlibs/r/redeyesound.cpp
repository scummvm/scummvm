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
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-object.h"
#include "director/lingo/lingo-utils.h"
#include "director/lingo/xlibs/r/redeyesound.h"

/**************************************************
 *
 * USED IN:
 * Escape from Planet Arizona
 *
 **************************************************/

/*
-- Sound XObject 2.0
-- May 12th 1995
-- Sound Recording and Playback Functions
-- Written by Scott Kildall
-- (c) 1995 by Red Eye Software
-- All rights reserved
II	mNew
I	mDispose
I	mGetError
V	mGetInfo
I	mStatus
V	mCheckInputDevice
V	mSetSoundFile
I	mClearSoundFile
I	mPlay
I	mRecord
I	mStop
I	mPause
I	mResume
IS	mIsASound
IS	mDeleteSound
V	mSetStartTime
V	mSetEndTime
X	mClearStartEnd
V	mSetSampleRate
II	mSetSampleDepth
II	mSetCompression
I	mGetInputLevel
I	mFreeRecordingTime
 */

namespace Director {

const char *RedEyeSoundXObj::xlibName = "XSound";
const XlibFileDesc RedEyeSoundXObj::fileNames[] = {
	{ "XSound",   "planetarizona" },
	{ nullptr,		nullptr },
};

static MethodProto xlibMethods[] = {
	{ "new",				RedEyeSoundXObj::m_new,		 1, 1,	400 },
	{ "dispose",				RedEyeSoundXObj::m_dispose,		 0, 0,	400 },
	{ "getError",				RedEyeSoundXObj::m_getError,		 0, 0,	400 },
	{ "getInfo",				RedEyeSoundXObj::m_getInfo,		 -1, 0,	400 },
	{ "status",				RedEyeSoundXObj::m_status,		 0, 0,	400 },
	{ "checkInputDevice",				RedEyeSoundXObj::m_checkInputDevice,		 -1, 0,	400 },
	{ "setSoundFile",				RedEyeSoundXObj::m_setSoundFile,		 -1, 0,	400 },
	{ "clearSoundFile",				RedEyeSoundXObj::m_clearSoundFile,		 0, 0,	400 },
	{ "play",				RedEyeSoundXObj::m_play,		 -1, 0,	400 },
	{ "record",				RedEyeSoundXObj::m_record,		 0, 0,	400 },
	{ "stop",				RedEyeSoundXObj::m_stop,		 0, 0,	400 },
	{ "pause",				RedEyeSoundXObj::m_pause,		 0, 0,	400 },
	{ "resume",				RedEyeSoundXObj::m_resume,		 0, 0,	400 },
	{ "isASound",				RedEyeSoundXObj::m_isASound,		 1, 1,	400 },
	{ "deleteSound",				RedEyeSoundXObj::m_deleteSound,		 1, 1,	400 },
	{ "setStartTime",				RedEyeSoundXObj::m_setStartTime,		 -1, 0,	400 },
	{ "setEndTime",				RedEyeSoundXObj::m_setEndTime,		 -1, 0,	400 },
	{ "clearStartEnd",				RedEyeSoundXObj::m_clearStartEnd,		 0, 0,	400 },
	{ "setSampleRate",				RedEyeSoundXObj::m_setSampleRate,		 -1, 0,	400 },
	{ "setSampleDepth",				RedEyeSoundXObj::m_setSampleDepth,		 1, 1,	400 },
	{ "setCompression",				RedEyeSoundXObj::m_setCompression,		 1, 1,	400 },
	{ "getInputLevel",				RedEyeSoundXObj::m_getInputLevel,		 0, 0,	400 },
	{ "freeRecordingTime",				RedEyeSoundXObj::m_freeRecordingTime,		 0, 0,	400 },

	{ nullptr, nullptr, 0, 0, 0 }
};

static BuiltinProto xlibBuiltins[] = {

	{ nullptr, nullptr, 0, 0, 0, VOIDSYM }
};

RedEyeSoundXObject::RedEyeSoundXObject(ObjectType ObjectType) :Object<RedEyeSoundXObject>("XSound") {
	_objType = ObjectType;
}

void RedEyeSoundXObj::open(ObjectType type, const Common::Path &path) {
	RedEyeSoundXObject::initMethods(xlibMethods);
	RedEyeSoundXObject *xobj = new RedEyeSoundXObject(type);
	if (type == kXtraObj) {
		g_lingo->_openXtras.push_back(xlibName);
		g_lingo->_openXtraObjects.push_back(xobj);
	}

	g_lingo->exposeXObject(xlibName, xobj);
	g_lingo->initBuiltIns(xlibBuiltins);
}

void RedEyeSoundXObj::close(ObjectType type) {
	RedEyeSoundXObject::cleanupMethods();
	g_lingo->_globalvars[xlibName] = Datum();
}

void RedEyeSoundXObj::m_new(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(g_lingo->_state->me);
}

// shortcut: ScummVM cannot record sounds
XOBJSTUB(RedEyeSoundXObj::m_dispose, 0)
XOBJSTUB(RedEyeSoundXObj::m_getError, 0)
XOBJSTUB(RedEyeSoundXObj::m_getInfo, 0)
XOBJSTUB(RedEyeSoundXObj::m_status, 0)
XOBJSTUB(RedEyeSoundXObj::m_checkInputDevice, 0)
XOBJSTUB(RedEyeSoundXObj::m_setSoundFile, 0)
XOBJSTUB(RedEyeSoundXObj::m_clearSoundFile, 0)
XOBJSTUB(RedEyeSoundXObj::m_play, 0)
XOBJSTUB(RedEyeSoundXObj::m_record, 0)
XOBJSTUB(RedEyeSoundXObj::m_stop, 0)
XOBJSTUB(RedEyeSoundXObj::m_pause, 0)
XOBJSTUB(RedEyeSoundXObj::m_resume, 0)
XOBJSTUB(RedEyeSoundXObj::m_isASound, 0)
XOBJSTUB(RedEyeSoundXObj::m_deleteSound, 0)
XOBJSTUB(RedEyeSoundXObj::m_setStartTime, 0)
XOBJSTUB(RedEyeSoundXObj::m_setEndTime, 0)
XOBJSTUBNR(RedEyeSoundXObj::m_clearStartEnd)
XOBJSTUB(RedEyeSoundXObj::m_setSampleRate, 0)
XOBJSTUB(RedEyeSoundXObj::m_setSampleDepth, 0)
XOBJSTUB(RedEyeSoundXObj::m_setCompression, 0)
XOBJSTUB(RedEyeSoundXObj::m_getInputLevel, 0)
XOBJSTUB(RedEyeSoundXObj::m_freeRecordingTime, 0)

} // End of namespace Director
