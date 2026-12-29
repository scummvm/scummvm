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

#include "common/debug.h"
#include "common/file.h"
#include "common/system.h"
#include "common/macresman.h"

#include "engines/util.h"

#include "graphics/macgui/mactext.h"
#include "graphics/macgui/macwindowmanager.h"

#include "director/director.h"
#include "director/archive.h"
#include "director/cast.h"
#include "director/debugger.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-profiler.h"
#include "director/lingo/lingo-timeout.h"
#include "director/lingo/lingo-values.h"
#include "director/movie.h"
#include "director/overview.h"
#include "director/window.h"
#include "director/score.h"
#include "director/channel.h"
#include "director/sound.h"
#include "director/sprite.h"
#include "director/castmember/castmember.h"
#include "director/castmember/digitalvideo.h"
#include "director/debugger/debugtools.h"
#include "graphics/managed_surface.h"

namespace Director {

bool commandsWindowCallback(Graphics::WindowClick click, Common::Event &event, void *window) {
	Window *w = (Window*)window;
	return w->processWMEvent(click, event);
}

Window::Window(int id, bool scrollable, bool resizable, bool editable, Graphics::MacWindowManager *wm, DirectorEngine *vm, bool isStage)
: Object<Window>("Window") {
	_vm = vm;
	_wm = wm;
	_isStage = isStage;
	_timeoutList.type = ARRAY;
	_timeoutList.u.farr = new FArray;
	_stageColor = _wm->_colorBlack;
	_puppetTransition = nullptr;
	_soundManager = new DirectorSound(this);
	_lingoState = new LingoState;
	_lingoPlayState = nullptr;

	_currentMovie = nullptr;
	_nextMovie.frameI = -1;
	_newMovieStarted = true;
	_newMovieFirstDraw = true;

	_objType = kWindowObj;
	_startFrame = _vm->getStartMovie().startFrame;

	_windowType = -1;
	_isModal = false;
	_skipFrameAdvance = false;
	_resetScreen = false;
	_playbackPaused = false;
	_movieSurface = nullptr;

	// Owned by the window manager
	_window = new Graphics::MacWindow(id, scrollable, resizable, editable, wm);
	_window->setDraggable(!_isStage);

	_window->setCallback(commandsWindowCallback, this);

	initOptions();
	updateBorderType();
}

Window::~Window() {
	clearOverviewClips();
	delete _lingoState;
	if (_lingoPlayState)
		delete _lingoPlayState;
	delete _soundManager;
	_soundManager = nullptr;	// The cast members of the movie ask for it
	delete _currentMovie;
	delete _movieSurface;

	for (auto &it : _overviews)
		delete it;
	for (uint i = 0; i < _frozenLingoStates.size(); i++)
		delete _frozenLingoStates[i];
	if (_puppetTransition)
		delete _puppetTransition;
	if (_isModal) {
		_wm->setLockedWidget(nullptr);
		_isModal = false;
	}
	g_director->_wm->removeWindow(_window);
	g_director->_wm->removeMarked();
	_window = nullptr;
}

void Window::invertChannel(Channel *channel, const Common::Rect &destRect) {
	const Graphics::Surface *mask;

	// VideoWorks inverts the whole rectangle of a shape
	if (channel->_sprite->isQDShape() && g_director->getVersion() < 100)
		mask = nullptr;
	else if (channel->_sprite->isQDShape() && channel->_sprite->_ink == kInkTypeMatte)
		mask = channel->_sprite->getQDMatte();
	else
		mask = channel->getMask(true);

	Common::Rect srcRect = channel->getBbox();
	srcRect.clip(destRect);

	// let compiler to optimize it
	int xoff = srcRect.left - channel->getBbox().left;
	int yoff = srcRect.top - channel->getBbox().top;

	Graphics::ManagedSurface *composeSurface = _window->getSurface();

	if (_wm->_pixelformat.bytesPerPixel == 1) {
		for (int i = 0; i < srcRect.height(); i++) {
			byte *src = (byte *)composeSurface->getBasePtr(srcRect.left, srcRect.top + i);
			const byte *msk = mask ? (const byte *)mask->getBasePtr(xoff, yoff + i) : nullptr;

			for (int j = 0; j < srcRect.width(); j++, src++)
				if (!mask || (msk && (*msk++)))
					*src = _wm->inverter(*src);
		}
	} else if (_wm->_pixelformat.bytesPerPixel == 2) {
		for (int i = 0; i < srcRect.height(); i++) {
			uint16 *src = (uint16 *)composeSurface->getBasePtr(srcRect.left, srcRect.top + i);
			const byte *msk = mask ? (const byte *)mask->getBasePtr(xoff, yoff + i) : nullptr;

			for (int j = 0; j < srcRect.width(); j++, src++)
				if (!mask || (msk && (*msk++)))
					*src = _wm->inverter(*src);
		}
	} else {

		for (int i = 0; i < srcRect.height(); i++) {
			uint32 *src = (uint32 *)composeSurface->getBasePtr(srcRect.left, srcRect.top + i);
			const byte *msk = mask ? (const byte *)mask->getBasePtr(xoff, yoff + i) : nullptr;

			for (int j = 0; j < srcRect.width(); j++, src++)
				if (!mask || (msk && (*msk++)))
					*src = _wm->inverter(*src);
		}
	}
}

void Window::drawFrameCounter(Graphics::ManagedSurface *blitTo) {
	const Graphics::Font *font = FontMan.getFontByUsage(Graphics::FontManager::kConsoleFont);
	Common::String msg = Common::String::format("Frame: %d", g_director->getCurrentMovie()->getScore()->getCurrentFrameNum());
	uint32 width = font->getStringWidth(msg);

	blitTo->fillRect(Common::Rect(blitTo->w - 3 - width, 1, blitTo->w - 1, font->getFontHeight() + 1), _wm->_colorBlack);
	font->drawString(blitTo, msg, blitTo->w - 1 - width, 3, width, _wm->_colorBlack);
	font->drawString(blitTo, msg, blitTo->w - 2 - width, 2, width, _wm->_colorWhite);
}

void Window::drawChannelBox(Director::Movie *currentMovie, Graphics::ManagedSurface *blitTo, int selectedChannel) {
	const Graphics::Font *font = FontMan.getFontByUsage(Graphics::FontManager::kConsoleFont);
	Channel *channel = currentMovie->getScore()->_channels[selectedChannel];

	if (!channel->isEmpty()) {
		Common::Rect bbox = channel->getBbox();
		blitTo->frameRect(bbox, g_director->_wm->_colorWhite);

		font->drawString(blitTo, Common::String::format("m: %d, l: %d, ch: %d, fr: %d", channel->_sprite->_castId.member, channel->_sprite->_castId.castLib, selectedChannel, channel->_filmLoopFrame ? channel->_filmLoopFrame : channel->_movieTime), bbox.left + 3, bbox.top + 3, 128, g_director->_wm->_colorBlack);
		font->drawString(blitTo, Common::String::format("m: %d, l: %d, ch: %d, fr: %d", channel->_sprite->_castId.member, channel->_sprite->_castId.castLib, selectedChannel, channel->_filmLoopFrame ? channel->_filmLoopFrame : channel->_movieTime), bbox.left + 2, bbox.top + 2, 128, g_director->_wm->_colorWhite);
	}
}

void Window::renderChannel(Channel *channel, const Common::Rect &rect, Graphics::ManagedSurface *blitTo, bool invert, bool erase) {
	Score *score = _currentMovie->getScore();
	if (rect.isEmpty())
		return;
	Common::Array<Channel *> dirtyChannels = score->getSpriteIntersections(rect);
	for (auto &clip : _overviewClips)
		if (clip->isVisible())
			dirtyChannels.push_back(clip->movie->getScore()->getSpriteIntersections(rect));

	Common::Array<Channel *> appendix;
	Common::Rect r = rect;
	r.clip(blitTo->getBounds());
	size_t idx = 0;
	// move direct-to-stage layers to the end of the list
	while (idx < dirtyChannels.size()) {
		Channel *ch = dirtyChannels[idx];
		if (ch->isDirectToStage()) {
			appendix.push_back(ch);
			dirtyChannels.remove_at(idx);
			continue;
		}
		idx++;
	}
	for (auto &it : appendix) {
		dirtyChannels.push_back(it);
	}

	size_t startIdx = 0;
	if ((channel->isTrail() && !erase) || (channel->isDirectToStage() && channel->_widget && rect == channel->getDrawRect())) {
		// don't redraw anything stationary below the target
		for (size_t i = 0; i < dirtyChannels.size(); i++) {
			if (dirtyChannels[i] == channel) {
				startIdx = i;
				break;
			}
		}
	} else {
		drawStage(blitTo, r);
	}
	debugC(7, kDebugImages, "Window::renderChannel(): rect (%d, %d, %d, %d), %d overlapping channels", r.left, r.top, r.right, r.bottom, dirtyChannels.size());

	for (size_t i = startIdx; i < dirtyChannels.size(); i++) {
		Channel *ch = dirtyChannels[i];

		if (ch->_visible && !ch->_hideFromStage) {
			if (ch->hasSubChannels()) {
				Common::Array<Channel> *list = ch->getSubChannels();
				for (auto &k : *list) {
					inkBlitFrom(&k, r, blitTo);
				}
			} else {
				inkBlitFrom(ch, r, blitTo);
				if ((ch == channel) && invert)
					invertChannel(ch, r);
			}
		}
	}
	addDirtyRect(r);
}

void Window::redrawMember(CastMember *member) {
	if (canDrawMember(member) && member->isModified())
		drawChangedMembers();
}

// Shows the changes of all texts and pictures, while changes of sprites wait for updateStage
// shortcut: sprites which overlap them are drawn with their changes, only matters if they were moved here
void Window::drawChangedMembers() {
	if (!_currentMovie)
		return;

	Score *score = _currentMovie->getScore();
	if (_isStageColorChanged) {
		score->updateWidgets(false, true);
		if (render())
			g_lingo->_needsWindowDraw = true;
		return;
	}

	Common::Array<CastMember *> changed;
	for (auto &it : score->_channels) {
		CastMember *member = it->_sprite->_cast;
		if (member && member->isTextOrPicture() && member->isModified())
			changed.push_back(member);
	}

	if (changed.empty() || !canDrawMember(changed[0]))
		return;

	score->updateWidgets(false, true);
	for (auto &it : changed)
		drawMember(it);
}

bool Window::canDrawMember(CastMember *member) {
	if (!_currentMovie || _resetScreen || _newMovieFirstDraw)
		return false;

	for (auto &chan : _currentMovie->getScore()->_channels) {
		if (chan->isShowing(member))
			return true;
	}
	return false;
}

void Window::drawMember(CastMember *member) {
	if (canDrawMember(member) && render(false, nullptr, member))
		g_lingo->_needsWindowDraw = true;
}

bool Window::render(bool forceRedraw, Graphics::ManagedSurface *blitTo, CastMember *onlyMember) {
	if (!_currentMovie)
		return false;

	// An embedded movie is composited via getSubChannels(); it must never
	// render the shared window itself (e.g. from its own updateStage), which
	// would draw its channels at the embedded movie's native origin.
	if (_currentMovie->_isEmbedded) {
		for (auto &it : _currentMovie->getScore()->_channels)
			it->updateDrawnBbox();
		return false;
	}

	// Scripts may build or walk through the score without showing it. Everything is painted afterwards
	if (_currentMovie->_updateLock && !blitTo) {
		for (auto &it : _currentMovie->getScore()->_channels)
			it->updateDrawnBbox();
		_resetScreen = true;
		return false;
	}

	// shortcut: transitions still draw the movie at its natural place
	const bool isMapped = !blitTo && !_drawRect.isEmpty();
	if (isMapped) {
		const Common::Rect &movieRect = _currentMovie->_movieRect;
		if (!_movieSurface || _movieSurface->w != movieRect.width() || _movieSurface->h != movieRect.height()) {
			delete _movieSurface;
			_movieSurface = new Graphics::ManagedSurface(movieRect.width(), movieRect.height(), _window->getSurface()->format);
			_resetScreen = true;
		}

		blitTo = _movieSurface;
	} else if (!blitTo) {
		blitTo = _window->getSurface();
	}

	Score *score = _currentMovie->getScore();

	Channel *hiliteChannel = score->getChannelById(_currentMovie->_currentHiliteChannelId);

	if (_resetScreen || _isStageColorChanged) {
		_resetScreen = false;
		_isStageColorChanged = false;
		forceRedraw = true;
	}
	if (_newMovieFirstDraw) {
		_newMovieFirstDraw = false;
		forceRedraw = true;
	}

	if (!_overviewCharts.empty())
		forceRedraw = true;

	if (forceRedraw) {
		drawStage(blitTo, blitTo->getBounds());
		_window->markAllDirty();
	}

	// for each channel
	// - check to see if it needs a redraw
	// - if it does:
	//	- if trails, just draw the sprite again
	//	- if not:
	//	 - draw every sprite underneath, then the sprite
	//	- disable redraw flag
	debugC(7, kDebugImages, "Window::render(): starting draw cycle for frame %d", score->getCurrentFrameNum());
	uint32 renderStartTime = g_system->getMillis();

	const Common::Array<Channel *> channels = getStageChannels();
	Common::Array<Channel *> trails;
	for (size_t i = 0; i < channels.size(); i++) {
		Channel *chan = channels[i];
		if (onlyMember) {
			if (!chan->isShowing(onlyMember))
				continue;

			// Still at its old place, even if a script has moved it
			const Common::Point pos = chan->getPosition();
			const Common::Rect bbox = chan->getDrawRect();
			chan->setPosition(chan->_lastRenderedPos.x, chan->_lastRenderedPos.y);

			const Common::Rect drawn = chan->getDrawRect();
			if (!chan->_lastTrail)
				renderChannel(chan, chan->_lastRenderedBbox, blitTo, chan == hiliteChannel);

			renderChannel(chan, drawn, blitTo, chan == hiliteChannel);
			chan->setPosition(pos.x, pos.y);
			chan->_lastRenderedBbox = drawn;
			chan->_needsDraw = drawn != bbox;
			chan->_isChanged &= chan->_needsDraw;
			continue;
		}

		chan->updateDrawnBbox();
		chan->updateFilters();
		if (!chan->_needsDraw && !forceRedraw)
			continue;

		Common::Rect bbox = chan->getDrawRect();

		debugC(7, kDebugImages, "Window::render(): drawing channel %d", (int)i);

		if (!chan->_lastTrail) {
			// Also if it leaves trails from now on
			renderChannel(chan, chan->_lastRenderedBbox, blitTo, chan == hiliteChannel, true);
		}

		if (chan->isTrail() && chan->_needsDraw && chan->_isChanged)
			trails.push_back(chan);
		else
			renderChannel(chan, bbox, blitTo, chan == hiliteChannel);
		chan->_needsDraw = false;
		chan->_isChanged = false;
		chan->_isDirtyDrawn = true;
		chan->_lastRenderedBbox = bbox;
		chan->_lastRenderedPos = chan->getPosition();
		chan->_lastRenderedCastId = chan->_sprite->_castId;
		chan->_lastTrail = chan->isTrail();
	}

	// Changed sprites with trails are painted last, also over the sprites above them
	for (auto &chan : trails) {
		Common::Rect r = chan->getDrawRect();
		r.clip(blitTo->getBounds());
		if (r.isEmpty() || !chan->_visible || chan->_hideFromStage)
			continue;

		if (chan->hasSubChannels()) {
			for (auto &k : *chan->getSubChannels())
				inkBlitFrom(&k, r, blitTo);
		} else {
			inkBlitFrom(chan, r, blitTo);
			if (chan == hiliteChannel)
				invertChannel(chan, r);
		}

		addDirtyRect(r);
	}

	if (!_overviewCharts.empty())
		drawOverviewLayers(blitTo);
	if (score->_version < kFileVer100)
		drawFieldFramesVW(blitTo);

	// Above all sprites, like everything which is direct to stage
	for (auto &chan : score->_channels) {
		Common::Rect bar;
		if (DigitalVideoCastMember *video = chan->getControlBar(bar)) {
			video->drawControlBar(blitTo, bar);
			_window->addDirtyRect(bar);
		}
	}

	Common::List<Common::Rect> &dirtyRects = _window->getDirtyRectList();

	if (forceRedraw) {
		_window->markAllDirty();
	} else {
		if (dirtyRects.size() == 0 && _currentMovie->_videoPlayback == false) {
			if (g_director->_debugDraw & kDebugDrawFrame) {
				drawFrameCounter(blitTo);
				_window->setContentDirty(true);
			}
			return false;
		}

		_window->mergeDirtyRects();
	}


#ifdef USE_IMGUI
	int selectedChannel = DT::getSelectedChannel();
	if (selectedChannel > 0)
		Window::drawChannelBox(_currentMovie, blitTo, selectedChannel);
#endif

	if (g_director->_debugDraw & kDebugDrawCast) {
		const Graphics::Font *font = FontMan.getFontByUsage(Graphics::FontManager::kConsoleFont);

		for (uint i = 0; i < _currentMovie->getScore()->_channels.size(); i++) {
			Channel *channel = _currentMovie->getScore()->_channels[i];
			if (!channel->isEmpty()) {
				Common::Rect bbox = channel->getBbox();
				blitTo->frameRect(bbox, g_director->_wm->_colorWhite);

				font->drawString(blitTo, Common::String::format("m: %d, l: %d, ch: %d, fr: %d", channel->_sprite->_castId.member, channel->_sprite->_castId.castLib, i, channel->_filmLoopFrame ? channel->_filmLoopFrame : channel->_movieTime), bbox.left + 3, bbox.top + 3, 128, g_director->_wm->_colorBlack);
				font->drawString(blitTo, Common::String::format("m: %d, l: %d, ch: %d, fr: %d", channel->_sprite->_castId.member, channel->_sprite->_castId.castLib, i, channel->_filmLoopFrame ? channel->_filmLoopFrame : channel->_movieTime), bbox.left + 2, bbox.top + 2, 128, g_director->_wm->_colorWhite);
			}
		}
	}

	if (g_director->_debugDraw & kDebugDrawFrame)
		drawFrameCounter(blitTo);

	debugC(7, kDebugImages, "Window::render(): Draw cycle finished in %d ms, %d dirty rects",  g_system->getMillis() - renderStartTime, dirtyRects.size());

	dirtyRects.clear();

	if (isMapped) {
		Graphics::ManagedSurface *surface = _window->getSurface();
		surface->clear(_stageColor);
		surface->blitFrom(*_movieSurface, Common::Rect(_movieSurface->w, _movieSurface->h), _drawRect);
		_window->markAllDirty();
	}

	drawSizeBox();
	_window->setContentDirty(true);

	return true;
}

// The box in the lower right corner of a resizable window lies above the movie. D4 does not have it.
static const int kSizeBoxSize = 15;

bool Window::hasSizeBox() const {
	const Common::Platform platform = g_director->getPlatform();
	const int version = g_director->getVersion();
	return (platform == Common::kPlatformMacintosh || (platform == Common::kPlatformWindows && version < 700)) && version >= 500 && isResizable();
}

bool Window::isMacDirector7() const {
	return g_director->getPlatform() == Common::kPlatformMacintosh && g_director->getVersion() >= 700 && g_director->getVersion() < 800;
}

bool Window::isWindowsDirector6() const {
	return g_director->getPlatform() == Common::kPlatformWindows && g_director->getVersion() >= 600 && g_director->getVersion() < 700;
}

bool Window::isWindowsDirector7() const {
	return g_director->getPlatform() == Common::kPlatformWindows && g_director->getVersion() >= 700;
}

bool Window::isResizable() const {
	return !_isStage && _window->isTitleVisible() && (_windowType == -1 || _windowType == 0 || _windowType == 8) &&
			(_options.empty() || getOption("resizable"));
}

void Window::drawSizeBox() {
	// It is a part of the border in Mac OS 9
	if (_window->isMacOS9Border() || !hasSizeBox() || _window->getSurface()->w < kSizeBoxSize || _window->getSurface()->h < kSizeBoxSize)
		return;

	const Common::Platform platform = g_director->getPlatform();
	const int size = kSizeBoxSize;
	Graphics::ManagedSurface *surface = _window->getSurface();
	Graphics::MacWindowManager *wm = g_director->_wm;
	const Common::Rect box(surface->w - size, surface->h - size, surface->w, surface->h);

	if (platform == Common::kPlatformWindows) {
		const uint32 shadow = wm->findBestColor(0x80, 0x80, 0x80);
		surface->fillRect(box, wm->findBestColor(0xc0, 0xc0, 0xc0));

		for (int y = 0; y < size; y++) {
			for (int x = 0; x < size; x++) {
				const int stripe = x + y - 17;
				if (stripe >= 0 && stripe % 4 < 3)
					surface->setPixel(box.left + x, box.top + y, stripe % 4 ? shadow : wm->_colorWhite);
			}
		}

		return;
	}

	const uint32 frame = wm->findBestColor(0x33, 0x33, 0x66), light = wm->findBestColor(0xcc, 0xcc, 0xff);

	surface->fillRect(box, _window->isActive() ? wm->findBestColor(0xee, 0xee, 0xee) : wm->_colorWhite);
	surface->hLine(box.left, box.top, box.right - 1, wm->_colorBlack);
	surface->vLine(box.left, box.top, box.bottom - 1, wm->_colorBlack);
	if (!_window->isActive())
		return;

	// A small window in front of a larger one
	const Common::Rect small(box.left + 3, box.top + 3, box.left + 9, box.top + 9);
	const Common::Rect large(box.left + 4, box.top + 4, box.left + 13, box.top + 13);
	const uint32 colors[] = { wm->findBestColor(0xa4, 0xa4, 0xa4), wm->findBestColor(0xbb, 0xbb, 0xbb) };
	const Common::Rect *squares[] = { &large, &small };
	for (int i = 0; i < 2; i++) {
		const Common::Rect &r = *squares[i];
		surface->fillRect(r, colors[i]);
		surface->frameRect(r, frame);
		surface->hLine(r.left + 1, r.top + 1, r.right - 1, light);
		surface->vLine(r.left + 1, r.top + 1, r.bottom - 1, light);
	}
}

void Window::setStageColor(uint32 stageColor, bool forceReset) {
	if (forceReset) {
		reset();
		_window->markAllDirty();
	} else if (stageColor != _stageColor) {
		_isStageColorChanged = true;
	}

	_stageColor = stageColor;
	_isStageColorRGB = false;
}

void Window::setBgColor(const ColorObject &color) {
	if (color.getPaletteIndex() >= 0) {
		setStageColor(g_director->transformColor(color.getPaletteIndex()));
		return;
	}

	byte *rgb = _stageColorRGB;
	color.getRGB(rgb[0], rgb[1], rgb[2]);
	setStageColor(_wm->findBestColor(rgb[0], rgb[1], rgb[2]));
	_isStageColorRGB = true;
}

void Window::setTitleVisible(bool titleVisible) {
	if (_window->isTitleVisible() == titleVisible)
		return;
	_window->setTitleVisible(titleVisible);
	reopenWithNewBorder();
}

void Window::setWindowType(int type) {
	if (_windowType == type)
		return;
	_windowType = type;
	reopenWithNewBorder();
}

// A new window takes the place of the old one: active, in front and with the whole picture
void Window::reopenWithNewBorder() {
	updateBorderType();
	if (_isStage)
		return;

	_resetScreen = true;
	_isActivationIgnored = isWindowsDirector6() || isWindowsDirector7();
	if (_window->isVisible())
		_wm->setActiveWindow(getId());
	_isActivationIgnored = false;

	// Since version 10 it is the same window
	if (isShown() && _currentMovie && _vm->getVersion() >= 500 && _vm->getVersion() < 1000) {
		_currentMovie->processEvent(kEventOpenWindow);
		if (isWindowsDirector6())
			sendWindowEvent(kEventActivateWindow);
	}
}

Graphics::ManagedSurface *Window::getSurface() {
	return _window->getSurface();
}

void Window::addDirtyRect(const Common::Rect &r) {
	_window->addDirtyRect(r);
}

void Window::resizeInner(int w, int h) {
	_window->resizeInner(w, h);
}

int Window::getId() {
	return _window->getId();
}

void Window::setDirty(bool dirty) {
	_window->setDirty(dirty);
}

void Window::disableBorder() {
	_window->disableBorder();
}

void Window::center(bool toCenter) {
	_window->center(toCenter);
}

Common::Point Window::getAbsolutePos() {
	return _window->getAbsolutePos();
}

void Window::setTitle(const Common::String &title) {
	_title = title;
	_window->setTitle(title);
}

void Window::move(int x, int y) {
	_window->move(x, y);
}

void Window::moveInner(const Common::Point &pos) {
	Common::Rect rect = _window->getInnerDimensions();
	rect.moveTo(pos);
	_window->setInnerDimensions(rect);
}

int Window::getIdleHandlerPeriod() const {
	if (_idleHandlerPeriod != -1)
		return _idleHandlerPeriod;
	return g_director->getVersion() >= 700 ? 1 : 0;
}

void Window::setIdleHandlerPeriod(int period) {
	_idleHandlerPeriod = period;
	_idleHandlerNextTime = 0;
}

bool Window::isIdleDue() {
	const int period = getIdleHandlerPeriod();
	// We don't step faster than once per tick, waiting for it would lose every other one
	if (period <= 1)
		return true;

	const uint32 now = g_system->getMillis();
	if (now < _idleHandlerNextTime)
		return false;
	_idleHandlerNextTime = now + period * 16;	// Director counts 16 ms for a tick here
	return true;
}

Datum Window::getStageRect() {
	ensureMovieIsLoaded();

	Common::Rect rect = _window->getInnerDimensions();
	Datum d;
	d.type = RECT;
	d.u.farr = new FArray;
	d.u.farr->arr.push_back(rect.left);
	d.u.farr->arr.push_back(rect.top);
	d.u.farr->arr.push_back(rect.right);
	d.u.farr->arr.push_back(rect.bottom);

	return d;
}

void Window::setStageRect(Datum datum) {
	if (datum.type != RECT) {
		warning("Window::setStageRect(): bad argument passed to rect field");
		return;
	}

	// Unpack rect from datum
	Common::Rect rect = Common::Rect(datum.u.farr->arr[0].asInt(), datum.u.farr->arr[1].asInt(), datum.u.farr->arr[2].asInt(), datum.u.farr->arr[3].asInt());

	// Without a desktop our screen is only the stage, and has to grow with it
	Graphics::MacWindowManager *wm = g_director->_wm;
	const int kMaxSize = 4096;
	if (this == g_director->getStage() && !g_director->desktopEnabled() && (rect.width() > wm->getWidth() || rect.height() > wm->getHeight()) &&
			rect.width() <= kMaxSize && rect.height() <= kMaxSize) {
		rect.moveTo(0, 0);
		wm->resizeScreen(rect.width(), rect.height());
		initGraphics(rect.width(), rect.height(), &g_director->_pixelformat);
	}

	const Common::Rect old = _window->getInnerDimensions();
	_window->setInnerDimensions(rect);

	// The new surface is empty
	if (_currentMovie && (old.width() != rect.width() || old.height() != rect.height()))
		reset();

	if (!isWindowsDirector7() || !_currentMovie || _isStage)
		return;
	if (old.left != rect.left || old.top != rect.top)
		_currentMovie->processEvent(kEventMoveWindow);
	if (old.width() != rect.width() || old.height() != rect.height())
		_currentMovie->processEvent(kEventResizeWindow);
}

Common::Rect Window::getDrawRect() const {
	if (!_drawRect.isEmpty() || !_currentMovie)
		return _drawRect;
	return Common::Rect(_currentMovie->_movieRect.width(), _currentMovie->_movieRect.height());
}

void Window::setDrawRect(const Common::Rect &rect) {
	_drawRect = Common::Rect();
	if (rect != getDrawRect())
		_drawRect = rect;
	reset();
	render(true);
}

Common::Point Window::toMoviePos(const Common::Point &pos) const {
	if (_drawRect.isEmpty() || !_currentMovie)
		return pos;
	const Common::Rect &movieRect = _currentMovie->_movieRect;
	return Common::Point((pos.x - _drawRect.left) * movieRect.width() / _drawRect.width(), (pos.y - _drawRect.top) * movieRect.height() / _drawRect.height());
}

void Window::setModal(bool modal) {
	if (_isModal && !modal) {
		_wm->setLockedWidget(nullptr);
		_isModal = false;
	} else if (!_isModal && modal) {
		if (_window->isVisible())
			_wm->setLockedWidget(this->_window);
		_isModal = true;
	}
}

void Window::setFileName(Common::String filename) {
	if (!setNextMovie(filename))
		return;

	// Since Director 7 the movie which the window has already just goes on.
	// Before, it starts anew, but not from under its own script.
	if (_currentMovie && _fileName == _currentMovie->getArchive()->getPathName() &&
			(g_director->getVersion() >= 700 || g_director->getCurrentWindow() == this)) {
		_nextMovie.movie.clear();
		return;
	}

	_takesOptions = true;

	ensureMovieIsLoaded();
}

void Window::reset() {
	Graphics::ManagedSurface *composeSurface = _window->getSurface();
	resizeInner(composeSurface->w, composeSurface->h);
	_window->setContentDirty(true);
	_resetScreen = true;
}

void Window::inkBlitFrom(Channel *channel, Common::Rect destRect, Graphics::ManagedSurface *blitTo) {
	if (channel->hasFilters()) {
		channel->drawFiltered(destRect, blitTo);
		return;
	}

	Common::Rect srcRect = channel->getBbox();
	destRect.clip(srcRect);

	// VideoWorks only draws the lines of a text, what is below them stays visible
	if (g_director->getVersion() < 100 && channel->_widget && channel->_sprite->_spriteType == kTextSprite) {
		destRect.bottom = MIN<int>(destRect.bottom, srcRect.top + ((Graphics::MacText *)channel->_widget)->getTextHeight());
		if (destRect.isEmpty() || !destRect.isValidRect())
			return;
	}

	DirectorPlotData pd = channel->getPlotData();
	pd.destRect = destRect;
	pd.dst = blitTo;

	CastType castType = channel->_sprite->_cast ? channel->_sprite->_cast->_type : kCastTypeNull;

	uint32 renderStartTime = 0;
	if (debugChannelSet(8, kDebugImages)) {
		debugC(8, kDebugImages, "Window::inkBlitFrom(): updating %dx%d @ %d,%d -> %dx%d @ %d,%d, type: %s, cast: %s, ink: %d",
				srcRect.width(), srcRect.height(), srcRect.left, srcRect.top,
				destRect.width(), destRect.height(), destRect.left, destRect.top,
				castType2str(castType), channel->_sprite->_castId.asString().c_str(),
				channel->_sprite->_ink);
		renderStartTime = g_system->getMillis();
	}

	if (pd.ms) {
		pd.inkBlitShape(srcRect);
	} else if (pd.srf) {
		const Graphics::Surface *mask = channel->getMask();
		pd.inkBlitSurface(srcRect, mask);

		// Before Director 4 a mask only cuts off the picture if it has the same place, else it just clears the background
		Common::Rect place, picture, maskRect;
		if (mask && g_director->getVersion() < 400 && channel->_sprite->placeMask(place, picture, maskRect) &&
				(channel->isStretched() || picture != maskRect)) {
			Graphics::Surface outside;
			outside.copyFrom(*mask);

			for (int y = 0; y < outside.h; y++) {
				byte *line = (byte *)outside.getBasePtr(0, y);
				for (int x = 0; x < outside.w; x++)
					line[x] = !line[x];
			}

			pd.ink = kInkTypeTransparent;
			pd.setApplyColor();
			pd.srcPoint = Common::Point();
			pd.inkBlitSurface(srcRect, &outside);

			outside.free();
		}
	} else {
		if (debugChannelSet(4, kDebugImages)) {
			warning("Window::inkBlitFrom(): No source surface: spriteType: %d (%s), castType: %d (%s), castId: %s",
				channel->_sprite->_spriteType, spriteType2str(channel->_sprite->_spriteType), castType, castType2str(castType),
				channel->_sprite->_castId.asString().c_str());
		}
	}

	if (debugChannelSet(8, kDebugImages)) {
		debugC(8, kDebugImages, "Window::inkBlitFrom(): Draw finished in %d ms",  g_system->getMillis() - renderStartTime);
	}
}

Common::Point Window::getMousePos() {
	if (Director::DT::isMouseInputIgnored() && _currentMovie) {
		return _currentMovie->_lastMousePos;
	}

	Common::Rect innerDims = _window->getInnerDimensions();
	return toMoviePos(g_system->getEventManager()->getMousePos() - Common::Point(innerDims.left, innerDims.top));
}

void Window::setVisible(bool visible, bool silent) {
	// setting visible triggers movie load
	if (!_currentMovie && !silent)
		ensureMovieIsLoaded();

	// If a modal window is not visible, release the locks it holds.
	if (!visible && _isModal)
		setModal(false);

	_isHiddenMinimized = false;
	if (visible && _window->isMinimized()) {
		_window->toggleMinimize();
		_wasMinimized = false;
	}
	_window->setVisible(visible);

	if (visible)
		_wm->setActiveWindow(getId());
}

bool Window::isShown() const {
	return _isHiddenMinimized || _window->isVisible();
}

bool Window::isMinimized() const {
	return _isHiddenMinimized || _window->isMinimized();
}

void Window::setMinimized(bool minimized) {
	if (_isStage)
		return;

	if (g_director->getPlatform() == Common::kPlatformWindows && _window->getBorderOffsets().titleTop >= 0) {
		if (minimized && !_window->isVisible())
			setVisible(true);
		if (_window->isMinimized() != minimized) {
			_window->toggleMinimize();
			sendSizeEvents();
		}

		return;
	}

	// shortcut: without a title bar there is nothing to click, only a script can bring the window back
	if (minimized)
		setVisible(false);
	else if (_isHiddenMinimized)
		setVisible(true);
	_isHiddenMinimized = minimized;
}

void Window::setMaximized(bool maximized) {
	if (_isStage)
		return;
	setVisible(true);
	if (_window->isZoomed() != maximized)
		_window->toggleZoom();
}

void Window::ensureMovieIsLoaded() {
	if (!_currentMovie) {
		if (_fileName.empty()) {
			Common::String movieName = getName();
			setNextMovie(movieName);
		}
	} else if (_nextMovie.movie.empty()) { // The movie is loaded and no next movie to load
		return;
	}

	if (_nextMovie.movie.empty()) {
		warning("Window::ensureMovieIsLoaded(): No movie to load");
		return;
	}

	if (_currentMovie) {
		if (!_lingoState->callstack.empty())
			freezeLingoState();
		_currentMovie->getScore()->stopPlay();
	}

	loadNextMovie();

	if (_currentMovie->getScore()->_playState == kPlayNotStarted)
		step(); // we will load it here and move to kPlayLoaded state
}

bool Window::setNextMovie(Common::String &movieFilenameRaw) {
	_fileName = findMoviePath(movieFilenameRaw);

	bool fileExists = false;
	Common::File file;
	if (!_fileName.empty() && file.open(_fileName)) {
		fileExists = true;
		file.close();
	}

	debug(1, "Window::setNextMovie: '%s' -> '%s' -> '%s'", movieFilenameRaw.c_str(), convertPath(movieFilenameRaw).c_str(), _fileName.toString(Common::Path::kNativeSeparator).c_str());

	if (!fileExists) {
		warning("Movie '%s' does not exist", movieFilenameRaw.c_str());
		_fileName.clear();
		return false;
	}

	_nextMovie.movie = _fileName.toString(g_director->_dirSeparator);

	return true;
}

// shortcut: only the types -1 and 5 were compared, in D4 and D5
int Window::getWindowsBorderType() const {
	if (!_options.empty()) {
		if (getOption("visible")) {
			// shortcut: a resizable window without buttons has the thinner frame too
			if (!getOption("closebox"))
				return Graphics::kWindowBorderWindowsFixedNoClose;

			return getOption("resizable") ? Graphics::kWindowBorderWindowsSizeable : Graphics::kWindowBorderWindowsFixed;
		}

		if (getOption("resizable"))
			return Graphics::kWindowBorderWindowsNoTitle;

		return _options.getValOrDefault("border").asString() == "line" ? (int)Graphics::kWindowBorderWindowsLine : 3;
	}

	const bool isOld = g_director->getVersion() < 600;
	if (_windowType == -1 && !_window->isTitleVisible())
		return isOld ? Graphics::kWindowBorderWindowsLine : Graphics::kWindowBorderWindowsNoTitle;

	switch (_windowType) {
	case 1:
		return Graphics::kWindowBorderWindowsNoTitle;
	case 2:
	case 3:
		return Graphics::kWindowBorderWindowsLine;
	case 4:
	case 12:
	case 16:
		return Graphics::kWindowBorderWindowsFixed;
	case 5:
		return isOld ? Graphics::kWindowBorderWindowsLine : Graphics::kWindowBorderWindowsFixedNoClose;
	default:
		return Graphics::kWindowBorderWindowsSizeable;
	}
}

void Window::updateBorderType() {
	if (!_options.empty())
		_window->setTitleVisible(getOption("visible"));

	if (_isStage) {
		_window->setBorderType(3);
	} else if (g_director->getPlatform() == Common::kPlatformWindows) {
		_window->setBorderType(getWindowsBorderType());
	} else if (!_window->isTitleVisible()) {
		_window->setBorderType(2);
	} else {
		int type = MAX(0, MIN(_windowType, 16));

		// The types 4 and 12 look the same but have no size box
		if ((type == 0 || type == 8) && (g_director->_wmMode & Graphics::kWMModeMacOS9) && !hasSizeBox())
			type += 4;
		_window->setBorderType(type);
	}

	_window->setSizingFrame(isResizable());

	// Director 4 for Mac does not draw the size box, but its place works
	const bool isMac4 = g_director->getPlatform() == Common::kPlatformMacintosh && g_director->getVersion() < 500;
	_window->setSizeBox(hasSizeBox() || (isMac4 && isResizable()) ? kSizeBoxSize : 0);
	_window->setResizeDistance(isMacDirector7() ? 3 : -1);
	_window->setZoomable(!_isStage && (_window->isTitleVisible() || g_director->getPlatform() == Common::kPlatformWindows) && (_windowType == 8 || _windowType == 12 || getOption("maximizebox")));
	_window->setMinimizable(!_isStage && ((g_director->getVersion() >= 700 && (_windowType == 8 || _windowType == 12)) || getOption("minimizebox")));
}

void Window::loadNewSharedCast(Cast *previousSharedCast) {
	if (g_director->getVersion() >= 500)
		return;

	Common::Path previousSharedCastPath;
	Common::Path newSharedCastPath = getSharedCastPath();
	if (previousSharedCast && previousSharedCast->getArchive()) {
		previousSharedCastPath = previousSharedCast->getArchive()->getPathName();
	}

	// Check if previous and new sharedCasts are the same
	if (!previousSharedCastPath.empty() && previousSharedCastPath == newSharedCastPath) {
		// Clear those previous widget pointers
		previousSharedCast->releaseCastMemberWidget();
		_currentMovie->_sharedCast = previousSharedCast;
		previousSharedCast->setMovie(_currentMovie);

		debugC(1, kDebugLoading, "Skipping loading already loaded shared cast, path: %s", previousSharedCastPath.toString(Common::Path::kNativeSeparator).c_str());
		return;
	}

	// Clean up the previous sharedCast
	if (previousSharedCast) {
		debug(0, "@@   Clearing shared cast '%s'", previousSharedCastPath.toString().c_str());

		g_director->_allSeenResFiles.erase(previousSharedCastPath);
		g_director->_allOpenResFiles.remove(previousSharedCastPath);
		delete previousSharedCast;
	} else {
		debug(0, "@@   No previous shared cast");
	}

	// Load the new sharedCast
	if (!newSharedCastPath.empty()) {
		_currentMovie->loadSharedCastsFrom(newSharedCastPath);
	}
}

bool Window::loadNextMovie() {
	getSoundManager()->changingMovie(this);
	_newMovieStarted = true;
	_newMovieFirstDraw = true;
	_currentPath = Common::firstPathComponents(_nextMovie.movie, g_director->_dirSeparator);

	Common::Path archivePath = Common::Path(_currentPath, g_director->_dirSeparator);
	archivePath.appendInPlace(Common::lastPathComponent(_nextMovie.movie, g_director->_dirSeparator));

	// The next slide of an overview may have the same movie, it is not loaded again
	if (_overviewIsStarting && _currentMovie && archivePath == _currentMovie->getArchive()->getPathName()) {
		debug(0, "Window::loadNextMovie: next movie '%s' is the same as current movie, skipping load", archivePath.toString(Common::Path::kNativeSeparator).c_str());

		// Jump to the correct frame
		_currentMovie->getScore()->_playState = kPlayStarted;
		_nextMovie.movie.clear();
		if (!_nextMovie.frameS.empty()) {
			_currentMovie->getScore()->setStartToLabel(_nextMovie.frameS);
			_nextMovie.frameS.clear();
		}

		if (_nextMovie.frameI != -1) {
			_currentMovie->getScore()->setCurrentFrame(_nextMovie.frameI);
			_nextMovie.frameI = -1;
		}
		return true;
	}

	Cast *previousSharedCast = nullptr;
	if (_currentMovie) {
		previousSharedCast = _currentMovie->getSharedCast();
		_currentMovie->_sharedCast = nullptr;
		if (previousSharedCast) {
			previousSharedCast->setMovie(nullptr);
		}
	}

	MovieSettings settings;
	settings._lastTimerReset = g_director->getMacTicks();
	if (_currentMovie) {
		settings = *_currentMovie;
		debug(0, "@@@@   Unloading movie '%s' in '%s'", utf8ToPrintable(_currentMovie->getMacName()).c_str(), _currentPath.c_str());

		delete _currentMovie;
		_currentMovie = nullptr;
	}

	Common::SharedPtr<Archive> mov = g_director->openArchive(archivePath);

	_nextMovie.movie.clear(); // Clearing it, so we will not attempt to load again

	if (!mov)
		return false;

	probeResources(mov.get());

	// Artificial delay for games that expect slow media, e.g. Spaceship Warlock
	if (g_director->_loadSlowdownFactor && !debugChannelSet(-1, kDebugFast)) {
		// Check that we're not cooling down from skipping a delay.
		if (g_system->getMillis() > g_director->_loadSlowdownCooldownTime) {
			uint32 delay = mov->getFileSize() * 1000 / g_director->_loadSlowdownFactor;
			debugC(5, kDebugLoading, "Slowing load of next movie by %d ms", delay);
			while (delay != 0) {
				uint32 dec = MIN((uint32)10, delay);
				// Skip delay if mouse is clicked
				if (g_director->processSysEvents(true, true)) {
					g_director->loadSlowdownCooloff();
					break;
				}
				g_director->_wm->replaceCursor(Graphics::kMacCursorWatch);
				g_director->draw();
				g_system->delayMillis(dec);
				delay -= dec;
			}
		}
		// If this movie switch is within the cooldown time,
		// don't add a delay. This is to allow for rapid navigation.
		// User input events will call loadSlowdownCooloff() and
		// extend the cooldown time.
	}

	_currentMovie = new Movie(this);
	static_cast<MovieSettings &>(*_currentMovie) = settings;
	_currentMovie->setArchive(mov);

	debug(0, "\n@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@");
	debug(0, "@@@@   Switching to movie '%s' in '%s'", utf8ToPrintable(_currentMovie->getMacName()).c_str(), _currentPath.c_str());
	debug(0, "@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@\n");

	if (g_director->getVersion() < 500)
		loadNewSharedCast(previousSharedCast);

	return true;
}

// How long to sleep until the next step, so that no frame is late
uint32 Window::getIdleTime() const {
	const uint32 now = g_system->getMillis();
	int32 idle = 10;

	Common::Array<Movie *> movies;
	movies.push_back(_currentMovie);
	for (auto &clip : _overviewClips)
		movies.push_back(clip->movie);

	for (auto &movie : movies) {
		const int32 left = movie && movie->getScore() ? (int32)(movie->getScore()->_nextFrameTime - now) : 0;
		if (left > 0)
			idle = MIN(idle, left);
	}

	for (auto &chart : _overviewCharts) {
		const int32 left = chart->nextTime - now;
		if (left > 0)
			idle = MIN(idle, left);
	}

	return idle;
}

bool Window::step() {
	// An overview goes on when its movie has ended or its time is over, until then the last image stays
	if (!_overviews.empty() && _currentMovie && _nextMovie.movie.empty() && !_vm->shouldQuit() &&
			!_overviewIsStarting && (_overviewMovieIsOver || _currentMovie->getScore()->_playState == kPlayStarted)) {
		if (isOverviewColumnOver()) {
			_currentMovie->getScore()->_playState = kPlayStopped;
			playOverviewColumn();
		} else if (_overviewMovieIsOver) {
			stepOverviewClips();
			stepOverviewCharts();
			return true;
		}
	}

	// finish last movie
	if (_currentMovie && _currentMovie->getScore()->_playState == kPlayStopped) {
		// attempt to thaw the lingo play state, if required
		// For movie switches, we want to run it in the context of the new movie.
		if (_nextMovie.movie.empty() && getLingoPlayState())
			requeueLingoPlayState();
		debugC(5, kDebugEvents, "\n@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@");
		debugC(5, kDebugEvents, "@@@@   Finishing movie '%s' in '%s'", utf8ToPrintable(_currentMovie->getMacName()).c_str(), _currentPath.c_str());
		debugC(5, kDebugEvents, "@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@\n");

		_currentMovie->getScore()->stopPlay();
		debugC(1, kDebugEvents, "Finished playback of movie '%s'", utf8ToPrintable(_currentMovie->getMacName()).c_str());

		if (_vm->getGameGID() == GID_TESTALL) {
			_nextMovie = getNextMovieFromQueue();
		}
	}

	if (debugChannelSet(-1, kDebugFewFramesOnly) && g_director->_framesRan > kFewFamesMaxCounter)
		return false;

	// prepare next movie
	if (!_nextMovie.movie.empty()) {
		if (!loadNextMovie())
			return (_vm->getGameGID() == GID_TESTALL);

		g_lingo->resetLingo();
		g_director->_lastPalette = CastMemberID();
	}

	// play current movie
	if (_currentMovie) {
		const bool isStarting = _overviewIsStarting && _currentMovie->getScore()->_playState != kPlayNotStarted;
		if (isStarting)
			startOverviewClips();

		switch (_currentMovie->getScore()->_playState) {
		case kPlayNotStarted:
			{
				debug(0, "\n@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@");
				debug(0, "@@@@   Loading movie '%s' in '%s'", utf8ToPrintable(_currentMovie->getMacName()).c_str(), _currentPath.c_str());
				debug(0, "@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@\n");

				bool goodMovie = _currentMovie->loadArchive();
				if (goodMovie)
					takeOptions(_currentMovie);
				// If we've just started, switch to the default palette
				if (g_director->_firstMovie)
					g_director->setPalette(_currentMovie->getCast()->_defaultPalette);

				// If we came in a loop, then skip as requested
				if (!_nextMovie.frameS.empty()) {
					_currentMovie->getScore()->setStartToLabel(_nextMovie.frameS);
					_nextMovie.frameS.clear();
				}

				if (_nextMovie.frameI != -1) {
					_currentMovie->getScore()->setCurrentFrame(_nextMovie.frameI);
					_nextMovie.frameI = -1;
				}

				if (debugChannelSet(-1, kDebugPauseOnLoad) ||
						(g_director->_firstMovie && debugChannelSet(-1, kDebugPaused))) {
					_currentMovie->getScore()->_playState = kPlayPausedAfterLoading;
					debug(0, "Window::step(): Putting score in paused state as requested");
					g_system->displayMessageOnOSD(Common::U32String("Paused"));

					g_director->_firstMovie = false;
					return true;
				}
				g_director->_firstMovie = false;

				if (!goodMovie)
					return false;

				_currentMovie->getScore()->_playState = kPlayLoaded;

				return true;
			}

		case kPlayLoaded:
			if (!debugChannelSet(-1, kDebugCompileOnly)) {
				debugC(1, kDebugEvents, "Starting playback of movie '%s'", _currentMovie->getMacName().c_str());

				if (_vm->getVersion() >= 600) {
					// We need to call this before behavior scripts are instantiated
					// or cast loaded
					_currentMovie->getScore()->_disableGoPlayUpdateStage = true;
					for (auto &it : _currentMovie->getScore()->_channels)
						it->updateDrawnBbox();
					if (_vm->getVersion() >= 800)
						LingoTimeout::sendEvent("prepareMovie");

					_currentMovie->processEvent(kEventPrepareMovie);
					_currentMovie->getScore()->_disableGoPlayUpdateStage = false;
				}

				_currentMovie->getScore()->startPlay();
				if (_startFrame != -1) {
					_currentMovie->getScore()->setCurrentFrame(_startFrame);
					_startFrame = -1;
				}
				g_debugger->movieHook();
			} else {
				return false;
			}
			// fall through
		case kPlayStarted:
			debugC(5, kDebugEvents, "\n@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@");
			debugC(5, kDebugEvents, "@@@@   Stepping movie '%s' in '%s'", utf8ToPrintable(_currentMovie->getMacName()).c_str(), _currentPath.c_str());
			debugC(5, kDebugEvents, "@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@\n");
			_currentMovie->getScore()->step();

			if (isStarting) {		// Times count from the end of the transition
				_overviewIsStarting = false;
				_overviewStartTime = g_system->getMillis();
			}

			stepOverviewClips();
			stepOverviewCharts();
			return true;
		case kPlayPausedAfterLoading:
		case kPlayPaused:
			return true;
		default:
			return false;
		}
	}

	return false;
}

Common::Path Window::getSharedCastPath() {
	Common::Array<Common::String> namesToTry;
	if (_vm->getVersion() < 400) {
		if (!_sharedCastFilenameHint.empty()) {
			namesToTry.push_back(_sharedCastFilenameHint);
		} else if (g_director->getPlatform() == Common::kPlatformWindows) {
			namesToTry.push_back("SHARDCST.MMM");
		} else if (_vm->getVersion() < 100) {
			namesToTry.push_back("Global Cast");
		} else {
			namesToTry.push_back("Shared Cast");
		}
	} else if (_vm->getVersion() < 500) {
		namesToTry.push_back("Shared.dir");
		if (!_sharedCastFilenameHint.empty()) {
			namesToTry.push_back(_sharedCastFilenameHint);
		}
	}

	Common::Path result;
	for (uint i = 0; i < namesToTry.size(); i++) {
		debugC(2, kDebugPaths, "getSharedCastPath(): trying '%s'", namesToTry[i].c_str());
		result = findMoviePath(namesToTry[i], true, true, _currentPath);
		if (!result.empty()) {
			debugC(2, kDebugPaths, "getSharedCastPath(): found '%s'", result.toString().c_str());
			return result;
		}
	}

	return result;
}

void Window::freezeLingoState() {
	if (g_director->_lingoProfiler)
		g_director->_lingoProfiler->onFreeze();
	_frozenLingoStates.push_back(_lingoState);
	_lingoState = new LingoState;
	debugC(3, kDebugLingoExec, "Freezing Lingo state, depth %d", _frozenLingoStates.size());
}

void Window::thawLingoState() {
	if (_frozenLingoStates.empty()) {
		warning("Tried to thaw when there's no frozen state, ignoring");
		return;
	}
	if (!_lingoState->callstack.empty()) {
		warning("Can't thaw a Lingo state in mid-execution, ignoring");
		return;
	}
	if (g_director->_lingoProfiler)
		g_director->_lingoProfiler->onThaw();
	delete _lingoState;
	debugC(3, kDebugLingoExec, "Thawing Lingo state, depth %d", _frozenLingoStates.size());
	_lingoState = _frozenLingoStates.back();
	_frozenLingoStates.pop_back();
}

// When "play frame x" or "play frame movie" is called, something special happens.
// The current Lingo state is frozen, in a different buffer to the normal frozen states.
// That state is resumed if the Score play head reaches the end of the movie, or "play done"
// is called. At that point, the current Lingo execution state is obliterated, and the
// play state is introduced as the very first frozen state to process.

void Window::freezeLingoPlayState() {
	if (_lingoPlayState) {
		warning("FIXME: Just clobbered the play state");
		delete _lingoPlayState;
	}
	_lingoPlayState = _lingoState;
	_lingoState = new LingoState;
	debugC(3, kDebugLingoExec, "Freezing Lingo play state");
}

bool Window::requeueLingoPlayState() {
	if (!_lingoPlayState) {
		warning("Tried to requeue when there's no frozen play state, ignoring");
		return false;
	}
	_frozenLingoStates.insert_at(0, _lingoPlayState);
	_lingoPlayState = nullptr;
	return true;
}


void Window::moveLingoState(Window *target) {
	if (target == this)
		return;
	if (!target->_lingoState->callstack.empty())
		target->freezeLingoState();
	delete target->_lingoState;
	target->_lingoState = _lingoState;
	_lingoState = new LingoState();
}


// Check how many times enterFrame/stepMovie have been called recursively.
// When Lingo encounters a go() call, it freezes the execution state and starts
// processing the next frame. In the case of enterFrame/stepMovie, it is possible
// to keep recursing without reaching a point where the frozen contexts are finished.
// D4 and higher will only process recursive handlers to a depth of 2.
// e.g. in a movie:
// - frame 1 has an enterFrame handler that calls go(2)
// - frame 2 has an enterFrame handler that calls go(3)
// - frame 3 has an enterFrame handler that calls go(4)
// The third enterFrame handler will be eaten and not called.
// We can count the number of frozen states which started from enterFrame/stepMovie.
uint32 Window::frozenLingoRecursionCount() {
	uint32 count = 0;

	bool stepFrameCanRecurse = _vm->getVersion() < 500;

	for (int i = (int)_frozenLingoStates.size() - 1; i >= 0; i--) {
		LingoState *state = _frozenLingoStates[i];
		if (state->callstack.empty())
			continue;
		CFrame *frame = state->callstack.front();
		if (frame->sp.name->equalsIgnoreCase("enterFrame") ||
				frame->sp.name->equalsIgnoreCase("stepMovie") ||
				(!stepFrameCanRecurse && frame->sp.name->equalsIgnoreCase("stepFrame"))) {
			count++;
		} else {
			break;
		}
	}

	return count;
}

Common::String Window::formatWindowInfo() {
	Common::Rect dims = _window->getDimensions();
	Common::Rect innerDims = _window->getInnerDimensions();
	return Common::String::format(
			"name: \"%s\", movie: \"%s\", currentPath: \"%s\", dims: (%d,%d) %dx%d, innerDims: (%d, %d) %dx%d, visible: %d\n  %s",
			_name.c_str(), _currentMovie->getMacName().c_str(), _currentPath.c_str(),
			dims.left, dims.top, dims.width(), dims.height(),
			innerDims.left, innerDims.top, innerDims.width(), innerDims.height(),
			_window->isVisible(), _currentMovie->formatMovieInfo().c_str()
	);
}

} // End of namespace Director
