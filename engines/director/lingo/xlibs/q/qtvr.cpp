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

/**********************************************
 *
 * USED IN:
 * Star Trek TNG Interactive Technial Manual
 *
 **********************************************/

/*
 * -- QTVRW External Factory. 14Oct94 GRB
 * QTVRW
 * X    mDispose
 * S    mGetHPanAngle
 * S    mGetMovieRect
 * I    mGetNodeID
 * I    mGetQuality
 * S    mGetVPanAngle
 * S    mGetZoomAngle
 * S    mMouseOver
 * S    mName
 * IS   mNew, type
 * ISII mOpenMovie filename, x, y
 * II   mSetActive mode
 * XS   mSetHPanAngle angle
 * II   mSetNodeID node
 * II   mSetQuality qual
 * XOS  mSetRolloverCallback factory, method
 * IS   mSetTransitionMode mode
 * II   mSetTransitionSpeed speed
 * XS   mSetVPanAngle angle
 * XS   mSetZoomAngle angle
 * I    mUpdate
 */

#include "director/director.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-builtins.h"
#include "director/lingo/lingo-code.h"
#include "director/lingo/lingo-object.h"
#include "director/lingo/lingo-utils.h"
#include "director/lingo/xlibs/q/qtvr.h"
#include "director/window.h"

namespace Director {

const char *const QTVR::xlibName = "QTVRW";
const XlibFileDesc QTVR::fileNames[] = {
	{ "QTVR",		nullptr },
	{ "QTVR.QTC",	nullptr },
	{ nullptr,		nullptr },
};

static const MethodProto xlibMethods[] = {
	{ "new",					QTVR::m_new,					1, 1,	400 },	// D4
	{ "dispose",				QTVR::m_dispose,				0, 0,	400 },	// D4
	{ "getHPanAngle",			QTVR::m_getHPanAngle,			0, 0,	400 },	// D4
	{ "getMovieRect",			QTVR::m_getMovieRect,			0, 0,	400 },	// D4
	{ "getNodeID",				QTVR::m_getNodeID,				0, 0,	400 },	// D4
	{ "getQuality",				QTVR::m_getQuality,				0, 0,	400 },	// D4
	{ "getVPanAngle",			QTVR::m_getVPanAngle,			0, 0,	400 },	// D4
	{ "getZoomAngle",			QTVR::m_getZoomAngle,			0, 0,	400 },	// D4
	{ "mouseOver",				QTVR::m_mouseOver,				0, 0,	400 },	// D4
	{ "name",					QTVR::m_name,					0, 0,	400 },	// D4
	{ "openMovie",				QTVR::m_openMovie,				3, 3,	400 },	// D4
	{ "setActive",				QTVR::m_setActive,				1, 1,	400 },	// D4
	{ "setHPanAngle",			QTVR::m_setHPanAngle,			1, 1,	400 },	// D4
	{ "setNodeID",				QTVR::m_setNodeID,				1, 1,	400 },	// D4
	{ "setQuality",				QTVR::m_setQuality,				1, 1,	400 },	// D4
	{ "setRolloverCallback",	QTVR::m_setRolloverCallback,	2, 2,	400 },	// D4
	{ "setTransitionMode",		QTVR::m_setTransitionMode,		1, 1,	400 },	// D4
	{ "setTransitionSpeed",		QTVR::m_setTransitionSpeed,		1, 1,	400 },	// D4
	{ "setVPanAngle",			QTVR::m_setVPanAngle,			1, 1,	400 },	// D4
	{ "setZoomAngle",			QTVR::m_setZoomAngle,			1, 1,	400 },	// D4
	{ "update",					QTVR::m_update,					0, 0,	400 },	// D4
	{ nullptr,					nullptr,						0, 0,	0 }
};

QTVRXObject::QTVRXObject(ObjectType ObjectType) :Object<QTVRXObject>("QTVR") {
	_objType = ObjectType;
}

void QTVRMovie::close() {
	delete _video;
	_video = nullptr;
	delete _widget;
	_widget = nullptr;
}

void QTVR::open(ObjectType type, const Common::Path &path) {
	if (type == kXObj) {
		QTVRXObject::initMethods(xlibMethods);
		QTVRXObject *xobj = new QTVRXObject(kXObj);
		g_lingo->exposeXObject(xlibName, xobj);
	}
}

void QTVR::close(ObjectType type) {
	if (type == kXObj) {
		QTVRXObject::cleanupMethods();
		g_lingo->_globalvars[xlibName] = Datum();
	}
}


void QTVR::m_new(int nargs) {
	g_lingo->printSTUBWithArglist("QTVR::m_new", nargs);
	g_lingo->dropStack(nargs);
	g_lingo->push(g_lingo->_state->me);
}

void QTVR::m_dispose(int nargs) {
	ARGNUMCHECK(0);

	QTVRXObject *me = (QTVRXObject *)g_lingo->_state->me.u.obj;
	me->close();
}

void QTVR::m_getHPanAngle(int nargs) {
	ARGNUMCHECK(0);

	QTVRXObject *me = (QTVRXObject *)g_lingo->_state->me.u.obj;

	g_lingo->push(me->_video->getPanAngle());
}

void QTVR::m_getMovieRect(int nargs) {
	ARGNUMCHECK(0);

	QTVRXObject *me = (QTVRXObject *)g_lingo->_state->me.u.obj;

	g_lingo->push(Common::String::format("%d,%d,%d,%d", me->_rect.left, me->_rect.top, me->_rect.right, me->_rect.bottom));
}

void QTVR::m_getNodeID(int nargs) {
	ARGNUMCHECK(0);

	QTVRXObject *me = (QTVRXObject *)g_lingo->_state->me.u.obj;

	g_lingo->push((int)me->_video->getCurrentNodeID());
}

void QTVR::m_getQuality(int nargs) {
	ARGNUMCHECK(0);

	QTVRXObject *me = (QTVRXObject *)g_lingo->_state->me.u.obj;

	g_lingo->push(me->_video->getQuality());
}

void QTVR::m_getVPanAngle(int nargs) {
	ARGNUMCHECK(0);

	QTVRXObject *me = (QTVRXObject *)g_lingo->_state->me.u.obj;

	g_lingo->push(me->_video->getTiltAngle());
}

void QTVR::m_getZoomAngle(int nargs) {
	ARGNUMCHECK(0);

	QTVRXObject *me = (QTVRXObject *)g_lingo->_state->me.u.obj;

	g_lingo->push(me->_video->getFOV());
}

void QTVR::m_mouseOver(int nargs) {
	ARGNUMCHECK(0);

	QTVRXObject *me = (QTVRXObject *)g_lingo->_state->me.u.obj;
	const Common::String action = me->mouseOver();

	g_lingo->push(action.empty() ? Common::String("none,0") : action);
}

void QTVRXObject::rollOver(int hotspot) {
	if (_rolloverCallbackMethod.empty())
		return;

	g_lingo->push(_rolloverCallbackObject);
	g_lingo->push(hotspot);

	int cframe = g_lingo->_state->callstack.size();
	LC::call(_rolloverCallbackObject.u.obj->getMethod(_rolloverCallbackMethod), 2, false);
	g_lingo->execute(cframe);
}

Common::String QTVRMovie::mouseOver() {
	Common::Point pos = g_director->getCurrentWindow()->getMousePos();

	if (!_video || !_active || !_rect.contains(pos))
		return "";

	// Execute handler on first call to MouseOver
	int hotspot;

	int node;
	bool nodeChanged = false;

	while (true) {
		Graphics::Surface const *frame = _video->decodeNextFrame();

		if (!frame)
			return "";

		Graphics::Surface *dither = frame->convertTo(g_director->_wm->_pixelformat, _video->getPalette(), 256, g_director->getPalette(), 256, Graphics::kDitherNaive);

		g_director->getCurrentWindow()->getSurface()->copyRectToSurface(
			dither->getPixels(), dither->pitch, _rect.left, _rect.top, dither->w, dither->h
		);

		dither->free();
		delete dither;

		g_director->getCurrentWindow()->setDirty(true);

		Common::Event event;

		while (g_system->getEventManager()->pollEvent(event)) {
			if (Common::isMouseEvent(event)) {
				pos = g_director->getCurrentWindow()->getMousePos();

				if (!_rect.contains(pos))
					break;
			}

			node = _video->getCurrentNodeID();

			if (event.type == Common::EVENT_LBUTTONUP) {
				_widget->processEvent(event);

				if (_video->getCurrentNodeID() != node)
					nodeChanged = true;

				// Objects only turn
				if (_video->getQTVRType() == Common::QuickTimeParser::QTVRType::OBJECT)
					continue;

				hotspot = _video->getClickedHotspotID();

				if (nodeChanged)
					return Common::String::format("jump,%d", _video->getCurrentNodeID());

				if (!hotspot)
					return "pan ,0";

				const Common::QuickTimeParser::PanoHotSpot *hotspotData = _video->getHotSpotByID(hotspot);

				if (hotspotData && hotspotData->type == MKTAG('l','i','n','k'))
					return Common::String::format("jump,%d", node);
				else
					return Common::String::format("%s,%d", hotspotData ? tag2str((uint32)hotspotData->type) : "undf", hotspot);
			}

			hotspot = _video->getRolloverHotspotID();

			_widget->processEvent(event);

			if (hotspot != _video->getRolloverHotspotID())
				rollOver(_video->getRolloverHotspotID());
		}

		LB::b_updateStage(0);

		if (!_rect.contains(pos)) {
			// We don't get the release of the button any more
			if (_video->_isMouseButtonDown) {
				pos -= Common::Point(_rect.left, _rect.top);
				_video->handleMouseMove(pos.x, pos.y);
				_video->handleMouseButton(false, pos.x, pos.y);
			}
			break;
		}

		if (event.type == Common::EVENT_QUIT) {
			g_director->processEventQUIT();
			break;
		}

		g_director->delayMillis(10);
	}

	return "";
}

void QTVR::m_name(int nargs) {
	// TODO Clarify that it is indeed hotspot name
	g_lingo->printArgs("QTVR::m_name", nargs);

	ARGNUMCHECK(0);

	QTVRXObject *me = (QTVRXObject *)g_lingo->_state->me.u.obj;

	const Common::QuickTimeParser::PanoHotSpot *hotspot = me->_video->getClickedHotspot();

	if (!hotspot) {
		g_lingo->push(Common::String(""));
		return;
	}

	g_lingo->push(me->_video->getHotSpotName(hotspot->id));
}

void QTVR::m_openMovie(int nargs) {
	g_lingo->printArgs("QTVR::m_QTVROpen", nargs);
	ARGNUMCHECK(3);

	int top = g_lingo->pop().asInt();
	int left = g_lingo->pop().asInt();
	Common::String pathStr = g_lingo->pop().asString();

	QTVRXObject *me = (QTVRXObject *)g_lingo->_state->me.u.obj;

	const Common::String error = me->open(pathStr, left, top);
	g_lingo->push(error.empty() ? findMoviePath(pathStr).toString() : error);
}

Common::String QTVRMovie::open(const Common::String &fileName, int left, int top) {
	Common::Path path = findMoviePath(fileName);
	if (path.empty())
		return Common::String::format("Error: Movie file ('%s') not found!", fileName.c_str());

	close();
	_video = new Video::QuickTimeDecoder();
	debugC(5, kDebugXObj, "QTVRMovie::open(): Loading QT file ('%s')", path.toString().c_str());
	if (!_video->loadFile(path))
		return Common::String::format("Error: Failed to load movie file ('%s')!", path.toString().c_str());

	if (_video->getQTVRType() == Common::QuickTimeParser::QTVRType::PANORAMA)
		_video->setTargetSize(320, 200);

	_rect = Common::Rect(left, top, left + _video->getWidth(), top + _video->getHeight());

	_widget = new QtvrWidget(this, g_director->getCurrentWindow()->getMacWindow(),
			_rect.left, _rect.top, _rect.width(), _rect.height(),
			g_director->getMacWindowManager());

	return "";
}

void QTVR::m_setActive(int nargs) {
	ARGNUMCHECK(1);

	QTVRXObject *me = (QTVRXObject *)g_lingo->_state->me.u.obj;

	me->_active = (g_lingo->pop().asInt() != 0);
}

void QTVR::m_setHPanAngle(int nargs) {
	ARGNUMCHECK(1);

	QTVRXObject *me = (QTVRXObject *)g_lingo->_state->me.u.obj;

	me->_video->setPanAngle(atof(g_lingo->pop().asString().c_str()));
}

void QTVR::m_setNodeID(int nargs) {
	ARGNUMCHECK(1);

	QTVRXObject *me = (QTVRXObject *)g_lingo->_state->me.u.obj;

	me->_video->goToNode(g_lingo->pop().asInt());
}

void QTVR::m_setQuality(int nargs) {
	ARGNUMCHECK(1);

	QTVRXObject *me = (QTVRXObject *)g_lingo->_state->me.u.obj;

	me->_video->setQuality(g_lingo->pop().asInt());
}

void QTVR::m_setRolloverCallback(int nargs) {
	ARGNUMCHECK(2);

	QTVRXObject *me = (QTVRXObject *)g_lingo->_state->me.u.obj;

	me->_rolloverCallbackMethod = g_lingo->pop().asString();
	me->_rolloverCallbackObject = g_lingo->pop();

	if (me->_rolloverCallbackObject.type != OBJECT || !(me->_rolloverCallbackObject.u.obj->getObjType() & kFactoryObj))
		error("QTVR::m_setRolloverCallback(): first argument is not a Factory but %s", me->_rolloverCallbackObject.type2str());
}

void QTVR::m_setTransitionMode(int nargs) {
	ARGNUMCHECK(1);

	QTVRXObject *me = (QTVRXObject *)g_lingo->_state->me.u.obj;

	me->_video->setTransitionMode(g_lingo->pop().asString());
}

void QTVR::m_setTransitionSpeed(int nargs) {
	ARGNUMCHECK(1);

	QTVRXObject *me = (QTVRXObject *)g_lingo->_state->me.u.obj;

	me->_video->setTransitionSpeed(g_lingo->pop().asFloat());
}

void QTVR::m_setVPanAngle(int nargs) {
	ARGNUMCHECK(1);

	QTVRXObject *me = (QTVRXObject *)g_lingo->_state->me.u.obj;

	me->_video->setTiltAngle(atof(g_lingo->pop().asString().c_str()));
}

void QTVR::m_setZoomAngle(int nargs) {
	ARGNUMCHECK(1);

	QTVRXObject *me = (QTVRXObject *)g_lingo->_state->me.u.obj;

	me->_video->setFOV(atof(g_lingo->pop().asString().c_str()));
}

void QTVR::m_update(int nargs) {
	ARGNUMCHECK(0);

	((QTVRXObject *)g_lingo->_state->me.u.obj)->update();
}

void QTVRMovie::update() {
	_active = true;

	Graphics::Surface const *frame = _video ? _video->decodeNextFrame() : nullptr;

	if (!frame)
		return;

	Graphics::Surface *dither = frame->convertTo(g_director->_wm->_pixelformat, _video->getPalette(), 256, g_director->getPalette(), 256, Graphics::kDitherNaive);

	g_director->getCurrentWindow()->getSurface()->copyRectToSurface(
		dither->getPixels(), dither->pitch, _rect.left, _rect.top, dither->w, dither->h
	);

	dither->free();
	delete dither;
}


///////////////
// Widget
///////////////

QtvrWidget::QtvrWidget(QTVRMovie *movie, Graphics::MacWidget *parent, int x, int y, int w, int h, Graphics::MacWindowManager *wm) :
	Graphics::MacWidget(parent, x, y, w, h, wm, true), _movie(movie) {

	_priority = 10000; // We stay on top of everything
}

bool QtvrWidget::processEvent(Common::Event &event) {
	if (!_movie->_active)
		return false;

	switch (event.type) {
	case Common::EVENT_LBUTTONDOWN:
		_movie->_video->handleMouseButton(true, event.mouse.x - _movie->_rect.left, event.mouse.y - _movie->_rect.top);

		return true;
	case Common::EVENT_LBUTTONUP:
		_movie->_video->handleMouseButton(false, event.mouse.x - _movie->_rect.left, event.mouse.y - _movie->_rect.top);

		return true;
	case Common::EVENT_MOUSEMOVE:
		_movie->_video->handleMouseMove(event.mouse.x - _movie->_rect.left, event.mouse.y - _movie->_rect.top);

		return true;
	case Common::EVENT_KEYDOWN:
	case Common::EVENT_KEYUP:
		_movie->_video->handleKey(event.kbd, event.type == Common::EVENT_KEYDOWN);

		return true;
	default:
		return false;
	}
}

} // End of namespace Director
