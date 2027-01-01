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
 * The Legend of Lotus Spring
 * Löwenzahn 2&3
 * Oscar the Balloonist Drops into the Countryside
 * Physicus / Physikus (l'Espresso, Italian; Ruske & Pühretmaier)
 *
 *************************************/

/*
* From "Director in a Nutshell":
+----------------------------------------------------------------------------------------------------------+--------+--------+--------+
| Command                                                                                                  | System | Member | Sprite |
+==========================================================================================================+========+========+========+
| canUseQuicktimeStreaming()                                                                               | ✓      |        |        |
| isUsingQuicktimeStreaming()                                                                              | ✓      |        |        |
| interface (xtra "QuickTimeSupport")                                                                      | ✓      |        |        |
| mMessageList (xtra "QuickTimeSupport")                                                                   | ✓      |        |        |
| new (#quickTimeMedia)                                                                                    | ✓      |        |        |
| qtRegisterAccessKey (category, key)                                                                      | ✓      |        |        |
| qtUnRegisterAccessKey (category, key)                                                                    | ✓      |        |        |
| quickTimeVersion()                                                                                       | ✓      |        |        |
| setTrackEnabled (sprite qtSprite, track)                                                                 |        |        | ✓      |
| trackCount (member qtMember); trackCount (sprite qtSprite)                                               |        | ✓      | ✓      |
| trackEnabled (sprite qtSprite, track)                                                                    |        |        | ✓      |
| trackText (sprite qtSprite, track)                                                                       |        |        | ✓      |
| trackType (member qtMember, track); trackType (sprite qtSprite, track)                                   |        | ✓      | ✓      |
| useQuickTimeStreaming (TRUE | FALSE)                                                                     | ✓      |        |        |
| VREnableHotSpot (sprite qtvrSprite, hotSpotID, TRUE | FALSE)                                             |        |        | ✓      |
| VRGetHotSpotRect (sprite qtvrSprite, hotSpotID)                                                          |        |        | ✓      |
| VRNudge (sprite qtvrSprite, #left | #upLeft | #up | #upRight | #right | #downRight | #down | #downLeft)  |        |        | ✓      |
| VRPtToHotSpotID (sprite qtvrSprite, point(the mouseH, the mouseV))                                       |        |        | ✓      |
| VRswing (sprite qtvrSprite, pan, tilt, fieldOfView)                                                      |        |        | ✓      |
+----------------------------------------------------------------------------------------------------------+--------+--------+--------+
*/

/*
-- xtra QuicktimeSupport
new object me
* QuickTimeVersion -- returns the latest version of QuickTime installed
* CheckQuickTimeRegistration -- fulfills the end user QuickTime license agreement
* QTRegisterAccessKey string category, string key -- registers an application level QT media key
* QTUnregisterAccessKey string category, string key -- unregisters an application level QT media key
* CanUseQuickTimeStreaming -- returns true if QuickTime supports streaming urls
* UseQuickTimeStreaming boolean useIt -- Tell the QT3 Asset Xtra to use QuickTime Streaming on urls
* IsUsingQuickTimeStreaming -- returns true if the QT3 Asset Xtra is set to use QuickTime streaming

- QuickTimeVersion() is a decimal number like 4.1, 0 without QuickTime. Later versions do not register any more, so that
  CheckQuickTimeRegistration is missing in Director 8.5 and newer.
- The last three are not in the list which interface() returns. mMessageList(xtra) is the old name of interface().
Not implemented: keys for encrypted media, streaming.

Member #quickTimeMedia and its sprites. castmember/digitalvideo.cpp has the properties, lingo-builtins.cpp the functions of
the tracks, which work for the member and the sprite.
- Member: filename, controller, loop, crop, center, directToStage, pausedAtStart, sound, video, digitalVideoType
  (#quickTime), duration, frameRate, timeScale, preload, scale, translation, rotation, mask (member of 1 bit), invertMask,
  streaming, percentStreamed, cuePointNames, cuePointTimes, isVRMovie.
- Tracks: trackCount(), and with a number: trackType() (#video #sound #text #sprite #music #timecode #tween #threeD
  #mpeg #base #dvc #flash #unknown), trackEnabled(), setTrackEnabled(), trackText(), trackStartTime(), trackStopTime(),
  trackNextKeyTime(), trackPreviousKeyTime(), trackNextSampleTime(), trackPreviousSampleTime().
- Sprite: currentTime and movieTime, movieRate, mostRecentCuePoint, isPastCuePoint(), startTime, stopTime, volume, visible,
  translation, rotation, scale, loopBounds ([start, end]), volumeLevel, mouseLevel (#none #controller #all #share, the
  manual says #shared), tempoScaleFactor.
Not implemented: tempoScaleFactor, and everything in VR movies:
- Every name also exists with VR in front, like VRpan. pan, tilt, fieldOfView, node, nodeType (#object #panorama #unknown),
  motionQuality and staticQuality (#minQuality #maxQuality #normalQuality), warpMode (#none #partial #full),
  enableHotSpot(sprite, ID, boolean), getHotSpotRect(sprite, ID), ptToHotSpotID(sprite, point) (0 for none),
  nudge(sprite, #left #upLeft #up #upRight #right #downRight #down #downLeft), swing(sprite, pan, tilt, fieldOfView, speed)
  with a speed of 1 to 10.
  Properties with the name of a handler, 0 for none. Its first argument is me, the others are:
  movedCallback nothing, hotSpotEnterCallback and hotSpotExitCallback the ID, nodeEnterCallback the node,
  nodeExitCallback the old and the new node, triggerCallback the ID of the hot spot which was clicked.
  The last two return #continue or #cancel.
 */

#include "director/director.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-object.h"
#include "director/lingo/lingo-utils.h"
#include "director/lingo/xlibs/q/qtsupport.h"


namespace Director {

const char *QTSupport::xlibName = "QuickTimeSupport";
const XlibFileDesc QTSupport::fileNames[] = {
	{ "QuickTimeSupport",	nullptr },
	{ "QuickTime Asset",	nullptr },
	{ "QTASSET",			nullptr },
	{ "QT3Asset",			nullptr },	// QuickTime 3 Asset Xtra
	{ "QT6Asset",			nullptr },	// Since D9
	{ nullptr,		nullptr },
};

static const MethodProto xlibMethods[] = {
	{ "new",						QTSupport::m_new,						0, 0,  600 },
	{ nullptr, nullptr, 0, 0, 0 }
};

const BuiltinProto QTSupport::builtins[] = {
	{ "QuickTimeVersion",			QTSupport::m_quickTimeVersion,			0, 0,  600, HBLTIN },
	{ "CheckQuickTimeRegistration",	QTSupport::m_checkQuickTimeRegistration, 0, 0,  600, HBLTIN },
	{ "QTRegisterAccessKey",		QTSupport::m_qtRegisterAccessKey,		2, 2,  600, HBLTIN },
	{ "QTUnregisterAccessKey",		QTSupport::m_qtUnRegisterAccessKey,		2, 2,  600, HBLTIN },
	{ "CanUseQuickTimeStreaming",	QTSupport::m_canUseQuickTimeStreaming,	0, 0,  600, HBLTIN },
	{ "UseQuickTimeStreaming",		QTSupport::m_useQuickTimeStreaming,		1, 1,  600, HBLTIN },
	{ "IsUsingQuickTimeStreaming",	QTSupport::m_isUsingQuickTimeStreaming,	0, 0,  600, HBLTIN },
	{ nullptr, nullptr, 0, 0, 0, VOIDSYM }
};

static bool usesStreaming = false;

QTSupportXObject::QTSupportXObject(ObjectType ObjectType) :Object<QTSupportXObject>("QuickTimeSupport") {
	_objType = ObjectType;
}

bool QTSupportXObject::hasProp(const Common::String &propName) {
	return (propName == "name");
}

Datum QTSupportXObject::getProp(const Common::String &propName) {
	if (propName == "name")
		return Datum(QTSupport::xlibName);
	warning("QTSupport::getProp: unknown property '%s'", propName.c_str());
	return Datum();
}

void QTSupport::open(ObjectType type, const Common::Path &path) {
    usesStreaming = false;
    QTSupportXObject::initMethods(xlibMethods);
    QTSupportXObject *xobj = new QTSupportXObject(type);
    if (type == kXtraObj) {
        g_lingo->_openXtras.push_back(xlibName);
		g_lingo->_openXtraObjects.push_back(xobj);
	}
    g_lingo->exposeXObject(xlibName, xobj);
    g_lingo->initBuiltIns(builtins);
}

void QTSupport::close(ObjectType type) {
	g_lingo->cleanupBuiltIns(builtins);
    QTSupportXObject::cleanupMethods();
    g_lingo->_globalvars[xlibName] = Datum();
}

void QTSupport::m_new(int nargs) {
	g_lingo->push(g_lingo->_state->me);
}

// The version which came with Directors of that time. Everything newer plays as well.
static double getQuickTimeVersion() {
	return g_director->getVersion() >= 850 ? 6.0 : 4.0;
}

void QTSupport::m_quickTimeVersion(int nargs) {
	g_lingo->push(getQuickTimeVersion());
}

// Has no effect since QuickTime needs no registration
void QTSupport::m_checkQuickTimeRegistration(int nargs) {
	g_lingo->push(Datum());
}

static void changeAccessKey(const char *handler) {
	const Datum key = g_lingo->pop();
	const Datum category = g_lingo->pop();
	if (key.type != STRING || category.type != STRING) {
		g_lingo->lingoError("String expected");
		return;
	}

	warning("STUB: QTSupport::%s(): encrypted media cannot be played, category '%s'", handler, category.u.s->c_str());
	g_lingo->push(Datum());
}

void QTSupport::m_qtRegisterAccessKey(int nargs) {
	changeAccessKey("m_qtRegisterAccessKey");
}

void QTSupport::m_qtUnRegisterAccessKey(int nargs) {
	changeAccessKey("m_qtUnRegisterAccessKey");
}

// QuickTime can do it since version 4
void QTSupport::m_canUseQuickTimeStreaming(int nargs) {
	g_lingo->push(getQuickTimeVersion() >= 4.0 ? 1 : 0);
}

void QTSupport::m_useQuickTimeStreaming(int nargs) {
	const Datum use = g_lingo->pop();
	if (use.type != INT) {
		if (g_director->getVersion() >= 1100)
			g_lingo->lingoError("Integer expected");
		else
			g_lingo->push(-2147483647);

		return;
	}

	usesStreaming = use.u.i;
	if (usesStreaming)
		warning("STUB: QTSupport::m_useQuickTimeStreaming(): there is no streaming from a network");
	g_lingo->push(Datum());
}

void QTSupport::m_isUsingQuickTimeStreaming(int nargs) {
	g_lingo->push(usesStreaming ? 1 : 0);
}

} // End of namespace Director
