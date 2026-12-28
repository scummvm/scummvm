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

#include "common/endian.h"
#include "common/system.h"

#include "director/director.h"
#include "director/flash/player.h"
#include "director/flash/script.h"

namespace Director {

namespace Flash {

const int kMaxDepth = 255;			// Of calls, as in the original
const uint32 kMaxTime = 15000;		// Longer scripts are stopped
const uint kMaxItems = 1000000;		// Of an array

enum Action {
	kEnd = 0x00,
	kNextFrame = 0x04,
	kPreviousFrame = 0x05,
	kPlay = 0x06,
	kStop = 0x07,
	kToggleQuality = 0x08,
	kStopSounds = 0x09,
	kAdd = 0x0a,
	kSubtract = 0x0b,
	kMultiply = 0x0c,
	kDivide = 0x0d,
	kEquals = 0x0e,
	kLess = 0x0f,
	kAnd = 0x10,
	kOr = 0x11,
	kNot = 0x12,
	kStringEquals = 0x13,
	kStringLength = 0x14,
	kStringExtract = 0x15,
	kPop = 0x17,
	kToInteger = 0x18,
	kGetVariable = 0x1c,
	kSetVariable = 0x1d,
	kSetTarget2 = 0x20,
	kStringAdd = 0x21,
	kGetProperty = 0x22,
	kSetProperty = 0x23,
	kCloneSprite = 0x24,
	kRemoveSprite = 0x25,
	kTrace = 0x26,
	kStartDrag = 0x27,
	kEndDrag = 0x28,
	kStringLess = 0x29,
	kThrow = 0x2a,
	kCastOp = 0x2b,
	kImplements = 0x2c,
	kRandomNumber = 0x30,
	kMBStringLength = 0x31,
	kCharToAscii = 0x32,
	kAsciiToChar = 0x33,
	kGetTime = 0x34,
	kMBStringExtract = 0x35,
	kMBCharToAscii = 0x36,
	kMBAsciiToChar = 0x37,
	kDelete = 0x3a,
	kDelete2 = 0x3b,
	kDefineLocal = 0x3c,
	kCallFunction = 0x3d,
	kReturn = 0x3e,
	kModulo = 0x3f,
	kNewObject = 0x40,
	kDefineLocal2 = 0x41,
	kInitArray = 0x42,
	kInitObject = 0x43,
	kTypeOf = 0x44,
	kTargetPath = 0x45,
	kEnumerate = 0x46,
	kAdd2 = 0x47,
	kLess2 = 0x48,
	kEquals2 = 0x49,
	kToNumber = 0x4a,
	kToString = 0x4b,
	kPushDuplicate = 0x4c,
	kStackSwap = 0x4d,
	kGetMember = 0x4e,
	kSetMember = 0x4f,
	kIncrement = 0x50,
	kDecrement = 0x51,
	kCallMethod = 0x52,
	kNewMethod = 0x53,
	kInstanceOf = 0x54,
	kEnumerate2 = 0x55,
	kBitAnd = 0x60,
	kBitOr = 0x61,
	kBitXor = 0x62,
	kBitLShift = 0x63,
	kBitRShift = 0x64,
	kBitURShift = 0x65,
	kStrictEquals = 0x66,
	kGreater = 0x67,
	kStringGreater = 0x68,
	kExtends = 0x69,
	kGoToFrame = 0x81,
	kGetURL = 0x83,
	kStoreRegister = 0x87,
	kConstantPool = 0x88,
	kWaitForFrame = 0x8a,
	kSetTarget = 0x8b,
	kGoToLabel = 0x8c,
	kWaitForFrame2 = 0x8d,
	kDefineFunction2 = 0x8e,
	kTry = 0x8f,
	kWith = 0x94,
	kPush = 0x96,
	kJump = 0x99,
	kGetURL2 = 0x9a,
	kDefineFunction = 0x9b,
	kIf = 0x9d,
	kCall = 0x9e,
	kGoToFrame2 = 0x9f
};

// Reads what follows an action. Behind the end there are only zeros
struct ActionReader {
	ActionReader(const byte *data_, uint size_) : data(data_), size(size_) {}

	byte readByte() { return pos < size ? data[pos++] : (pos++, 0); }
	uint16 readUint16() { const byte low = readByte(); return low | readByte() << 8; }
	uint32 readUint32() { const uint16 low = readUint16(); return low | (uint32)readUint16() << 16; }
	Common::String readString() {
		Common::String text;
		while (pos < size && data[pos])
			text += (char)data[pos++];
		pos++;
		return text;
	}

	const byte *data;
	uint size, pos = 0;
};

Property *Object::find(const Common::String &name, bool isExact) {
	Common::String key = name;
	key.toLowercase();
	const auto it = index.find(key);
	if (it == index.end())
		return nullptr;

	for (uint i = it->_value; i < properties.size(); i++) {
		if (!properties[i].isDeleted && Script::compareNames(properties[i].name, name, isExact))
			return &properties[i];
		if (!isExact)
			break;
	}

	return nullptr;
}

Property &Object::make(const Common::String &name, bool isExact) {
	if (Property *property = find(name, isExact))
		return *property;

	Common::String key = name;
	key.toLowercase();
	Property property;
	property.name = name;
	properties.push_back(property);
	const auto it = index.find(key);
	if (it == index.end() || properties[it->_value].isDeleted)
		index[key] = properties.size() - 1;

	return properties.back();
}

// Values

Common::String formatNumber(double value, int radix) {
	if (value != value)
		return "NaN";
	if (value == INFINITY || value == -INFINITY)
		return value > 0 ? "Infinity" : "-Infinity";

	if (radix != 10 && radix >= 2 && radix <= 36) {
		Common::String text;
		double rest = fmod(floor(fabs(value)), 4294967296.0);
		do {
			text.insertChar("0123456789abcdefghijklmnopqrstuvwxyz"[(int)fmod(rest, radix)], 0);
			rest = floor(rest / radix);
		} while (rest >= 1);

		return value <= -1 ? "-" + text : text;
	}

	Common::String text = Common::String::format("%.15g", value == 0 ? 0 : value);
	if (fabs(value) >= 0.00001 && fabs(value) < 0.0001) {
		const int digits = text.findFirstOf("e") - (text.contains('.') ? 1 : 0) - (value < 0 ? 1 : 0);
		return Common::String::format("%.*f", digits + 4, value);
	}

	// Exponents have no zeros in front
	const uint32 pos = text.findFirstOf("e");
	if (pos != Common::String::npos)
		while (pos + 3 < text.size() && text[pos + 2] == '0')
			text.deleteChar(pos + 2);

	return text;
}

double parseNumber(const Common::String &text, int version) {
	uint i = 0;
	while (i < text.size() && Common::isSpace(text[i]))
		i++;

	if (version >= 6 && i + 1 < text.size() && text[i] == '0' && (text[i + 1] == 'x' || text[i + 1] == 'X')) {
		if (i + 2 == text.size())
			return NAN;

		uint32 value = 0;
		for (i += 2; i < text.size(); i++) {
			if (!Common::isXDigit(text[i]))
				return NAN;

			value = value << 4 | (Common::isDigit(text[i]) ? text[i] - '0' : (text[i] | 0x20) - 'a' + 10);
		}

		return (int32)value;
	}

	const uint start = i;
	if (i < text.size() && (text[i] == '-' || text[i] == '+'))
		i++;

	// Octal if all digits are
	if (version >= 6 && i + 1 < text.size() && text[i] == '0' && text.findFirstNotOf("01234567", i) == Common::String::npos)
		return (int32)strtoul(text.c_str() + i, nullptr, 8) * (text[start] == '-' ? -1 : 1);

	uint digits = 0;
	for (; i < text.size() && Common::isDigit(text[i]); i++)
		digits++;
	if (i < text.size() && text[i] == '.')
		for (i++; i < text.size() && Common::isDigit(text[i]); i++)
			digits++;

	if (digits && i < text.size() && (text[i] == 'e' || text[i] == 'E')) {
		i++;
		if (i < text.size() && (text[i] == '-' || text[i] == '+'))
			i++;
		while (i < text.size() && Common::isDigit(text[i]))
			i++;
	}

	const double value = digits ? strtod(text.substr(start, i - start).c_str(), nullptr) : NAN;

	// Flash 4 takes what is there
	if (version < 5)
		return digits ? value : 0;

	return i < text.size() ? NAN : value;
}

Value Script::toPrimitive(const Value &value, bool isNumber) {
	if (value.type != Value::kObject)
		return value;
	if (value.object->kind == Object::kClip)
		return isNumber ? value : Value(toString(value));

	const char *const names[] = { "valueOf", "toString" };
	const Value result = callMethod(value, names[isNumber ? 0 : 1], Values());
	if (isNumber || (result.type != Value::kObject && !result.isUndefined()))
		return result;	// An object is no number

	return value.object->kind == Object::kFunction ? "[type Function]" : "[type Object]";
}

double Script::toNumber(const Value &value) {
	switch (value.type) {
	case Value::kBoolean:
	case Value::kNumber:
		return value.number;

	case Value::kString:
		return parseNumber(value.string, _version);

	case Value::kObject: {
		if (value.object->kind == Object::kClip)
			return NAN;

		const Value primitive = toPrimitive(value);
		return primitive.type == Value::kObject ? NAN : toNumber(primitive);
	}

	default:
		return _version < 7 ? 0 : NAN;
	}
}

int Script::toInt(const Value &value) {
	const double number = toNumber(value);
	if (number != number || fabs(number) == INFINITY)
		return 0;
	double rest = fmod(number < 0 ? ceil(number) : floor(number), 4294967296.0);
	if (rest < 0)
		rest += 4294967296.0;
	return (int32)(uint32)rest;
}

bool Script::toBoolean(const Value &value) const {
	switch (value.type) {
	case Value::kBoolean:
	case Value::kNumber:
		return value.number == value.number && value.number != 0;

	case Value::kString:
		if (_version < 7) {
			const double number = parseNumber(value.string, _version);
			return number == number && number != 0;
		}

		return !value.string.empty();

	case Value::kObject:
		return true;

	default:
		return false;
	}
}

Common::String Script::toString(const Value &value) {
	switch (value.type) {
	case Value::kNull:
		return "null";

	case Value::kBoolean:
		return _version < 5 ? (value.number ? "1" : "0") : (value.number ? "true" : "false");

	case Value::kNumber:
		return formatNumber(value.number);

	case Value::kString:
		return value.string;

	case Value::kObject: {
		if (value.object->kind == Object::kClip) {
			const Common::SharedPtr<Clip> clip = toClip(value);
			return clip ? _player.getPath(clip, false) : Common::String();
		}

		const Value primitive = toPrimitive(value, false);
		return primitive.type == Value::kObject ? Common::String("[type Object]") : toString(primitive);
	}

	default:
		return _version < 7 ? "" : "undefined";
	}
}

Object *Script::toObject(const Value &value) {
	if (value.type == Value::kObject)
		return value.object;
	if (value.isUndefined())
		return nullptr;
	BoxObject *box = add(new BoxObject(value));
	box->prototype = getPrototype(value.type == Value::kString ? "String" : value.type == Value::kNumber ? "Number" : "Boolean");
	return box;
}

bool Script::isEqual(const Value &a, const Value &b, bool isStrict) {
	if (a.type == b.type) {
		switch (a.type) {
		case Value::kBoolean:
		case Value::kNumber:
			return a.number == b.number || (g_director->getVersion() >= 1100 && !isStrict && a.number != a.number && b.number != b.number);

		case Value::kString:
			return a.string == b.string;

		case Value::kObject:
			// Numbers, booleans and texts as objects have the same value before version 6
			if (_version < 6 && !isStrict && a.object->kind == Object::kBox && b.object->kind == Object::kBox)
				return isEqual(static_cast<BoxObject *>(a.object)->value, static_cast<BoxObject *>(b.object)->value);
			return a.object == b.object;

		default:
			return true;
		}
	}

	if (isStrict)
		return false;
	if (a.isUndefined() || b.isUndefined())
		return a.isUndefined() && b.isUndefined();

	if (a.type == Value::kObject || b.type == Value::kObject) {
		const Value &object = a.type == Value::kObject ? a : b, &other = a.type == Value::kObject ? b : a;
		const Value primitive = object.object->kind == Object::kClip ? object : callMethod(object, "valueOf", Values());
		return primitive.type != Value::kObject && isEqual(primitive, other);
	}

	return toNumber(a) == toNumber(b);	// One is no string
}

Value Script::isLess(const Value &a, const Value &b) {
	const Value first = toPrimitive(a), second = toPrimitive(b);
	if (first.type == Value::kObject || second.type == Value::kObject)
		return false;
	if (first.type == Value::kString && second.type == Value::kString)
		return !first.string.empty() && first.string < second.string;	// Nothing is not less in the original
	const double left = toNumber(first), right = toNumber(second);
	return left != left || right != right ? Value() : Value(left < right);
}

// Objects

Script::Script(Player &player, int version) : _player(player), _version(version) {
	_objectPrototype = add(new Object());
	_functionPrototype = add(new Object());
	_functionPrototype->prototype = _objectPrototype;
	_global = add(new Object());

	_registers.resize(4);
	addCoreClasses(*this);
	addMovieClasses(*this);
}

Script::~Script() {
	for (Object *object : _objects)
		delete object;
}

void Script::reach(Object *object) {
	if (object && !object->isReached) {
		object->isReached = true;
		_reached.push_back(object);
	}
}

void Script::reachClip(Clip &clip) {
	reach(clip.object);
	for (auto &child : clip.children)
		reachClip(*child);
}

void Script::collect() {
	if (_depth || _objects.size() < _nextCollection)
		return;

	reach(_objectPrototype);
	reach(_functionPrototype);
	reach(_global);
	reachClip(*_player.getMain());
	for (auto &clip : _player.getQueuedClips())
		reachClip(*clip);
	for (auto &it : _classes)
		reach(it._value);

	for (auto &timer : _timers) {
		reach(timer.function);
		for (auto &arg : timer.args)
			reach(arg);
	}

	for (auto &value : _registers)
		reach(value);
	for (Object *sound : _playingSounds)
		reach(sound);
	while (!_reached.empty()) {
		Object &object = *_reached.back();
		_reached.pop_back();
		reach(object.prototype);

		for (auto &property : object.properties) {
			reach(property.value);
			reach(property.getter);
			reach(property.setter);
		}

		for (Object *it : object.interfaces)
			reach(it);

		if (object.kind == Object::kArray) {
			for (auto &item : static_cast<ArrayObject &>(object).items)
				reach(item);
		} else if (object.kind == Object::kFunction) {
			for (Object *scope : static_cast<FunctionObject &>(object).scopes)
				reach(scope);
			reach(static_cast<FunctionObject &>(object).target);
		} else if (object.kind == Object::kSuper) {
			reach(static_cast<SuperObject &>(object).self);
			reach(static_cast<SuperObject &>(object).owner);
		}
	}

	uint count = 0;
	for (Object *object : _objects) {
		if (!object->isReached) {
			if (object->kind == Object::kClip && static_cast<ClipObject *>(object)->clip->object == object)
				static_cast<ClipObject *>(object)->clip->object = nullptr;
			delete object;
			continue;
		}

		object->isReached = false;
		_objects[count++] = object;
	}

	_objects.resize(count);
	_nextCollection = MAX<uint>(10000, count * 2);
}

Object *Script::getPrototype(const Common::String &className) {
	Property *constructor = _global->find(className, false);
	if (constructor && constructor->value.type == Value::kObject)
		if (Property *prototype = constructor->value.object->find("prototype", false))
			if (prototype->value.type == Value::kObject)
				return prototype->value.object;
	return _objectPrototype;
}

Object *Script::createObject(const char *className) {
	Object *object = add(new Object());
	object->prototype = getPrototype(className);
	return object;
}

ArrayObject *Script::createArray() {
	ArrayObject *array = add(new ArrayObject());
	array->prototype = getPrototype("Array");
	return array;
}

FunctionObject *Script::createFunction(Native native) {
	FunctionObject *function = add(new FunctionObject());
	function->prototype = _functionPrototype;
	function->native = native;
	return function;
}

ClipObject *Script::getClipObject(const Common::SharedPtr<Clip> &clip) {
	if (!clip)
		return nullptr;

	if (!clip->object) {
		ClipObject *object = add(new ClipObject(clip));
		const Character *character = clip->character;
		object->prototype = getPrototype(clip->frames ? "MovieClip" : character && character->type == Character::kButton ? "Button" : character && character->type == Character::kEditText ? "TextField" : "Object");
		clip->object = object;
	}

	return static_cast<ClipObject *>(clip->object);
}

Common::SharedPtr<Clip> Script::toClip(const Value &value) {
	if (value.type == Value::kObject) {
		if (value.object->kind == Object::kSuper)
			return toClip(static_cast<SuperObject *>(value.object)->self);
		if (value.object->kind != Object::kClip)
			return Common::SharedPtr<Clip>();

		const Common::SharedPtr<Clip> &clip = static_cast<ClipObject *>(value.object)->clip;
		return clip->isRemoved ? Common::SharedPtr<Clip>() : clip;
	}

	if (value.type != Value::kString)
		return Common::SharedPtr<Clip>();
	if (value.string.empty())
		return getTarget();

	Common::String name;
	Object *object = findPath(value.string, _activation ? _activation->target : getClipObject(_player.getMain()), name);
	return object && !name.empty() ? toClip(get(object, name)) : toClip(Value(object));
}

Common::SharedPtr<Clip> Script::getTarget() const {
	return _activation && _activation->target ? static_cast<ClipObject *>(_activation->target)->clip : _player.getMain();
}

static bool isIndex(const Common::String &name, uint &index) {
	index = 0;
	for (char c : name) {
		if (!Common::isDigit(c) || index > kMaxItems)
			return false;
		index = index * 10 + c - '0';
	}
	return !name.empty() && index < kMaxItems && (name.size() == 1 || name[0] != '0');
}

Value Script::get(Object *object, const Common::String &name, Object **owner) {
	if (!object)
		return Value();

	Object *self = object;
	if (object->kind == Object::kSuper) {
		self = static_cast<SuperObject *>(object)->self;
		object = static_cast<SuperObject *>(object)->owner;
		object = object ? object->prototype : nullptr;
	} else if (object->kind == Object::kArray) {
		const Values &items = static_cast<ArrayObject *>(object)->items;
		uint index;
		if (isIndex(name, index))
			return items.get(index);
		if (compareNames(name, "length", isExact()))
			return items.size();
	} else if (object->kind == Object::kBox && static_cast<BoxObject *>(object)->value.type == Value::kString && compareNames(name, "length", isExact())) {
		return callMethod(Value(object), "$length", Values());
	}

	if (compareNames(name, "__proto__", isExact()))
		return object && object->prototype ? Value(object->prototype) : Value();

	for (int i = 0; object && i < kMaxDepth; i++, object = object->prototype) {
		if (const Property *property = object->find(name, isExact())) {
			if (owner)
				*owner = object;
			if (property->getter)
				return call(Value(property->getter), Value(self), Values());

			return property->value;
		}

		if (!i && object->kind == Object::kClip) {
			const Common::SharedPtr<Clip> &clip = static_cast<ClipObject *>(object)->clip;
			Value value;
			if (!clip->isRemoved && getClipProperty(*this, clip, name, value))
				return value;
		}
	}

	if (self->kind != Object::kPlain || name == "__resolve")
		return Value();

	const Value resolve = get(self, "__resolve");
	Values args;
	args.push_back(name);

	return resolve.type == Value::kObject ? call(resolve, Value(self), args) : Value();
}

bool Script::has(Object *object, const Common::String &name) {
	if (!object)
		return false;

	uint index;
	if (object->kind == Object::kArray && isIndex(name, index))
		return index < static_cast<ArrayObject *>(object)->items.size();

	Value value;
	if (object->kind == Object::kClip && !static_cast<ClipObject *>(object)->clip->isRemoved && getClipProperty(*this, static_cast<ClipObject *>(object)->clip, name, value))
		return true;
	for (int i = 0; object && i < kMaxDepth; i++, object = object->prototype)
		if (object->find(name, isExact()))
			return true;

	return false;
}

void Script::set(Object *object, const Common::String &name, const Value &value) {
	if (object && object->kind == Object::kSuper)
		object = static_cast<SuperObject *>(object)->self;
	if (!object || name.empty())
		return;

	if (compareNames(name, "__proto__", isExact())) {
		object->prototype = value.object;
		return;
	}

	if (object->kind == Object::kArray) {
		Values &items = static_cast<ArrayObject *>(object)->items;
		uint index;
		if (isIndex(name, index)) {
			if (index >= items.size())
				items.resize(index + 1);
			items[index] = value;
			return;
		}

		if (compareNames(name, "length", isExact())) {
			items.resize(CLIP<double>(toNumber(value), 0, kMaxItems));
			return;
		}
	}

	Property *own = object->find(name, isExact());
	if (!own && object->kind == Object::kClip) {
		const Common::SharedPtr<Clip> &clip = static_cast<ClipObject *>(object)->clip;
		if (!clip->isRemoved && setClipProperty(*this, clip, name, value))
			return;
	}

	Object *it = object;
	for (int i = 0; it && i < kMaxDepth; i++, it = it->prototype) {
		const Property *property = it == object ? own : it->find(name, isExact());
		if (property && (property->getter || property->setter)) {
			Values args;
			args.push_back(value);
			if (property->setter)
				call(Value(property->setter), Value(object), args);
			return;
		}

		if (property)
			break;
	}

	if (own && (own->flags & Property::kReadOnly))
		return;

	(own ? *own : object->make(name, isExact())).value = value;
	if (object->kind == Object::kClip)
		_player.changeVariable(static_cast<ClipObject *>(object)->clip, name);
}

// An item of an array which was deleted. It is undefined, but "for in" leaves it out
static Value makeHole() {
	Value value;
	value.number = 1;
	return value;
}

static bool isHole(const Value &value) {
	return !value.type && value.number;
}

bool Script::remove(Object *object, const Common::String &name) {
	if (!object)
		return false;

	uint index;
	if (object->kind == Object::kArray && isIndex(name, index) && index < static_cast<ArrayObject *>(object)->items.size()) {
		static_cast<ArrayObject *>(object)->items[index] = makeHole();
		return true;
	}

	Property *property = object->find(name, isExact());
	if (!property || (property->flags & Property::kPermanent))
		return false;

	*property = Property();
	property->isDeleted = true;

	// The rest closes up now and then
	object->index.clear(true);

	if (++object->deleted > 32 && object->deleted > object->properties.size() / 2) {
		uint count = 0;
		for (uint i = 0; i < object->properties.size(); i++)
			if (!object->properties[i].isDeleted)
				object->properties[count++] = object->properties[i];

		object->properties.resize(count);
		object->deleted = 0;
	}

	for (uint i = object->properties.size(); i > 0; i--) {
		if (object->properties[i - 1].isDeleted)
			continue;

		Common::String key = object->properties[i - 1].name;
		key.toLowercase();
		object->index[key] = i - 1;
	}

	return true;
}

void Script::listNames(Object *object, Common::StringArray &names) {
	Common::HashMap<Common::String, bool> known;
	for (int depth = 0; object && depth < kMaxDepth; depth++, object = object->prototype) {
		Common::StringArray own;
		if (object->kind == Object::kClip)
			for (auto &child : static_cast<ClipObject *>(object)->clip->children)
				if (!child->name.empty())
					own.push_back(child->name);
		if (object->kind == Object::kArray)
			for (uint i = 0; i < static_cast<ArrayObject *>(object)->items.size(); i++)
				if (!isHole(static_cast<ArrayObject *>(object)->items[i]))
					own.push_back(Common::String::format("%u", i));

		for (auto &property : object->properties) {
			if (property.isDeleted)
				continue;

			if (!(property.flags & Property::kHidden))
				own.push_back(property.name);
			else
				known[property.name] = true;
		}

		for (uint i = own.size(); i > 0; i--) {
			if (known.contains(own[i - 1]))
				continue;

			known[own[i - 1]] = true;
			names.push_back(own[i - 1]);
		}
	}
}

bool Script::isInstance(Object *object, Object *constructor) {
	Object *prototype = constructor ? get(constructor, "prototype").object : nullptr;
	if (!object || !prototype)
		return false;

	Object *it = object->prototype;
	for (int i = 0; it && i < kMaxDepth; i++, it = it->prototype) {
		if (it == prototype)
			return true;
		for (Object *interface : it->interfaces)
			if (interface == constructor || get(interface, "prototype").object == prototype)
				return true;
	}

	return false;
}

// Calls

void Script::takeArgs(Values &args) {
	const int count = CLIP<int>(toInt(pop()), 0, _stack.size());
	for (int i = 0; i < count; i++)
		args.push_back(pop());
}

Value Script::pop() {
	if (_stack.empty())
		return Value();
	const Value value = _stack.back();
	_stack.pop_back();
	return value;
}

Value Script::call(const Value &function, const Value &self, const Values &args, Object *owner) {
	if (function.type != Value::kObject || _isStopped || _isThrown)
		return Value();

	Object *object = function.object;
	Value target = self;
	if (object->kind == Object::kSuper) {	// The constructor of what is above
		SuperObject &super = static_cast<SuperObject &>(*object);
		if (!super.owner)
			return Value();

		target = Value(super.self);
		owner = super.owner->prototype;
		const Property *constructor = super.owner->find("__constructor__", isExact());
		if (!constructor && owner)
			constructor = owner->find("constructor", isExact());
		object = constructor ? constructor->value.object : nullptr;
	}

	if (!object || object->kind != Object::kFunction)
		return Value();

	FunctionObject &callee = static_cast<FunctionObject &>(*object);
	if (_depth >= kMaxDepth) {
		if (!_isStopped)
			warning("Script::call(): Too much recursion, all actions of the Flash movie stop");
		_isStopped = true;
		return Value();
	}

	if (callee.native) {
		_depth++;
		const Value result = callee.native(*this, target, args);
		_depth--;
		return result;
	}

	Activation activation;
	activation.code = callee.code;
	activation.pool = callee.pool;
	activation.scopes = callee.scopes;
	activation.base = activation.target = callee.target;
	activation.locals = add(new Object());
	activation.scopes.push_back(activation.locals);
	activation.self = target;
	activation.callee = &callee;
	activation.owner = owner;

	Values registers;
	if (callee.hasRegisters)
		registers.resize(MAX(callee.registerCount, 1));
	activation.registers = callee.hasRegisters ? &registers : _activation ? _activation->registers : &_registers;

	const int flags = callee.flags;
	Value arguments, super;
	if (!(flags & FunctionObject::kNoArguments)) {
		ArrayObject *list = createArray();
		for (auto &arg : args)
			list->items.push_back(arg);

		list->set("callee", function);
		if (_activation && _activation->callee)
			list->set("caller", Value(_activation->callee));
		arguments = Value(list);
	}

	if (!(flags & FunctionObject::kNoSuper) && target.type == Value::kObject && _version >= 6)
		super = Value(add(new SuperObject(target.object, owner ? owner : target.object)));
	uint next = 1;
	const Common::SharedPtr<Clip> base = toClip(Value(callee.target));
	const struct {
		int flag;
		Value value;
	} preloads[] = {
		{ FunctionObject::kPreloadThis, target },
		{ FunctionObject::kPreloadArguments, arguments },
		{ FunctionObject::kPreloadSuper, super },
		{ FunctionObject::kPreloadRoot, Value(getClipObject(_player.getMain())) },
		{ FunctionObject::kPreloadParent, base && base->parent ? Value(getClipObject(_player.getShared(base->parent))) : Value() },
		{ FunctionObject::kPreloadGlobal, Value(_global) }
	};

	for (auto &preload : preloads)
		if ((flags & preload.flag) && callee.hasRegisters && next < registers.size())
			registers[next++] = preload.value;
	if (arguments.type && !(flags & FunctionObject::kPreloadArguments))
		activation.locals->set("arguments", arguments);
	if (super.type && !(flags & FunctionObject::kPreloadSuper))
		activation.locals->set("super", super);

	for (uint i = 0; i < callee.params.size(); i++) {
		const byte target2 = callee.paramRegisters[i];
		if (!target2)
			activation.locals->make(callee.params[i], isExact()).value = args.get(i);
		else if (target2 < activation.registers->size())
			(*activation.registers)[target2] = args.get(i);
	}

	Activation *caller = _activation;
	_activation = &activation;
	_depth++;
	const uint height = _stack.size();
	execute(activation, callee.start, callee.end);
	while (_stack.size() > height)
		_stack.pop_back();

	_depth--;
	_activation = caller;
	return activation.result;
}

Value Script::callMethod(const Value &value, const Common::String &name, const Values &args) {
	Object *object = toObject(value), *owner = nullptr;
	const Value function = get(object, name, &owner);

	// Natives get the text or number itself
	const bool isSuper = object && object->kind == Object::kSuper;
	return call(function, isSuper ? Value(static_cast<SuperObject *>(object)->self) : value, args, owner);
}

Value Script::construct(const Value &function, const Values &args) {
	if (function.type != Value::kObject || function.object->kind != Object::kFunction)
		return Value();

	FunctionObject &constructor = static_cast<FunctionObject &>(*function.object);
	Object *prototype = get(function.object, "prototype").object;
	Object *object = add(new Object());
	object->prototype = prototype;
	object->set("__constructor__", function);
	if (_version < 7)
		object->set("constructor", function);
	const Value result = call(function, Value(object), args, prototype);

	// The ones of the player make their own kinds of objects
	if (constructor.native && result.type == Value::kObject) {
		if (!result.object->prototype)
			result.object->prototype = prototype;
		return result;
	}

	return Value(object);
}

bool Script::callHandler(const Common::SharedPtr<Clip> &clip, const char *name, const Values &args) {
	if (!clip->object)
		return false;

	Object *owner = nullptr;
	const Value function = get(clip->object, name, &owner);
	if (function.type != Value::kObject || function.object->kind != Object::kFunction)
		return false;

	if (!_depth) {
		_deadline = g_system->getMillis() + kMaxTime;
		_isThrown = false;
	}
	call(function, Value(clip->object), args, owner);

	return true;
}

Value Script::callFunction(const Common::SharedPtr<Clip> &from, const Common::String &path, const Values &args) {
	Common::String name;
	Object *object = findPath(path, getClipObject(from), name), *owner = nullptr;
	const Value function = get(object, name, &owner);
	_deadline = g_system->getMillis() + kMaxTime;
	_isThrown = false;
	return call(function, Value(object), args, owner);
}

void Script::run(const Common::SharedPtr<Clip> &clip, const Code &code) {
	if (_isStopped)
		return;

	if (!_depth) {
		_deadline = g_system->getMillis() + kMaxTime;
		_isThrown = false;
	}

	Activation activation;
	activation.code = &code;
	activation.pool.reset(new Common::StringArray());
	activation.base = activation.target = getClipObject(clip);
	activation.scopes.push_back(activation.base);
	activation.self = Value(activation.base);
	activation.registers = &_registers;

	Activation *caller = _activation;
	_activation = &activation;
	_depth++;
	const uint height = _stack.size();
	execute(activation, 0, code.size());
	while (_stack.size() > height)
		_stack.pop_back();

	_depth--;
	_activation = caller;
	if (_isThrown && !_depth) {
		warning("Script::run(): Nothing catches the exception %s", toString(_exception).c_str());
		_isThrown = false;
	}
}

void Script::step(uint32 now) {
	for (uint i = 0; i < _timers.size() && !_isStopped; i++) {
		if ((int32)(now - _timers[i].next) < 0)
			continue;

		const Timer timer = _timers[i];
		if (timer.isOnce)
			_timers.remove_at(i--);
		else
			_timers[i].next = MAX(timer.next + timer.interval, now);

		_deadline = g_system->getMillis() + kMaxTime;
		_isThrown = false;
		if (timer.method.empty())
			call(timer.function, Value(), timer.args);
		else
			callMethod(timer.function, timer.method, timer.args);

		// It can have cleared some
		if (!timer.isOnce)
			for (uint j = 0; j < _timers.size(); j++)
				if (_timers[j].id == timer.id)
					i = j;
	}
}

// Names

// The object which has the last name of the path. Slashes and dots separate, a colon comes before a variable
Object *Script::findPath(const Common::String &path, Object *from, Common::String &name) {
	Object *object = from;
	const uint32 colon = path.findLastOf(":");
	const Common::String way = colon == Common::String::npos ? path : path.substr(0, colon);
	const bool hasSlash = way.contains('/') || colon != Common::String::npos;
	if (hasSlash && way.hasPrefix("/"))
		object = getClipObject(_player.getMain());

	Common::StringArray parts;
	Common::String part;
	for (uint i = 0; i <= way.size(); i++) {
		const char c = i < way.size() ? way[i] : '\0';
		const bool isUp = way.substr(i, 2) == ".." && part.empty();
		if (isUp) {
			parts.push_back("_parent");
			i++;
		} else if (!c || c == '/' || c == '.' || c == ':') {
			if (!part.empty())
				parts.push_back(part);
			part.clear();
		} else {
			part += c;
		}
	}

	name.clear();

	if (colon != Common::String::npos) {
		name = path.substr(colon + 1);
	} else if (!parts.empty() && !(hasSlash && parts.back() == "_parent")) {
		name = parts.back();
		parts.pop_back();
	}

	for (uint i = 0; i < parts.size() && object; i++) {
		Value next = parts[i] == "this" ? Value(object) : get(object, parts[i]);
		if (!i && next.isUndefined() && !hasSlash && _activation)	// A local variable
			next = getName(*_activation, parts[i]);
		object = next.type == Value::kObject ? next.object : nullptr;
	}

	return object;
}

static bool isPath(const Common::String &name) {
	return name.contains('.') || name.contains('/') || name.contains(':');
}

Value Script::getName(Activation &activation, const Common::String &name, Value *self) {
	if (self)
		*self = Value(activation.target);
	if (compareNames(name, "this", isExact()))
		return activation.self;

	if (isPath(name)) {
		Common::String last;
		Object *object = findPath(name, activation.target, last);
		if (self)
			*self = Value(object);
		return last.empty() ? Value(object) : get(object, last);
	}

	for (uint i = activation.scopes.size(); i > 0; i--) {
		Object *scope = activation.scopes[i - 1];
		if (scope == activation.base)
			scope = activation.target;

		Object *owner = nullptr;
		if (!has(scope, name))
			continue;
		if (self && scope->kind != Object::kClip && scope != activation.locals)
			*self = Value(scope);
		return get(scope, name, &owner);
	}

	if (_version >= 6 && compareNames(name, "_global", isExact()))
		return Value(_global);
	if (compareNames(name, "_root", isExact()) || compareNames(name, "_level0", isExact()))
		return Value(getClipObject(_player.getMain()));
	return get(_global, name);
}

void Script::setName(Activation &activation, const Common::String &name, const Value &value) {
	if (isPath(name)) {
		Common::String last;
		Object *object = findPath(name, activation.target, last);
		set(object, last, value);
		return;
	}

	for (uint i = activation.scopes.size(); i > 0; i--) {
		Object *scope = activation.scopes[i - 1];
		if (scope == activation.base)
			break;

		if (has(scope, name)) {
			set(scope, name, value);
			return;
		}
	}

	set(activation.target, name, value);
}

void Script::setTarget(Activation &activation, const Value &target) {
	const Common::SharedPtr<Clip> clip = target.type == Value::kString && target.string.empty() ? Common::SharedPtr<Clip>() : toClip(target);
	activation.target = clip ? getClipObject(clip) : activation.base;
}

bool Script::getVariable(const Common::SharedPtr<Clip> &from, const Common::String &path, Value &value) {
	Common::String name;
	Object *object = findPath(path, getClipObject(from), name);
	if (!object)
		return false;

	if (name.empty()) {
		value = Value(object);
		return true;
	}

	const bool isKnown = has(object, name);
	value = isKnown ? get(object, name) : get(_global, name);

	return isKnown || has(_global, name);
}

void Script::setVariable(const Common::SharedPtr<Clip> &from, const Common::String &path, const Value &value) {
	Common::String name;
	Object *object = findPath(path, getClipObject(from), name);
	set(object, name, value);
}

// Actions

void Script::push(const Activation &activation, const byte *data, uint size) {
	ActionReader reader(data, size);
	while (reader.pos < size) {
		const byte type = reader.readByte();
		switch (type) {
		case 0:
			push(Value(reader.readString()));
			break;

		case 1: {
			const uint32 bits = reader.readUint32();
			float value;
			memcpy(&value, &bits, 4);
			push(Value((double)value));
			break;
		}

		case 2:
			push(Value(static_cast<Object *>(nullptr)));
			break;

		case 3:
			push(Value());
			break;

		case 4: {
			const byte number = reader.readByte();
			push(activation.registers->get(number));
			break;
		}

		case 5:
			push(Value(reader.readByte() != 0));
			break;

		case 6: {	// The upper half comes first
			const uint64 high = reader.readUint32(), bits = high << 32 | reader.readUint32();
			double value;
			memcpy(&value, &bits, 8);
			push(Value(value));
			break;
		}

		case 7:
			push(Value((double)(int32)reader.readUint32()));
			break;

		case 8:
		case 9: {
			const uint index = type == 8 ? reader.readByte() : reader.readUint16();
			push(index < activation.pool->size() ? Value((*activation.pool)[index]) : Value());
			break;
		}

		default:
			warning("Script::push(): Unknown type %d", type);
			return;
		}
	}
}

FunctionObject *Script::readFunction(Activation &activation, byte code, const byte *data, uint size, uint pos) {
	ActionReader reader(data, size);
	FunctionObject *function = createFunction(nullptr);
	function->code = activation.code;
	function->pool = activation.pool;
	function->scopes = activation.scopes;
	function->target = activation.target;

	for (Object *&scope : function->scopes)
		if (scope == activation.base)
			scope = activation.target;

	function->name = reader.readString();
	const uint count = reader.readUint16();

	if (code == kDefineFunction2) {
		function->hasRegisters = true;
		function->registerCount = reader.readByte();
		function->flags = reader.readUint16();
	}

	for (uint i = 0; i < count && reader.pos < size; i++) {
		function->paramRegisters.push_back(code == kDefineFunction2 ? reader.readByte() : 0);
		function->params.push_back(reader.readString());
	}

	function->start = pos;
	function->end = MIN<uint>(pos + reader.readUint16(), activation.code->size());
	Object *prototype = createObject();
	prototype->set("constructor", Value(function));
	function->set("prototype", Value(prototype));

	return function;
}

bool Script::execute(Activation &activation, uint start, uint end) {
	const Code &code = *activation.code;
	end = MIN<uint>(end, code.size());

	for (uint pos = start; pos < end;) {
		const byte action = code[pos++];
		uint size = 0;
		if (action & 0x80) {
			if (pos + 2 > end)
				return true;

			size = READ_LE_UINT16(&code[pos]);
			pos += 2;
			if (size > end - pos)
				return true;
		}

		const byte *data = size ? &code[pos] : nullptr;
		pos += size;
		ActionReader reader(data, size);

		switch (action) {
		case kEnd:
			return true;

		case kPush:
			push(activation, data, size);
			break;

		case kConstantPool: {
			const uint count = reader.readUint16();
			activation.pool.reset(new Common::StringArray());
			for (uint i = 0; i < count && reader.pos < size; i++)
				activation.pool->push_back(reader.readString());
			break;
		}

		case kStoreRegister: {
			const byte number = reader.readByte();
			if (number < activation.registers->size() && !_stack.empty())
				(*activation.registers)[number] = _stack.back();
			break;
		}

		case kJump:
		case kIf: {
			const int16 offset = reader.readUint16();
			if (action == kIf && !toBoolean(pop()))
				break;

			const int64 next = (int64)pos + offset;
			if (next < 0 || next > (int64)code.size())
				return true;

			pos = (uint)next;

			if (offset < 0 && ++_jumps % 256 == 0 && g_system->getMillis() > _deadline) {
				if (!_isStopped)
					warning("Script::execute(): A script takes too long, all actions of the Flash movie stop");
				_isStopped = true;
			}
			break;
		}

		case kDefineFunction:
		case kDefineFunction2: {
			FunctionObject *function = readFunction(activation, action, data, size, pos);
			pos = function->end;

			if (function->name.empty())
				push(Value(function));
			else if (activation.locals)
				activation.locals->make(function->name, isExact()).value = Value(function);
			else
				set(activation.target, function->name, Value(function));
			break;
		}

		case kReturn:
			activation.result = pop();
			return false;

		case kWith: {
			const uint next = MIN<uint>(pos + reader.readUint16(), end);
			Object *object = toObject(pop());
			if (object) {
				activation.scopes.push_back(object);
				const bool goesOn = execute(activation, pos, next);
				activation.scopes.pop_back();
				if (!goesOn)
					return false;
			}

			pos = next;
			break;
		}

		case kTry: {
			enum { kHasCatch = 1, kHasFinally = 2, kInRegister = 4 };
			const byte flags = reader.readByte();
			const uint trySize = reader.readUint16(), catchSize = reader.readUint16(), finallySize = reader.readUint16();
			const Common::String name = flags & kInRegister ? "" : reader.readString();
			const byte number = flags & kInRegister ? reader.readByte() : 0;
			bool goesOn = execute(activation, pos, pos + trySize);
			pos += trySize;

			if (_isThrown && (flags & kHasCatch)) {
				_isThrown = false;

				if (!name.empty() && activation.locals)
					activation.locals->make(name, isExact()).value = _exception;
				else if (!name.empty())
					set(activation.target, name, _exception);
				else if (number < activation.registers->size())
					(*activation.registers)[number] = _exception;

				goesOn = execute(activation, pos, pos + catchSize);
			}

			pos += catchSize;

			if (flags & kHasFinally) {
				const bool wasThrown = _isThrown;
				_isThrown = false;
				if (!execute(activation, pos, pos + finallySize))
					return false;

				_isThrown |= wasThrown;
			}

			pos += finallySize;
			if (!goesOn)
				return false;
			break;
		}

		case kThrow:
			_exception = pop();
			_isThrown = true;
			return false;

		case kWaitForFrame:	// All are there
			break;

		case kWaitForFrame2:
			pop();
			break;

		default:
			if (action & 0x80 || (action >= kNextFrame && action <= kStopSounds) || (action >= kGetProperty && action <= kEndDrag) || action == kSetTarget2)
				executeTimeline(activation, action, data, size);
			else if (action >= kDelete || action == kGetVariable || action == kSetVariable || action == kCastOp || action == kImplements)
				executeObject(activation, action);
			else
				executeSimple(action);
		}

		if (_isThrown || _isStopped)
			return false;
	}

	return true;
}

// Numbers and texts
void Script::executeSimple(byte code) {
	const Value top = pop();
	const auto makeBoolean = [this](bool value) { return _version < 5 ? Value(value ? 1 : 0) : Value(value); };

	switch (code) {
	case kPop:
		break;

	case kAdd:
		push(Value(toNumber(top) + toNumber(pop())));
		break;

	case kSubtract:
		push(Value(toNumber(pop()) - toNumber(top)));
		break;

	case kMultiply:
		push(Value(toNumber(top) * toNumber(pop())));
		break;

	case kDivide: {
		const double divisor = toNumber(top), dividend = toNumber(pop());
		if (divisor == 0 && _version < 5)
			push(Value("#ERROR#"));
		else
			push(Value(dividend / divisor));
		break;
	}

	case kEquals:
		push(makeBoolean(toNumber(top) == toNumber(pop())));
		break;

	case kLess:
		push(makeBoolean(toNumber(pop()) < toNumber(top)));
		break;

	case kAnd: {
		const bool other = toBoolean(pop());
		push(makeBoolean(toBoolean(top) && other));
		break;
	}

	case kOr: {
		const bool other = toBoolean(pop());
		push(makeBoolean(toBoolean(top) || other));
		break;
	}

	case kNot:
		push(makeBoolean(!toBoolean(top)));
		break;

	case kStringEquals:
		push(makeBoolean(toString(top) == toString(pop())));
		break;

	case kStringLess:
		push(makeBoolean(toString(pop()) < toString(top)));
		break;

	case kStringLength:
	case kMBStringLength:
		push(get(Value(toString(top)), "length"));
		break;

	case kStringExtract:
	case kMBStringExtract: {
		Values args;
		args.push_back(Value(MAX(toInt(pop()), 1) - 1));
		if (toInt(top) >= 0)
			args.push_back(Value(toInt(top)));
		push(callMethod(Value(toString(pop())), "substr", args));
		break;
	}

	case kStringAdd:
		push(Value(toString(pop()) + toString(top)));
		break;

	case kToInteger:
		push(Value(toInt(top)));
		break;

	case kRandomNumber:
		push(Value(toInt(top) > 0 ? (int)_random.getRandomNumber(toInt(top) - 1) : 0));
		break;

	case kCharToAscii:
	case kMBCharToAscii: {
		const Value number = callMethod(Value(toString(top)), "charCodeAt", Values());
		push(number.number == number.number ? number : Value(0));
		break;
	}

	case kAsciiToChar:
	case kMBAsciiToChar: {
		Values args;
		args.push_back(top);
		push(callMethod(get(_global, "String"), "fromCharCode", args));
		break;
	}

	case kGetTime:
		push(top);
		push(Value(_player.getTime()));
		break;

	default:
		push(top);
		warning("Script::executeSimple(): Unknown action 0x%02x", code);
	}
}

void Script::executeObject(Activation &activation, byte code) {
	switch (code) {
	case kGetVariable:
		push(getName(activation, toString(pop())));
		break;

	case kSetVariable: {
		const Value value = pop();
		setName(activation, toString(pop()), value);
		break;
	}

	case kDefineLocal:
	case kDefineLocal2: {
		const Value value = code == kDefineLocal ? pop() : Value();
		const Common::String name = toString(pop());
		Object *scope = activation.locals ? activation.locals : activation.target;
		if (code == kDefineLocal2 && (activation.locals ? scope->find(name, isExact()) != nullptr : has(scope, name)))
			break;

		if (activation.locals)
			scope->make(name, isExact()).value = value;
		else
			set(scope, name, value);
		break;
	}

	case kDelete: {
		const Common::String name = toString(pop());
		push(Value(remove(toObject(pop()), name)));
		break;
	}

	case kDelete2: {
		const Common::String name = toString(pop());
		bool isRemoved = false;
		for (uint i = activation.scopes.size(); i > 0 && !isRemoved; i--)
			isRemoved = remove(activation.scopes[i - 1] == activation.base ? activation.target : activation.scopes[i - 1], name);
		push(Value(isRemoved || remove(_global, name)));
		break;
	}

	case kGetMember: {
		const Common::String name = toString(pop());
		push(get(toObject(pop()), name));
		break;
	}

	case kSetMember: {
		const Value value = pop();
		const Common::String name = toString(pop());
		set(toObject(pop()), name, value);
		break;
	}

	case kCallFunction: {
		const Common::String name = toString(pop());
		Values args;
		takeArgs(args);

		Value self;
		const Value function = getName(activation, name, &self);
		push(call(function, self, args));
		break;
	}

	case kCallMethod: {
		const Value name = pop(), object = pop();
		Values args;
		takeArgs(args);

		if (name.isUndefined() || (name.type == Value::kString && name.string.empty()))
			push(call(object, object.object && object.object->kind == Object::kSuper ? object : Value(), args));
		else
			push(callMethod(object, toString(name), args));
		break;
	}

	case kNewObject: {
		const Common::String name = toString(pop());
		Values args;
		takeArgs(args);
		push(construct(getName(activation, name), args));
		break;
	}

	case kNewMethod: {
		const Value name = pop(), object = pop();
		Values args;
		takeArgs(args);
		push(construct(name.isUndefined() || (name.type == Value::kString && name.string.empty()) ? object : get(toObject(object), toString(name)), args));
		break;
	}

	case kInitArray: {
		ArrayObject *array = createArray();
		takeArgs(array->items);
		push(Value(array));
		break;
	}

	case kInitObject: {
		Object *object = createObject();
		const int count = CLIP<int>(toInt(pop()), 0, _stack.size() / 2);
		for (int i = 0; i < count; i++) {
			const Value value = pop();
			set(object, toString(pop()), value);
		}

		push(Value(object));
		break;
	}

	case kTypeOf: {
		const Value value = pop();
		static const char *const names[] = { "undefined", "null", "boolean", "number", "string", "object" };
		const Common::SharedPtr<Clip> clip = value.object && value.object->kind == Object::kClip ? static_cast<ClipObject *>(value.object)->clip : Common::SharedPtr<Clip>();
		push(Value(value.type == Value::kObject && value.object->kind == Object::kFunction ? "function" : clip && clip->frames ? "movieclip" : names[value.type]));
		break;
	}

	case kTargetPath: {
		const Common::SharedPtr<Clip> clip = toClip(pop());
		push(clip ? Value(_player.getPath(clip, false)) : Value());
		break;
	}

	case kEnumerate:
	case kEnumerate2: {
		const Value value = pop();
		Object *object = toObject(code == kEnumerate ? getName(activation, toString(value)) : value);
		Common::StringArray names;
		listNames(object, names);
		push(Value(static_cast<Object *>(nullptr)));

		for (uint i = names.size(); i > 0; i--)
			push(Value(names[i - 1]));
		break;
	}

	case kAdd2: {
		const Value second = pop(), first = pop();
		const auto isDate = [this](const Value &value) { return _version >= 6 && value.object && value.object->kind == Object::kDate; };
		const Value left = toPrimitive(first, !isDate(first)), right = toPrimitive(second, !isDate(second));
		if (left.type == Value::kString || right.type == Value::kString)
			push(Value(toString(left) + toString(right)));
		else
			push(Value(toNumber(left) + toNumber(right)));
		break;
	}

	case kLess2:
	case kGreater: {
		const Value second = pop(), first = pop();
		push(code == kLess2 ? isLess(first, second) : isLess(second, first));
		break;
	}

	case kStringGreater: {
		const Common::String second = toString(pop());
		push(Value(toString(pop()) > second));
		break;
	}

	case kEquals2:
	case kStrictEquals: {
		const Value second = pop();
		push(Value(isEqual(pop(), second, code == kStrictEquals)));
		break;
	}

	case kModulo: {
		const double second = toNumber(pop());
		push(Value(fmod(toNumber(pop()), second)));
		break;
	}

	case kToNumber:
		push(Value(toNumber(pop())));
		break;

	case kToString:
		push(Value(toString(pop())));
		break;

	case kPushDuplicate:
		push(_stack.empty() ? Value() : Value(_stack.back()));
		break;

	case kStackSwap: {
		const Value second = pop(), first = pop();
		push(second);
		push(first);
		break;
	}

	case kIncrement:
		push(Value(toNumber(pop()) + 1));
		break;

	case kDecrement:
		push(Value(toNumber(pop()) - 1));
		break;

	case kInstanceOf: {
		Object *constructor = toObject(pop());
		push(Value(isInstance(toObject(pop()), constructor)));
		break;
	}

	case kCastOp: {
		const Value value = pop();
		push(isInstance(toObject(value), toObject(pop())) ? value : Value(static_cast<Object *>(nullptr)));
		break;
	}

	case kImplements: {
		Object *constructor = toObject(pop());
		Object *prototype = constructor ? get(constructor, "prototype").object : nullptr;
		Values interfaces;
		takeArgs(interfaces);

		for (auto &interface : interfaces)
			if (prototype && interface.object)
				prototype->interfaces.push_back(interface.object);
		break;
	}

	case kExtends: {
		Object *super = toObject(pop()), *sub = toObject(pop());
		if (!super || !sub)
			break;

		Object *prototype = add(new Object());
		prototype->prototype = get(super, "prototype").object;
		prototype->set("constructor", Value(super));
		prototype->set("__constructor__", Value(super));
		sub->set("prototype", Value(prototype));
		break;
	}

	case kBitAnd:
	case kBitOr:
	case kBitXor: {
		const int32 second = toInt(pop()), first = toInt(pop());
		push(Value(code == kBitAnd ? first & second : code == kBitOr ? first | second : first ^ second));
		break;
	}

	case kBitLShift:
	case kBitRShift:
	case kBitURShift: {
		const int count = toInt(pop()) & 31;
		const int32 value = toInt(pop());
		push(code == kBitLShift ? Value((int32)((uint32)value << count)) : code == kBitRShift ? Value(value >> count) : Value((double)((uint32)value >> count)));
		break;
	}

	default:
		warning("Script::executeObject(): Unknown action 0x%02x", code);
	}
}

// What moves timelines and sprites
void Script::executeTimeline(Activation &activation, byte code, const byte *data, uint size) {
	ActionReader reader(data, size);
	const Common::SharedPtr<Clip> clip = toClip(Value(activation.target));
	switch (code) {
	case kPlay:
	case kStop:
		if (clip)
			_player.setPlaying(clip, code == kPlay);
		break;

	case kNextFrame:
	case kPreviousFrame:
	case kGoToFrame:
	case kGoToLabel: {
		if (!clip || !clip->frames)
			break;

		int frame = clip->frame + (code == kNextFrame ? 1 : -1);
		if (code == kGoToFrame)
			frame = reader.readUint16();
		else if (code == kGoToLabel)
			frame = _player.findFrame(clip, reader.readString());

		_player.setPlaying(clip, false);
		if (frame >= 0 || code != kGoToLabel)
			_player.goToFrame(clip, frame);
		break;
	}

	case kGoToFrame2: {
		const byte flags = reader.readByte();
		const int bias = flags & 2 ? reader.readUint16() : 0;
		const Value value = pop();
		Common::SharedPtr<Clip> target = clip;
		int frame = -1;
		if (value.type == Value::kString) {
			const uint32 colon = value.string.findLastOf(":");
			if (colon != Common::String::npos)
				target = toClip(Value(value.string.substr(0, colon)));
			if (target)
				frame = _player.findFrame(target, colon == Common::String::npos ? value.string : value.string.substr(colon + 1));
		} else {
			frame = toInt(value) - 1;
		}

		if (!target || !target->frames || frame < 0)
			break;

		_player.setPlaying(target, flags & 1);
		_player.goToFrame(target, frame + bias);
		break;
	}

	case kCall: {
		const Value value = pop();
		Common::SharedPtr<Clip> target = clip;
		Common::String name = toString(value);
		const uint32 colon = name.findLastOf(":");
		if (colon != Common::String::npos) {
			target = toClip(Value(name.substr(0, colon)));
			name = name.substr(colon + 1);
		}

		const int frame = target ? _player.findFrame(target, name) : -1;
		if (frame >= 0 && target->frames && frame < (int)target->frames->size())
			for (auto &actions : (*target->frames)[frame].actions)
				run(target, actions);
		break;
	}

	case kToggleQuality:
		break;

	case kStopSounds:
		_player.stopSounds();
		break;

	case kSetTarget:
		setTarget(activation, Value(reader.readString()));
		break;

	case kSetTarget2:
		setTarget(activation, pop());
		break;

	case kGetURL: {
		const Common::String url = reader.readString();
		_player.openLink(url, reader.readString());
		break;
	}

	case kGetURL2: {
		enum { kLoadTarget = 1 << 6, kLoadVariables = 1 << 7 };
		const byte flags = reader.readByte();
		const Common::String window = toString(pop()), url = toString(pop());
		const Common::SharedPtr<Clip> target = url.empty() && (flags & kLoadTarget) ? _player.findClip(getTarget(), window) : Common::SharedPtr<Clip>();
		if (target)
			_player.empty(target);
		else if ((flags & (kLoadTarget | kLoadVariables)) || window.hasPrefixIgnoreCase("_level"))
			warning("STUB: Script::executeTimeline(): Loading %s into %s", url.c_str(), window.c_str());
		else
			_player.openLink(url, window);
		break;
	}

	case kGetProperty: {
		const int index = toInt(pop());
		push(takeProperty(index, toClip(pop())));
		break;
	}

	case kSetProperty: {
		const Value value = pop();
		const int index = toInt(pop());
		putProperty(index, toClip(pop()), value);
		break;
	}

	case kCloneSprite: {
		const int depth = toInt(pop());
		const Common::String name = toString(pop());
		if (const Common::SharedPtr<Clip> source = toClip(pop()))
			_player.duplicate(source, name, depth);
		break;
	}

	case kRemoveSprite:
		if (const Common::SharedPtr<Clip> target = toClip(pop()))
			_player.removeClip(target);
		break;

	case kTrace: {
		const Common::String text = toString(pop());
		debug("Flash: %s", text.c_str());
		break;
	}

	case kStartDrag: {
		const Common::SharedPtr<Clip> target = toClip(pop());
		const bool isCentered = toBoolean(pop()), isLimited = toBoolean(pop());
		Common::Rect32 limits;
		if (isLimited) {
			const double bottom = toNumber(pop()), right = toNumber(pop()), top = toNumber(pop()), left = toNumber(pop());
			limits = Player::makeRect(left, top, right, bottom);
		}

		if (target)
			_player.startDrag(target, isCentered, isLimited ? &limits : nullptr);
		break;
	}

	case kEndDrag:
		_player.stopDrag();
		break;

	default:
		warning("Script::executeTimeline(): Unknown action 0x%02x", code);
	}
}

Value Script::takeProperty(int index, const Common::SharedPtr<Clip> &clip) {
	Value value;
	if (clip && index >= 0 && index < ARRAYSIZE(clipProperties))
		getClipProperty(*this, clip, clipProperties[index], value);
	return value;
}

void Script::putProperty(int index, const Common::SharedPtr<Clip> &clip, const Value &value) {
	if (clip && index >= 0 && index < ARRAYSIZE(clipProperties))
		setClipProperty(*this, clip, clipProperties[index], value);
}

} // End of namespace Flash

} // End of namespace Director
