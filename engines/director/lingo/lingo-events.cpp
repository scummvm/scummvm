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
#include "director/debugger.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-builtins.h"
#include "director/lingo/lingo-code.h"
#include "director/lingo/lingo-object.h"
#include "director/cast.h"
#include "director/castmember/castmember.h"
#include "director/channel.h"
#include "director/frame.h"
#include "director/movie.h"
#include "director/score.h"
#include "director/sprite.h"
#include "director/castmember/movie.h"
#include "director/types.h"
#include "director/window.h"
#include "director/castmember/text.h"

namespace Director {

struct EventHandlerType {
	LEvent handler;
	const char *name;
} static const eventHandlerDescs[] = {
	{ kEventPrepareMovie,		"prepareMovie" },		//					D6
	{ kEventStartMovie,			"startMovie" },			//		D3
	{ kEventStepMovie,			"stepMovie" },			//		D3
	{ kEventStopMovie,			"stopMovie" },			//		D3

	{ kEventBeginSprite,		"beginSprite" },		//					D6
	{ kEventEndSprite,			"endSprite" },			//					D6

	{ kEventEnterFrame,			"enterFrame" },			//			D4
	{ kEventPrepareFrame,		"prepareFrame" },		//					D6
	{ kEventIdle,				"idle" },				//		D3
	{ kEventStepFrame,			"stepFrame"},			//				D5
	{ kEventExitFrame,			"exitFrame" },			//			D4

	{ kEventActivateWindow,		"activateWindow" },		//				D5
	{ kEventDeactivateWindow,	"deactivateWindow" },	//				D5
	{ kEventMoveWindow,			"moveWindow" },			//				D5
	{ kEventResizeWindow,		"resizeWindow" },		//				D5
	{ kEventOpenWindow,			"openWindow" },			//				D5
	{ kEventCloseWindow,		"closeWindow" },		//				D5
	{ kEventZoomWindow,			"zoomWindow" },			//				D5

	{ kEventKeyUp,				"keyUp" },				//			D4
	{ kEventKeyDown,			"keyDown" },			// D2 w		D4 (as when from D2)
	{ kEventMouseUp,			"mouseUp" },			// D2 w	D3
	{ kEventMouseDown,			"mouseDown" },			// D2 w	D3
	{ kEventRightMouseDown,		"rightMouseDown" },		//				D5
	{ kEventRightMouseUp,		"rightMouseUp" },		//				D5
	{ kEventMouseEnter,			"mouseEnter" },			//					D6, present in D5
	{ kEventMouseLeave,			"mouseLeave" },			//					D6, present in D5
	{ kEventMouseUpOutSide,		"mouseUpOutSide" },		// 					D6
	{ kEventMouseWithin,		"mouseWithin" },		//					D6, present in D5

	{ kEventTimeout,			"timeout" },			// D2 as when
	{ kEventCuePassed,			"cuePassed" },			//					D6

	{ kEventActivateApplication,	"activateApplication" },	//						D7
	{ kEventDeactivateApplication,	"deactivateApplication" },	//						D7

	{ kEventStartUp,			"startUp" },

	{ kEventGetBehaviorDescription,	"getBehaviorDescription" }, //			D6
	{ kEventGetPropertyDescriptionList,	"getPropertyDescriptionList" }, //	D6
	{ kEventRunPropertyDialog,	"runPropertyDialog" },	 //					D6

	{ kEventGeneric,			"scummvm_generic" },

	{ kEventNone, nullptr }
};

void Lingo::initEventHandlerTypes() {
	for (const EventHandlerType *t = &eventHandlerDescs[0]; t->handler != kEventNone; ++t) {
		_eventHandlerTypeIds[t->name] = t->handler;
		_eventHandlerTypes[t->handler] = t->name;
	}
	_eventHandlerTypes[kEventNone] = 0;
}

ScriptType Lingo::event2script(LEvent ev) {
	if (_vm->getVersion() < 400) {
		switch (ev) {
		//case kEventStartMovie: // We are precompiling it now
		//	return kMovieScript;
		case kEventExitFrame:
			return kScoreScript;
		default:
			return kNoneScript;
		}
	}

	return kNoneScript;
}

void Movie::setPrimaryEventHandler(LEvent event, const Common::String &code) {
	debugC(3, kDebugLingoExec, "setting primary event handler (%s)", _lingo->_eventHandlerTypes[event]);
	LingoArchive *mainArchive = getMainLingoArch();
	mainArchive->primaryEventHandlers[event] = code;
	mainArchive->replaceCode(code, kEventScript, event);
}

void Movie::flipButton(uint16 channelId) {
	Sprite *sprite = _score->_channels[channelId]->_sprite;
	// Since D7 push buttons are left out
	const bool isPush = g_director->getVersion() >= 700 && sprite->_cast && sprite->_cast->_type == kCastButton &&
		((TextCastMember *)sprite->_cast)->_buttonType == kTypeButton;
	if (sprite->isButton() && !isPush && _checkBoxAccess != 2)
		sprite->_cast->_hilite = _checkBoxAccess == 1 || !sprite->_cast->_hilite;
}

void Movie::resolveScriptEvent(LingoEvent &event) {
	// Resolve the script details of an event.
	// This must be done at execution time, as it relies on
	// e.g. the current frame, the current arrangement of sprites...
	uint16 spriteId = 0;
	if (event.mousePos != Common::Point(-1, -1)) {
		// Fetch the sprite underneath the mouse cursor.

		// D3 doesn't have both mouse up and down.
		// But we still want to know if the mouse is down for press effects.
		// Since we don't have mouse up and down before D3, then we use ActiveSprite
		if (g_director->getVersion() < 400)
			spriteId = _score->getActiveSpriteIDFromPos(event.mousePos);
		else
			spriteId = _score->getMouseSpriteIDFromPos(event.mousePos);

		debugC(3, kDebugEvents, "Movie::resolveScriptEvent(%s): id: %d sourceType: %s, handlerType: %s, pos: [%d, %d], spriteId: %d",
			leventType2str(event.event), event.eventId, scriptType2str(event.scriptType),
			eventHandlerSourceType2str(event.eventHandlerSourceType), event.mousePos.x, event.mousePos.y, spriteId);

		if (event.event == kEventMouseDown || event.event == kEventRightMouseDown) {
			_lastClickedSpriteId = spriteId; // the clickOn
		} else 	if (event.event == kEventMouseUp || event.event == kEventRightMouseUp) {
			// Do not override when clicked on Score. It needs a pressed sprite since D4, since D7 it stays that one
			if (spriteId && (_vm->getVersion() < 400 || (_vm->getVersion() < 700 && _currentMouseDownChannelId)))
				_lastClickedSpriteId = spriteId;
		}

	}
	// Very occasionally, we want to specify an event with a channel ID
	// rather than infer it from the position. Allow it to override.
	if (event.channelId == 0) {
		event.channelId = spriteId;
	}

	// If an earlier script jumped to a frame without this sprite, it gets no more frame events
	if (event.channelId && (event.event == kEventEnterFrame || event.event == kEventExitFrame)) {
		Channel *channel = _score->getChannelById(event.channelId);
		int nextFrame = _score->getNextFrame();
		if (nextFrame && (nextFrame < channel->_startFrame || nextFrame > channel->_endFrame))
			return;
	}

	// mouseDown/mouseUp events will have one of each of the source types queued.
	// run these steps at the very beginning (i.e. before the first source type).
	if (event.eventHandlerSourceType == kPrimaryHandler) {
		if ((event.event == kEventMouseDown) || (event.event == kEventRightMouseDown)) {
			if (!event.channelId && _isBeepOn) {
				g_lingo->func_beep(1);
			}

			if (event.channelId > 0) {
				Sprite *pressed = _score->_channels[event.channelId]->_sprite;
				if (pressed->shouldHilite() && !(pressed->_immediate && _vm->getVersion() < 600)) {
					_currentHiliteChannelId = event.channelId;
					g_director->_wm->_hilitingWidget = true;
					g_director->getCurrentWindow()->setDirty(true);
					_score->_channels[_currentHiliteChannelId]->setDirty();
				}

				if (_score->_channels[event.channelId]->_sprite->isButton())
					_mouseDownWasInButton = true;

				if (_score->_channels[event.channelId]->_sprite->_moveable) {
					_draggingSpriteOffset = _score->_channels[event.channelId]->getPosition() - event.mousePos;
					_currentDraggedChannel = _score->_channels[event.channelId];
					_lastDragPos = Common::Point(-1, -1);
				}

				// In the case of clicking the mouse, it is possible for a mouseDown action to
				// change the cast member underneath. on mouseUp should always load the cast
				// script for the original cast member, not the new one.
				_currentMouseDownChannelId = event.channelId;
				_currentMouseDownCastID = _score->_channels[event.channelId]->_sprite->_castId;
				_currentMouseDownSpriteScriptID = _score->_channels[event.channelId]->_sprite->_scriptId;
			} else {
				_currentHiliteChannelId = 0;
				_mouseDownWasInButton = false;
				_draggingSpriteOffset = Common::Point(0, 0);
				_currentDraggedChannel = nullptr;
				_currentMouseDownChannelId = 0;

				_currentMouseDownCastID = CastMemberID();
				_currentMouseDownSpriteScriptID = CastMemberID();
			}

		} else if ((event.event == kEventMouseUp) || (event.event == kEventRightMouseUp)) {
			const uint releasedId = _currentHiliteChannelId ? _currentHiliteChannelId : (_mouseDownWasInButton ? event.channelId : 0);
			if (releasedId) {
				g_director->getCurrentWindow()->setDirty(true);
				_score->_channels[releasedId]->setNeedsDraw();

				// The widget gets the event only after the script
				Graphics::MacWidget *widget = _score->_channels[releasedId]->_widget;
				if (_score->_channels[releasedId]->_sprite->isButton() && widget) {
					widget->setActive(false);
					widget->draw();
				}
			}
			g_director->_wm->_hilitingWidget = false;

			// Before D7, the release moves the sprite once more, even if a script has placed it elsewhere
			if (_currentDraggedChannel && _currentDraggedChannel->_sprite->_moveable && g_director->getVersion() < 700)
				dragSprite(event.mousePos);
			_currentDraggedChannel = nullptr;

			// If this is a button cast member, and the last mouse down event was in a button
			// (any button), flip this button's hilite flag.
			// Now you might think, "Wait, we don't flip this flag in the mouseDown event.
			// And why any button??? This doesn't make any sense."
			// No, it doesn't make sense, but it's what Director does.
			if (_mouseDownWasInButton && event.channelId)
				flipButton(event.channelId);
			if (_vm->getVersion() < 100 && event.channelId && _currentMouseDownCastID.member)
				_score->clickButtonVW(event.channelId);

			// Released on another sprite: that one gets the event, but only if a sprite was pressed
			if (_vm->getVersion() < 400 && _currentMouseDownChannelId) {
				const int invertStyle = getInvertStyleVW();
				if (invertStyle == 2 || (invertStyle == 1 && event.channelId != _currentMouseDownChannelId)) {
					_currentMouseDownCastID = CastMemberID();
					_currentMouseDownSpriteScriptID = CastMemberID();
				} else if (event.channelId != _currentMouseDownChannelId) {
					const Sprite *released = _score->_channels[event.channelId]->_sprite;
					_currentMouseDownCastID = released->_castId;
					_currentMouseDownSpriteScriptID = released->_scriptId;
				}

				_currentMouseDownChannelId = 0;
			}

			_currentHiliteChannelId = 0;
			_mouseDownWasInButton = false;

			// The script could wait, for example in an alert
			if (releasedId) {
				if (_score->_channels[releasedId]->_sprite->isButton())	// It may look different now
					_score->_channels[releasedId]->replaceWidget(CastMemberID(), true);
				_window->render();
			}

			g_director->loadSlowdownCooloff();
		}
	}

	// The mouseUp of an immediate button before Director 4 comes without the primary event
	if (_vm->getVersion() < 400 && event.event == kEventMouseUp && event.eventHandlerSourceType == kSpriteHandler && _mouseDownWasInButton && event.channelId) {
		_mouseDownWasInButton = false;
		flipButton(event.channelId);
		_score->_channels[event.channelId]->replaceWidget(CastMemberID(), true);
		_score->_channels[event.channelId]->setDirty();
	}

	// With outdated Lingo mouseUp goes no further than the sprite, since the
	// frame script would run its statements outside of handlers
	if (_vm->getVersion() >= 400 && _allowOutdatedLingo && (event.event == kEventMouseUp || event.event == kEventRightMouseUp)
			&& (event.eventHandlerSourceType == kFrameHandler || event.eventHandlerSourceType == kMovieHandler))
		return;

	switch (event.eventHandlerSourceType) {
	case kPrimaryHandler:
		// Run the primary event handler.
		// Note that this isn't a "real" cast member ID, it's just the enum
		// of the type of event, so it can be crammed into the script context
		// index. kEventScript is a script type reserved for the primary event
		// handlers (e.g. the mouseDownScript, the mouseUpScript), so there will
		// be no collision with script cast members like ScoreScripts.
		{
			CastMemberID scriptId(event.event, DEFAULT_CAST_LIB);
			if (getScriptContext(kEventScript, scriptId)) {
				event.event = kEventGeneric;
				event.scriptType = kEventScript;
				event.scriptId = scriptId;
			}
		}
		break;
	/* When the mouseDown or mouseUp occurs over a sprite, the message
	 * goes first to the sprite script, then to the script of the cast
	 * member, to the frame script and finally to the movie scripts.
	 *
	 * When the mouseDown or mouseUp doesn't occur over a sprite, the
	 * message goes to the frame script and then to the movie script.
	 *
	 * When more than one movie script [...]
	 * [D4 docs] */
	case kSpriteHandler:
		{
			if (!event.channelId)
				return;

			CastMemberID scriptId;
			// Before D4, mouseUp goes to the mouseDown sprite; from D4 on it goes
			// to the sprite under the mouse at release (see T_EVNT21 in D4-unit).
			if (((event.event == kEventMouseUp) || (event.event == kEventRightMouseUp)) && _vm->getVersion() < 400) {
				scriptId = _currentMouseDownSpriteScriptID;
			} else if (((event.event == kEventKeyDown) || (event.event == kEventKeyUp)) && _vm->getVersion() < 400) {
				scriptId = _currentKeyDownSpriteScriptID;
			} else {
				// clickOn must reflect the release sprite so drop-target scripts
				// can identify the channel
				if ((event.event == kEventMouseUp || event.event == kEventRightMouseUp) && event.channelId && _vm->getVersion() < 700)
					_lastClickedSpriteId = event.channelId;

				Frame *currentFrame = _score->_currentFrame;
				assert(currentFrame != nullptr);
				Sprite *sprite = _score->getSpriteById(event.channelId);
				if (!sprite)
					return;

				if (_vm->getVersion() >= 600) {
					const Common::Array<Datum> &behaviors = _score->_channels[event.channelId]->getScriptInstances();
					if (event.behaviorIndex < 0 || event.behaviorIndex >= (int)behaviors.size() || behaviors[event.behaviorIndex].type != OBJECT)
						return;

					event.scriptType = kScoreScript;
					if (event.behaviorIndex < (int)sprite->_behaviors.size())
						event.scriptId = sprite->_behaviors[event.behaviorIndex].memberID;
					event.scriptInstance = behaviors[event.behaviorIndex].u.obj;
					return;
				} else {
					if (!sprite->_scriptId.member) {
						return;
					}

					scriptId = sprite->_scriptId;
				}
			}

			// Sprite (score) script
			ScriptContext *script = getScriptContext(kScoreScript, scriptId);
			if (script) {
				if (script->_eventHandlers.contains(event.event) && _vm->getVersion() >= 400) {
					// D4-style event handler
					event.scriptType = kScoreScript;
					event.scriptId = scriptId;
				} else if (script->_eventHandlers.contains(kEventGeneric) || _vm->getVersion() < 400) {
					// D3-style sprite script, not contained in a handler
					// Before D4, handlers in it are ignored, and one without statements
					// also keeps the script of the cast member from running
					if (event.event == kEventMouseUp) {
						event.event = kEventGeneric;
						event.scriptType = kScoreScript;
						event.scriptId = scriptId;
					}
					return; // FIXME: Do not execute the cast script if there is a D3-style sprite script
				}
			}
		}
		break;
	case kCastHandler:
		{
			// Cast script
			// A strange quirk; if we're in a mouseDown event, Director will test
			// at runtime to find out whatever is under the mouse and use that.
			// If we're in a mouseUp event, Director will use whatever was
			// discovered -at the very beginning- of the mouseDown event chain.
			// This means e.g. the cast member can be swapped out from underneath in
			// the mouseDown sprite script and the event passed down, which
			// will mean the old cast member cast script does not get a mouseDown
			// call, but it -does- get a mouseUp call.
			// A bit unhinged, but we have a test that proves Director does this,
			// so we have to do it too.
			//
			// mouseEnter and mouseLeave events should also defer to the value of channelId.
			CastMemberID targetCast = _currentMouseDownCastID;

			// Released on another sprite or none. If the script went to a frame without
			// the pressed sprite, its cast member still gets the mouseUp before D6
			bool isElsewhere = false;
			if ((event.event == kEventMouseUp || event.event == kEventRightMouseUp) && _vm->getVersion() >= 400 && _currentMouseDownChannelId && event.channelId != _currentMouseDownChannelId) {
				const Sprite *pressed = _score->getSpriteById(_currentMouseDownChannelId);
				isElsewhere = _vm->getVersion() >= 600 || (pressed && pressed->_castId.member);
			}

			if ((event.event == kEventKeyUp) || (event.event == kEventKeyDown))
				targetCast = _currentKeyDownCastID;
			if ((event.event == kEventMouseDown) || (event.event == kEventRightMouseDown) ||
				(event.event == kEventMouseEnter) || (event.event == kEventMouseLeave) ||
				(event.event == kEventEnterFrame) || (event.event == kEventExitFrame) ||
				(event.event == kEventCuePassed) || (event.event == kEventMouseUpOutSide) || isElsewhere) {
				if (!event.channelId)
					return;
				Sprite *sprite = _score->getSpriteById(event.channelId);
				targetCast = sprite->_castId;
			}

			ScriptContext *script = getScriptContext(kCastScript, targetCast);
			if (script && script->_eventHandlers.contains(event.event)) {
				event.scriptType = kCastScript;
				event.scriptId = targetCast;
			}
		}
		break;
	case kFrameHandler:
		{
			/* [in D4] the enterFrame, exitFrame, idle and timeout messages
			 * are sent to a frame script and then a movie script.	If the
			 * current frame has no frame script when the event occurs, the
			 * message goes to movie scripts.
			 * [p.81 of D4 docs]
			 */

			if (_score->_currentFrame == nullptr)
				return;

			if (_vm->getVersion() >= 600) {
				if (_score->_scriptChannelScriptInstance.type == OBJECT &&
						_score->_scriptChannelScriptInstance.u.obj->getMethod(_lingo->_eventHandlerTypes[event.event]).type != VOIDSYM) {
					event.scriptType = kScoreScript;
					event.scriptId = CastMemberID(); // No ID for the script channel script
					event.scriptInstance = _score->_scriptChannelScriptInstance.u.obj;
				}
				return;
			}

			// Pre D6
			CastMemberID scriptId = _score->_currentFrame->_mainChannels.actionId;
			if (!scriptId.member)
				return;

			ScriptContext *script = getScriptContext(kScoreScript, scriptId);
			if (!script)
				return;

			if (script->_eventHandlers.contains(event.event) && _vm->getVersion() >= 400) {
				event.scriptType = kScoreScript;
				event.scriptId = scriptId;
				return;
			}

			// Scopeless statements (ie one lined lingo commands) are executed at exitFrame
			// A score script can have both scopeless and scoped lingo. (eg. porting from D3.1 to D4)
			// In the event of both being specified in the ScoreScript, the scopeless handler is ignored,
			// before D4 the handlers are.

			if (event.event == kEventExitFrame && script->_eventHandlers.contains(kEventGeneric) &&
				(_vm->getVersion() < 400 || !(script->_eventHandlers.contains(kEventExitFrame) || script->_eventHandlers.contains(kEventEnterFrame)))) {
				event.event = kEventGeneric;
				event.scriptType = kScoreScript;
				event.scriptId = scriptId;
			}
		}
		break;
	case kMovieHandler:
		{
			/* If more than one movie script handles the same message, Lingo
			 * searches the movie scripts according to their order in the cast
			 * window [p.81 of D4 docs]
			 */

			// FIXME: shared cast movie scripts could come before main movie ones
			// Movie scripts are fixed, so it's fine to look them up in advance.
			for (auto &cast : _casts) {
				LingoArchive *archive = cast._value->_lingoArchive;
				for (auto &it : archive->scriptContexts[kMovieScript]) {
					if (it._value->_eventHandlers.contains(event.event)) {
						event.scriptType = kMovieScript;
						event.scriptId = CastMemberID(it._key, cast._key);
						return;
					}
				}
			}
			LingoArchive *sharedArchive = getSharedLingoArch();
			if (sharedArchive) {
				for (auto &it : sharedArchive->scriptContexts[kMovieScript]) {
					if (it._value->_eventHandlers.contains(event.event)) {
						event.scriptType = kMovieScript;
						event.scriptId = CastMemberID(it._key, DEFAULT_CAST_LIB);
						return;
					}
				}
			}
		}
		break;
	default:
		break;
	}
}

void Movie::queueEvent(Common::Queue<LingoEvent> &queue, LEvent event, int targetId, Common::Point pos, bool isImmediate) {
	if (_nextEventId < 0)
		_nextEventId = 0;
	_nextEventId++;
	int eventId = _nextEventId;

	int oldQueueSize = queue.size();

	uint16 channelId = 0;
	uint16 pointedSpriteId = 0;
	// Without a pressed sprite the release only reaches the frame
	const bool isReleaseOnly = (event == kEventMouseUp || event == kEventRightMouseUp) && !_currentMouseDownChannelId && !isImmediate;

	// In D6+ there are multiple behavors per sprite, find the sprite.
	// prepareFrame is broadcast per channel, so for it targetId 0 means
	// "no sprite" rather than "whatever is under the mouse".
	if (g_director->getVersion() >= 600) {
		if (targetId != 0) {
			pointedSpriteId = targetId;
		} else if (event != kEventPrepareFrame) {
			if (!isReleaseOnly)
				pointedSpriteId = _score->getMouseSpriteIDFromPos(pos);
		}
	}

	/* When an event occurs the message [...] is first sent to a
	 * primary event handler: [... if exists it is executed] and the
	 * event is passed on to other objects unless you explicitly stop
	 * the message by including the dontPassEvent command in the script
	 * [D4 docs page 77]
	 */
	/* N.B.: No primary event handlers for events other than
	 * keyup, keydown, mouseup, mousedown, timeout
	 * [see: www.columbia.edu/itc/visualarts/r4110/s2001/handouts
	 * /03_03_Event_Hierarchy.pdf]
	 */
	const bool isImmediateUp = event == kEventMouseUp && _currentMouseDownSpriteImmediate;
	if (isImmediateUp) {	// A button has changed its look already
		Channel *channel = _score->getChannelById(_vm->getVersion() < 400 ? _score->getActiveSpriteIDFromPos(pos) : _score->getMouseSpriteIDFromPos(pos));
		if (channel && channel->_sprite->isButton()) {
			channel->replaceWidget(CastMemberID(), true);
			channel->setDirty();
		}
	}

	if (isImmediateUp && _vm->getVersion() >= 400) {	// It was sent when the button was pressed
		_currentMouseDownSpriteImmediate = false;
		return;
	}

	switch (event) {
	case kEventMouseDown:
	case kEventMouseUp:
	case kEventRightMouseDown:
	case kEventRightMouseUp:
	case kEventKeyUp:
	case kEventKeyDown:
	case kEventTimeout:
		{
			// Queue a call to the the primary event handler.
			// As per above, by default this will pass through to any subsequent handlers,
			// unless the script calls "dontPassEvent".
			queue.push(LingoEvent(event, eventId, kPrimaryHandler, true, pos));

			// Key up and key down events can be sent to the channel with an active widget
			if ((event == kEventKeyUp) || (event == kEventKeyDown)) {
				channelId = targetId;
			}
		}
		break;
	case kEventMenuCallback:
		{
			CastMemberID scriptID = CastMemberID(targetId, DEFAULT_CAST_LIB);
			if (getScriptContext(kEventScript, scriptID)) {
				queue.push(LingoEvent(kEventGeneric, eventId, kEventScript, true, scriptID, pos));
			}
		}
		break;
	// For mouseEnter/mouseLeave events, we want to specify exactly what sprite channel to resolve to.
	case kEventMouseEnter:
	case kEventMouseLeave:
	case kEventPrepareFrame:
	case kEventBeginSprite:
	case kEventEndSprite:
	case kEventMouseUpOutSide:	// D6+
	case kEventMouseWithin:		// D6+
		if (targetId != 0) {
			channelId = targetId;
		}
		break;
	default:
		break;
	}

	// Pressing an immediate sprite sends mouseUp at once, and nothing when the button is released
	if (event == kEventMouseDown) {
		uint16 spriteId = _vm->getVersion() < 400 ? _score->getActiveSpriteIDFromPos(pos) : _score->getMouseSpriteIDFromPos(pos);
		Sprite *sprite = _score->getSpriteById(spriteId);
		_currentMouseDownSpriteImmediate = sprite && sprite->_immediate;

		if (_currentMouseDownSpriteImmediate && _vm->getVersion() < 600) {
			queue.push(LingoEvent(kEventMouseDown, eventId, kSpriteHandler, false, pos, spriteId));
			queue.push(LingoEvent(kEventMouseDown, eventId, kCastHandler, false, pos, spriteId));
			_nextEventId++;
			if (_vm->getVersion() >= 400)
				queue.push(LingoEvent(kEventMouseUp, _nextEventId, kPrimaryHandler, true, pos));

			queue.push(LingoEvent(kEventMouseUp, _nextEventId, kSpriteHandler, false, pos, spriteId));
			queue.push(LingoEvent(kEventMouseUp, _nextEventId, kCastHandler, false, pos, spriteId));
			return;
		}
	} else if (isImmediateUp) {	// Before Director 4 only the primary handler gets it
		_currentMouseDownSpriteImmediate = false;
		return;
	}

	if (_vm->getVersion() < 400) {
		// In D2-3, specific objects handle each event, with no passing
		switch(event) {
		case kEventMouseUp:
		case kEventMouseDown:
			queue.push(LingoEvent(event, eventId, kSpriteHandler, false, pos));
			queue.push(LingoEvent(event, eventId, kCastHandler, false, pos));
			break;

		case kEventExitFrame:
			queue.push(LingoEvent(event, eventId, kFrameHandler, false, pos));
			break;

		case kEventIdle:
		case kEventStartUp:
		case kEventStartMovie:
		case kEventStepMovie:
		case kEventStopMovie:
			queue.push(LingoEvent(event, eventId, kMovieHandler, false, pos));
			break;

		// no-op; only handled by the primary event handler above
		// empty case avoids them generating logs from the default
		// unhandled event case below.
		case kEventKeyUp:
		case kEventKeyDown:
		case kEventTimeout:
		case kEventMenuCallback:
			break;

		default:
			warning("registerEvent: Unhandled event %s", _lingo->_eventHandlerTypes[event]);
		}
	} else {
		/* In D4+, queue any objects that responds to this event, in order of precedence.
		 *   (Sprite -> Cast Member -> Frame -> Movie)
		 * Once one of these objects handles the event, any event handlers queued
		 * for the same event will be ignored unless the pass command was called.
		 */

		switch (event) {
		case kEventKeyUp:
		case kEventKeyDown:
		case kEventMouseUp:
		case kEventMouseDown:
		case kEventRightMouseUp:
		case kEventRightMouseDown:
		case kEventBeginSprite:
		case kEventEndSprite:
		case kEventMouseEnter:
		case kEventMouseLeave:
		case kEventPrepareFrame:	// D6+
		case kEventMouseUpOutSide:	// D6+
		case kEventMouseWithin:		// D6+
			if (_vm->getVersion() >= 600) {
				if (targetId == 0 && (event == kEventBeginSprite || event == kEventEndSprite)) {
					// Channel 0 is the script channel
					queue.push(LingoEvent(event, eventId, kFrameHandler, false, pos));
					break;
				}

				if (pointedSpriteId != 0) {
					Channel *channel = _score->getChannelById(pointedSpriteId);

					if (event == kEventMouseDown || event == kEventMouseUp)
						queue.push(LingoEvent(event, eventId, kXtraHandler, true, pos, pointedSpriteId));
					// All behaviors get the event. It goes on if none of them handles it without "pass"
					for (uint i = 0; i < channel->getScriptInstances().size(); i++)
						queue.push(LingoEvent(event, eventId, kSpriteHandler, true, pos, pointedSpriteId, i));

					if (event == kEventMouseUpOutSide)
						queue.push(LingoEvent(event, eventId, kCastHandler, false, pos, channelId));
					if (event == kEventBeginSprite || event == kEventEndSprite || event == kEventMouseUpOutSide
							|| event == kEventPrepareFrame) {
						// These events do not go any further
						break;
					}
				} else {
					// We have no sprite under the mouse, no SpriteHandler to queue.
				}
			} else if (!isReleaseOnly) {
				if (_vm->getVersion() >= 500 && (event == kEventMouseDown || event == kEventMouseUp))
					queue.push(LingoEvent(event, eventId, kXtraHandler, true, pos, channelId));
				queue.push(LingoEvent(event, eventId, kSpriteHandler, false, pos, channelId));
			}

			if (!isReleaseOnly)
				queue.push(LingoEvent(event, eventId, kCastHandler, false, pos, channelId));

			// Keys typed into a field do not go any further
			if (event == kEventKeyDown && targetId != 0)
				break;
			// fall through

		case kEventEnterFrame:
		case kEventExitFrame:
			// D6+ sends these to each sprite. The cast member script gets the
			// event only if no behavior handles it.
			if (_vm->getVersion() >= 600 && targetId != 0 && (event == kEventEnterFrame || event == kEventExitFrame)) {
				// With outdated Lingo sprites do not get them, as before D6
				if (_allowOutdatedLingo)
					break;

				Channel *channel = _score->getChannelById(targetId);

				// shortcut: since D7 channels above the last one with a cell in the score get none,
				// add this if a movie gives such a channel a list
				for (uint i = 0; i < channel->getScriptInstances().size(); i++)
					queue.push(LingoEvent(event, eventId, kSpriteHandler, true, pos, targetId, i));
				queue.push(LingoEvent(event, eventId, kCastHandler, false, pos, targetId));
				break;
			}

			// fall through

		case kEventCuePassed:
			// Sprites have a target, sound channels begin with the frame script
			if (event == kEventCuePassed && targetId != 0) {
				Channel *channel = _score->getChannelById(targetId);
				for (uint i = 0; channel && i < channel->getScriptInstances().size(); i++)
					queue.push(LingoEvent(event, eventId, kSpriteHandler, true, pos, targetId, i));
				queue.push(LingoEvent(event, eventId, kCastHandler, false, pos, targetId));

				// The frame script sees the currentSpriteNum of the sprite since D7
				if (_vm->getVersion() >= 700)
					channelId = targetId;
			}

			// fall through

		case kEventIdle:
		case kEventTimeout:
		case kEventActivateApplication:		// D7
		case kEventDeactivateApplication:	// D7
			queue.push(LingoEvent(event, eventId, kFrameHandler, false, pos, channelId));
			// fall through

		case kEventStartUp:
		case kEventStartMovie:
		case kEventStepMovie:
		case kEventStopMovie:

		case kEventPrepareMovie:		// D6

		case kEventActivateWindow:		// D5
		case kEventDeactivateWindow:	// D5
		case kEventMoveWindow:  		// D5
		case kEventResizeWindow:  		// D5
		case kEventOpenWindow:  		// D5
		case kEventCloseWindow:  		// D5
		case kEventZoomWindow:  		// D5
			queue.push(LingoEvent(event, eventId, kMovieHandler, false, pos, channelId));
			break;

		default:
			warning("registerEvent: Unhandled event %s", _lingo->_eventHandlerTypes[event]);
		}
	}

	// Since D6 a sprite can have several behaviors, all of them get the mouseDown first
	if (event == kEventMouseDown && _currentMouseDownSpriteImmediate) {
		_currentMouseDownSpriteImmediate = false;
		queueEvent(queue, kEventMouseUp, targetId, pos, true);
		_currentMouseDownSpriteImmediate = true;
	}

	if (oldQueueSize == queue.size()) {
		debugC(9, kDebugEvents, "Lingo::queueEvent(%s): no event handler", _lingo->_eventHandlerTypes[event]);
	}
}

bool Movie::flushInputEvents() {
	bool result = false;
	for (uint i = _inputEventQueue.size(); i; i--) {
		const LingoEvent event = _inputEventQueue.pop();
		if (event.eventId == _inputEventId) {	// Its other scripts still get it
			_inputEventQueue.push(event);
			continue;
		}

		switch (event.event) {
		case kEventKeyUp:
		case kEventKeyDown:
		case kEventMouseUp:
		case kEventMouseUpOutSide:
		case kEventMouseDown:
		case kEventRightMouseUp:
		case kEventRightMouseDown:
			result = true;
			break;
		default:
			_inputEventQueue.push(event);
		}
	}

	return result;
}

void Movie::queueInputEvent(LEvent event, int targetId, Common::Point pos) {
	Common::Queue<LingoEvent> queue;
	queueEvent(queue, event, targetId, pos);
	while (!queue.empty()) {
		LingoEvent el = queue.pop();
		el.key = _vm->_pressedKey;
		el.keyCode = _vm->_pressedKeyCode;
		_inputEventQueue.push(el);
	}
}


bool Movie::processInputEvent(LEvent event, int targetId, Common::Point pos) {
	// Route a mouse event on a movie cast member into its linked movie so that
	// movie's own scripts (mouseUp, the clickOn) handle it.
	if (event >= kEventMouseUp && event <= kEventMouseWithin) {
		uint16 spriteId = _score->getMouseSpriteIDFromPos(pos);
		if (spriteId) {
			Channel *ch = _score->getChannelById(spriteId);
			if (ch && ch->_sprite->_cast && ch->_sprite->_cast->_type == kCastMovie)
				((MovieCastMember *)ch->_sprite->_cast)->routeInputEvent(event, pos, ch->getBbox());
		}
	}

	queueInputEvent(event, targetId, pos);
	if (_lingo->_runningScripts || !_lingo->_state->callstack.empty() || _lingo->_currentInputEvent.type != VOIDSYM) {
		// We're in the middle of executing something else, queue input event for later
		return true;
	}
	// Try and process input events now
	_vm->setCurrentWindow(this->getWindow());
	_lingo->processEvents(_inputEventQueue, true);
	return _lingo->_passEvent;
}


void Movie::sendCuePassed(const Datum &channel, int number, const Common::String &name) {
	DatumArray args;
	args.push_back(channel);
	args.push_back(Datum(number));
	args.push_back(Datum(name));
	processEvent(kEventCuePassed, channel.type == INT ? channel.u.i : 0, &args);
}

void Movie::processEvent(LEvent event, int targetId, const DatumArray *args) {
	Common::Queue<LingoEvent> queue;
	queueEvent(queue, event, targetId);
	for (uint i = queue.size(); args && i > 0; i--) {
		LingoEvent el = queue.pop();
		el.args = *args;
		queue.push(el);
	}

	// Hold a reference across the dispatch: setCurrentWindow() below drops the
	// one the engine held, and the handlers we are about to run can close the
	// window we mean to go back to.
	Window *savedWindow = _vm->getCurrentWindow();
	if (savedWindow)
		savedWindow->incRefCount();
	_vm->setCurrentWindow(this->getWindow());

	_lingo->switchStateFromWindow();
	_lingo->processEvents(queue, false);
	if (savedWindow) {
		_vm->setCurrentWindow(savedWindow);
		_lingo->switchStateFromWindow();
		savedWindow->decRefCount();
	}
}

void Movie::broadcastEvent(LEvent event) {
	// Restore the current window after dispatching, holding a reference across
	// it for the same reason as in processEvent() above.
	Window *savedWindow = _vm->getCurrentWindow();
	if (savedWindow)
		savedWindow->incRefCount();
	_vm->setCurrentWindow(this->getWindow());

	_lingo->switchStateFromWindow();

	// Each sprite is an independent recipient. A script can go to another frame,
	// then the event goes on with the sprites in there.
	Common::Queue<LingoEvent> queue;
	for (uint i = 1; i < _score->_channels.size(); i++) {
		if (_score->_channels[i] && _score->_channels[i]->_sprite) {
			queueEvent(queue, event, i);
			_lingo->processEvents(queue, false);
		}
	}

	// The frame and movie scripts get the event exactly once, after every behavior.
	queueEvent(queue, event, 0);
	_lingo->processEvents(queue, false);

	if (savedWindow) {
		_vm->setCurrentWindow(savedWindow);
		_lingo->switchStateFromWindow();
		savedWindow->decRefCount();
	}
}

void Lingo::processEvents(Common::Queue<LingoEvent> &queue, bool isInputEvent) {
	if (isInputEvent && _currentInputEvent.type != VOIDSYM) {
		// only one input event should be in flight at a time.
		return;
	}
	Movie *movie = _vm->getCurrentMovie();
	Score *sc = movie->getScore();

	bool behavioursCompleted = false;

	// Other events can be sent while a handler runs, for example endSprite by "go"
	const bool prevPassEvent = _passEvent;
	const bool prevPassCalled = _passCalled;
	const int prevConsumedEventId = movie->_consumedEventId;

	while (!queue.empty()) {
		LingoEvent el = queue.pop();

		if (sc->_playState == kPlayStopped && el.event != kEventStopMovie)
			continue;

		if (isInputEvent && (el.event == kEventKeyDown || el.event == kEventKeyUp)) {
			_vm->_key = el.key;
			_vm->_keyCode = el.keyCode;
		}

		// fetch the sprite ID, script ID to call, etc if not present.
		// Scripts without a handler change the event to kEventGeneric
		const LEvent queuedEvent = el.event;
		movie->resolveScriptEvent(el);

		// if this is the first event in the handler chain,
		// ignore _passEvent for the first time
		if (el.eventHandlerSourceType == kPrimaryHandler) {
			_passEvent = true;
		}

		if (el.eventHandlerSourceType == kXtraHandler) {
			Channel *channel = sc->getChannelById(el.channelId);
			if (_passEvent && channel && channel->_sprite->_cast && !channel->_sprite->_cast->handleMouse(channel, el.mousePos, el.event == kEventMouseDown)) {
				movie->_lastEventId[queuedEvent] = el.eventId;
				_passEvent = false;
			}

			continue;
		}

		if (el.scriptType == kNoneScript) {
			debugC(9, kDebugEvents, "Lingo::processEvents: no matching script for event (%s, %s, %s, %d), continuing",
				_eventHandlerTypes[el.event], scriptType2str(el.scriptType), el.scriptId.asString().c_str(), el.channelId
			);
			continue;
		}

		int lastEventId = movie->_lastEventId.getValOrDefault(queuedEvent, 0);
		if (lastEventId && lastEventId == el.eventId && !_passEvent) {
			debugC(5, kDebugEvents, "Lingo::processEvents: swallowed event (%s, %s, %s, %d) because _passEvent was false",
				_eventHandlerTypes[el.event], scriptType2str(el.scriptType), el.scriptId.asString().c_str(), el.channelId
			);
			continue;
		}

		const bool isBehavior = _vm->getVersion() >= 600 && el.eventHandlerSourceType == kSpriteHandler;
		if (isBehavior && el.scriptInstance->getMethod(_eventHandlerTypes[el.event]).type == VOIDSYM)
			continue;

		if (!isBehavior && movie->_consumedEventId == el.eventId) {
			debugC(5, kDebugEvents, "Lingo::processEvents: swallowed event (%s, %s, %s, %d) because a behavior handled it",
				_eventHandlerTypes[el.event], scriptType2str(el.scriptType), el.scriptId.asString().c_str(), el.channelId
			);
			continue;
		}

		_passEvent = el.passByDefault;
		_passCalled = false;

		debugC(5, kDebugEvents, "Lingo::processEvents: starting event script (%s, %s, %s, %d)",
			_eventHandlerTypes[el.event], scriptType2str(el.scriptType), el.scriptId.asString().c_str(), el.channelId
		);
		bool spriteFrameEvent = el.channelId && (el.event == kEventEnterFrame || el.event == kEventExitFrame);
		Window *window = movie->getWindow();
		bool prevSkipFrameAdvance = window->_skipFrameAdvance;
		if (spriteFrameEvent)
			window->_skipFrameAdvance = false;

		if (isInputEvent)
			movie->_inputEventId = el.eventId;
		const uint prevSpriteNum = movie->_currentSpriteNum;
		const uint32 frozenCount = window->frozenLingoStateCount();
		bool completed = processEvent(el.event, el.scriptType, el.scriptId, el.channelId, el.scriptInstance, &el.args);
		movie->_lastEventId[queuedEvent] = el.eventId;

		const int consumedEventId = movie->_consumedEventId;
		if (isBehavior && !_passCalled)
			movie->_consumedEventId = el.eventId;

		if (spriteFrameEvent) {
			// Jumping to another frame skips the remaining behaviors of this sprite
			if (window->_skipFrameAdvance)
				_passEvent = false;
			window->_skipFrameAdvance |= prevSkipFrameAdvance;
		}

		if (el.event == kEventEnterFrame || el.event == kEventExitFrame) {
			const bool passEvent = _passEvent;
			sc->finishJump(frozenCount);

			// The handler can call "pass" after "go"
			if (spriteFrameEvent || !_passCalled)
				_passEvent = passEvent;
			else
				movie->_consumedEventId = consumedEventId;

			movie->_lastEventId[queuedEvent] = el.eventId;
		}

		if (_vm->getVersion() >= 600) {
			// Reset it for further event processing, or for the script which caused this event
			movie->_currentSpriteNum = prevSpriteNum;

			// We need to execute all behaviours before deciding if we pass
			// through or not
			if (isBehavior && !queue.empty() && queue.front().eventId == el.eventId && queue.front().eventHandlerSourceType == kSpriteHandler) {
				behavioursCompleted |= completed;
				completed = true;
			} else {
				completed |= behavioursCompleted;
			}
		}

		if (isInputEvent && !completed) {
			debugC(5, kDebugEvents, "Lingo::processEvents: context frozen on an input event, stopping");
			LingoState *state = g_director->getCurrentWindow()->getLastFrozenLingoState();
			if (state && !state->callstack.empty()) {
				_currentInputEvent = state->callstack.front()->sp;
			}
			break;
		}

	}

	if (!isInputEvent) {
		_passEvent = prevPassEvent;
		_passCalled = prevPassCalled;
		movie->_consumedEventId = prevConsumedEventId;
	}
}

bool Lingo::processEvent(LEvent event, ScriptType st, CastMemberID scriptId, int channelId, AbstractObject *obj, const DatumArray *args) {
	if (!_eventHandlerTypes.contains(event))
		error("processEvent: Unknown event %d", event);

	if (g_director->getVersion() >= 600 && st == kScoreScript && obj) {
		if (obj->getMethod(_eventHandlerTypes[event]).type != VOIDSYM) {
			LingoState *state = _state;
			int prevChannelId = state->currentChannelId;
			ScriptType prevScriptType = state->currentScriptType;
			state->currentChannelId = channelId;
			state->currentScriptType = st;

			g_director->getCurrentMovie()->_currentSpriteNum = channelId;

			// The sound channels have this number since D7
			if (event == kEventCuePassed && channelId == 0 && g_director->getVersion() >= 700)
				g_director->getCurrentMovie()->_currentSpriteNum = -5;

			// This can be called while another script is running, for example
			// endSprite when it jumps to another frame
			int frame = state->callstack.size();
			push(Datum(obj));
			for (uint i = 0; args && i < args->size(); i++)
				push((*args)[i]);
			LC::call(_eventHandlerTypes[event], 1 + (args ? args->size() : 0), false);
			bool res = execute(frame);

			if (_state == state) {
				state->currentChannelId = prevChannelId;
				state->currentScriptType = prevScriptType;
			}
			return res;
		} else {
			return true;
		}
	}

	ScriptContext *script = g_director->getCurrentMovie()->getScriptContext(st, scriptId);
	int nargs = 0;

	if (script && script->_eventHandlers.contains(event)) {
		LingoState *state = _state;
		int prevChannelId = state->currentChannelId;
		ScriptType prevScriptType = state->currentScriptType;
		state->currentChannelId = channelId;
		state->currentScriptType = st;

		debugC(1, kDebugEvents, "Lingo::processEvent(%s, %s, %s): executing event handler", _eventHandlerTypes[event], scriptType2str(st), scriptId.asString().c_str());
		g_debugger->eventHook(event);

		// Normally event handlers are called with no arguments, however RolloverToolkit expects
		// the first argument to be the sprite number.
		if ((event == kEventMouseEnter && script->_eventHandlers[event].name->equalsIgnoreCase("startRollover")) ||
			(event == kEventMouseLeave && script->_eventHandlers[event].name->equalsIgnoreCase("endRollover"))) {
			push(Datum(channelId));
			nargs = 1;
		}

		// Only the handler, not the rest of a script which caused the event
		const int frame = state->callstack.size();
		for (uint i = 0; args && i < args->size(); i++, nargs++)
			push((*args)[i]);

		LC::call(script->_eventHandlers[event], nargs, false);
		bool res = execute(frame);

		if (_state == state) {
			state->currentChannelId = prevChannelId;
			state->currentScriptType = prevScriptType;
		}
		return res;
	} else {
		debugC(9, kDebugEvents, "Lingo::processEvent(%s, %s, %s): no handler", _eventHandlerTypes[event], scriptType2str(st), scriptId.asString().c_str());
	}
	return true;
}

/***********************
 * Script Instances
 ***********************/

// The frame script gets beginSprite and endSprite like the sprites do
void Score::sendScriptChannelEvent(LEvent event) {
	bool prevDis = _disableGoPlayUpdateStage;
	_disableGoPlayUpdateStage = true;
	_movie->processEvent(event, 0);
	_disableGoPlayUpdateStage = prevDis;
}

void Score::killScriptInstances(int frameNum) {
	if (_version < kFileVer600) // No-op for early Directors
		return;

	if (frameNum < _currentFrame->_mainChannels.scriptSpriteInfo.startFrame ||
	    frameNum > _currentFrame->_mainChannels.scriptSpriteInfo.endFrame) {
		if (_scriptChannelScriptInstance.type == OBJECT) {
			sendScriptChannelEvent(kEventEndSprite);
			_scriptChannelScriptInstance = Datum();
			debugC(1, kDebugLingoExec, "Score::killScriptInstances(): Killed script instances for script channel. frame %d [%d-%d]",
				frameNum,
				_currentFrame->_mainChannels.scriptSpriteInfo.startFrame,
				_currentFrame->_mainChannels.scriptSpriteInfo.endFrame);
		}
	}

	for (int i = 0; i < (int)_channels.size(); i++) {
		Channel *channel = _channels[i];

		if (channel->_scriptInstanceList.isVoid())
			continue;

		if (frameNum < channel->_startFrame || frameNum > channel->_endFrame) {
			bool prevDis = _disableGoPlayUpdateStage;
			_disableGoPlayUpdateStage = true;
			_movie->processEvent(kEventEndSprite, i);
			_disableGoPlayUpdateStage = prevDis;

			channel->_scriptInstanceList = Datum();
			channel->_isImpliedActive = false;
			channel->_sprite->_behaviors.clear();
			debugC(1, kDebugLingoExec, "Score::killScriptInstances(): Killed script instances for channel %d. frame %d [%d-%d]",
					i + 1, frameNum, channel->_startFrame, channel->_endFrame);

			channel->_startFrame = channel->_endFrame = -1;
		}
	}
}

// Since Director 7 the script does not need to declare the property
static void setBehaviorProp(Datum &instance, const Common::String &name, const Datum &value) {
	if (g_director->getVersion() >= 700)
		static_cast<ScriptContext *>(instance.u.obj)->addProp(name, value);
	else
		instance.u.obj->setProp(name, value);
}

// Behaviors in the list of a sprite which do not have the number of a sprite yet get it
void Score::updateBehaviorSpriteNums(const Datum &list) {
	if (g_director->getVersion() < 800 || list.type != ARRAY)
		return;

	for (uint i = 0; i < _channels.size(); i++) {
		const Datum &instances = _channels[i]->_scriptInstanceList;
		if (instances.type != ARRAY || instances.u.farr != list.u.farr)
			continue;

		for (auto &it : list.u.farr->arr) {
			if (it.type != OBJECT || it.u.obj->getObjType() != kScriptObj)
				continue;

			// A declared property which was never set stays empty
			ScriptContext *behavior = static_cast<ScriptContext *>(it.u.obj);
			const Datum number = behavior->hasProp("spriteNum") ? behavior->getProp("spriteNum") : Datum(0);
			if (number.type == INT && !number.u.i)
				behavior->addProp("spriteNum", Datum(i ? (int)i : -5));
		}
	}
}

Datum Score::createScriptInstance(BehaviorElement *element, int channelId) {
	// The new handler can record the score, which replaces the frame with the behavior
	const BehaviorElement copy = *element, *behavior = &copy;

	// Instantiate the behavior
	ScriptContext *scr = _movie->getScriptContext(kScoreScript, behavior->memberID);

	// Some movies have behaviors with missing scripts
	if (scr == nullptr) {
		debugC(7, kDebugLingoExec, "Score::createScriptInstance(): Missing script for behavior %s", behavior->toString().c_str());
		return Datum();
	}

	// The script channel has the number -5
	const Datum spriteNum(channelId ? channelId : -5);
	Datum instance;

	// Only Director 6 sets it for the new handler
	const uint previousSpriteNum = _movie->_currentSpriteNum;
	if (_version < kFileVer700 && channelId)
		_movie->_currentSpriteNum = channelId;

	if (scr->getMethod("new").type == HANDLER) {
		// The handler has to finish before the behavior gets its parameters.
		// What it returns does not matter.
		instance = scr->clone();
		setBehaviorProp(instance, "spriteNum", spriteNum);

		int frame = g_lingo->_state->callstack.size();
		g_lingo->push(instance);
		LC::call(instance.u.obj->getMethod("new"), 1, false);

		g_lingo->execute(frame);
	} else {
		g_lingo->push(scr);
		LC::call("new", 1, true);
		instance = g_lingo->pop();
		if (instance.type == OBJECT && instance.u.obj->getObjType() == kScriptObj)
			setBehaviorProp(instance, "spriteNum", spriteNum);
	}

	_movie->_currentSpriteNum = previousSpriteNum;

	if (instance.type != OBJECT || instance.u.obj->getObjType() != kScriptObj) {
		warning("Score::createScriptInstance(): Could not instantiate behavior %s", behavior->toString().c_str());
		return Datum();
	}

	debugC(1, kDebugLingoExec, "   Instantiated behavior %s", behavior->toString().c_str());

	// No initializer, we are done
	if (behavior->initializerIndex == 0)
		return instance;

	// Evaluate the params. A handler which is waiting must not go on meanwhile
	const int frame = g_lingo->_state->callstack.size();
	const uint stackSize = g_lingo->_state->stack.size();
	g_lingo->push(behavior->initializerParams);
	LB::b_value(1);
	g_lingo->execute(frame);

	if (debugChannelSet(5, kDebugLingoExec)) {
		g_lingo->printStack("  Parsed behavior parameters: ", 0);
	}

	if (g_lingo->_state->stack.size() <= stackSize) {
		warning("Score::createScriptInstance(): Could not evaluate initializer params '%s' for behavior %s",
			behavior->initializerParams.c_str(), behavior->toString().c_str());
		return instance;
	}

	Datum proplist = _lingo->pop();

	if (proplist.type != PARRAY) {
		warning("Score::createScriptInstance(): Could not evaluate initializer params '%s' for behavior %s",
			behavior->initializerParams.c_str(), behavior->toString().c_str());
		return instance;
	}

	debugC(2, kDebugLingoExec, "   Setting %d properties", proplist.u.parr->arr.size());

	for (uint k = 0; k < proplist.u.parr->arr.size(); k++) {
		Datum key = proplist.u.parr->arr[k].p;
		Datum val = proplist.u.parr->arr[k].v;

		setBehaviorProp(instance, key.asString(), val);
	}

	return instance;
}


void Score::createScriptInstances(int frameNum, bool isNewFrame) {
	if (_version < kFileVer600) // No-op for early Directors
		return;

	// From D7 on the sprites get their new places one after the other, and the frame script comes first
	if (isNewFrame && _version >= kFileVer700) {
		for (auto &it : _channels)
			it->_isWaiting = true;
	}

	if (frameNum >= _currentFrame->_mainChannels.scriptSpriteInfo.startFrame &&
	    frameNum <= _currentFrame->_mainChannels.scriptSpriteInfo.endFrame) {

		// We have no instantiated script
		if (_scriptChannelScriptInstance.type != OBJECT) {
			if (_currentFrame->_mainChannels.behaviors.size() > 0) {
				debugC(1, kDebugLingoExec, "Score::createScriptInstances(): Creating script instances for script channel, frames [%d-%d]",
					_currentFrame->_mainChannels.scriptSpriteInfo.startFrame,
					_currentFrame->_mainChannels.scriptSpriteInfo.endFrame);
				_updatesSprites++;

				_scriptChannelScriptInstance = createScriptInstance(&_currentFrame->_mainChannels.behaviors[0], 0);
				if (_scriptChannelScriptInstance.type == OBJECT)
					sendScriptChannelEvent(kEventBeginSprite);

				_updatesSprites--;
			}
		}
	}

	for (int i = 0; i < (int)_channels.size(); i++)
		createChannelInstances(i, frameNum);
}

// Also called when a script changes a sprite which has not begun yet
void Score::createChannelInstances(int channelId, int frameNum) {
	Channel *channel = _channels[channelId];
	Sprite *sprite = channel->_sprite;

	if (channel->_isWaiting) {
		channel->_isWaiting = false;
		channel->updateDrawnBbox();
	}

	// The frame does not belong to the range
	if (frameNum < channel->_startFrame || frameNum > channel->_endFrame)
		return;

	// We create scriptInstance only for new sprites
	if (!channel->_scriptInstanceList.isVoid())
		return;

	// No behaviors, nothing to do
	if (sprite->_behaviors.size() == 0)
		return;

	debugC(1, kDebugLingoExec, "Score::createChannelInstances(): Creating script instances for channel %d, %d behaviors, frames [%d-%d]",
		channelId + 1, sprite->_behaviors.size(), channel->_startFrame, channel->_endFrame);

	channel->_scriptInstanceList.type = ARRAY;
	channel->_scriptInstanceList.u.farr = new FArray;

	_updatesSprites++;
	for (uint j = 0; j < sprite->_behaviors.size(); j++) {
		Datum instance = createScriptInstance(&sprite->_behaviors[j], channelId);

		if (instance.type != OBJECT) {
			if (!instance.isVoid())
				warning("Score::createChannelInstances(): Could not instantiate behavior %s", sprite->_behaviors[j].toString().c_str());

			continue;
		}

		if (channel->_scriptInstanceList.type == ARRAY)
			channel->_scriptInstanceList.u.farr->arr.push_back(instance);
	}

	bool prevDis = _disableGoPlayUpdateStage;
	_disableGoPlayUpdateStage = true;
	_movie->processEvent(kEventBeginSprite, channelId);
	_disableGoPlayUpdateStage = prevDis;
	_updatesSprites--;
}

} // End of namespace Director
