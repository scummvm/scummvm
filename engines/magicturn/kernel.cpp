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
#include "common/random.h"
#include "common/textconsole.h"
#include "common/util.h"

#include "magicturn/detection.h"
#include "magicturn/game.h"
#include "magicturn/script.h"

// The functions that the scripts can call. The arguments are on the stack, so they have to be popped in reverse order.
// The ones that the games have in common are in Interpreter.

namespace MagicTurn {

#define KERNEL(name) {#name, &Script::kernel##name}
#define KERNEL_UNUSED(name) {name, nullptr}

const Script::KernelFunction Script::kKernelFunctions[] = {
	KERNEL_UNUSED("Sin0"),
	KERNEL(Sin),
	KERNEL(Cos),
	KERNEL(Abs),
	KERNEL_UNUSED("GetTurn"),
	KERNEL(ExitMessage),
	KERNEL_UNUSED("Exit"),
	KERNEL(CreateText),
	KERNEL(DeleteText),
	KERNEL(SetTextColor),
	KERNEL(GetTextLength),
	KERNEL(GetTextSpeaker),
	KERNEL_UNUSED("GetClockMinutes"),
	KERNEL_UNUSED("GetClockHours"),
	KERNEL(MakeColor),
	KERNEL(GetLastKey),
	KERNEL(System),
	KERNEL(CameraFollowsPlayer),
	KERNEL(CreateObject),
	KERNEL(SetPosition),
	KERNEL(AddPosition),
	KERNEL(MoveObject),
	KERNEL(MoveForward),
	KERNEL(SetAngles),
	KERNEL(RotateObject),
	KERNEL(GetX),
	KERNEL(GetY),
	KERNEL(GetZ),
	KERNEL(GetPosition),
	KERNEL(GetHeading),
	KERNEL(GetPitch),
	KERNEL(GetRoll),
	KERNEL(GetAngles),
	KERNEL(DeleteObject),
	KERNEL(PlayerControl),
	KERNEL(SetVisible),
	KERNEL_UNUSED("IsVisible"),
	KERNEL(LookAt),
	KERNEL(LookAtSlowly),
	KERNEL(IsKeyDown),
	KERNEL(Sqrt),
	KERNEL_UNUSED("DebugMessage"),
	KERNEL(Distance),
	KERNEL(CreateLine),
	KERNEL(DeleteLines),
	KERNEL(ToInt),
	KERNEL(ToFloat),
	KERNEL(GetPathNumber),
	KERNEL_UNUSED("SetPathNumber"),
	KERNEL_UNUSED("SavePaths"),
	KERNEL(GetPathSize),
	KERNEL_UNUSED("CopyVariables"),
	KERNEL(PlaceOnPath),
	KERNEL(GetPathLength),
	KERNEL(SetAnimation),
	KERNEL_UNUSED("GetAnimation"),
	KERNEL(AnimationFrame),
	KERNEL(GetPathValue),
	KERNEL(GetObjectKind),
	KERNEL(Atan2),
	KERNEL(IsProcessRunning),
	KERNEL_UNUSED("IsPointInBox"),
	KERNEL(IsObjectInBox),
	KERNEL(IsPathInView),
	KERNEL(Random),
	KERNEL(GetTextSound),
	KERNEL(AttachObject),
	KERNEL(PlaySound),
	KERNEL(Music)
};

#undef KERNEL
#undef KERNEL_UNUSED

/** The last argument of kernelSystem() */
enum SystemCall {
	kSystemFrameCount = 4,
	kSystemMouseX = 5,
	kSystemMouseY = 6,
	kSystemMouseButtons = 7,
	kSystemMouseMoved = 8,
	kSystemFastForwardOn = 9,
	kSystemFastForwardOff = 10,
	kSystemMetal = 11,
	kSystemNoiseEffect = 12,
	kSystemMaxSpeed = 14,
	kSystemPushPlayer = 15,
	kSystemMouseSensitivity = 16,
	kSystemSetMouse = 17,
	kSystemEyes = 18,
	kSystemFadeLevel = 20,
	kSystemIsSpeaking = 21,
	kSystemShadow = 22,
	kSystemOpenRecording = 23,
	kSystemReadRecording = 24,
	kSystemNotSolid = 25,
	kSystemTextEffect = 26,
	kSystemUseKey = 27,
	kSystemInventoryKey = 28,
	kSystemObjectSerial = 29,
	kSystemStopSounds = 30,
	kSystemSubtitles = 31,
	kSystemIntroOnly = 32,
	kSystemQuit = 33,
	kSystemLogoLevel = 34
};

void Script::kernelCall(uint number) {
	if (number >= ARRAYSIZE(kKernelFunctions))
		error("Invalid kernel function %d at %x in process %d", number, _pc, _currentProcess);
	const KernelFunction &kernelFunction = kKernelFunctions[number];
	if (!kernelFunction.function)
		error("Unimplemented kernel function %s at %x in process %d", kernelFunction.name, _pc, _currentProcess);
	debugC(5, kDebugScript, "Process %d, %x: %s", _currentProcess, _pc, kernelFunction.name);
	(this->*kernelFunction.function)();
}

// Math

void Script::kernelAtan2() {
	const float x = popFloat();
	const float y = popFloat();
	pushFloat(atan2((double)y, (double)x));
}

void Script::kernelSqrt() {
	pushFloat(sqrtf(ABS(popFloat())));
}

void Script::kernelRandom() {
	const uint kMax = 0x7FFF;
	pushFloat((float)_game._rnd.getRandomNumber(kMax) / kMax);
}

void Script::kernelDistance() {
	const Math::Vector3d b = popVector();
	const Math::Vector3d a = popVector();
	pushFloat(a.getDistanceTo(b));
}

void Script::kernelMakeColor() {
	const int blue = popInt();
	const int green = popInt();
	const int red = popInt();
	pushInt(red << 16 | green << 8 | blue);
}

// Processes and input

void Script::kernelExitMessage() {
	const int text = popInt();
	if (text >= 0)
		error("Error message from process %d: %s", _currentProcess, _game._textManager.getText(text).lines[0].c_str());
}

void Script::kernelIsProcessRunning() {
	pushInt(getProcess(popInt()).state == kStateRunning);
}

void Script::kernelGetLastKey() {
	pushInt(_lastKey);
	_lastKey = 0;
}

void Script::kernelIsKeyDown() {
	pushInt(_game._input.keys[popInt() & 0xFF]);
}

// Texts

void Script::kernelCreateText() {
	const TextManager::Mode mode = (TextManager::Mode)popInt();
	const int y = popInt();
	const int x = popInt();
	const TextManager::Text &text = _game._textManager.getText(popInt());
	Common::StringArray lines;
	for (const Common::String &line : text.lines)
		lines.push_back(expandVariables(line));
	pushInt(_game._textManager.createLabel(lines, text.color, x, y, mode));
}

void Script::kernelDeleteText() {
	const int number = popHandle();
	if (number != -1)
		_game._textManager.deleteLabel(number);
}

void Script::kernelSetTextColor() {
	const int color = popInt();
	_game._textManager.setLabelColor(popInt(), color);
}

void Script::kernelGetTextLength() {
	pushInt(_game._textManager.getLastLength());
}

void Script::kernelGetTextSpeaker() {
	pushInt(_game._textManager.getText(popInt()).speaker);
}

void Script::kernelGetTextSound() {
	pushInt(_game._textManager.getText(popInt()).sound);
}

// Player and camera. With a negative argument the state does not change.

void Script::kernelCameraFollowsPlayer() {
	const int value = popInt();
	pushInt(_game._cameraFollowsPlayer);
	if (value >= 0)
		_game._cameraFollowsPlayer = value != 0;
}

void Script::kernelPlayerControl() {
	const int value = popInt();
	pushInt(_game._playerControl);
	if (value >= 0)
		_game._playerControl = value != 0;
}

// Objects

void Script::kernelCreateObject() {
	const int kCharacterCount = 100;
	const Math::Vector3d position = popVector();
	const int kind = popInt();
	int model = kind;
	if (kind < kCharacterCount)
		model = getValue(getVariable("main.models").address + kind * 4, false).intValue;
	const int number = _game._world.createObject(model);
	_game._world.setObjectKind(number, kind);
	_game._world.getObject(number)->position = position;
	pushInt(number);
}

void Script::kernelDeleteObject() {
	const int number = popHandle();
	if (number == -1)
		return;
	_game._soundManager.stopSounds(number);
	_game._world.deleteObject(number);
}

void Script::kernelSetPosition() {
	const Math::Vector3d position = popVector();
	popObject().position = position;
}

void Script::kernelAddPosition() {
	const Math::Vector3d movement = popVector();
	popObject().position += movement;
}

void Script::kernelSetVisible() {
	const bool visible = popInt() != 0;
	popObject().visible = visible;
}

/** Get the down direction of an object that stands on a side of the room */
static const Math::Vector3d &getDownDirection(int side) {
	static const Math::Vector3d kDirections[] = {
		Math::Vector3d(0.0f, 1.0f, 0.0f),
		Math::Vector3d(0.0f, -1.0f, 0.0f),
		Math::Vector3d(-1.0f, 0.0f, 0.0f),
		Math::Vector3d(1.0f, 0.0f, 0.0f),
		Math::Vector3d(0.0f, 0.0f, 1.0f),
		Math::Vector3d(0.0f, 0.0f, -1.0f)
	};
	return kDirections[side >= 0 && side < ARRAYSIZE(kDirections) ? side : ARRAYSIZE(kDirections) - 1];
}

void Script::kernelLookAt() {
	const int side = popInt();
	const Math::Vector3d target = popVector();
	Object &object = popObject();
	object.setAngles(object.getAnglesTo(target, getDownDirection(side)));
}

void Script::kernelLookAtSlowly() {
	const int side = popInt();
	const int steps = popInt();
	const Math::Vector3d target = popVector();
	Object &object = popObject();

	const Math::Vector3d targetAngles = object.getAnglesTo(target, getDownDirection(side));
	object.setAngles(object.angles + Object::getShortestRotation(object.angles, targetAngles) / steps);
}

// Returns the frame count of the animation
void Script::kernelSetAnimation() {
	const int number = popInt();
	Object &object = popObject();
	const Model *model = _game._world.getModel(object.model);
	if (!model || number < 0 || (uint)number >= model->getAnimations().size())
		error("Invalid animation %d of model %d", number, object.model);
	const Model::Animation &animation = model->getAnimations()[number];
	object.animationStart = animation.firstFrame;
	object.frame = 0;
	pushInt(animation.frameCount);
}

// With a negative argument it returns the current frame
void Script::kernelAnimationFrame() {
	const int frame = popInt();
	Object &object = popObject();
	if (frame >= 0)
		object.frame = frame;
	else
		pushInt(object.frame);
}

void Script::kernelGetPathValue() {
	pushInt(popObject().pathValue);
}

void Script::kernelGetObjectKind() {
	pushInt(_game._world.getObjectKind(popInt()));
}

void Script::kernelAttachObject() {
	const int node = popInt(); // Starts from 1
	const int heldNumber = popInt();
	const int holderNumber = popInt();
	Object *holder = _game._world.getObject(holderNumber);
	Object *held = _game._world.getObject(heldNumber);
	if (!holder || !held || node < 1)
		error("Could not attach object %d to node %d of object %d", heldNumber, node, holderNumber);
	holder->held = heldNumber;
	holder->heldNode = node - 1;
	held->holder = holderNumber;
}

void Script::kernelCreateLine() {
	Line line;
	line.group = popInt();
	line.color = popInt();
	line.end = popVector();
	line.start = popVector();
	pushInt(_game._world.createLine(line));
}

void Script::kernelDeleteLines() {
	const int group = popHandle();
	if (group != -1)
		_game._world.deleteLines(group);
}

// Paths

void Script::kernelGetPathNumber() {
	const int index = popInt();
	pushFloat(_game._pathManager.getValue(popInt(), index));
}

void Script::kernelGetPathSize() {
	pushInt(_game._pathManager.getSize(popInt()));
}

void Script::kernelGetPathLength() {
	pushFloat(_game._pathManager.getLength(popInt()));
}

// Returns the distance after wrapping it if the path is a loop, otherwise whether the object has reached the end
void Script::kernelPlaceOnPath() {
	const bool isLoop = popInt() != 0;
	float distance = popFloat();
	const int path = popInt();
	Object &object = popObject();
	const float length = _game._pathManager.getLength(path);
	float result = 0.0f;
	if (isLoop) {
		if (distance > length)
			distance -= length;
		if (distance < 0.0f)
			distance += length;
		result = distance;
	} else if (distance > length || distance < 0.0f) {
		distance = CLIP(distance, 0.0f, length);
		result = 1.0f;
	}

	const PathManager::PathPoint point = _game._pathManager.interpolate(path, distance);
	object.position = point.position;
	object.setAngles(point.angles);
	object.pathValue = point.userValue;
	pushFloat(result);
}

void Script::kernelIsObjectInBox() {
	const Object &object = popObject();
	pushFloat(_game._pathManager.isInBox(popInt(), object.position) ? 1.0f : 0.0f);
}

void Script::kernelIsPathInView() {
	const int path = popInt();
	Common::Array<Math::Vector3d> points;
	for (int i = 0; i < _game._pathManager.getPointCount(path); i++)
		points.push_back(_game._pathManager.getPoint(path, i));
	if (points.empty()) {
		pushInt(0);
		return;
	}

	// The first user value is the maximum distance. If it is negative, the path is only visible from one side.
	const float maxDistance = _game._pathManager.getUserValue(path, 0);
	const Math::Vector3d fromCamera = points[0] - _game._world.getObject(World::kCamera)->position;
	bool inView = fromCamera.getMagnitude() <= ABS(maxDistance) && _game._camera.isVisible(points);
	if (maxDistance < 0.0f && points.size() > 1 && fromCamera.dotProduct(points[0] - points[1]) < 0.0f)
		inView = false;
	pushInt(inView);
}

// Sounds

void Script::kernelPlaySound() {
	const float maxDistance = popInt();
	const float minDistance = popInt();
	popInt(); // Whether to loop the sound, never used
	const SoundManager::SoundType type = (SoundManager::SoundType)popInt();
	const int object = popObjectNumber();
	_game._soundManager.playSound(popInt(), object, type, minDistance, maxDistance);
}

// The argument is a CD track, or 0 to stop the music, or -1 to check if it is playing
void Script::kernelMusic() {
	const int track = popInt();
	if (track > 0)
		_game._soundManager.playMusic(track);
	else if (track == 0)
		_game._soundManager.stopMusic();
	else
		pushInt(_game._soundManager.isMusicPlaying());
}

// Miscellaneous

void Script::kernelSystem() {
	const int kMinMouseMovement = 2;
	const int call = popInt();
	switch (call) {
	case kSystemFrameCount:
		pushInt(_game._frameCount);
		break;
	case kSystemMouseX:
		pushFloat(_game._cursor.getX());
		break;
	case kSystemMouseY:
		pushFloat(_game._cursor.getY());
		break;
	case kSystemMouseButtons:
		pushInt(_game._input.mouseButtons);
		break;
	case kSystemMouseMoved:
		pushInt(ABS(_game._input.mouseX) + ABS(_game._input.mouseY) > kMinMouseMovement);
		break;
	case kSystemSetMouse:
		_game._cursor.setY(popFloat());
		_game._cursor.setX(popFloat());
		break;
	case kSystemUseKey:
		pushInt(kActionUse);
		break;
	case kSystemInventoryKey:
		pushInt(kActionInventory);
		break;

	case kSystemFastForwardOn:
		_game._fastForward = true;
		break;
	case kSystemFastForwardOff:
		_game._fastForward = false;
		break;
	case kSystemSubtitles:
		pushInt(_game._subtitles);
		break;
	case kSystemIntroOnly:
		// Set when the introduction is started from the menu of the original
		pushInt(0);
		break;
	case kSystemQuit:
		_game._finished = true;
		break;

	case kSystemMaxSpeed:
		systemPlayerSpeed(_game._player._maxSpeed);
		break;
	case kSystemMouseSensitivity:
		systemPlayerSpeed(_game._player._mouseSensitivity);
		break;
	case kSystemPushPlayer:
		_game._player.push(_game._world.getObject(World::kPlayer)->toObjectSpace(popVector()));
		break;

	case kSystemMetal: {
		const bool metal = popInt() != 0;
		popObject().metal = metal;
		break;
	}
	case kSystemEyes: {
		const int eyes = popInt();
		popObject().eyes = eyes;
		break;
	}
	case kSystemShadow: {
		const int shadow = popInt();
		popObject().shadow = shadow;
		break;
	}
	case kSystemNotSolid:
		popObject().solid = false;
		break;
	case kSystemObjectSerial: {
		const Object *object = _game._world.getObject(popInt());
		pushInt(object ? object->serial : -1);
		break;
	}

	case kSystemNoiseEffect:
		_game._noiseEffect = popInt() != 0;
		break;
	case kSystemFadeLevel:
		_game._fadeLevel = popInt();
		break;
	case kSystemTextEffect:
		_game._textEffect = popInt();
		break;
	case kSystemLogoLevel:
		_game._logoLevel = popInt();
		break;

	case kSystemIsSpeaking:
		pushInt(_game._soundManager.isSpeaking(popInt()));
		break;
	case kSystemStopSounds:
		_game._soundManager.stopAllSounds();
		break;

	case kSystemOpenRecording: {
		const bool open = popInt() != 0;
		const int number = popInt();
		if (open)
			_game._readPathManager.open(number);
		else
			_game._readPathManager.close();
		break;
	}
	case kSystemReadRecording:
		systemReadRecording();
		break;

	default:
		error("Unknown system call %d at %x in process %d", call, _pc, _currentProcess);
	}
}

// With a negative argument it returns the current value
void Script::systemPlayerSpeed(float &speed) {
	const float newSpeed = popFloat();
	if (newSpeed < 0.0f)
		pushFloat(speed);
	else
		speed = newSpeed;
}

// Store the position and the angles in an array, and return whether the recording has ended
void Script::systemReadRecording() {
	const int frame = popInt();
	const Value variable = pop();
	Math::Vector3d state[2];
	const bool found = _game._readPathManager.read(frame, state[0], state[1]);
	for (int i = 0; found && i < 6; i++) {
		Value value;
		value.isFloat = true;
		value.floatValue = state[i / 3].getValue(i % 3);
		setValue(variable.address + i * 4, value);
	}
	pushInt(!found);
}

} // End of namespace MagicTurn
