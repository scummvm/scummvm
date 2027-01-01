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

#include "common/algorithm.h"
#include "common/system.h"

#include "math/utils.h"

#include "director/director.h"
#include "director/flash/player.h"

namespace Director {

namespace Flash {

const uint32 kLastEvents = 1 << kEventInitialize | 1 << kEventConstruct | 1 << kEventLoad | 1 << kEventUnload;	// Of those which leave
const uint kMaxQueuedActions = 20000;	// A frame which goes to itself would not end

// Functions with these names get the events since version 6
static const char *const eventNames[] = {
	"onLoad", "onEnterFrame", "onUnload", "onMouseMove", "onMouseDown", "onMouseUp", "onKeyDown", "onKeyUp", "onData", nullptr,
	"onPress", "onRelease", "onReleaseOutside", "onRollOver", "onRollOut", "onDragOver", "onDragOut", nullptr, nullptr
};

void Clip::splitMatrix() {
	if (isSplit)
		return;

	isSplit = true;
	const double angle = atan2(matrix.skewX, matrix.scaleX);
	xScale = hypot(matrix.scaleX, matrix.skewX) * 100;
	yScale = hypot(matrix.skewY, matrix.scaleY) * 100;
	rotation = Math::rad2deg<double>(angle);
	skew = atan2(-matrix.skewY, matrix.scaleY) - angle;
}

void Clip::joinMatrix() {
	const double angle = Math::deg2rad<double>(rotation);
	matrix.scaleX = cos(angle) * xScale / 100;
	matrix.skewX = sin(angle) * xScale / 100;
	matrix.skewY = -sin(angle + skew) * yScale / 100;
	matrix.scaleY = cos(angle + skew) * yScale / 100;
}

void Clip::move(const Common::SWFMatrix &newMatrix) {
	matrix = newMatrix;
	isSplit = false;
}

void Player::clear() {
	_sounds.reset();
	_script.reset();	// Nobody hears of the end
	remove(_main);
	_main.reset(new Clip());
	_button.reset();

	_dragged.reset();
	_textFields.clear();
	_queue.clear();
	_initQueue.clear();
	_leaving.clear();
	_initFrame = 0;
}

Script &Player::getScript() {
	if (!_script)
		_script.reset(new Script(*this, _movie->_version));
	return *_script;
}

void Player::start(const Movie &movie) {
	_movie = &movie;
	_main->frames = &movie._frames;
	_startTime = g_system->getMillis();
	goToFrame(_main, 0);
}

static uint findChild(const Clip &clip, int depth) {
	uint i = 0;
	while (i < clip.children.size() && clip.children[i]->depth < depth)
		i++;
	return i;
}

// Its actions do not run any more
void Player::remove(const Common::SharedPtr<Clip> &clip) {
	if (clip->isRemoved)
		return;

	clip->isRemoved = true;
	clip->mask.reset();
	clip->textTarget.reset();
	if (_sounds)
		_sounds->stopStream(clip.get());
	for (auto &child : clip->children)
		remove(child);
}

// Tells it and its sprites about their end, if they want to know
bool Player::unload(const Common::SharedPtr<Clip> &clip) {
	bool isWaiting = false;
	for (auto &child : clip->children)
		isWaiting |= unload(child);

	if (!clip->isLeaving && clip->frames && _areActionsEnabled) {
		bool hasHandler = clip->object && _script->_version >= 6 && _script->has(clip->object, eventNames[kEventUnload]);
		for (uint i = 0; clip->clipActions && i < clip->clipActions->size(); i++)
			hasHandler |= ((*clip->clipActions)[i].events & 1 << kEventUnload) != 0;
		if (hasHandler)
			queueEvent(clip, kEventUnload);
		isWaiting |= hasHandler;
	}

	clip->isLeaving = true;

	return isWaiting;
}

// For one which is no child any more. Scripts can reach it until its last actions have run, but its place is free
void Player::retire(Clip &parent, const Common::SharedPtr<Clip> &clip) {
	const Common::SharedPtr<Clip> kept = clip;
	if (!_script || !unload(kept)) {
		remove(kept);
		return;
	}

	kept->depth = -kept->depth - 1;
	parent.children.insert_at(findChild(parent, kept->depth), kept);
	_leaving.push_back(kept);
}

static bool isSameButton(const Clip &a, const Clip &b) {
	return a.parent == b.parent && a.character == b.character && a.depth == b.depth && a.ratio == b.ratio;
}

// Shows the parts of this state
void Player::setButtonState(Clip &button, ButtonState state) {
	static const byte partStates[] = { kButtonUp, kButtonOver, kButtonDown, kButtonOver };
	button.buttonState = state;
	_changes++;

	// All which do not belong to it go first, parts can share a depth
	for (auto &part : button.character->parts) {
		const uint i = findChild(button, part.placement.depth);
		if (!(part.states & partStates[state]) && i < button.children.size() && button.children[i]->depth == part.placement.depth
				&& button.children[i]->character == part.placement.character) {
			remove(button.children[i]);
			button.children.remove_at(i);
		}
	}

	for (auto &part : button.character->parts) {
		const uint i = findChild(button, part.placement.depth);
		const bool isTaken = i < button.children.size() && button.children[i]->depth == part.placement.depth;
		if ((part.states & partStates[state]) && !isTaken)
			place(button, part.placement);
	}
}

Common::SharedPtr<Clip> Player::place(Clip &clip, const Placement &placement) {
	const uint index = findChild(clip, placement.depth);
	const bool isTaken = index < clip.children.size() && clip.children[index]->depth == placement.depth;
	if (!placement.flags) {
		if (isTaken) {
			const Common::SharedPtr<Clip> old = clip.children[index];
			clip.children.remove_at(index);
			retire(clip, old);
		}

		return Common::SharedPtr<Clip>();
	}
	if (placement.flags & Placement::kMove) {
		if (!isTaken)
			return Common::SharedPtr<Clip>();

		Clip &child = *clip.children[index];
		if ((placement.flags & Placement::kCharacter) && child.character->type == placement.character->type)
			child.character = placement.character;
		if ((placement.flags & Placement::kMatrix) && !child.isScripted)
			child.move(placement.matrix);
		if ((placement.flags & Placement::kColors) && !child.isScripted)
			child.colors = placement.colors;
		if (placement.flags & Placement::kRatio)
			child.ratio = placement.ratio;

		return clip.children[index];
	}
	if (!placement.character)
		return Common::SharedPtr<Clip>();

	Common::SharedPtr<Clip> child(new Clip());
	child->number = ++_clipCount;
	child->parent = &clip;
	child->character = placement.character;
	child->depth = placement.depth;
	child->ratio = placement.ratio;
	child->maskDepth = placement.maskDepth;
	child->matrix = placement.matrix;
	child->colors = placement.colors;
	child->name = placement.name;
	clip.children.insert_at(index, child);

	if (placement.character->type == Character::kSprite)
		child->frames = &placement.character->frames;
	if (child->canHaveObject() && child->name.empty())
		child->name = Common::String::format("instance%u", ++_nameCount);
	if (placement.character->type == Character::kEditText) {
		child->text.reset(new TextField(*_movie, placement.character->editText));
		bindText(child);
	}

	if (placement.character->type == Character::kButton) {
		// It goes on for one which was removed
		const bool isTracked = _button && _button->isRemoved && isSameButton(*_button, *child);
		const ButtonState state = isTracked ? _button->buttonState : kButtonIdle;
		if (isTracked)
			_button = child;
		setButtonState(*child, state);
	}

	if (placement.clipActions.size())
		child->clipActions = &placement.clipActions;

	// If scripts have a class for it, they know only later
	const bool needsEvents = child->clipActions || !placement.character->exportName.empty();
	if (needsEvents) {
		getScript();
		queueEvent(child, kEventInitialize);
		queueEvent(child, kEventConstruct);
	}

	if (placement.character->type == Character::kSprite) {
		if (needsEvents && (child->clipActions || child->depth < kScriptDepth))
			queueEvent(child, kEventLoad);
		showFrame(child, 0);
		startSounds(child, 0);
	}

	return child;
}

static bool isSamePlace(const Clip &a, const Clip &b) {
	for (int i = 0; i < 4; i++)
		if (a.colors.factors[i] != b.colors.factors[i] || a.colors.sums[i] != b.colors.sums[i])
			return false;
	return a.matrix.scaleX == b.matrix.scaleX && a.matrix.scaleY == b.matrix.scaleY && a.matrix.skewX == b.matrix.skewX && a.matrix.skewY == b.matrix.skewY
		&& a.matrix.x == b.matrix.x && a.matrix.y == b.matrix.y;
}

// What is still there keeps its state when the timeline goes back
void Player::mergeChildren(Clip &clip, Common::Array<Common::SharedPtr<Clip> > &oldChildren) {
	for (auto &old : oldChildren) {
		const uint index = findChild(clip, old->depth);
		bool isKept = false;
		if (index < clip.children.size()) {
			Common::SharedPtr<Clip> &child = clip.children[index];
			isKept = old->depth == child->depth && old->character == child->character && old->ratio == child->ratio && old->maskDepth == child->maskDepth
				&& (old->frames || old->text || isSamePlace(*old, *child));

			if (isKept) {
				if (!old->isScripted) {
					old->move(child->matrix);
					old->colors = child->colors;
				}

				remove(child);
				child = old;
			}
		}
		if (isKept)
			continue;

		retire(clip, old);
		if (old == _button && index < clip.children.size() && isSameButton(*old, *clip.children[index])) {
			_button = clip.children[index];
			setButtonState(*_button, old->buttonState);
		}
	}
}

void Player::showFrame(const Common::SharedPtr<Clip> &clip, int frame) {
	Common::Array<Common::SharedPtr<Clip> > oldChildren;
	const bool isBack = frame <= clip->frame;
	const int first = isBack ? 0 : clip->frame + 1;

	if (isBack) {
		// Those of scripts and those which leave have nothing to do with the frames
		const uint start = findChild(*clip, 0), end = findChild(*clip, kScriptDepth);
		for (uint i = start; i < end; i++)
			oldChildren.push_back(clip->children[i]);
		clip->children.erase(clip->children.begin() + start, clip->children.begin() + end);
	}

	clip->frame = frame;
	for (; clip == _main && _initFrame <= frame && _initFrame < (int)clip->frames->size(); _initFrame++)
		for (auto &actions : (*clip->frames)[_initFrame].initActions)
			queue(_initQueue, clip, &actions);

	for (int i = first; i <= frame && i < (int)clip->frames->size(); i++) {
		// The actions run in the order in which the file has them and the sprites
		const Frame &current = (*clip->frames)[i];
		uint next = 0;
		for (uint j = 0; j <= current.placements.size(); j++) {
			for (; i == frame && _areActionsEnabled && next < current.actions.size() && current.actionPlaces[next] <= j; next++)
				queue(_queue, clip, &current.actions[next]);
			if (j < current.placements.size())
				place(*clip, current.placements[j]);
		}
	}

	mergeChildren(*clip, oldChildren);
	if (clip == _main && _movie->_editTextFrame >= 0 && frame >= _movie->_editTextFrame)
		_hasEditText = true;
	_changes++;
}

void Player::setPlaying(const Common::SharedPtr<Clip> &clip, bool isPlaying) {
	clip->isPlaying = isPlaying;
	if (!isPlaying && _sounds)
		_sounds->stopStream(clip.get());
}

// shortcut: the frames follow the clock, not the stream. Matters if the clock and the mixer drift apart
void Player::startSounds(const Common::SharedPtr<Clip> &clip, int frame) {
	if (!_sounds || _isMuted || frame < 0 || frame >= (int)clip->frames->size())
		return;
	const Frame &current = (*clip->frames)[frame];
	for (auto &start : current.sounds)
		_sounds->start(start);
	if (clip->isPlaying && !current.streamBlock.empty())
		_sounds->startStream(clip.get(), *clip->frames, frame);
}

void Player::queueActions(const Common::SharedPtr<Clip> &clip, int frame) {
	if (!_areActionsEnabled || frame < 0 || frame >= (int)clip->frames->size())
		return;
	for (auto &actions : (*clip->frames)[frame].actions)
		queue(_queue, clip, &actions);
}

void Player::queue(Common::Array<QueuedAction> &list, const Common::SharedPtr<Clip> &clip, const Code *actions, int event) {
	QueuedAction action;
	action.clip = clip;
	action.actions = actions;
	action.event = event;
	list.push_back(action);
}

void Player::queueEvent(const Common::SharedPtr<Clip> &clip, ClipEvent event) {
	if (_areActionsEnabled)
		queue(event == kEventInitialize || event == kEventConstruct ? _initQueue : _queue, clip, nullptr, event);
}

void Player::goToFrame(const Common::SharedPtr<Clip> &clip, int frame) {
	if (!clip->frames || clip->frames->empty())
		return;

	frame = CLIP<int>(frame, 0, clip->frames->size() - 1);
	if (frame == clip->frame)
		return;	// It has already run its actions
	if (frame != clip->frame + 1 && _sounds)
		_sounds->stopStream(clip.get());
	showFrame(clip, frame);
	startSounds(clip, frame);
}

static void collectClips(const Common::SharedPtr<Clip> &clip, Common::Array<Common::SharedPtr<Clip> > &clips) {
	if (clip->frames)
		clips.push_back(clip);
	for (auto &child : clip->children)
		collectClips(child, clips);
}

static void collectAll(const Common::SharedPtr<Clip> &clip, Common::Array<Common::SharedPtr<Clip> > &clips) {
	clips.push_back(clip);
	for (auto &child : clip->children)
		collectAll(child, clips);
}

static bool isLower(const Common::SharedPtr<Clip> &a, const Common::SharedPtr<Clip> &b) {
	return a->depth < b->depth;
}

static bool isNewer(const Common::SharedPtr<Clip> &a, const Common::SharedPtr<Clip> &b) {
	return a->number > b->number;
}

void Player::step(bool isLooping, bool isMoving) {
	// Sprites which appear in this step show their first frame
	Common::Array<Common::SharedPtr<Clip> > clips;
	collectClips(_main, clips);
	Common::sort(clips.begin(), clips.end(), isNewer);

	for (auto &clip : clips) {
		if (clip->isRemoved || clip->isLeaving)
			continue;
		if (_script && (clip->object || clip->clipActions))
			queueEvent(clip, kEventEnterFrame);
		if (!clip->isPlaying || !isMoving)
			continue;

		if (clip->frame + 1 < (int)clip->frames->size())
			goToFrame(clip, clip->frame + 1);
		else if (clip->frame > 0 && (isLooping || clip != _main))
			goToFrame(clip, 0);
		else
			setPlaying(clip, false);
	}

	runActions();
}

void Player::runTimers() {
	if (!_script || !_areActionsEnabled)
		return;

	_script->step(getTime());

	for (uint i = 0; i < _script->_playingSounds.size(); i++) {
		TargetObject *sound = _script->_playingSounds[i];
		if (_sounds && _sounds->isPlaying(sound->number))
			continue;

		_script->_playingSounds.remove_at(i--);
		_script->callMethod(Value(sound), "onSoundComplete", Values());
	}
	runActions();
}

static Common::SharedPtr<Clip> findShared(const Common::SharedPtr<Clip> &from, const Clip *clip) {
	if (from.get() == clip)
		return from;
	for (auto &child : from->children)
		if (Common::SharedPtr<Clip> found = findShared(child, clip))
			return found;
	return Common::SharedPtr<Clip>();
}

Common::SharedPtr<Clip> Player::getShared(const Clip *clip) const {
	return clip ? findShared(_main, clip) : Common::SharedPtr<Clip>();
}

// Which it is a part of
Common::SharedPtr<Clip> Player::getTimeline(const Clip &clip) const {
	const Clip *timeline = &clip;
	while (timeline && !timeline->frames)
		timeline = timeline->parent;
	return findShared(_main, timeline);
}

void Player::changeButton(const Common::SharedPtr<Clip> &button, ButtonChange change) {
	static const ClipEvent buttonEvents[] = { kEventRollOver, kEventRollOut, kEventPress, kEventRelease, kEventDragOut, kEventDragOver, kEventReleaseOutside, kEventDragOver, kEventDragOut };
	static const ButtonState states[] = { kButtonOverUp, kButtonIdle, kButtonOverDown, kButtonOverUp, kButtonOutDown, kButtonOverDown, kButtonIdle, kButtonOverDown, kButtonIdle };
	if (button->frames) {
		static const char *const labels[] = { "_up", "_over", "_down", "_over" };
		button->buttonState = states[change];

		const int frame = _movie->findLabel(*button->frames, labels[button->buttonState]);
		if (frame >= 0) {
			setPlaying(button, false);
			goToFrame(button, frame);
		}

		queueEvent(button, buttonEvents[change]);
		_button = button->buttonState == kButtonIdle ? Common::SharedPtr<Clip>() : button;
		return;
	}

	setButtonState(*button, states[change]);
	if (_sounds && !_isMuted && change < ARRAYSIZE(button->character->buttonSounds))
		_sounds->start(button->character->buttonSounds[change]);
	const Common::SharedPtr<Clip> timeline = getTimeline(*button);
	for (auto &action : button->character->buttonActions) {
		if (!_areActionsEnabled || !timeline || !(action.conditions & 1 << change))
			continue;

		queue(_queue, timeline, &action.actions);
	}

	if (_script && button->object)
		queueEvent(button, buttonEvents[change]);
	_button = button->buttonState == kButtonIdle ? Common::SharedPtr<Clip>() : button;
}

void Player::trackMouse(const Common::SharedPtr<Clip> &button, bool isDown) {
	if (!hasButton())
		_button.reset();

	// When one is left, the next one can begin
	for (int i = 0; i < 2; i++) {
		const Common::SharedPtr<Clip> current = _button;
		const bool isSame = current == button;

		if (!current) {
			if (button && (!isDown || isMenu(*button)))
				changeButton(button, isDown ? kIdleToOverDown : kIdleToOverUp);
			break;
		}

		if (current->buttonState == kButtonOverUp) {
			if (!isSame)
				changeButton(current, kOverUpToIdle);
			else if (isDown)
				changeButton(current, kOverUpToOverDown);
		} else if (current->buttonState == kButtonOverDown) {
			if (!isSame)
				changeButton(current, isMenu(*current) ? kOverDownToIdle : kOverDownToOutDown);
			else if (!isDown)
				changeButton(current, kOverDownToOverUp);
		} else if (isSame) {
			changeButton(current, kOutDownToOverDown);
		} else if (!isDown) {
			changeButton(current, kOutDownToIdle);
		}

		if (_button)
			break;
	}

	runActions();
}

Common::SharedPtr<Clip> Player::findClip(const Common::SharedPtr<Clip> &from, const Common::String &path) {
	Common::Array<Common::SharedPtr<Clip> > clips;
	collectClips(_main, clips);
	const Clip *clip = path.hasPrefix("/") ? _main.get() : from.get();

	// A dot separates names, two of them are the one above
	Common::String name;
	for (uint i = 0; i <= path.size() && clip; i++) {
		const char c = i < path.size() ? path[i] : '/';
		if (c != '/' && (c != '.' || name == "." || (name.empty() && i + 1 < path.size() && path[i + 1] == '.'))) {
			name += c;
			continue;
		}

		if (name == ".." || name.equalsIgnoreCase("_parent")) {
			do
				clip = clip->parent;	// Buttons do not count
			while (clip && !clip->frames);
		} else if (name.equalsIgnoreCase("_root") || name.equalsIgnoreCase("_level0")) {
			clip = _main.get();
		} else if (!name.empty() && !name.equalsIgnoreCase("this")) {
			const Clip *found = nullptr;
			for (auto &child : clip->children)
				if (!found && child->name.equalsIgnoreCase(name))
					found = child.get();

			clip = found;
		}

		name.clear();
	}

	for (auto &it : clips)
		if (it.get() == clip)
			return it;

	return Common::SharedPtr<Clip>();
}

void Player::runActions() {
	if (_isRunning)
		return;

	_isRunning = true;
	uint count = 0, first = 0;
	while ((!_initQueue.empty() || first < _queue.size()) && count++ < kMaxQueuedActions) {
		const bool isInit = !_initQueue.empty();
		const QueuedAction action = isInit ? _initQueue[0] : _queue[first++];

		if (isInit)
			_initQueue.remove_at(0);
		if (action.clip->isRemoved)
			continue;

		if (action.actions && !action.clip->isLeaving)
			getScript().run(action.clip, *action.actions);
		else if (!action.actions && (!action.clip->isLeaving || kLastEvents & 1 << action.event))
			sendEvent(action.clip, (ClipEvent)action.event);
	}

	for (uint i = 0; i < _leaving.size(); i++) {
		const Common::SharedPtr<Clip> clip = _leaving[i];
		remove(clip);
		for (uint j = 0; clip->parent && j < clip->parent->children.size(); j++)
			if (clip->parent->children[j] == clip)
				clip->parent->children.remove_at(j--);
	}

	_leaving.clear();
	_queue.clear();
	_initQueue.clear();
	_isRunning = false;
	if (_script)
		_script->collect();
}

void Player::sendEvent(const Common::SharedPtr<Clip> &clip, ClipEvent event) {
	Script &script = getScript();
	if (event == kEventConstruct && script._version >= 6 && clip->character && !clip->character->exportName.empty())
		construct(clip);
	for (uint i = 0; clip->clipActions && i < clip->clipActions->size(); i++)
		if ((*clip->clipActions)[i].events & 1 << event)
			script.run(clip, (*clip->clipActions)[i].actions);
	if (event == kEventLoad)
		clip->isLoaded = true;

	// Keys only go to who has the focus
	if (script._version >= 6 && eventNames[event] && event != kEventKeyDown && event != kEventKeyUp)
		script.callHandler(clip, eventNames[event]);
}

// If scripts have registered a class for this character
void Player::construct(const Common::SharedPtr<Clip> &clip) {
	Script &script = getScript();
	Object *function = script._classes.getValOrDefault(clip->character->exportName, nullptr);
	if (!function)
		return;

	Object *object = script.getClipObject(clip);
	const Value prototype = script.get(function, "prototype");
	object->prototype = prototype.object;
	script.call(Value(function), Value(object), Values(), prototype.object);
}

// To all sprites, and to those who listen to Mouse or Key
void Player::sendToAll(ClipEvent event, const char *source) {
	if (!_script || !_areActionsEnabled)
		return;

	Common::Array<Common::SharedPtr<Clip> > clips;
	collectClips(_main, clips);
	for (auto &clip : clips)
		if (clip->object || clip->clipActions)
			queueEvent(clip, event);

	runActions();
	Values args;
	args.push_back(eventNames[event]);
	_script->callMethod(_script->get(_script->_global, source), "broadcastMessage", args);
	runActions();
}

void Player::setMouse(const Common::Point32 &place, bool isDown) {
	const bool isMoved = _mouse != place, isChanged = _isMouseDown != isDown;
	_mouse = place;
	_isMouseDown = isDown;
	if (isMoved) {
		moveDragged();
		sendToAll(kEventMouseMove, "Mouse");
	}

	if (isChanged)
		sendToAll(isDown ? kEventMouseDown : kEventMouseUp, "Mouse");
}

// As the actions count them
static int getKeyNumber(int code, int ascii) {
	static const byte codes[] = { 37, 39, 36, 35, 45, 46, 0, 8, 0, 0, 0, 0, 13, 38, 40, 33, 34, 9, 27 };
	for (int i = 0; i < ARRAYSIZE(codes); i++)
		if (codes[i] == code)
			return i + 1;
	return ascii;
}

void Player::pressKey(int code, int ascii, bool isDown) {
	if (isDown)
		_keys[code] = true;
	else
		_keys.erase(code);

	_keyCode = code;
	_keyAscii = ascii;
	const int number = getKeyNumber(code, ascii);
	Common::Array<Common::SharedPtr<Clip> > clips;
	if (isDown && number && _areActionsEnabled)
		collectAll(_main, clips);

	for (auto &clip : clips) {
		for (uint i = 0; clip->clipActions && i < clip->clipActions->size(); i++)
			if (((*clip->clipActions)[i].events & 1 << kEventKeyPress) && (*clip->clipActions)[i].key == number)
				queue(_queue, clip, &(*clip->clipActions)[i].actions);
		if (!clip->character || clip->character->type != Character::kButton)
			continue;
		for (auto &action : clip->character->buttonActions)
			if (action.conditions >> 9 == number)
				queue(_queue, getTimeline(*clip), &action.actions);
	}

	runActions();
	sendToAll(isDown ? kEventKeyDown : kEventKeyUp, "Key");
}

bool Player::isMenu(const Clip &clip) {
	const Value value = clip.object ? _script->get(clip.object, "trackAsMenu") : Value();
	return value.type ? _script->toBoolean(value) : clip.character && clip.character->isMenu;
}

// Also sprites are buttons if they have an event or a function for the mouse
bool Player::isButton(const Clip &clip) {
	if (clip.object) {
		const Value isEnabled = _script->get(clip.object, "enabled");
		if (isEnabled.type && !_script->toBoolean(isEnabled))
			return false;
	}

	if (clip.character && clip.character->type == Character::kButton)
		return true;
	if (!clip.frames || &clip == _main.get())
		return false;

	uint32 events = 0;
	for (uint i = 0; clip.clipActions && i < clip.clipActions->size(); i++)
		events |= (*clip.clipActions)[i].events;
	for (int event = kEventPress; event <= kEventDragOut; event++)
		if ((events & 1 << event) || (clip.object && _script->_version >= 6 && _script->has(clip.object, eventNames[event])))
			return true;

	return false;
}

Common::Array<Common::SharedPtr<Clip> > Player::getQueuedClips() const {
	Common::Array<Common::SharedPtr<Clip> > clips;
	for (auto &action : _queue)
		clips.push_back(action.clip);
	for (auto &action : _initQueue)
		clips.push_back(action.clip);
	return clips;
}

Common::String Player::getPath(const Common::SharedPtr<Clip> &clip, bool hasSlashes) const {
	Common::String path;
	for (const Clip *it = clip.get(); it->parent; it = it->parent)
		path = (hasSlashes ? "/" : ".") + it->name + path;
	return hasSlashes ? path.empty() ? "/" : path : "_level0" + path;
}

int Player::findFrame(const Common::SharedPtr<Clip> &clip, const Common::String &name) const {
	if (!clip->frames)
		return -1;
	const int frame = _movie->findLabel(*clip->frames, name);
	const double number = frame < 0 ? parseNumber(name, 5) : 0;
	return frame >= 0 ? frame : number >= 1 ? (int)MIN<double>(number, 65536) - 1 : -1;
}

Common::SharedPtr<Clip> Player::attach(const Common::SharedPtr<Clip> &parent, const Character &character, const Common::String &name, int depth, const Value &properties) {
	if (depth < -kScriptDepth || depth > 2130690045 || !parent->frames)
		return Common::SharedPtr<Clip>();

	Placement placement;
	placement.depth = depth + kScriptDepth;
	place(*parent, placement);	// Nothing, so that the place is free
	placement.flags = Placement::kCharacter;
	placement.character = &character;
	placement.name = name;

	const Common::SharedPtr<Clip> clip = place(*parent, placement);
	if (!clip)
		return clip;

	Script &script = getScript();
	Object *object = script.getClipObject(clip);
	Common::StringArray names;
	if (properties.object)
		script.listNames(properties.object, names);
	for (uint i = names.size(); i > 0; i--)
		script.set(object, names[i - 1], script.get(properties.object, names[i - 1]));

	// The script goes on with the finished object
	for (uint i = 0; i < _initQueue.size(); i++) {
		if (_initQueue[i].clip != clip)
			continue;

		const int event = _initQueue[i].event;
		_initQueue.remove_at(i--);
		sendEvent(clip, (ClipEvent)event);
	}

	// Only if its class has one, not if the script sets it afterwards
	if (script._version >= 6 && script.has(object, eventNames[kEventLoad]))
		queueEvent(clip, kEventLoad);
	_changes++;

	return clip;
}

// It stays, without its contents
void Player::empty(const Common::SharedPtr<Clip> &clip) {
	static const Timeline nothing;
	setPlaying(clip, false);
	const Common::Array<Common::SharedPtr<Clip> > children = clip->children;
	clip->children.clear();
	for (auto &child : children)
		retire(*clip, child);

	clip->frames = &nothing;
	clip->drawing.reset();
	_changes++;
}

Common::SharedPtr<Clip> Player::duplicate(const Common::SharedPtr<Clip> &clip, const Common::String &name, int depth) {
	if (!clip->parent || !clip->character)
		return Common::SharedPtr<Clip>();

	const Common::SharedPtr<Clip> copy = attach(getShared(clip->parent), *clip->character, name, depth - kScriptDepth, Value());
	if (!copy)
		return copy;

	copy->move(clip->matrix);
	copy->colors = clip->colors;
	copy->ratio = clip->ratio;
	copy->clipActions = clip->clipActions;
	if (clip->drawing)
		copy->drawing.reset(new Drawing(*clip->drawing));

	return copy;
}

void Player::removeClip(const Common::SharedPtr<Clip> &clip) {
	if (!clip->parent || clip->depth < kScriptDepth)
		return;
	Placement placement;
	placement.depth = clip->depth;
	place(*clip->parent, placement);
	_changes++;
}

void Player::changeDepth(const Common::SharedPtr<Clip> &clip, int depth) {
	if (!clip->parent || depth < 0 || clip->depth == depth)
		return;

	Common::Array<Common::SharedPtr<Clip> > &children = clip->parent->children;
	const Common::SharedPtr<Clip> kept = clip;
	const uint other = findChild(*clip->parent, depth);
	if (other < children.size() && children[other]->depth == depth)
		children[other]->depth = clip->depth;
	kept->depth = depth;
	Common::sort(children.begin(), children.end(), isLower);
	_changes++;
}

Transform Player::getGlobalTransform(const Clip &clip) const {
	Transform transform = clip.matrix;
	for (const Clip *parent = clip.parent; parent; parent = parent->parent)
		transform.concat(parent->matrix);
	return transform;
}

struct Bounds {
	void add(const Common::Rect32 &area, const Transform &transform) {
		const Common::Point32 corners[] = { Common::Point32(area.left, area.top), Common::Point32(area.right, area.top), Common::Point32(area.left, area.bottom), Common::Point32(area.right, area.bottom) };
		for (auto &corner : corners) {
			const Common::Point32 point = transform.apply(corner, 0x3ffffff);
			rect = hasPoints ? Common::Rect32(MIN(rect.left, point.x), MIN(rect.top, point.y), MAX(rect.right, point.x), MAX(rect.bottom, point.y)) : Common::Rect32(point.x, point.y, point.x, point.y);
			hasPoints = true;
		}
	}

	void add(const Clip &clip, const Transform &transform) {
		if (clip.character && clip.character->canBeDrawn())
			add(clip.character->shape.bounds, transform);
		if (clip.text)
			add(clip.text->getBounds(), transform);
		if (clip.drawing && clip.drawing->hasBounds)
			add(clip.drawing->shape.bounds, transform);

		for (auto &child : clip.children) {
			Transform own = child->matrix;
			own.concat(transform);
			add(*child, own);
		}
	}

	Common::Rect32 rect;
	bool hasPoints = false;
};

Common::Rect32 Player::getClipBounds(const Clip &clip, const Transform &transform) const {
	Bounds bounds;
	bounds.add(clip, transform);
	return bounds.rect;
}

bool Player::isClipAt(const Common::SharedPtr<Clip> &clip, const Common::Point32 &place) {
	// One pixel is enough, it begins at this place
	const double scale = 4.0 / kTwips;
	Transform transform = clip->parent ? getGlobalTransform(*clip->parent) : Transform(), toPixel(scale, 0, 0, scale);
	toPixel.dx = -place.x * scale;
	toPixel.dy = -place.y * scale;
	transform.concat(toPixel);

	Raster raster(1, 1, 4);
	Common::SharedPtr<Clip> hit;
	return hitClip(raster, clip, transform, 0, 0, false, hit);
}

// The variable of a text: a path with dots, or with slashes and a colon
void Player::bindText(const Common::SharedPtr<Clip> &clip, bool isNew) {
	const Common::String &path = clip->text->_style.variable;
	clip->textTarget.reset();
	if (path.empty())
		return;
	if (Common::find(_textFields.begin(), _textFields.end(), clip) == _textFields.end())
		_textFields.push_back(clip);

	const uint32 end = path.findLastOf(".:");
	const Common::SharedPtr<Clip> timeline = getTimeline(*clip);
	const Common::SharedPtr<Clip> target = end == Common::String::npos ? timeline : findClip(timeline, path.substr(0, MAX<uint32>(end, 1)));
	if (!target)
		return;

	clip->textTarget = target;
	clip->textVariable = path.substr(end == Common::String::npos ? 0 : end + 1);
	Script &script = getScript();
	if (script.has(script.getClipObject(target), clip->textVariable))
		changeVariable(target, clip->textVariable);
	else if (isNew)
		sendTextToVariable(clip);
}

void Player::changeVariable(const Common::SharedPtr<Clip> &clip, const Common::String &name) {
	for (uint i = 0; i < _textFields.size(); i++) {
		const Common::SharedPtr<Clip> field = _textFields[i];
		if (field->isRemoved) {
			_textFields.remove_at(i--);
			continue;
		}

		if (field->textTarget != clip || !Script::compareNames(field->textVariable, name, _script->isExact()))
			continue;

		const Common::U32String text = decodeText(_script->_version, _script->toString(_script->get(_script->getClipObject(clip), name)));
		if (field->text->_style.isHTML)
			field->text->setHTML(text);
		else
			field->text->setText(text);

		_changes++;
	}
}

void Player::sendTextToVariable(const Common::SharedPtr<Clip> &clip) {
	if (!clip->textTarget)
		return;
	const Common::SharedPtr<Clip> target = clip->textTarget;
	const Common::U32String text = clip->text->_style.isHTML ? clip->text->getHTML() : clip->text->getText();
	clip->textTarget.reset();	// It knows already
	_script->set(_script->getClipObject(target), clip->textVariable, encodeText(_script->_version, text));
	clip->textTarget = target;
}

void Player::startDrag(const Common::SharedPtr<Clip> &clip, bool isCentered, const Common::Rect32 *limits) {
	_dragged = clip;
	const Common::Point32 mouse = clip->parent ? getMouse(*clip->parent) : _mouse;
	_dragOffset = isCentered ? Common::Point32() : Common::Point32(clip->matrix.x - mouse.x, clip->matrix.y - mouse.y);
	_isDragLimited = limits != nullptr;
	if (limits)
		_dragLimits = *limits;
	moveDragged();
}

void Player::moveDragged() {
	if (!_dragged || _dragged->isRemoved)
		return;

	const Common::Point32 mouse = _dragged->parent ? getMouse(*_dragged->parent) : _mouse;
	Common::Point32 place(mouse.x + _dragOffset.x, mouse.y + _dragOffset.y);
	if (_isDragLimited) {
		place.x = CLIP(place.x, _dragLimits.left, _dragLimits.right);
		place.y = CLIP(place.y, _dragLimits.top, _dragLimits.bottom);
	}

	_dragged->matrix.x = place.x;
	_dragged->matrix.y = place.y;
	_dragged->isScripted = true;
	_changes++;
}

// shortcut: only those of this sprite, others are also silent in the original
void Player::stopSounds() {
	if (_sounds)
		_sounds->stop();
}

uint Player::startSound(const Character &sound, double offset, int loops, int volume, int pan, TargetObject *object) {
	if (!_sounds || _isMuted)
		return 0;

	SoundStart start;
	start.sound = &sound.sound;
	start.start = (uint32)CLIP<double>(offset * 44100, 0, 0x7fffffff);
	start.loops = loops;

	const uint number = _sounds->start(start);
	_sounds->setVolume(number, volume, pan);
	Common::Array<TargetObject *> &playing = _script->_playingSounds;
	if (number && Common::find(playing.begin(), playing.end(), object) == playing.end())
		playing.push_back(object);

	return number;
}

void Player::openLink(const Common::String &url, const Common::String &window) {
	_links.push_back(url);
	_links.push_back(window);
}

uint32 Player::getTime() const {
	return g_system->getMillis() - _startTime;
}

Common::Rect32 Player::makeRect(double left, double top, double right, double bottom) {
	const int sides[] = { limitPlace(left * kTwips, 0x3ffffff), limitPlace(top * kTwips, 0x3ffffff), limitPlace(right * kTwips, 0x3ffffff), limitPlace(bottom * kTwips, 0x3ffffff) };
	return Common::Rect32(MIN(sides[0], sides[2]), MIN(sides[1], sides[3]), MAX(sides[0], sides[2]), MAX(sides[1], sides[3]));
}

// Numbers between those of two shapes, ratio is a part of 65536
static uint32 mixColors(uint32 from, uint32 to, uint16 ratio) {
	uint32 color = 0;
	for (int shift = 24; shift >= 0; shift -= 8) {
		const int first = from >> shift & 0xff, second = to >> shift & 0xff;
		color = color << 8 | (first + multiplyFixed(second - first, ratio));
	}
	return color;
}

static Common::Point32 mixPoints(const Common::Point32 &from, const Common::Point32 &to, uint16 ratio) {
	return Common::Point32(from.x + multiplyFixed(to.x - from.x, ratio), from.y + multiplyFixed(to.y - from.y, ratio));
}

static double mixFactors(double from, double to, uint16 ratio) {
	return from + Transform::roundTo((to - from) * ratio / 65536);
}

static Common::SWFFillStyle mixFills(const Common::SWFFillStyle &from, const Common::SWFFillStyle &to, uint16 ratio) {
	Common::SWFFillStyle style = from;
	style.color = mixColors(from.color, to.color, ratio);
	for (uint i = 0; i < style.stops.size(); i++) {
		style.stops[i].ratio = from.stops[i].ratio + multiplyFixed(to.stops[i].ratio - from.stops[i].ratio, ratio);
		style.stops[i].color = mixColors(from.stops[i].color, to.stops[i].color, ratio);
	}

	if (style.isGradient()) {	// The original leaves bitmaps where they are
		const Common::SWFMatrix &a = from.matrix, &b = to.matrix;
		style.matrix.scaleX = mixFactors(a.scaleX, b.scaleX, ratio);
		style.matrix.scaleY = mixFactors(a.scaleY, b.scaleY, ratio);
		style.matrix.skewX = mixFactors(a.skewX, b.skewX, ratio);
		style.matrix.skewY = mixFactors(a.skewY, b.skewY, ratio);
		style.matrix.x = a.x + multiplyFixed(b.x - a.x, ratio);
		style.matrix.y = a.y + multiplyFixed(b.y - a.y, ratio);
	}

	return style;
}

uint Player::addFill(Raster &raster, const Common::SWFFillStyle &style, const Transform &transform, const ColorTransform &colors) {
	if (style.isGradient())
		return raster.addGradient(style, transform, colors);
	const Bitmap *bitmap = style.isBitmap() ? _movie->findBitmap(style.bitmapId) : nullptr;
	if (bitmap)
		return raster.addBitmap(*bitmap, style, transform, colors, _movie->_frames.size() == 1);	// Others have no time for it
	return raster.addColor(style.isBitmap() ? 0xffff0000 : colors.apply(style.color));	// The original shows missing ones in red
}

void Player::drawShape(Raster &raster, const Common::SWFShape &shape, const Common::SWFShape *endShape, uint16 ratio, const Transform &transform, const ColorTransform &colors, uint mask) {
	Common::Array<ShapeSegment> ends;
	for (uint i = 0; endShape && i < endShape->layers[0].paths.size(); i++) {
		const Common::SWFPath &path = endShape->layers[0].paths[i];
		Common::Point32 from = path.from;
		for (auto &edge : path.edges) {
			ends.push_back(transform.apply(makeSegment(from, edge.control, edge.to, !edge.isCurve)));
			from = edge.to;
		}
	}

	uint edges = 0;
	for (auto &layer : shape.layers) {
		Common::Array<uint> fills(1), lines(1);
		Common::Array<int> widths(1);
		for (uint i = 0; i < layer.fills.size(); i++)
			fills.push_back(mask ? mask : addFill(raster, endShape ? mixFills(layer.fills[i], endShape->layers[0].fills[i], ratio) : layer.fills[i], transform, colors));

		for (uint i = 0; i < layer.lines.size(); i++) {
			const Common::SWFLineStyle &from = layer.lines[i], &to = endShape ? endShape->layers[0].lines[i] : from;
			widths.push_back(transform.getThickness(from.width + multiplyFixed(to.width - from.width, ratio)));
			const bool isShown = !mask && (!endShape || widths.back());
			lines.push_back(isShown ? raster.addColor(colors.apply(mixColors(from.color, to.color, ratio))) : 0);
		}

		ShapeCurve stroke;
		uint strokeLine = 0;
		Common::Point32 strokeEnd;
		for (auto &path : layer.paths) {
			if (stroke.size() && (path.line != strokeLine || path.from != strokeEnd)) {
				raster.addStroke(stroke, widths[strokeLine], lines[strokeLine]);
				stroke.clear();
			}

			strokeLine = path.line < lines.size() ? path.line : 0;
			const uint fill0 = path.fill0 < fills.size() ? fills[path.fill0] : 0, fill1 = path.fill1 < fills.size() ? fills[path.fill1] : 0;
			Common::Point32 from = path.from;
			for (auto &edge : path.edges) {
				ShapeSegment segment = transform.apply(makeSegment(from, edge.control, edge.to, !edge.isCurve));
				if (edges < ends.size()) {
					const ShapeSegment &end = ends[edges++];
					segment = makeSegment(mixPoints(segment.from, end.from, ratio), mixPoints(segment.control, end.control, ratio),
						mixPoints(segment.to, end.to, ratio), segment.isLine && end.isLine);
				}

				if (fill0 || fill1)
					raster.addEdge(segment, fill0 ? fill0 : fill1, fill0 ? fill1 : 0);
				if (strokeLine && lines[strokeLine])
					stroke.push_back(segment);
				from = edge.to;
			}

			strokeEnd = from;
		}

		if (stroke.size())
			raster.addStroke(stroke, widths[strokeLine], lines[strokeLine]);
	}
}

void Player::drawText(Raster &raster, const Common::Array<TextRun> &runs, const Transform &own, const ColorTransform &colors, uint mask) {
	uint paint = mask;
	for (auto &run : runs) {
		if (run.hasNewColor && !mask)
			paint = raster.addColor(colors.apply(run.color));
		if (!run.font || !paint)
			continue;

		const double scale = (double)run.height / run.font->glyphHeight;
		Transform place(scale, 0, 0, scale);
		place.dx = run.place.x;
		place.dy = run.place.y;

		for (auto &glyph : run.glyphs) {
			Transform toPicture = place;
			toPicture.concat(own);
			place.dx += glyph.width;
			if (glyph.index >= run.font->glyphs.size())
				continue;

			for (auto &path : run.font->glyphs[glyph.index].layers[0].paths) {
				Common::Point32 from = path.from;
				for (auto &edge : path.edges) {
					if ((path.fill0 != 0) != (path.fill1 != 0))
						raster.addGlyphEdge(toPicture.apply(makeSegment(from, edge.control, edge.to, !edge.isCurve)), paint);
					from = edge.to;
				}
			}
		}
	}
}

void Player::drawCharacter(Raster &raster, const Character &character, uint16 ratio, const Transform &transform, const ColorTransform &colors, uint mask) {
	if (character.type == Character::kText) {
		Transform own = character.textMatrix;
		own.concat(transform);
		drawText(raster, character.runs, own, colors, mask);
	} else if (character.canBeDrawn())
		drawShape(raster, character.shape, character.type == Character::kMorphShape ? &character.endShape : nullptr, ratio, transform, colors, mask);
}

static void addRect(Raster &raster, const Common::Rect32 &rect, const Transform &transform, uint paint, bool isLine) {
	const Common::Point32 corners[] = { Common::Point32(rect.left, rect.top), Common::Point32(rect.left, rect.bottom), Common::Point32(rect.right, rect.bottom), Common::Point32(rect.right, rect.top) };
	ShapeCurve line;
	for (int i = 0; i < 4; i++) {
		line.push_back(transform.apply(makeSegment(corners[i], corners[i], corners[(i + 1) % 4], true)));
		if (!isLine)
			raster.addEdge(line.back(), paint);
	}

	if (isLine)
		raster.addStroke(line, transform.getThickness(1), paint);
}

void Player::drawTextField(Raster &raster, TextField &field, const Transform &transform, const ColorTransform &colors, uint mask) {
	const EditText &style = field._style;
	const Common::Rect32 bounds = field.getBounds();
	if (style.hasBackground)
		addRect(raster, bounds, transform, mask ? mask : raster.addColor(colors.apply(style.backgroundColor)), false);
	if (style.hasBorder && !mask)
		addRect(raster, bounds, transform, raster.addColor(colors.apply(style.borderColor)), true);

	Transform own;
	own.dx = field.getOffset().x;
	own.dy = field.getOffset().y;
	own.concat(transform);
	const bool isCut = !mask && (field.getTextWidth() + 2 * TextField::kMargin > bounds.width() || field.getTextHeight() + 2 * TextField::kMargin > bounds.height());
	const uint outerMask = raster.getMask(), ownMask = isCut ? raster.addMask() : 0;

	if (isCut) {
		addRect(raster, bounds, transform, ownMask, false);
		raster.setMask(ownMask);
	}
	drawText(raster, field.getRuns(), own, colors, mask);
	raster.setMask(outerMask);
}

// Without its children
void Player::drawContent(Raster &raster, const Clip &clip, const Transform &transform, const ColorTransform &colors, uint mask) {
	if (clip.character)
		drawCharacter(raster, *clip.character, clip.ratio, transform, colors, mask);
	if (clip.drawing)
		drawShape(raster, clip.drawing->shape, nullptr, 0, transform, colors, mask);
	if (clip.text)
		drawTextField(raster, *clip.text, transform, colors, mask);
}

// With a mask it is no picture, but the place where the others are seen
void Player::drawClip(Raster &raster, const Clip &clip, const Transform &transform, ColorTransform colors, uint mask) {
	if (!mask && (!clip.isVisible || clip.isMask))
		return;

	const uint outerMask = raster.getMask();

	if (!mask && clip.mask && !clip.mask->isRemoved && clip.mask->parent) {
		const uint ownMask = raster.addMask();
		Transform toPicture = getGlobalTransform(*clip.mask->parent);
		toPicture.concat(_view);
		drawClip(raster, *clip.mask, toPicture, ColorTransform(), ownMask);
		raster.setMask(ownMask);
	}

	Transform own = clip.matrix;
	own.concat(transform);
	colors.concat(clip.colors);
	drawContent(raster, clip, own, colors, mask);

	for (uint i = 0; i < clip.children.size();) {
		if (mask)
			drawClip(raster, *clip.children[i++], own, colors, mask);
		else
			i = drawChild(raster, clip, i, own, colors);
	}

	raster.setMask(outerMask);
}

// Draws one child, together with those which it masks. Returns the next one
uint Player::drawChild(Raster &raster, const Clip &parent, uint index, const Transform &transform, const ColorTransform &colors) {
	const Clip &child = *parent.children[index++];
	if (!child.maskDepth) {
		drawClip(raster, child, transform, colors);
		return index;
	}

	// The first players only had shapes and texts as masks
	if (!child.character->canBeDrawn() && g_director->getVersion() < 900)
		return index;

	const uint outerMask = raster.getMask(), mask = raster.addMask();
	raster.setMask(mask);
	while (index < parent.children.size() && parent.children[index]->depth <= child.maskDepth)
		index = drawChild(raster, parent, index, transform, colors);
	raster.setMask(outerMask);
	drawClip(raster, child, transform, colors, mask);

	return index;
}

// The last one which is hit covers the others. A clip on its way with a mask is only reached through that
bool Player::hitClip(Raster &raster, const Common::SharedPtr<Clip> &clip, Transform transform, int x, int y, bool isForButtons, Common::SharedPtr<Clip> &hit) {
	Transform own = clip->matrix;
	own.concat(transform);
	const ColorTransform colors;
	if (!isForButtons) {
		drawContent(raster, *clip, own, colors, 0);
		if (raster.takeHit(x, y))
			hit = clip;
	} else if (!clip->isVisible) {
		return hit;
	} else if (isButton(*clip) && clip->frames) {
		// What is in it hears nothing of the mouse
		const Common::SharedPtr<Clip> other = clip->object ? _script->toClip(_script->get(clip->object, "hitArea")) : Common::SharedPtr<Clip>();
		Transform toPicture = other && other->parent ? getGlobalTransform(*other->parent) : Transform();
		toPicture.concat(_view);

		Common::SharedPtr<Clip> part;
		if (other ? hitClip(raster, other, toPicture, x, y, false, part) : hitClip(raster, clip, transform, x, y, false, part))
			hit = clip;

		return hit;
	} else if (clip->character && isButton(*clip)) {
		for (auto &part : clip->character->parts) {
			if (!(part.states & kButtonHitArea) || !part.placement.character)
				continue;

			Transform area = part.placement.matrix;
			area.concat(own);
			drawCharacter(raster, *part.placement.character, 0, area, colors, 0);

			if (raster.takeHit(x, y)) {
				hit = clip;
				break;
			}
		}
	}

	for (uint i = 0; i < clip->children.size();) {
		const Clip &child = *clip->children[i];
		if (!child.maskDepth) {
			hitClip(raster, clip->children[i++], own, x, y, isForButtons, hit);
			continue;
		}

		Transform mask = child.matrix;
		mask.concat(own);

		drawContent(raster, child, mask, colors, 0);
		i++;
		if (!raster.takeHit(x, y))
			while (i < clip->children.size() && clip->children[i]->depth <= child.maskDepth)
				i++;
	}

	return hit;
}

Common::SharedPtr<Clip> Player::findButton(Raster &raster, const Transform &transform, int x, int y) {
	Common::SharedPtr<Clip> hit;
	_view = transform;
	hitClip(raster, _main, transform, x, y, true, hit);
	return hit;
}

bool Player::isHit(Raster &raster, const Transform &transform, int x, int y) {
	Common::SharedPtr<Clip> hit;
	_view = transform;
	hitClip(raster, _main, transform, x, y, false, hit);
	return hit;
}

void Player::draw(Raster &raster, const Transform &transform, const ColorTransform &colors) {
	_view = transform;
	drawClip(raster, *_main, transform, colors);
}

} // End of namespace Flash

} // End of namespace Director
