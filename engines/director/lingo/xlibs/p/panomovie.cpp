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

#include "director/director.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-code.h"
#include "director/lingo/lingo-object.h"
#include "director/lingo/xlibs/p/panomovie.h"
#include "director/lingo/xlibs/q/qtvr.h"

/*************************************
 *
 * USED IN:
 * Star Trek: The Next Generation Interactive Technical Manual (Mac)
 *
 *************************************/

/*
 * PanoMovie plays QuickTime VR panoramas and NavMovie objects, both are XCMDs. An error is a text which begins with
 * "Error: ", everything is a string. The first argument is the command:
 *
 * OpenMovie, windowType, fileName, location, options...
 *     Returns the ID of the movie. The location is "x,y".
 * Direct, movieID, command
 *     Update			Shows the movie
 *     Idle
 *     MouseOver		Plays until the button is released or the mouse leaves the movie. Then the result is the action and
 *						its ID: "jump,node", "pan ,0" or the type of the hot spot, which has always 4 characters
 *     Dispose
 * Direct, movieID, Get, property
 * Direct, movieID, Set, property, value
 *     PanoMovie: hPanAngle, vPanAngle, zoomAngle, quality, nodeID, hotSpotID,
 *     hotSpotName, transitionMode (normal, swing), transitionSpeed, movieRect, rollOverHotSpotHandler
 *     NavMovie: hPanAngle, vPanAngle, movieRect
 * Version
 *
 * A handler gets its values as strings. PanoMovie sends the call as a message to the card, which is the method
 * mSendCardMessage of the factory which setCallBack has set.
 *
 * Not implemented:
 * - OpenMovie: the window types MovieWDEF, Document, Windoid, TallWindoid, Dialog, AltDialog, Plain and a number, all
 *   movies are on the stage. The options Loop, Palindrome, Mute, Invisible, NoController, Paused, CloseOnFinish, ShowPoster,
 *   ClipTo, ShowController, LoadIntoRAM, ShowPreview, SeeAllFrames, DontPaintWhite, Badge, FastIdle, DirectWindow,
 *   CmdKeyDraggable, ShowGrowBox, DocumentLayer, UseCustomCLUT, BorderWidth.
 * - Direct, PanoMovie: Swing, MouseDown, ExitMouseOver. NavMovie: MouseDown, Nudge (left, right, up, down), ZoomOutMovie,
 *   PreloadFrame. Both: Play, Pause, Reverse, StepFwd, StepRev, GoNextKeyFrame, GoPrevKeyFrame, PlotPath, PassMouseDown,
 *   CopyFrame, CopyPreview, CopyPoster, ShowPoster, LoadSegIntoRAM, LoadMovieIntoRam, ShowController, HideController,
 *   PasteBitMapClip, GoToBack, GoToFront, CancelMessage, SendTrackToBack, SendGroupToBack, BringTrackToFront,
 *   BringGroupToFront.
 * - Properties of PanoMovie: updateMode, clickLoc, clickPanLoc, clickPanAngles, rolloverHotSpotCursor, rolloverJumpCursor,
 *   swingPanAmount, swingZoomAmount, swingTime, nudgePanAmount, nudgeZoomAmount, showPanCursors, followLink,
 *   collapseToHotSpotRgn, mouseOverHandler, nodeLeaveHandler, nodeEnterHandler, swingHandler, mouseDownHandler,
 *   mouseStillDownHandler, mouseUpHandler, panZoomStartHandler, windowCloseHandler, movieControlHandler, statusHandler,
 *   timedCallBackHandler, callBackHandler, callBackTime.
 * - Properties of both: currTime, rate, duration, segments, tracks, groups, audioLevel, mute, loop, palindrome, visible,
 *   movieLoc, clipRect, windowRect, windowLoc, windowName, the colors, paths, languages and texts of movies.
 */

namespace Director {

const char *const PanoMovie::xlibName = "PanoMovie";
const XlibFileDesc PanoMovie::fileNames[] = {
	{ "PanoMovie",	nullptr },
	{ nullptr,		nullptr },
};

const char *const NavMovie::xlibName = "NavMovie";
const XlibFileDesc NavMovie::fileNames[] = {
	{ "NavMovie",	nullptr },
	{ nullptr,		nullptr },
};

static const BuiltinProto panoBuiltins[] = {
	{ "PanoMovie",	PanoMovie::b_panoMovie, -1, 0, 300, HBLTIN },
	{ nullptr, nullptr, 0, 0, 0, VOIDSYM }
};

static const BuiltinProto navBuiltins[] = {
	{ "NavMovie",	NavMovie::b_navMovie, -1, 0, 300, HBLTIN },
	{ nullptr, nullptr, 0, 0, 0, VOIDSYM }
};

namespace {

class XCMDMovie : public QTVRMovie {
public:
	void rollOver(int hotspot) override {
		if (_rollOverHandler.empty())
			return;

		const Datum factory = g_lingo->_xcmdCallBacks.getValOrDefault(PanoMovie::xlibName);
		if (factory.type != OBJECT) {
			warning("STUB: PanoMovie: the handler %s without setCallBack", _rollOverHandler.c_str());
			return;
		}

		g_lingo->push(factory);
		g_lingo->push(Common::String::format("%s \"%d\",", _rollOverHandler.c_str(), hotspot));
		const int cframe = g_lingo->_state->callstack.size();
		LC::call(factory.u.obj->getMethod("mSendCardMessage"), 2, false);
		g_lingo->execute(cframe);
	}

	Common::String _rollOverHandler;
};

typedef Common::HashMap<int, XCMDMovie *> MovieMap;
MovieMap *panoMovies = nullptr, *navMovies = nullptr;
int lastID = 0;

void closeMovies(MovieMap *&movies) {
	if (movies) {
		for (auto &it : *movies)
			delete it._value;
	}
	delete movies;
	movies = nullptr;
}

// "30.0", "30.500", "30.005"
Common::String formatFixed(float value) {
	const int thousandths = (int)roundf(fabsf(value) * 1000);
	return Common::String::format(thousandths % 1000 ? "%s%d.%03d" : "%s%d.%d", value < 0 ? "-" : "", thousandths / 1000, thousandths % 1000);
}

Common::String getProperty(XCMDMovie *movie, bool isPano, const Common::String &name) {
	Video::QuickTimeDecoder *video = movie->_video;

	if (name.equalsIgnoreCase("movieRect"))
		return Common::String::format("%d,%d,%d,%d", movie->_rect.left, movie->_rect.top, movie->_rect.right, movie->_rect.bottom);

	if (isPano) {
		if (name.equalsIgnoreCase("hPanAngle"))
			return formatFixed(video->getPanAngle());
		if (name.equalsIgnoreCase("vPanAngle"))
			return formatFixed(video->getTiltAngle());
		if (name.equalsIgnoreCase("zoomAngle"))
			return formatFixed(video->getFOV());
		if (name.equalsIgnoreCase("quality"))
			return formatFixed(video->getQuality());
		if (name.equalsIgnoreCase("nodeID"))
			return Common::String::format("%d", video->getCurrentNodeID());
		if (name.equalsIgnoreCase("hotSpotID"))
			return Common::String::format("%d", video->getClickedHotspotID());
		if (name.equalsIgnoreCase("hotSpotName"))
			return video->getClickedHotspot() ? video->getHotSpotName(video->getClickedHotspotID()) : "";
		if (name.equalsIgnoreCase("transitionMode"))
			return video->getTransitionMode();
		if (name.equalsIgnoreCase("transitionSpeed"))
			return formatFixed(video->getTransitionSpeed());
		if (name.equalsIgnoreCase("rollOverHotSpotHandler"))
			return movie->_rollOverHandler;
	}

	warning("STUB: %s: get %s", isPano ? "PanoMovie" : "NavMovie", name.c_str());
	return "Error: Couldn't get that property";
}

void setProperty(XCMDMovie *movie, bool isPano, const Common::String &name, const Common::String &value) {
	Video::QuickTimeDecoder *video = movie->_video;
	const float number = atof(value.c_str());

	if (isPano && name.equalsIgnoreCase("hPanAngle"))
		video->setPanAngle(number);
	else if (isPano && name.equalsIgnoreCase("vPanAngle"))
		video->setTiltAngle(number);
	else if (isPano && name.equalsIgnoreCase("zoomAngle"))
		video->setFOV(number);
	else if (isPano && name.equalsIgnoreCase("quality"))
		video->setQuality(number);
	else if (isPano && name.equalsIgnoreCase("nodeID"))
		video->goToNode((int)number);
	else if (isPano && name.equalsIgnoreCase("transitionMode"))
		video->setTransitionMode(value);
	else if (isPano && name.equalsIgnoreCase("transitionSpeed"))
		video->setTransitionSpeed(number);
	else if (isPano && name.equalsIgnoreCase("rollOverHotSpotHandler"))
		movie->_rollOverHandler = value;
	else
		warning("STUB: %s: set %s to %s", isPano ? "PanoMovie" : "NavMovie", name.c_str(), value.c_str());
}

Common::String directCommand(MovieMap &movies, bool isPano, const Common::StringArray &args) {
	if (args.size() < 3)
		return "Error: Direct Command Syntax: QTMovie Direct, movieID, command";

	const int id = atoi(args[1].c_str());
	XCMDMovie *movie = movies.getValOrDefault(id);
	if (!movie)
		return "Error: Invalid movie ID";

	const Common::String &command = args[2];
	if (command.equalsIgnoreCase("Update")) {
		movie->update();
	} else if (command.equalsIgnoreCase("MouseOver")) {
		return movie->mouseOver();
	} else if (command.equalsIgnoreCase("Dispose")) {
		movies.erase(id);
		delete movie;
	} else if (command.equalsIgnoreCase("Get")) {
		if (args.size() < 4)
			return "Error: Get Command Syntax: QTMovie Direct, movieID, Get, property";

		return getProperty(movie, isPano, args[3]);
	} else if (command.equalsIgnoreCase("Set")) {
		if (args.size() < 5)
			return "Error: Set Command Syntax: QTMovie Direct, movieID, Set, property, value";

		setProperty(movie, isPano, args[3], args[4]);
	} else if (!command.equalsIgnoreCase("Idle")) {
		warning("STUB: %s: %s", isPano ? "PanoMovie" : "NavMovie", command.c_str());
	}

	return "";
}

Common::String openMovie(MovieMap &movies, const Common::StringArray &args) {
	if (args.size() < 4)
		return "Error: Not enough parameters to OpenMovie";
	if (!args[1].equalsIgnoreCase("Direct"))
		warning("STUB: PanoMovie, NavMovie: window type %s, the movie is on the stage", args[1].c_str());

	Common::StringTokenizer location(args[3], ",");
	const int left = atoi(location.nextToken().c_str());
	const int top = atoi(location.nextToken().c_str());

	XCMDMovie *movie = new XCMDMovie();
	const Common::String error = movie->open(args[2], left, top);
	if (!error.empty()) {
		delete movie;
		return error;
	}

	movies[++lastID] = movie;

	return Common::String::format("%d", lastID);
}

void callXCMD(MovieMap &movies, bool isPano, int nargs) {
	Common::StringArray args;
	for (int i = 0; i < nargs; i++)
		args.insert_at(0, g_lingo->pop().asString());

	Common::String result;
	if (args.empty())
		result = "Error: Not enough parameters";
	else if (args[0].equalsIgnoreCase("OpenMovie"))
		result = openMovie(movies, args);
	else if (args[0].equalsIgnoreCase("Direct"))
		result = directCommand(movies, isPano, args);
	else if (args[0].equalsIgnoreCase("Version"))
		result = "Sep 16 1994";
	else
		result = "Error: Unrecognized command name";

	g_lingo->_theResult = result;	// For a call as a command
	g_lingo->push(result);
}

} // End of anonymous namespace

void PanoMovie::open(ObjectType type, const Common::Path &path) {
	panoMovies = new MovieMap();
	g_lingo->initBuiltIns(panoBuiltins);
}

void PanoMovie::close(ObjectType type) {
	closeMovies(panoMovies);
	g_lingo->cleanupBuiltIns(panoBuiltins);
}

void NavMovie::open(ObjectType type, const Common::Path &path) {
	navMovies = new MovieMap();
	g_lingo->initBuiltIns(navBuiltins);
}

void NavMovie::close(ObjectType type) {
	closeMovies(navMovies);
	g_lingo->cleanupBuiltIns(navBuiltins);
}

void PanoMovie::b_panoMovie(int nargs) {
	callXCMD(*panoMovies, true, nargs);
}

void NavMovie::b_navMovie(int nargs) {
	callXCMD(*navMovies, false, nargs);
}

} // End of namespace Director
