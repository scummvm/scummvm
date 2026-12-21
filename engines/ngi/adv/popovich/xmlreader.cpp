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

#include "common/file.h"
#include "common/textconsole.h"

#include "ngi/ngi.h"
#include "ngi/objects.h"
#include "ngi/adv/popovich/framework.h"

namespace NGI {

namespace Popovich {

namespace {

// The tree of the original is built by the callbacks of expat, in the order of the file (xml_*)
class XmlTreeBuilder {
public:
	XmlTreeBuilder(const CSymbolTable &symbols) : _symbols(symbols), _current(nullptr), _root(nullptr) {}

	GameVar *parse(const Common::String &text);

private:
	const CSymbolTable &_symbols;
	// the element on top (480380) and the root (480384) of the variable tree
	GameVar *_current;
	GameVar *_root;

	GameVar *startElement(const Common::String &name);
	void endElement();
	void addAttr(GameVar *element, const Common::String &name, const Common::String &value);

	static bool isNameChar(char c);
	static void skipSpace(const Common::String &text, uint &pos);
	static bool readName(const Common::String &text, uint &pos, Common::String &name);
	static bool readValue(const Common::String &text, uint &pos, Common::String &value);
	static void appendEntity(Common::String &value, const Common::String &entity);
};

bool XmlTreeBuilder::isNameChar(char c) {
	return c != ' ' && c != '\t' && c != '\r' && c != '\n' && c != '=' && c != '>' && c != '/' && c != '<' && c != '"' && c != '\'';
}

void XmlTreeBuilder::skipSpace(const Common::String &text, uint &pos) {
	while (pos < text.size() && (text[pos] == ' ' || text[pos] == '\t' || text[pos] == '\r' || text[pos] == '\n'))
		pos++;
}

bool XmlTreeBuilder::readName(const Common::String &text, uint &pos, Common::String &name) {
	const uint start = pos;

	while (pos < text.size() && isNameChar(text[pos]))
		pos++;

	name = text.substr(start, pos - start);

	return pos > start;
}

// The character of a reference in windows-1251, '?' for the unknown (WideCharToMultiByte)
void XmlTreeBuilder::appendEntity(Common::String &value, const Common::String &entity) {
	if (entity == "lt") {
		value += '<';
	} else if (entity == "gt") {
		value += '>';
	} else if (entity == "amp") {
		value += '&';
	} else if (entity == "quot") {
		value += '"';
	} else if (entity == "apos") {
		value += '\'';
	} else if (entity.size() > 1 && entity[0] == '#') {
		const bool hex = entity[1] == 'x';
		const uint code = strtoul(entity.c_str() + (hex ? 2 : 1), nullptr, hex ? 16 : 10);

		if (code < 0x80)
			value += static_cast<char>(code);
		else if (code >= 0x410 && code <= 0x44F)
			value += static_cast<char>(code - 0x410 + 0xC0);
		else if (code == 0x401)
			value += static_cast<char>(0xA8);
		else if (code == 0x451)
			value += static_cast<char>(0xB8);
		else
			value += '?';
	} else {
		value += '&' + entity + ';';
	}
}

// The value of an attribute: the references are resolved, a tab or a line end is a space (expat)
bool XmlTreeBuilder::readValue(const Common::String &text, uint &pos, Common::String &value) {
	if (pos >= text.size() || (text[pos] != '"' && text[pos] != '\''))
		return false;

	const char quote = text[pos++];
	value.clear();

	while (pos < text.size() && text[pos] != quote) {
		const char c = text[pos];

		if (c == '&') {
			const uint end = text.find(';', pos);

			if (end == Common::String::npos)
				return false;

			appendEntity(value, text.substr(pos + 1, end - pos - 1));
			pos = end + 1;
			continue;
		}

		if (c == '\t' || c == '\r' || c == '\n')
			value += ' ';
		else
			value += c;

		pos++;
	}

	if (pos >= text.size())
		return false;

	pos++;
	return true;
}

// xml_startElement (439A80) with xml_createElementW (439A00): a node named like the element
GameVar *XmlTreeBuilder::startElement(const Common::String &name) {
	GameVar *element = new GameVar();

	element->_varName = name;
	element->_varType = 0;

	if (_root) {
		_current->addSubVar(element);
	} else {
		_root = element;
	}

	_current = element;

	return element;
}

// xml_endElement (439AD0)
void XmlTreeBuilder::endElement() {
	if (_current)
		_current = _current->_parentVarObj;
}

// xml_addAttrW (4398A0): the text gives an int, a float or a string; a string that is a name of the
// id table (gameobj.h) becomes its id
void XmlTreeBuilder::addAttr(GameVar *element, const Common::String &name, const Common::String &value) {
	GameVar *attr = new GameVar();

	attr->_varName = name;

	// GameVar_setVarValueByString (439820)
	const char first = value.empty() ? 0 : value[0];

	if (first == '-' || first == '.' || (first >= '0' && first <= '9')) {
		if (strchr(value.c_str(), '.')) {
			attr->_varType = 1;
			attr->_value.floatValue = static_cast<float>(atof(value.c_str()));
		} else {
			attr->_varType = 0;
			attr->_value.intValue = atoi(value.c_str());
		}
	} else {
		attr->_varType = 2;
		attr->_value.stringValue = scumm_strdup(value.c_str());
	}

	uint16 id = 0;

	if (attr->_varType == 2 && _symbols.lookup(attr->_value.stringValue, id)) {
		free(attr->_value.stringValue);
		attr->_varType = 0;
		attr->_value.intValue = id;
	}

	element->addAttr(attr);
}

// the parse of var_loadXml: elements and attributes, the text is not read (no character handler)
GameVar *XmlTreeBuilder::parse(const Common::String &text) {
	uint pos = 0;

	while (pos < text.size()) {
		const uint lt = text.find('<', pos);

		if (lt == Common::String::npos)
			break;

		pos = lt + 1;

		if (pos >= text.size())
			break;

		if (text[pos] == '?') {
			const uint end = text.find("?>", pos);

			if (end == Common::String::npos)
				break;

			pos = end + 2;
		} else if (text[pos] == '!') {
			uint end;

			if (text.substr(pos, 3) == "!--")
				end = text.find("-->", pos);
			else if (text.substr(pos, 8) == "![CDATA[")
				end = text.find("]]>", pos);
			else
				end = text.find('>', pos);

			if (end == Common::String::npos)
				break;

			pos = text.find('>', end) + 1;
		} else if (text[pos] == '/') {
			pos++;
			Common::String name;

			readName(text, pos, name);
			skipSpace(text, pos);

			if (pos >= text.size() || text[pos] != '>')
				break;

			pos++;
			endElement();
		} else {
			Common::String name;

			if (!readName(text, pos, name))
				break;

			// a second root is an error of the file
			if (_root && !_current)
				break;

			GameVar *element = startElement(name);
			bool selfClosing = false;
			bool failed = false;

			while (true) {
				skipSpace(text, pos);

				if (pos >= text.size()) {
					failed = true;
					break;
				}

				if (text[pos] == '>') {
					pos++;
					break;
				}

				if (text[pos] == '/') {
					if (pos + 1 >= text.size() || text[pos + 1] != '>') {
						failed = true;
						break;
					}

					pos += 2;
					selfClosing = true;
					break;
				}

				Common::String attrName;
				Common::String attrValue;

				if (!readName(text, pos, attrName)) {
					failed = true;
					break;
				}

				skipSpace(text, pos);

				if (pos >= text.size() || text[pos] != '=') {
					failed = true;
					break;
				}

				pos++;
				skipSpace(text, pos);

				if (!readValue(text, pos, attrValue)) {
					failed = true;
					break;
				}

				addAttr(element, attrName, attrValue);
			}

			if (failed)
				break;

			if (selfClosing)
				endElement();
		}
	}

	// the original reports the failure of XML_ParseBuffer and goes on with what it has
	if (_current)
		warning("gvParseXML: XML_ParseBuffer failed");

	return _root;
}

} // End of anonymous namespace

// idNames_loadHeader (43CFE0): the lines "#define NAME id"; the file ConstId.h of the same folder
// goes to another table of the original, which nothing reads
void CSymbolTable::loadHeader(const Common::Path &header) {
	Common::File file;

	if (!file.open(header))
		return;

	while (!file.eos()) {
		// CStdioFile::ReadString (80 characters)
		Common::String line = file.readLine();

		if (line.size() > 79)
			line = line.substr(0, 79);

		if (!strstr(line.c_str(), "#define") || strstr(line.c_str(), "//") == line.c_str())
			continue;

		Common::String tokens[3];
		uint count = 0;
		uint pos = 0;

		while (count < 3 && pos < line.size()) {
			while (pos < line.size() && (line[pos] == ' ' || line[pos] == '\n' || line[pos] == '\r'))
				pos++;

			const uint start = pos;

			while (pos < line.size() && line[pos] != ' ' && line[pos] != '\n' && line[pos] != '\r')
				pos++;

			if (pos > start)
				tokens[count++] = line.substr(start, pos - start);
		}

		// the original passes the missing tokens on as they are
		if (count < 3)
			continue;

		_ids[tokens[1]] = static_cast<uint16>(atoi(tokens[2].c_str()));
	}
}

// CMapStringToWord_Lookup (43D870)
bool CSymbolTable::lookup(const char *name, uint16 &id) const {
	if (!name)
		return false;

	Common::HashMap<Common::String, uint16>::const_iterator it = _ids.find(name);

	if (it == _ids.end())
		return false;

	id = it->_value;

	return true;
}

Common::String CSymbolTable::findName(uint16 id) const {
	for (Common::HashMap<Common::String, uint16>::const_iterator it = _ids.begin(); it != _ids.end(); ++it) {
		if (it->_value == id)
			return it->_key;
	}

	return "unknown";
}

// var_loadXml (439AF0): the root of the tree, null if the file is not there
GameVar *var_loadXml(const Common::Path &fileName, const Common::Path &header) {
	CSymbolTable symbols;

	symbols.loadHeader(header);

	Common::File file;

	if (!file.open(fileName))
		return nullptr;

	const uint32 size = file.size();
	Common::String text;
	char *buffer = new char[size + 1];

	file.read(buffer, size);
	buffer[size] = 0;
	text = Common::String(buffer, size);
	delete[] buffer;

	XmlTreeBuilder builder(symbols);

	return builder.parse(text);
}

} // End of namespace Popovich

} // End of namespace NGI
