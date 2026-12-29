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

#ifndef DIRECTOR_STAGE_H
#define DIRECTOR_STAGE_H

#include "graphics/macgui/macwindow.h"

#include "director/lingo/lingo-object.h"

namespace Common {
class Error;
}

namespace Graphics {
class ManagedSurface;
class MacWindow;
class MacWindowManager;
}

namespace Director {

class Channel;
class ColorObject;
class MacArchive;
class Overview;
struct OverviewChart;
struct AcceleratorOptions;
struct OverviewClip;
struct OverviewIcon;
class Window;
struct MacShape;
struct LingoState;

/** DISSOLVE of a later VideoWorks player */
struct DissolveVW {
	bool isRandom = false;	///< Pixel by pixel, otherwise with patterns
	int rate = 1;			///< The delay after each pixel, or how many patterns come before the end
	int amount = 100;		///< Percentage of the pixels which come one by one
};

// Which transition Xtra a cast member uses and the data it keeps there
struct TransitionXtra {
	Common::String symbol;	///< Empty for the transitions of Director
	Common::Array<byte> data;
};

struct TransParams {
	TransitionType type;
	uint frame;
	uint duration;
	uint chunkSize;
	uint area;

	int steps;
	int stepDuration;
	int stepTicks = -1;		// VideoWorks: from one step to the next, in place of the duration
	int blinds = 12;

	int xStepSize;
	int yStepSize;

	int xpos, ypos;

	int stripSize;

	const byte *sourcePal;
	uint16 sourcePalLength;
	const byte *targetPal;
	uint16 targetPalLength;
	byte tempPal[768];

	TransitionXtra xtra;

	TransParams() : tempPal() {
		type = kTransNone;
		frame = 0;
		duration = 250;
		chunkSize = 1;
		area = 0;
		steps = 0;
		stepDuration = 0;
		stripSize = 0;

		xStepSize = yStepSize = 0;
		xpos = ypos = 0;

		sourcePal = nullptr;
		sourcePalLength = 0;
		targetPal = nullptr;
		targetPalLength = 0;
	}

	TransParams(uint16 d, uint16 a, uint16 c, TransitionType t) :
			duration(d), area(a), chunkSize(c), type(t), tempPal() {
		frame = 0;
		steps = 0;
		stepDuration = 0;
		stripSize = 0;

		xStepSize = yStepSize = 0;
		xpos = ypos = 0;

		sourcePal = nullptr;
		sourcePalLength = 0;
		targetPal = nullptr;
		targetPalLength = 0;
	}
};

class Window : public Object<Window> {
public:
	Window(int id, bool scrollable, bool resizable, bool editable, Graphics::MacWindowManager *wm, DirectorEngine *vm, bool isStage);
	~Window();

	bool render(bool forceRedraw = false, Graphics::ManagedSurface *blitTo = nullptr, CastMember *onlyMember = nullptr);
	void drawMember(CastMember *member);
	bool canDrawMember(CastMember *member);
	void redrawMember(CastMember *member);
	void drawChangedMembers();
	Common::Array<Channel *> getStageChannels() const;
	void drawStage(Graphics::ManagedSurface *blitTo, const Common::Rect &rect);
	void renderChannel(Channel *channel, const Common::Rect &rect, Graphics::ManagedSurface *blitTo = nullptr, bool invert = false, bool erase = false);
	void invertChannel(Channel *channel, const Common::Rect &destRect);

	bool needsAppliedColor(DirectorPlotData *pd);
	void setStageColor(uint32 stageColor, bool forceReset = false);
	uint32 getStageColor() { return _stageColor; }
	void setBgColor(const ColorObject &color);

	void reset();

	// transitions.cpp
	void exitTransition(TransParams &t, Graphics::ManagedSurface *nextFrame, Common::Rect clipRect);
	void stepTransition(TransParams &t, int step);
	void playTransition(uint frame, RenderMode mode, uint16 transDuration, uint8 transArea, uint8 transChunkSize, TransitionType transType, CastMemberID paletteId, int stepTicks = -1, int blinds = 12, const TransitionXtra *xtra = nullptr);
	bool playDissolvesVW(RenderMode mode);
	void dissolveVW(const DissolveVW &dissolve, const Common::Rect &r, const Graphics::ManagedSurface &nextFrame);
	void initTransParams(TransParams &t, Common::Rect &clipRect);
	void dissolveTrans(TransParams &t, Common::Rect &clipRect, Graphics::ManagedSurface *tmpSurface);
	void dissolvePatternsTrans(TransParams &t, Common::Rect &clipRect, Graphics::ManagedSurface *tmpSurface);
	void transMultiPass(TransParams &t, Common::Rect &clipRect, Graphics::ManagedSurface *tmpSurface);
	void transXtra(TransParams &t, const Common::Rect &clipRect, const Graphics::ManagedSurface &currentFrame, Graphics::ManagedSurface *nextFrame);
	void transZoom(TransParams &t, Common::Rect &clipRect, Graphics::ManagedSurface *currentFrame, Graphics::ManagedSurface *nextFrame);

	// window.cpp
	Common::Point getMousePos();
	Common::Point toMoviePos(const Common::Point &pos) const;

	DirectorEngine *getVM() const { return _vm; }
	Graphics::MacWindow *getMacWindow() const { return _window; }
	Movie *getCurrentMovie() const { return _currentMovie; }
	int getIdleHandlerPeriod() const;
	void setIdleHandlerPeriod(int period);
	bool isIdleDue();	// Starts the next period if it is
	// Temporarily retarget the current movie when stepping an embedded movie
	// so getCurrentMovie()-based context (go, globals, events) points at it.
	void setCurrentMovie(Movie *movie) { _currentMovie = movie; }
	Common::String getCurrentPath() const { return _currentPath; }
	// Sound channels are shared by the Stage and every MIAW (Director in a Nutshell),
	// so route every window through the Stage's manager.
	DirectorSound *getSoundManager() const {
		Window *stage = g_director->getStage();
		if (stage && stage != this)
			return stage->getSoundManager();
		return _soundManager;
	}

	void setVisible(bool visible, bool silent = false);
	bool setNextMovie(Common::String &movieFilenameRaw);

	void ensureMovieIsLoaded();

	void setWindowType(int type);
	int getWindowType() const { return _windowType; }
	void setTitleVisible(bool titleVisible);
	Graphics::ManagedSurface *getSurface();
	void addDirtyRect(const Common::Rect &r);
	void resizeInner(int w, int h);
	int getId();
	void setDirty(bool dirty);
	void disableBorder();
	void center(bool toCenter = true);
	Common::Point getAbsolutePos();
	void setTitle(const Common::String &title);
	void move(int x, int y);
	void moveInner(const Common::Point &pos);

	Datum getStageRect();
	void setStageRect(Datum datum);
	Common::Rect getDrawRect() const;
	void setDrawRect(const Common::Rect &rect);
	void setModal(bool modal);
	void setMinimized(bool minimized);
	bool isMinimized() const;
	void setMaximized(bool maximized);
	bool isShown() const;	// Also when it is minimized
	bool getModal() { return _isModal; };
	void setFileName(Common::String filename);
	Common::String getFileName() { return _fileName.toString(g_director->_dirSeparator); }

	void updateBorderType();
	void reopenWithNewBorder();
	int getWindowsBorderType() const;
	Common::HashMap<Common::String, bool, Common::IgnoreCase_Hash, Common::IgnoreCase_EqualTo> _changedOptions;
	bool _hasMovieOptions = false;	// A movie has already set them
	bool _takesOptions = true;	// The next movie sets them
	Common::String _title;	// Also when the window does not show it
	DatumHash _options;	// D10+, the titlebarOptions, appearanceOptions and others by name
	void initOptions();
	void takeOptions(Movie *movie);
	void setOption(const Common::String &name, const Datum &value);
	bool getOption(const char *name) const { return _options.getValOrDefault(name).asInt() != 0; }

	bool step();
	uint32 getIdleTime() const;
	bool loadNextMovie();
	void loadNewSharedCast(Cast *previousSharedCast);

	Common::Path getSharedCastPath();

	LingoState *getLingoState() { return _lingoState; };
	LingoState *getLingoPlayState() { return _lingoPlayState; };
	uint32 frozenLingoStateCount() { return _frozenLingoStates.size(); };
	uint32 frozenLingoRecursionCount();
	void freezeLingoState();
	void thawLingoState();
	void freezeLingoPlayState();
	bool requeueLingoPlayState();
	LingoState *getLastFrozenLingoState() { return _frozenLingoStates.empty() ? nullptr : _frozenLingoStates[_frozenLingoStates.size() - 1]; }
	void moveLingoState(Window *target);

	// Swap the window's Lingo state (current + frozen stack) with an external
	// one, so an embedded movie runs isolated and its go()/freeze does not
	// block the host's scripts.
	void swapLingoState(LingoState *&state, Common::Array<LingoState *> &frozen) {
		SWAP(_lingoState, state);
		SWAP(_frozenLingoStates, frozen);
	}

	Common::String formatWindowInfo();

	static void inkBlitFrom(Channel *channel, Common::Rect destRect, Graphics::ManagedSurface *blitTo = nullptr);

	// events.cpp
	bool processSysEvent(Common::Event &event);
	bool processWMEvent(Graphics::WindowClick click, Common::Event &event);
	void sendWindowEvent(LEvent event);
	void sendSizeEvents();
	void show();	// by Lingo
	void hide();
	void activateNext();
	void sendFirstActivation();
	void moveToBack();

	// tests.cpp
	Common::HashMap<Common::String, Movie *> *scanMovies(const Common::Path &folder);
	void testFontScaling();
	void testFonts();
	void enqueueAllMovies();
	MovieReference getNextMovieFromQueue();
	void runTests();

	// resource.cpp
	Common::Error loadInitialMovie();
	void probeResources(Archive *archive);
	void loadINIStream();
	void loadXtrasFromPath();
	void loadStartMovieXLibs();
	void loadBuiltInXLibs();

	// overview.cpp
	bool startOverview(const Common::Path &path);
	bool playOverviewColumn();
	bool endOverviewMovie(Movie *movie);
	bool hasOverviewSound(Movie *movie) const;
	bool isOverviewColumnOver() const;
	void skipOverviewColumn() { _overviewIsSkipped = true; }
	void playAccelerator(const Common::Path &path, const AcceleratorOptions &options);
	void startOverviewClips();
	void stepOverviewClips();
	void clearOverviewClips();
	bool loadOverviewChart(const OverviewIcon &icon, bool isFirst);
	void stepOverviewCharts();
	bool isPlayingOverview() const { return !_overviews.empty(); }
	const Common::Array<Overview *> &getOverviews() const { return _overviews; }
	bool isOverviewChartWaiting() const;
	void drawOverviewLayers(Graphics::ManagedSurface *blitTo);
	void drawFieldFramesVW(Graphics::ManagedSurface *blitTo);
	bool loadOverviewDocument(const OverviewIcon &icon, const Common::Path &path);

	// lingo/lingo-object.cpp
	Common::String asString() override;
	bool hasProp(const Common::String &propName) override;
	Datum getProp(const Common::String &propName) override;
	void setProp(const Common::String &propName, const Datum &value, bool force = false) override;
	bool hasField(int field) override;
	Datum getField(int field) override;
	void setField(int field, const Datum &value) override;

	Common::Path _fileName;

public:
	Graphics::MacWindow *_window;
	Graphics::MacWindowManager *_wm;

	TransParams *_puppetTransition;
	Common::HashMap<int, DissolveVW> _dissolvesVW;	///< By channel, 0 is the whole Stage

	MovieReference _nextMovie;
	Common::List<MovieReference> _movieStack;
	Common::String _startMovieVW;		// VideoWorks returns to it if no movie was called
	Common::Array<Overview *> _overviews;	// The last one is playing, nested in those before
	bool _newMovieStarted;
	int _idleHandlerPeriod = -1;	// In ticks, -1 if no script has set it
	uint32 _idleHandlerNextTime = 0;
	bool _newMovieFirstDraw;
	bool _skipFrameAdvance;
	bool _resetScreen;
	bool _playbackPaused;
	bool _isPlayingAccelerator = false;
	bool _acceleratorTakesKeys = false;		// Until Command-period
	Datum _timeoutList;		// Of all movies which play in the window

private:
	uint32 _stageColor;
	bool _isStageColorRGB = false;
	bool _isStageColorChanged = false;	// Shown with the next drawing
	byte _stageColorRGB[3] = {};	// As it was given to Lingo

	DirectorEngine *_vm;
	DirectorSound *_soundManager;
	LingoState *_lingoState;
	Common::Array<LingoState *> _frozenLingoStates;
	LingoState *_lingoPlayState;
	bool _isStage;
	bool _isHiddenMinimized = false;	// Minimized without a bar
	bool _wasMinimized = false;	// At the last events about its size
	bool _wasOpened = false;
	bool _isActivationIgnored = false;
	bool _isActiveBehind = false;	// Moved to the back while it was active
	Movie *_currentMovie;
	Common::String _currentPath;
	Common::StringArray _movieQueue;
	int _overviewRepeats = 0;
	bool _overviewMovieIsOver = false;
	bool _overviewUsesTimer = false;		// The movie on the stage
	bool _overviewIsStarting = false;
	bool _overviewIsSkipped = false;		// By a click nothing else uses
	Common::Array<OverviewClip *> _overviewClips;
	Graphics::ManagedSurface *_overviewDocument = nullptr;	// Below all sprites
	Common::Point _overviewDocumentPos;
	Common::Array<OverviewChart *> _overviewCharts;
	Common::Rect _overviewTransitionRect;	// For a new line of a chart
	bool _overviewHasSound = false;		// Only this movie has sound, or none if it is nullptr
	Movie *_overviewSoundMovie = nullptr;
	Common::Point _overviewSound;			// Menu and number in it, if no movie before it has sound
	uint32 _overviewStartTime = 0;
	uint _overviewSeconds = 0;		// Set by a timer for all columns after it
	int16 _startFrame;

	int _windowType;
	bool _isModal;
	Common::Rect _drawRect;	// Where the movie is drawn in the window, empty for its natural place
	Graphics::ManagedSurface *_movieSurface;	// The unscaled movie, if it has a _drawRect
	Common::String _sharedCastFilenameHint;
	Common::String _soundsFilenameHint;

private:
	static void drawChannelBox(Director::Movie *currentMovie, Graphics::ManagedSurface *blitTo, int selectedChannel);
	void drawFrameCounter(Graphics::ManagedSurface *blitTo);
	bool hasSizeBox() const;
	bool isResizable() const;
	bool isMacDirector7() const;	// Some details of its windows are its own
	bool isWindowsDirector6() const;	// Every window which appears gets active, the event comes later
	bool isWindowsDirector7() const;	// And later: more events, at once
	void drawSizeBox();


};

} // End of namespace Director

#endif
