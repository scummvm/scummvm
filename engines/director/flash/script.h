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

#ifndef DIRECTOR_FLASH_SCRIPT_H
#define DIRECTOR_FLASH_SCRIPT_H

#include "common/array.h"
#include "common/hashmap.h"
#include "common/hash-str.h"
#include "common/ptr.h"
#include "common/random.h"
#include "common/str.h"
#include "common/str-array.h"
#include "common/ustr.h"

namespace Director {

namespace Flash {

struct Clip;
struct Object;
class Player;
class Script;

struct Value {
	enum Type {
		kUndefined,
		kNull,
		kBoolean,
		kNumber,
		kString,
		kObject
	};

	Value() {}
	Value(double value) : type(kNumber), number(value) {}
	Value(int value) : type(kNumber), number(value) {}
	Value(uint value) : type(kNumber), number(value) {}
	Value(long value) : type(kNumber), number(value) {}
	Value(unsigned long value) : type(kNumber), number(value) {}
	Value(bool value) : type(kBoolean), number(value) {}
	Value(const char *value) : type(kString), string(value) {}
	Value(const Common::String &value) : type(kString), string(value) {}
	Value(Object *value) : type(value ? kObject : kNull), object(value) {}

	bool isUndefined() const { return type <= kNull; }	// Or null

	Type type = kUndefined;
	double number = 0;		// Also of a boolean
	Common::String string;
	Object *object = nullptr;
};

// Behind the last one all are undefined
class Values : public Common::Array<Value> {
public:
	const Value &get(uint index) const { return index < size() ? (*this)[index] : _none; }

private:
	Value _none;
};

typedef Value (*Native)(Script &script, const Value &self, const Values &args);

struct Property {
	enum Flags {
		kHidden = 1 << 0,		// From "for in"
		kPermanent = 1 << 1,
		kReadOnly = 1 << 2
	};

	Common::String name;
	Value value;
	int flags = 0;
	Object *getter = nullptr, *setter = nullptr;
	bool isDeleted = false;
};

// They live until nothing leads to them any more, see Script::collect()
struct Object {
	enum Kind {
		kPlain,
		kArray,
		kFunction,
		kSuper,
		kClip,
		kBox,		// A string, number or boolean as an object
		kDate,
		kColor,
		kSound,
		kTextFormat
	};

	Object(Kind kind_ = kPlain) : kind(kind_) {}
	virtual ~Object() {}

	Property *find(const Common::String &name, bool isExact);	// Only its own, or null
	Property &make(const Common::String &name, bool isExact);
	void set(const char *name, const Value &value, int flags = Property::kHidden) { Property &property = make(name, false); property.value = value; property.flags = flags; }

	const Kind kind;
	Object *prototype = nullptr;
	Common::Array<Property> properties;	// In the order they were made
	Common::HashMap<Common::String, uint> index;	// By names in lower case, those with the same one follow each other
	Common::Array<Object *> interfaces;
	bool isReached = false;
	uint deleted = 0;
};

struct ArrayObject : public Object {
	ArrayObject() : Object(kArray) {}
	Values items;
};

struct BoxObject : public Object {
	BoxObject(const Value &value_) : Object(kBox), value(value_) {}
	Value value;
};

struct DateObject : public Object {
	DateObject() : Object(kDate) {}
	double time = 0;	// Milliseconds since 1970, UTC
};

// Of a sprite, button or text. It stays when that is gone, but does nothing any more
struct ClipObject : public Object {
	ClipObject(const Common::SharedPtr<Clip> &clip_) : Object(kClip), clip(clip_) {}
	Common::SharedPtr<Clip> clip;
};

// The target of a color or sound, the movie if there is none
struct TargetObject : public Object {
	TargetObject(Kind kind_) : Object(kind_) {}
	Common::SharedPtr<Clip> clip;
	Common::String sound;	// Its name
	int volume = 100, pan = 0;
	uint number = 0;		// For the player of the sounds
};

typedef Common::Array<byte> Code;

struct FunctionObject : public Object {
	enum Flags {
		kPreloadThis = 1 << 0,
		kNoThis = 1 << 1,
		kPreloadArguments = 1 << 2,
		kNoArguments = 1 << 3,
		kPreloadSuper = 1 << 4,
		kNoSuper = 1 << 5,
		kPreloadRoot = 1 << 6,
		kPreloadParent = 1 << 7,
		kPreloadGlobal = 1 << 8
	};

	FunctionObject() : Object(kFunction) {}

	Native native = nullptr;
	Common::String name;
	// One of the movie
	const Code *code = nullptr;
	uint start = 0, end = 0;
	Common::SharedPtr<Common::StringArray> pool;
	Common::StringArray params;
	Common::Array<byte> paramRegisters;	// 0 for a variable
	int registerCount = 0, flags = 0;
	bool hasRegisters = false;			// It has its own ones
	Common::Array<Object *> scopes;		// Where it was made
	Object *target = nullptr;
};

// "super" in a method: the object, but methods come from what is above the owner of the current one
struct SuperObject : public Object {
	SuperObject(Object *self_, Object *owner_) : Object(kSuper), self(self_), owner(owner_) {}
	Object *self, *owner;
};

// Runs the actions of a movie, ActionScript 1 and 2
class Script {
public:
	Script(Player &player, int version);
	~Script();

	void run(const Common::SharedPtr<Clip> &clip, const Code &code);
	// Calls a function which the clip can have, true if it does
	bool callHandler(const Common::SharedPtr<Clip> &clip, const char *name, const Values &args = Values());
	void step(uint32 now);		// Timers
	void collect();				// Not while something runs
	bool isRunning() const { return _depth > 0; }

	// For Lingo and texts: paths with dots or slashes and a name
	bool getVariable(const Common::SharedPtr<Clip> &from, const Common::String &path, Value &value);
	void setVariable(const Common::SharedPtr<Clip> &from, const Common::String &path, const Value &value);
	Value callFunction(const Common::SharedPtr<Clip> &from, const Common::String &path, const Values &args);

	double toNumber(const Value &value);
	int toInt(const Value &value);
	bool toBoolean(const Value &value) const;
	Common::String toString(const Value &value);
	Object *toObject(const Value &value);	// Or null
	Value toPrimitive(const Value &value, bool isNumber = true);

	Value get(Object *object, const Common::String &name, Object **owner = nullptr);
	Value get(const Value &value, const Common::String &name) { return get(toObject(value), name); }
	void set(Object *object, const Common::String &name, const Value &value);
	bool has(Object *object, const Common::String &name);
	bool remove(Object *object, const Common::String &name);
	void listNames(Object *object, Common::StringArray &names);	// For "for in", the last one first
	Value call(const Value &function, const Value &self, const Values &args, Object *owner = nullptr);
	Value callMethod(const Value &value, const Common::String &name, const Values &args);
	Value construct(const Value &function, const Values &args);
	bool isInstance(Object *object, Object *constructor);

	template<class T>
	T *add(T *object) {
		_objects.push_back(object);
		return object;
	}
	Object *createObject(const char *className = "Object");	// Plain, with the prototype of the class
	ArrayObject *createArray();
	FunctionObject *createFunction(Native native);
	ClipObject *getClipObject(const Common::SharedPtr<Clip> &clip);
	Object *getPrototype(const Common::String &className);
	Common::SharedPtr<Clip> toClip(const Value &value);	// Also a path, or null
	Common::SharedPtr<Clip> getTarget() const;	// Of the actions which run

	static bool compareNames(const Common::String &a, const Common::String &b, bool isExact) { return isExact ? a == b : a.equalsIgnoreCase(b); }
	bool isExact() const { return _version >= 7 && !_isLingo; }
	bool _isLingo = false;		// Its names can be written in any case
	bool isEqual(const Value &a, const Value &b, bool isStrict = false);
	Value isLess(const Value &a, const Value &b);	// Undefined if one is no number

	struct Timer {
		uint id;
		Value function;		// Or an object and the name of its method
		Common::String method;
		Values args;
		uint32 interval, next;
		bool isOnce;
	};

	Player &_player;
	const int _version;			// Of the movie, many rules depend on it
	Object *_global = nullptr;
	Common::Array<Timer> _timers;
	uint _timerCount = 0;
	Common::Array<TargetObject *> _playingSounds;	// They want to know when it ends
	Common::HashMap<Common::String, Object *> _classes;	// By the names of the characters which get them
	Common::RandomSource _random{"director_flash"};
	Value _exception;
	bool _isThrown = false;

private:
	struct Activation {
		const Code *code = nullptr;
		Common::SharedPtr<Common::StringArray> pool;
		Common::Array<Object *> scopes;	// The last one is the innermost
		Object *base = nullptr, *target = nullptr;
		Object *locals = nullptr;		// Null outside of functions
		Value self;
		Object *callee = nullptr, *owner = nullptr, *arguments = nullptr;
		Values *registers = nullptr;
		Value result;
	};

	void addClasses();
	bool execute(Activation &activation, uint start, uint end);	// False after a return
	void executeSimple(byte code);
	void executeTimeline(Activation &activation, byte code, const byte *data, uint size);
	void executeObject(Activation &activation, byte code);
	void push(const Activation &activation, const byte *data, uint size);
	FunctionObject *readFunction(Activation &activation, byte code, const byte *data, uint size, uint pos);
	Value getName(Activation &activation, const Common::String &name, Value *self = nullptr);
	void setName(Activation &activation, const Common::String &name, const Value &value);
	void setTarget(Activation &activation, const Value &target);
	Object *findPath(const Common::String &path, Object *from, Common::String &name);
	Value takeProperty(int index, const Common::SharedPtr<Clip> &clip);
	void putProperty(int index, const Common::SharedPtr<Clip> &clip, const Value &value);

	Value pop();
	void push(const Value &value) { _stack.push_back(value); }
	void takeArgs(Values &args);
	void reach(const Value &value) { reach(value.object); }
	void reach(Object *object);
	void reachClip(Clip &clip);

	Common::Array<Object *> _objects;
	uint _nextCollection = 10000;
	Common::Array<Object *> _reached;
	Values _stack;
	Values _registers;		// Outside of functions
	Activation *_activation = nullptr;
	Object *_objectPrototype = nullptr, *_functionPrototype = nullptr;
	int _depth = 0;
	uint32 _deadline = 0;
	uint _jumps = 0;
	bool _isStopped = false;	// It took too long
};

// Classes which are part of the player
struct NativeMethod {
	const char *name;
	Native native;
};

Common::String formatNumber(double value, int radix = 10);
double parseNumber(const Common::String &text, int version);
Common::U32String decodeText(int version, const Common::String &text);	// Since version 6 texts are UTF-8
Common::String encodeText(int version, const Common::U32String &text);

// Members which are no variables, such as _x. False if there is none with this name
bool getClipProperty(Script &script, const Common::SharedPtr<Clip> &clip, const Common::String &name, Value &value);
bool setClipProperty(Script &script, const Common::SharedPtr<Clip> &clip, const Common::String &name, const Value &value);
extern const char *const clipProperties[22];	// As numbered in the actions

void addCoreClasses(Script &script);
void addMovieClasses(Script &script);
void addBroadcaster(Script &script, Object *object);	// It can have listeners
FunctionObject *addClass(Script &script, const char *name, Native constructor, const NativeMethod *methods, const NativeMethod *statics = nullptr);

} // End of namespace Flash

} // End of namespace Director

#endif
