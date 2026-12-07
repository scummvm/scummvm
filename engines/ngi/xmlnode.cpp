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
#include "common/tokenizer.h"

#include "ngi/xmlnode.h"

namespace NGI {

namespace {

// a function-local static: no global destructor
const XmlNode &emptyNode() {
	static const XmlNode node;
	return node;
}

// PP_Split(string, 32): the numbers of the attribute, a missing one is 0 (CXmlNode::AttrVector2)
Common::Array<Common::String> splitBySpace(const Common::String &text) {
	Common::Array<Common::String> parts;
	Common::StringTokenizer tokenizer(text, " ");
	while (!tokenizer.empty())
		parts.push_back(tokenizer.nextToken());
	return parts;
}

float numberOf(const Common::Array<Common::String> &parts, uint index) {
	return index < parts.size() ? strtof(parts[index].c_str(), nullptr) : 0.0f;
}

} // End of anonymous namespace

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

const XmlNode &XmlNode::first() const {
	return _children.empty() ? emptyNode() : *_children[0];
}

const char *XmlNode::attrStr(const char *name, const char *defaultValue) const {
	const Common::String *value = findAttr(name);
	return value ? value->c_str() : defaultValue;
}

int XmlNode::attrInt(const char *name, int defaultValue) const {
	const Common::String *value = findAttr(name);
	return value ? atoi(value->c_str()) : defaultValue;
}

bool XmlNode::attrBool(const char *name, bool defaultValue) const {
	const Common::String *value = findAttr(name);
	if (!value)
		return defaultValue;
	// the first character: '1', 't' or 'T', 'y' or 'Y'
	const char c = value->empty() ? 0 : value->firstChar();
	return c == '1' || c == 't' || c == 'T' || c == 'y' || c == 'Y';
}

float XmlNode::attrFloat(const char *name, float defaultValue) const {
	const Common::String *value = findAttr(name);
	return value ? strtof(value->c_str(), nullptr) : defaultValue;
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
	_children.push_back(node);
	return node;
}

void XmlNode::appendAttr(const Common::String &name, const Common::String &value) {
	_attrNames.push_back(name);
	_attrValues.push_back(value);
}

void XmlCapture::start(const Common::String &name, int depth, const Common::StringMap &values) {
	_document.reset(new XmlNode());
	XmlNode *node = _document->append(name);
	for (const auto &attribute : values)
		node->appendAttr(attribute._key, attribute._value);
	_stack.clear();
	_stack.push_back(node);
	_rootDepth = depth;
}

bool XmlCapture::add(const Common::String &name, int depth, const Common::StringMap &values) {
	if (!active() || depth <= _rootDepth || static_cast<uint>(depth - _rootDepth) > _stack.size())
		return false;
	XmlNode *node = _stack[depth - _rootDepth - 1]->append(name);
	for (const auto &attribute : values)
		node->appendAttr(attribute._key, attribute._value);
	_stack.resize(depth - _rootDepth);
	_stack.push_back(node);
	return true;
}

const XmlNode &XmlCapture::root() const {
	return active() ? _document->first() : emptyNode();
}

void XmlCapture::clear() {
	_document.reset();
	_stack.clear();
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
