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

#include "common/events.h"
#include "common/macresman.h"
#include "common/system.h"

#include "graphics/cursorman.h"
#include "graphics/managed_surface.h"
#include "graphics/macgui/macwindow.h"

#include "video/qt_decoder.h"

#include "director/director.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-object.h"
#include "director/lingo/lingo-utils.h"
#include "director/util.h"
#include "director/window.h"
#include "director/lingo/xlibs/q/qtcatmovieplayerxobj.h"

/**************************************************
 *
 * USED IN:
 * Jewels of the Oracle - Win
 * Jewels of the Oracle - Mac
 *
 **************************************************/

/*
-- CatPlayr External Factory. 16/03/95 - AAF - Changed to play concatenated movies
CatPlayr
IS         mNew, fileName --Creates a new instance of the XObject
X          mDispose --Disposes of XObject instance
IIIIIIIIIS mPlay, movieOffset, startTime, duration, interruptable, horizontal, vertical, hideCursor, everyFrame, siblingWindowName --Plays QT


-- QTCatMoviePlayer, QuickTime Player XObject - js 95.05.01
IS         mNew, fileName, -- Open movie and place at h,v
X          mDispose -- Dispose of movie and close file
XIIIIIIIIS mPlay, filesOffset, startTime, duration, interruptable, h, v, hideCursor, playEveryFrame, windowName --  Play movie from start to end

 */

namespace Director {

const char *const QTCatMoviePlayerXObj::xlibName = "CatPlayr";
const XlibFileDesc QTCatMoviePlayerXObj::fileNames[] = {
	{ "CATPLAYR",				nullptr }, // Jewels of the Oracle - Win
	{ "QTCatMov",				nullptr }, // Jewels of the Oracle - Mac
	{ nullptr,					nullptr },
};

static const MethodProto xlibMethods[] = {
	{ "new",				QTCatMoviePlayerXObj::m_new,		 1, 1,	400 },
	{ "dispose",			QTCatMoviePlayerXObj::m_dispose,	 0, 0,	400 },
	{ "play",				QTCatMoviePlayerXObj::m_play,		 9, 9,	400 },
	{ nullptr, nullptr, 0, 0, 0 }
};

QTCatMoviePlayerXObject::QTCatMoviePlayerXObject(ObjectType ObjectType) :Object<QTCatMoviePlayerXObject>("CatPlayr") {
	_objType = ObjectType;
}

static const char *getXObjectName() {
	return g_director->getPlatform() == Common::kPlatformMacintosh ? "QTCatMov" : QTCatMoviePlayerXObj::xlibName;
}

void QTCatMoviePlayerXObj::open(ObjectType type, const Common::Path &path) {
	if (type == kXObj) {
		QTCatMoviePlayerXObject::initMethods(xlibMethods);
		QTCatMoviePlayerXObject *xobj = new QTCatMoviePlayerXObject(kXObj);
		g_lingo->exposeXObject(getXObjectName(), xobj);
	}
}

void QTCatMoviePlayerXObj::close(ObjectType type) {
	if (type == kXObj) {
		QTCatMoviePlayerXObject::cleanupMethods();
		g_lingo->_globalvars[getXObjectName()] = Datum();
	}
}

void QTCatMoviePlayerXObj::m_new(int nargs) {
	QTCatMoviePlayerXObject *me = static_cast<QTCatMoviePlayerXObject *>(g_lingo->_state->me.u.obj);
	me->_path = findPath(g_lingo->pop().asString());
	if (me->_path.empty())
		warning("QTCatMoviePlayerXObj::m_new(): Movie file not found");
	g_lingo->push(g_lingo->_state->me);
}

void QTCatMoviePlayerXObj::m_dispose(int nargs) {
}

static void showFrame(Video::QuickTimeDecoder &video, Window *window, const Common::Point &pos) {
	const Graphics::Surface *frame = video.decodeNextFrame();
	if (!frame)
		return;

	Graphics::Surface *converted = frame->convertTo(g_director->_pixelformat, video.getPalette());
	Common::Rect rect(pos.x, pos.y, pos.x + frame->w, pos.y + frame->h);
	window->getSurface()->simpleBlitFrom(*converted, pos);
	converted->free();
	delete converted;
	window->getMacWindow()->addDirtyRect(rect);
	window->getMacWindow()->setContentDirty(true);
}

// The offsets inside of a movie count from the begin of the file. The times are in ticks.
// Also in the original, everyFrame has no effect on the Mac
void QTCatMoviePlayerXObj::m_play(int nargs) {
	QTCatMoviePlayerXObject *me = static_cast<QTCatMoviePlayerXObject *>(g_lingo->_state->me.u.obj);
	const Common::String windowName = g_lingo->pop().asString();
	g_lingo->pop();		// everyFrame
	const bool hideCursor = g_lingo->pop().asInt();
	Common::Point pos;
	pos.y = g_lingo->pop().asInt();
	pos.x = g_lingo->pop().asInt();

	const bool interruptable = g_lingo->pop().asInt();
	const int duration = g_lingo->pop().asInt();
	const int start = g_lingo->pop().asInt();
	const int offset = g_lingo->pop().asInt();
	g_lingo->push(0);

	Common::SeekableReadStream *file = me->_path.empty() ? nullptr : Common::MacResManager::openFileOrDataFork(me->_path);
	if (!file || offset < 0 || !file->seek(offset)) {
		warning("QTCatMoviePlayerXObj::m_play(): No movie at %d in '%s'", offset, me->_path.toString().c_str());
		delete file;
		return;
	}

	Video::QuickTimeDecoder video;
	if (!video.loadStream(file)) {
		warning("QTCatMoviePlayerXObj::m_play(): Cannot play the movie at %d in '%s'", offset, me->_path.toString().c_str());
		return;
	}

	Window *window = g_director->findWindow(windowName);
	if (!window)
		window = g_director->getStage();

	debugC(3, kDebugXObj, "QTCatMoviePlayerXObj::m_play(): movie at %d, %d ms, in '%s'", offset, video.getDuration().msecs(), window->getName().c_str());

	const Audio::Timestamp startTime(start * 1000 / 60, 600);
	if (start > 0)
		video.seek(startTime);
	if (duration >= 0)
		video.setEndTime(startTime.addMsecs(duration * 1000 / 60));
	if (hideCursor)
		CursorMan.showMouse(false);

	video.start();
	bool isDone = false;
	while (!isDone && !video.endOfVideo()) {
		Common::Event event;
		while (g_director->pollEvent(event)) {
			if (event.type == Common::EVENT_QUIT) {
				g_director->processEventQUIT();
				isDone = true;
			} else if (interruptable && (event.type == Common::EVENT_LBUTTONDOWN || event.type == Common::EVENT_KEYDOWN)) {
				// The last picture stays
				const Audio::Timestamp end = duration >= 0 ? startTime.addMsecs(duration * 1000 / 60) : video.getDuration();
				video.seek(end.addFrames(-1));
				showFrame(video, window, pos);
				isDone = true;
			}

			g_director->_wm->processEvent(event);
		}

		if (!isDone && video.needsUpdate())
			showFrame(video, window, pos);
		g_director->draw();
		g_director->delayMillis(10);
	}

	if (hideCursor)
		CursorMan.showMouse(!g_director->_isCursorHidden);
}

}
