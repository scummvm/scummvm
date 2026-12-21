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

#ifndef NGI_ANIGAMES_MODEL_BOOK_H
#define NGI_ANIGAMES_MODEL_BOOK_H

#include "common/array.h"
#include "common/str.h"

namespace NGI {

namespace AniGames {

class IniFile;
class Resources;

// A picture of an article, its icon and the key of its credit (Image_load 4275C0)
struct BookImage {
	Common::String _picture;
	Common::String _icon;
	Common::String _author;
};

// A link of an article: the text and the address (Para 24 bytes, Para_ctor 4277F0)
struct BookLink {
	Common::String _text;
	Common::String _address;
};

// An entry of the encyclopedia (Article 0x5C bytes, ctor 427060)
struct Article {
	// the tab of the book
	int _tab = 0;
	// the key of the text, book_<name>
	Common::String _key;
	// the parts of the text that are split at the bars: the title, two lines of the head, the text
	Common::String _title;
	Common::String _head1;
	Common::String _head2;
	Common::String _text;
	Common::Array<BookImage> _images;
	Common::Array<BookLink> _links;
	// the entry has no pictures: it is a heading, the whole text is the title
	bool _heading = false;
};

// The encyclopedia of book.ini (BookArticles 482C7C, BookArticles_load 425F90)
class BookArticles {
public:
	enum {
		kTabs = 4
	};

	~BookArticles();

	// BookArticles_load (425F90): the entries of [enum] in the order of the file
	bool load(Resources &resources);

	uint size() const { return _articles.size(); }
	const Article *at(uint index) const { return _articles[index]; }

	// the tab of the book that is open and the row selected in every tab (dword_482E7C, dword_482E80)
	int _tab = 0;
	int _selected[kTabs] = { 0, 0, 0, 0 };

private:
	// Article_load (426140), Article_parse (427340), Image_load (4275C0)
	Article *loadArticle(Resources &resources, const IniFile &ini, const Common::String &name);
	void parse(Resources &resources, Article *article);

	Common::Array<Article *> _articles;
};

} // End of namespace AniGames

} // End of namespace NGI

#endif
