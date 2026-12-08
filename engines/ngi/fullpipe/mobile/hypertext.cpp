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

#include "common/system.h"

#include "ngi/ngi.h"
#include "ngi/font.h"
#include "ngi/input.h"
#include "ngi/messages.h"
#include "ngi/scene.h"
#include "ngi/fullpipe/constants.h"
#include "ngi/fullpipe/mobile/hypertext.h"

namespace NGI {

namespace {

// CCommand::CCommand(CXmlNode &) (10EDBC): the texts of the game only have user commands
Command *createCommand(const XmlNode &node) {
	Common::StringMap attributes;
	for (uint i = 0; i < node.attrCount(); i++)
		attributes[node.attrName(i)] = node.attrValue(i);
	Common::String kind = attributes.getValOrDefault("cmd");
	kind.toUppercase();
	if (kind != "USER" && kind != "12")
		warning("STUB/untested: CHyperText::Parse: the command '%s' of a text is not a user command", kind.c_str());

	const Common::String wait = attributes.getValOrDefault("wait");
	Command *command = new Command();
	command->_cmd = kCmdUser;
	command->_messageName = attributes.getValOrDefault("type", kind);
	command->_args = attributes;
	command->_excFlags = 2;
	command->_wait = wait == "1" || wait == "true" || wait == "yes";
	return command;
}

} // End of anonymous namespace

// CHyperText::CHyperText (153894)
HyperText::HyperText(const Common::String &font, const Common::String &redFont, const Common::String &text, const XmlNode *node) {
	_font = g_ngi->getFont(font);
	_redFont = g_ngi->getFont(redFont);
	parse(text, node);
}

// CHyperText::~CHyperText (153468)
HyperText::~HyperText() {
	for (uint i = 0; i < _items.size(); i++)
		delete _items[i].command;
}

// CHyperText::Parse (153750): the pieces between the markers are plain text and links in turn
void HyperText::parse(const Common::String &text, const XmlNode *node) {
	_text = text;
	uint32 position = 0;
	uint commandIndex = 0;
	bool link = false;
	uint32 found;
	do {
		found = _text.find("[command]", position);
		Item item;
		item.hit = false;
		if (found == Common::String::npos) {
			if (position >= _text.size())
				break;
			item.start = position;
			item.end = _text.size();
		} else {
			item.start = position;
			item.end = found;
			_text.erase(found, 9);
			position = found;
		}
		if (link) {
			// a text without its node: the original indexes a null pointer
			if (!node)
				warning("STUB/untested: CHyperText::Parse: the text '%s' has no TEXT node", text.c_str());
			const XmlNode none;
			item.command = createCommand(node ? (*node)[commandIndex] : none);
			++commandIndex;
		} else {
			item.command = nullptr;
		}
		_items.push_back(item);
		link = !link;
	} while (found != Common::String::npos);
}

// CHyperText::Print (1534A8)
void HyperText::print(float x, float y, float width, float height, int align, int verticalAlign) {
	if (!_font || !_redFont)
		return;
	const float hotX = g_ngi->_inputController->_hotScreenX;
	const float hotY = g_ngi->_inputController->_hotScreenY;
	for (uint i = 0; i < _items.size(); i++) {
		Item &item = _items[i];
		if (item.command) {
			bool hit = false;
			_redFont->hitPart(_text, x, y, static_cast<int>(hotX), static_cast<int>(hotY), 0, width, height, align, verticalAlign, item.start, item.end, hit);
			_redFont->printPart(g_ngi->_backgroundSurface, _text, x, y, width, height, align, verticalAlign, item.start, item.end, XmlColor(), 0);
			item.hit = hit;
		} else {
			_font->printPart(g_ngi->_backgroundSurface, _text, x, y, width, height, align, verticalAlign, item.start, item.end, XmlColor(), 0);
		}
	}
}

// CHyperText::OnMouseUp (15361C): the position is not used, the link was found by Print
void HyperText::onMouseUp(float x, float y) {
	for (uint i = 0; i < _items.size(); i++) {
		const Item &item = _items[i];
		if (item.command && item.hit) {
			debugC(1, kDebugInfo, "INFO t %u HYPERTEXT link %u: %s %s", g_system->getMillis(), i, item.command->_messageName.c_str(),
				item.command->_args.getValOrDefault("persId").c_str());
			g_ngi->getSceneInStack(0)->execCmd(item.command, 1);
			g_ngi->playSound(SND_CMN_078, 0);
			return;
		}
	}
}

} // End of namespace NGI
