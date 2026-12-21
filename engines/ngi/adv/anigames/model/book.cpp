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

#include "ngi/adv/anigames/inifile.h"
#include "ngi/adv/anigames/model/book.h"
#include "ngi/adv/anigames/resources.h"
#include "ngi/adv/anigames/ui/text.h"

namespace NGI {

namespace AniGames {

BookArticles::~BookArticles() {
	for (uint i = 0; i < _articles.size(); i++)
		delete _articles[i];
}

// BookArticles_load (425F90)
bool BookArticles::load(Resources &resources) {
	IniFile ini;
	Common::Path path;
	Common::Array<Common::String> lines;

	for (uint i = 0; i < _articles.size(); i++)
		delete _articles[i];

	_articles.clear();

	if (!resources.folders().find("book.ini", path) || !ini.load(path))
		return false;

	ini.getSection("enum", lines);

	for (uint i = 0; i < lines.size(); i++) {
		Common::String name = lines[i];

		name.trim();

		if (!name.empty())
			_articles.push_back(loadArticle(resources, ini, name));
	}

	return true;
}

// Article_load (426140)
Article *BookArticles::loadArticle(Resources &resources, const IniFile &ini, const Common::String &name) {
	Article *article = new Article();

	article->_heading = !ini.hasKey(name.c_str(), "img");
	article->_tab = ini.getInt(name.c_str(), "tab");
	article->_key = "book_" + name;
	parse(resources, article);

	if (!article->_heading) {
		const int count = ini.getInt(name.c_str(), "img");

		for (int i = 1; i <= count; i++) {
			// Image_load (4275C0)
			const Common::String image = Common::String::format("%s%02d", name.c_str(), i);
			BookImage entry;

			entry._picture = image + ".ngb";
			entry._icon = image + "i.ngb";
			entry._author = "author_" + image;
			article->_images.push_back(entry);
		}
	}

	return article;
}

// Article_parse (427340)
void BookArticles::parse(Resources &resources, Article *article) {
	const Common::String text = resources.getText(article->_key);

	resources.eraseText(article->_key);

	if (article->_heading) {
		article->_title = text;

		return;
	}

	TextLines parts;

	splitText(text, "|", parts);

	// crash guard: the original reads the first four parts without a test
	Common::String *fields[4] = { &article->_title, &article->_head1, &article->_head2, &article->_text };

	for (uint i = 0; i < 4 && i < parts.size(); i++)
		*fields[i] = parts[i];

	for (uint i = 4; i < parts.size(); i++) {
		TextLines pair;
		BookLink link;

		splitText(parts[i], ";", pair);

		if (pair.size() > 0)
			link._text = pair[0];

		if (pair.size() > 1)
			link._address = pair[1];

		article->_links.push_back(link);
	}
}

} // End of namespace AniGames

} // End of namespace NGI
