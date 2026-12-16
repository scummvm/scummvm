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

#include "common/formats/xmlparser.h"
#include "common/memstream.h"
#include "common/ptr.h"

#include "ngi/xmlnode.h"

namespace NGI {

namespace {

// a function-local static: no global destructor
const XmlNode &emptyNode() {
	static const XmlNode node;
	return node;
}

// PP_Split (EBF98) at a separator: every part, the empty ones too (an empty number is 0)
Common::Array<Common::String> splitBy(const Common::String &text, char separator) {
	Common::Array<Common::String> parts;
	uint start = 0;
	for (uint i = 0; i < text.size(); i++) {
		if (text[i] == separator) {
			parts.push_back(Common::String(text.c_str() + start, i - start));
			start = i + 1;
		}
	}
	parts.push_back(Common::String(text.c_str() + start, text.size() - start));
	return parts;
}

// the strtod wrapper 128666, the number is stored as a float
float numberOf(const Common::Array<Common::String> &parts, uint index) {
	return index < parts.size() ? static_cast<float>(strtod(parts[index].c_str(), nullptr)) : 0.0f;
}

} // End of anonymous namespace

Common::Array<Common::String> splitBySpace(const Common::String &text) {
	return splitBy(text, ' ');
}

Common::Array<Common::String> ppSplit(const Common::String &text, char separator) {
	if (text.empty())
		return Common::Array<Common::String>();
	return splitBy(text, separator);
}

XmlNode::~XmlNode() {
	for (uint i = 0; i < _children.size(); i++)
		delete _children[i];
}

const Common::String *XmlNode::findAttr(const char *name) const {
	if (!_valid)
		return nullptr;
	for (uint i = 0; i < _attrNames.size(); i++) {
		if (_attrNames[i] == name)
			return &_attrValues[i];
	}
	return nullptr;
}

bool XmlNode::checkAttr(const char *name) const {
	return findAttr(name) != nullptr;
}

bool XmlNode::checkChild(const char *name) const {
	for (uint i = 0; i < _children.size(); i++) {
		if (_children[i]->_name == name)
			return true;
	}
	return false;
}

const XmlNode &XmlNode::child(const char *name) const {
	for (uint i = 0; i < _children.size(); i++) {
		if (_children[i]->_name == name)
			return *_children[i];
	}
	return emptyNode();
}

// CXmlNode::operator[] (129B3C): the node itself when there is no such child
const XmlNode &XmlNode::operator[](uint index) const {
	if (_children.empty())
		return *this;
	if (index >= _children.size()) {
		warning("xml_node: cannot found node 'No %u'.", index);
		return *this;
	}
	return *_children[index];
}

// CXmlNode::operator[] (129ACC): the node itself when it has no children or none of the name
const XmlNode &XmlNode::operator[](const char *name) const {
	if (_children.empty())
		return *this;
	for (uint i = 0; i < _children.size(); i++) {
		if (_children[i]->_name == name)
			return *_children[i];
	}
	warning("xml_node: cannot found node '%s'.", name);
	return *this;
}

const XmlNode *XmlNode::first() const {
	return _children.empty() ? nullptr : _children[0];
}

// CXmlNode::Last (128D2E)
const XmlNode *XmlNode::last() const {
	return _children.empty() ? nullptr : _children.back();
}

int XmlNode::siblingIndex() const {
	if (!_parent)
		return -1;
	for (uint i = 0; i < _parent->_children.size(); i++) {
		if (_parent->_children[i] == this)
			return static_cast<int>(i);
	}
	return -1;
}

// CXmlNode::Next (128D02)
const XmlNode *XmlNode::next() const {
	const int index = siblingIndex();
	if (index < 0 || static_cast<uint>(index) + 1 >= _parent->_children.size())
		return nullptr;
	return _parent->_children[index + 1];
}

// CXmlNode::Prev (128D06)
const XmlNode *XmlNode::prev() const {
	const int index = siblingIndex();
	return index <= 0 ? nullptr : _parent->_children[index - 1];
}

// CXmlNode::Next (129CD8)
const XmlNode *XmlNode::next(const char *name) const {
	const int index = siblingIndex();
	if (index >= 0) {
		for (uint i = index + 1; i < _parent->_children.size(); i++) {
			if (_parent->_children[i]->_name == name)
				return _parent->_children[i];
		}
	}
	warning("xml_node: cannot found node '%s'.", name);
	return nullptr;
}

// CXmlNode::Prev (129D3C)
const XmlNode *XmlNode::prev(const char *name) const {
	int index = siblingIndex();
	while (index > 0) {
		index--;
		if (_parent->_children[index]->_name == name)
			return _parent->_children[index];
	}
	warning("xml_node: cannot found node '%s'.", name);
	return nullptr;
}

// CXmlNode::Parent (128D0A)
const XmlNode *XmlNode::parent() const {
	return _parent;
}

// CXmlNode::Root (128D0E)
const XmlNode &XmlNode::root() const {
	const XmlNode *node = this;
	while (node->_parent)
		node = node->_parent;
	return *node;
}

const char *XmlNode::attrStr(const char *name, const char *defaultValue) const {
	const Common::String *value = findAttr(name);
	return value ? value->c_str() : defaultValue;
}

int XmlNode::attrInt(const char *name, int defaultValue) const {
	const Common::String *value = findAttr(name);
	return value ? atoi(value->c_str()) : defaultValue;
}

// CXmlNode::AttrInt64 (128C34): atoll
int64 XmlNode::attrInt64(const char *name, int64 defaultValue) const {
	const Common::String *value = findAttr(name);
	if (!value)
		return defaultValue;

	// atoll is missing on some ports
	const char *str = value->c_str();
	while (Common::isSpace(*str))
		str++;
	const bool negative = *str == '-';
	if (*str == '-' || *str == '+')
		str++;
	const int64 result = (int64)Common::String(str).asUint64();
	return negative ? -result : result;
}

bool XmlNode::attrBool(const char *name, bool defaultValue) const {
	const Common::String *value = findAttr(name);
	if (!value)
		return defaultValue;
	// the first character: '1', 't' or 'T', 'y' or 'Y'
	const char c = value->empty() ? 0 : value->firstChar();
	return c == '1' || c == 't' || c == 'T' || c == 'y' || c == 'Y';
}

// CXmlNode::AttrFloat (128CC0): the strtod wrapper 128666, the double is stored as a float
float XmlNode::attrFloat(const char *name, float defaultValue) const {
	const Common::String *value = findAttr(name);
	return value ? static_cast<float>(strtod(value->c_str(), nullptr)) : defaultValue;
}

XmlVector2 XmlNode::attrVector2(const char *name, float defaultX, float defaultY) const {
	XmlVector2 result;
	const Common::String text = attrStr(name, "");
	if (text.empty()) {
		result.x = defaultX;
		result.y = defaultY;
		return result;
	}
	const Common::Array<Common::String> parts = splitBySpace(text);
	result.x = numberOf(parts, 0);
	result.y = numberOf(parts, 1);
	return result;
}

// CXmlNode::AttrVector3 (12A744)
XmlVector3 XmlNode::attrVector3(const char *name, float defaultX, float defaultY, float defaultZ) const {
	XmlVector3 result;
	const Common::String text = attrStr(name, "");
	if (text.empty()) {
		result.x = defaultX;
		result.y = defaultY;
		result.z = defaultZ;
		return result;
	}
	const Common::Array<Common::String> parts = splitBySpace(text);
	result.x = numberOf(parts, 0);
	result.y = numberOf(parts, 1);
	result.z = numberOf(parts, 2);
	return result;
}

// CXmlNode::AttrArrVector2 (12AA48): the original reads the second number of a pair without a
// check (a one-number pair reads past the vector); a missing number is 0 here
Common::Array<XmlVector2> XmlNode::attrArrVector2(const char *name, const Common::Array<XmlVector2> &defaultValue) const {
	const Common::String text = attrStr(name, "");
	if (text.empty())
		return defaultValue;
	Common::Array<XmlVector2> result;
	const Common::Array<Common::String> pairs = splitBy(text, ',');
	for (uint i = 0; i < pairs.size(); i++) {
		const Common::Array<Common::String> parts = splitBySpace(pairs[i]);
		XmlVector2 point;
		point.x = numberOf(parts, 0);
		point.y = numberOf(parts, 1);
		result.push_back(point);
	}
	return result;
}

XmlVector4 XmlNode::attrVector4(const char *name, float defaultX, float defaultY, float defaultZ, float defaultW) const {
	XmlVector4 result;
	const Common::String text = attrStr(name, "");
	if (text.empty()) {
		result.x = defaultX;
		result.y = defaultY;
		result.z = defaultZ;
		result.w = defaultW;
		return result;
	}
	const Common::Array<Common::String> parts = splitBySpace(text);
	result.x = numberOf(parts, 0);
	result.y = numberOf(parts, 1);
	result.z = numberOf(parts, 2);
	result.w = numberOf(parts, 3);
	return result;
}

// CXmlNode::Attr(index) (129C50): a log line, then the first attribute
bool XmlNode::attrSlot(uint index, uint &slot) const {
	if (_attrNames.empty()) {
		warning("xml_node: no attributes found in node.");
		return false;
	}
	if (index >= _attrNames.size()) {
		warning("xml_node: cannot found attribute 'No %u'.", index);
		index = 0;
	}
	slot = index;
	return true;
}

const char *XmlNode::attrName(uint index) const {
	uint slot = 0;
	return attrSlot(index, slot) ? _attrNames[slot].c_str() : "";
}

const char *XmlNode::attrValue(uint index) const {
	uint slot = 0;
	return attrSlot(index, slot) ? _attrValues[slot].c_str() : "";
}

XmlColor XmlNode::attrColor(const char *name, float defaultR, float defaultG, float defaultB, float defaultA) const {
	XmlColor result;
	const Common::String text = attrStr(name, "");
	if (text.empty()) {
		result.r = defaultR;
		result.g = defaultG;
		result.b = defaultB;
		result.a = defaultA;
		return result;
	}
	const Common::Array<Common::String> parts = splitBySpace(text);
	// the first number is the alpha, then r, g, b (the original order)
	result.a = numberOf(parts, 0);
	result.r = numberOf(parts, 1);
	result.g = numberOf(parts, 2);
	result.b = numberOf(parts, 3);
	return result;
}

XmlNode *XmlNode::append(const Common::String &name) {
	XmlNode *node = new XmlNode(name);
	node->_parent = this;
	_children.push_back(node);
	return node;
}

void XmlNode::appendAttr(const Common::String &name, const Common::String &value) {
	_attrNames.push_back(name);
	_attrValues.push_back(value);
}

// Every node and attribute of the file goes into the tree
class XmlDocumentParser : public Common::XMLParser {
public:
	explicit XmlDocumentParser(XmlNode &document) {
		_nodes.push_back(&document);
	}

private:
	Common::Array<XmlNode *> _nodes;

	CUSTOM_XML_PARSER(XmlDocumentParser) {
		(void)lay; // no known keys: every key goes to handleUnknownKey
	} PARSER_END()

	bool handleUnknownKey(ParserNode *node) override {
		node->layout = _XMLkeys;
		if (static_cast<uint>(node->depth) >= _nodes.size())
			return false;
		XmlNode *child = _nodes[node->depth]->append(node->name);
		for (const auto &attribute : node->values)
			child->appendAttr(attribute._key, attribute._value);
		_nodes.resize(node->depth + 1);
		_nodes.push_back(child);
		node->ignore = true;
		return true;
	}
};

XmlNode *loadXmlDocument(const Common::Path &path) {
	Common::ScopedPtr<XmlNode> document(new XmlNode(""));
	XmlDocumentParser parser(*document);
	if (!parser.loadFile(path) || !parser.parse())
		return nullptr;
	return document.release();
}

XmlNode *loadXmlDocument(Common::SeekableReadStream *stream, const Common::String &name) {
	Common::ScopedPtr<XmlNode> document(new XmlNode(""));
	XmlDocumentParser parser(*document);
	if (!parser.loadStream(stream, name) || !parser.parse())
		return nullptr;
	return document.release();
}

XmlNode *parseXmlDocument(const Common::String &text, const Common::String &name) {
	byte *copy = static_cast<byte *>(malloc(text.size()));
	if (!copy)
		return nullptr;
	memcpy(copy, text.c_str(), text.size());
	return loadXmlDocument(new Common::MemoryReadStream(copy, text.size(), DisposeAfterUse::YES), name);
}

} // End of namespace NGI
