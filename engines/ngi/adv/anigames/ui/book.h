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

#ifndef NGI_ANIGAMES_UI_BOOK_H
#define NGI_ANIGAMES_UI_BOOK_H

#include "ngi/adv/anigames/model/book.h"
#include "ngi/adv/anigames/ui/bars.h"
#include "ngi/adv/anigames/ui/box.h"
#include "ngi/adv/anigames/ui/button.h"
#include "ngi/adv/anigames/ui/dialog.h"
#include "ngi/adv/anigames/ui/list.h"
#include "ngi/adv/anigames/ui/tabbar.h"
#include "ngi/adv/anigames/ui/text.h"

namespace NGI {

namespace AniGames {

struct Picture;

// A picture of an article in its own window (ImagePopup_ctor 4290E0, singleton 482E90)
class ImagePopup : public Dialog {
public:
	ImagePopup();
	// ImagePopup_dtor (4291D0): the picture goes
	~ImagePopup() override;

	// ImagePopup_draw (429260)
	void paint() override;
	// ImagePopup_release (429240)
	void onClose() override;
	// the slots 1, 3 and 8 of the listener (43E7C0): the window closes at a click or a key
	bool onLeftDown(const MouseEvent &event) override;
	bool onRightDown(const MouseEvent &event) override;
	bool onKeyDown(const KeyEvent &event) override;

	// the code at 429040: the window is made new
	static ImagePopup *get();
	static ImagePopup *instance() { return _instance; }
	// ImagePopup_show (4294C0): the file of the picture and the key of its credit
	void show(const Common::String &picture, const Common::String &author);

private:
	static ImagePopup *_instance;

	Picture *_picture = nullptr;
};

// The pictures, the text and the links of an article (ArticleViewer_ctor 428880, vtable 46E810)
class ArticleViewer : public Control {
public:
	enum {
		kImages = 4,
		kLinks = 4
	};

	ArticleViewer(Control *parent, const Area &area);
	// ArticleViewer_dtor (428AF0): the pictures and the children go
	~ArticleViewer() override;

	// ArticleViewer_draw (428BA0)
	void paint() override;
	// ArticleViewer_onCommand (428F70)
	void onCommand(Control *child, int code) override;

	// ArticleViewer_setLayout (429010): the text starts after the column of the pictures
	void setLayout(bool pictures);
	// ArticleViewer_setArticle (428CD0)
	void setArticle(const Article *article);
	const Article *article() const { return _article; }

private:
	const Article *_article = nullptr;
	ZoomPicButton *_buttons[kImages];
	LinkTextBox *_links[kLinks];
	TextBox *_text = nullptr;
	Picture *_pictures[kImages];
};

// The encyclopedia (HelpScreen_ctor 426520, singleton 482E60)
class HelpScreen : public Dialog {
public:
	HelpScreen();
	// HelpScreen_dtor (426590)
	~HelpScreen() override;

	// HelpScreen_onShow (426640)
	void createButtons() override;
	// HelpScreen_onClose (426880)
	void onClose() override;
	// HelpScreen_onCommand (4268C0)
	void onCommand(Control *child, int code) override;

	// HelpScreen_get (41D4C0): a new window instead of the old one
	static HelpScreen *get();
	static HelpScreen *instance() { return _instance; }
	// HelpScreen_open (426D30): the article with the name is selected, the book is shown
	void open(const char *name);

private:
	// HelpScreen_fillList (426A10), HelpScreen_selectArticle (426960)
	void fillList();
	void selectArticle(int row);

	static HelpScreen *_instance;

	TabBar *_tabs = nullptr;
	StripedList *_list = nullptr;
	VSlider *_slider = nullptr;
	ArticleViewer *_viewer = nullptr;
};

// The text of a help button with links to articles (TooltipPopup_ctor 4233E0, 482C68)
class TooltipPopup : public Dialog {
public:
	TooltipPopup();
	// TooltipPopup_dtor (423560)
	~TooltipPopup() override;

	// TooltipPopup_draw (423650)
	void paint() override;
	// TooltipPopup_release (423630)
	void onClose() override;
	// TooltipPopup_onLinkClick (423CA0): the book opens at the article
	void onCommand(Control *child, int code) override;
	// the slots 1, 3 and 8 of the listener (43E7C0): the window closes at a click or a key
	bool onLeftDown(const MouseEvent &event) override;
	bool onRightDown(const MouseEvent &event) override;
	bool onKeyDown(const KeyEvent &event) override;

	// the code at 409640 and the singleton 482C68: the window is made new
	static TooltipPopup *get();
	static TooltipPopup *instance() { return _instance; }
	// TooltipPopup_show (423720): the text of the key, in the free place near the anchor
	void show(const Common::String &textKey, const Area &anchor);

private:
	enum {
		kLinks = 2
	};

	static TooltipPopup *_instance;

	TextLines _lines;
	LinkTextBox *_links[kLinks];
};

} // End of namespace AniGames

} // End of namespace NGI

#endif
