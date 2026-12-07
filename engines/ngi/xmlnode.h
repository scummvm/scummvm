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

#ifndef NGI_XMLNODE_H
#define NGI_XMLNODE_H

#include "common/array.h"
#include "common/hash-str.h"
#include "common/path.h"
#include "common/ptr.h"
#include "common/str.h"

namespace Common {
class SeekableReadStream;
}

namespace NGI {

struct XmlVector2 {
	float x = 0;
	float y = 0;
};

struct XmlVector4 {
	float x = 0;
	float y = 0;
	float z = 0;
	float w = 0;
};

struct XmlColor {
	float r = 1;
	float g = 1;
	float b = 1;
	float a = 1;
};

/** CXmlNode (rapidxml node): original names and defaults (missing attribute: default) */
class XmlNode {
public:
	XmlNode() {}
	explicit XmlNode(const Common::String &name) : _name(name), _valid(true) {}
	~XmlNode();

	/** CXmlNode::Empty: a node that was not found */
	bool empty() const { return !_valid; }
	/** CXmlNode::Name */
	const Common::String &name() const { return _name; }
	/** CXmlNode::CheckAttr */
	bool checkAttr(const char *name) const;
	/** CXmlNode::CheckChild */
	bool checkChild(const char *name) const;
	/** CXmlNode::Child and operator[] with a name: first child with the name, else an empty node */
	const XmlNode &child(const char *name) const;
	/** CXmlNode::operator[] with an index */
	const XmlNode &operator[](uint index) const { return *_children[index]; }
	const XmlNode &operator[](const char *name) const { return child(name); }
	/** CXmlNode::ChildCount, AttrCount */
	uint childCount() const { return _children.size(); }
	uint attrCount() const { return _attrNames.size(); }
	/** CXmlNode::First: the first child (an empty node when there is none) */
	const XmlNode &first() const;

	const char *attrStr(const char *name, const char *defaultValue) const;
	int attrInt(const char *name, int defaultValue) const;
	bool attrBool(const char *name, bool defaultValue) const;
	float attrFloat(const char *name, float defaultValue) const;
	/** CXmlNode::AttrVector2: "x y", the numbers are separated by one space, a missing one is 0 */
	XmlVector2 attrVector2(const char *name, float defaultX, float defaultY) const;
	/** CXmlNode::AttrVector4 (12A830): "x y z w", a missing number is 0 */
	XmlVector4 attrVector4(const char *name, float defaultX, float defaultY, float defaultZ, float defaultW) const;
	/** CXmlNode::Attr(index) (129C50): out of range gives the first attribute and a log line;
	    the order is the parser's, not the file's */
	const char *attrName(uint index) const;
	const char *attrValue(uint index) const;
	/** CXmlNode::AttrColor (12A93C): "a r g b", the defaults are given as r g b a */
	XmlColor attrColor(const char *name, float defaultR, float defaultG, float defaultB, float defaultA) const;

	/** CXmlNode::Append / AppendAttr: for loaders that build the tree; the parent owns the node */
	XmlNode *append(const Common::String &name);
	void appendAttr(const Common::String &name, const Common::String &value);

private:
	Common::String _name;
	bool _valid = false;
	Common::Array<XmlNode *> _children;
	Common::Array<Common::String> _attrNames;
	Common::Array<Common::String> _attrValues;

	const Common::String *findAttr(const char *name) const;
	bool attrSlot(uint index, uint &slot) const;
};

/** The subtree of a node while a SAX parser walks it (D14, design 3.2): the first node is the
    root, deeper ones go below their parent, the owner reads root() when the root closes */
class XmlCapture {
public:
	/** The node at this depth opens and starts the capture (the capture before it is dropped) */
	void start(const Common::String &name, int depth, const Common::StringMap &values);
	/** A node opens: false when no capture runs or the node is not below its root */
	bool add(const Common::String &name, int depth, const Common::StringMap &values);
	bool active() const { return _document != nullptr; }
	/** The node that closes at this depth is the root of the capture */
	bool isRootClosing(int depth) const { return active() && depth == _rootDepth; }
	/** The captured root node (an empty node without a capture) */
	const XmlNode &root() const;
	void clear();

private:
	Common::ScopedPtr<XmlNode> _document;
	Common::Array<XmlNode *> _stack;
	int _rootDepth = 0;
};

/** CXmlDocument::ParseFile: the file as a tree, the document node has the root as its only child */
XmlNode *loadXmlDocument(const Common::Path &path);
/** CXmlDocument::Parse: from a stream, which is taken over; needs the <?xml?> header */
XmlNode *loadXmlDocument(Common::SeekableReadStream *stream, const Common::String &name);
/** CXmlDocument::Parse: from the text of a file (the files of SaveFiles) */
XmlNode *parseXmlDocument(const Common::String &text, const Common::String &name);

} // End of namespace NGI

#endif // NGI_XMLNODE_H
