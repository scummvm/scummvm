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

#include "ngi/adv/anigames/resources.h"
#include "ngi/adv/anigames/ui/book.h"
#include "ngi/adv/anigames/ui/label.h"
#include "ngi/adv/anigames/ui/mapcontext.h"
#include "ngi/adv/anigames/ui/ui.h"

namespace NGI {

namespace AniGames {

ImagePopup *ImagePopup::_instance = nullptr;
HelpScreen *HelpScreen::_instance = nullptr;
TooltipPopup *TooltipPopup::_instance = nullptr;

namespace {

enum {
	kFrame = 14460520,
	kFill = 16631177,
	kInner = 8866561,
	kHeader = 15710079,
	kPanel = 16769471,
	kHeadText = 16904,
	kHeadShadow = 65303,
	kPopupFill = 15657417
};

BookArticles &book() {
	return *ui()->map()->_book;
}

}

// ImagePopup_ctor (4290E0)
ImagePopup::ImagePopup() : Dialog(Area(0, 0, 100, 100), nullptr, 0) {
	_font = ui()->resources().getFont(0);
}

// ImagePopup_dtor (4291D0)
ImagePopup::~ImagePopup() {
	delete _picture;
}

// the code at 429040
ImagePopup *ImagePopup::get() {
	ImagePopup *popup = new ImagePopup();

	delete _instance;
	_instance = popup;

	return popup;
}

// ImagePopup_release (429240)
void ImagePopup::onClose() {
	_instance = nullptr;
	delete this;
}

bool ImagePopup::onLeftDown(const MouseEvent &event) {
	close();

	return true;
}

bool ImagePopup::onRightDown(const MouseEvent &event) {
	close();

	return true;
}

bool ImagePopup::onKeyDown(const KeyEvent &event) {
	close();

	return true;
}

// ImagePopup_show (4294C0)
void ImagePopup::show(const Common::String &picture, const Common::String &author) {
	ui()->cursors().push(CursorStack::kWait, true);

	_picture = ui()->resources().loadPictureByName(picture.c_str(), nullptr);
	resize(_picture->width() + 25, _picture->height() + 25);
	center(true);

	if (!author.empty()) {
		setText(ui()->resources().getText(author).c_str());
		ui()->resources().eraseText(author);
	}

	ui()->cursors().pop();
}

// ImagePopup_draw (429260)
void ImagePopup::paint() {
	Screen &screen = ui()->screen();
	const int left = _area._left;
	const int top = _area._top;
	const int right = _area._right;
	const int bottom = _area._bottom;

	screen.applyFx(0, 0, 0, 1023, 767);

	if (_picture) {
		screen.line(kFrame, left, top, right, top);
		screen.line(kFrame, left, bottom, right, bottom);
		screen.line(kFrame, left, top, left, bottom);
		screen.line(kFrame, right, top, right, bottom);
		screen.rectangle(kFill, left + 1, top + 1, right - 1, bottom - 1);

		for (int inset = 11; inset <= 12; inset++) {
			screen.line(kInner, left + inset, top + inset, right - inset, top + inset);
			screen.line(kInner, left + inset, bottom - inset, right - inset, bottom - inset);
			screen.line(kInner, left + inset, top + inset, left + inset, bottom - inset);
			screen.line(kInner, right - inset, top + inset, right - inset, bottom - inset);
		}

		_picture->setOrigin(left + 13, top + 13);
		screen.putPicture(_picture);
	}

	if (!_text.empty()) {
		const int x = right - screen.textWidth(_font, _text.c_str()) - 13;
		const int y = bottom - _font->_info._height - 13;

		screen.setAlphaBlend(1, 110);
		screen.rectangle(0, x - 6, y - 4, right - 13, bottom - 13);
		screen.setAlphaBlend(0, 0);
		_font->_info._color = 0xFFFF;
		screen.text(_font, _text.c_str(), x, y);
	}

	Control::paint();
}

// ArticleViewer_ctor (428880)
ArticleViewer::ArticleViewer(Control *parent, const Area &area) : Control(parent, area) {
	for (int i = 0; i < kImages; i++) {
		_pictures[i] = nullptr;
		_buttons[i] = new ZoomPicButton(this, Area());
		_buttons[i]->hide();
	}

	for (int i = 0; i < kLinks; i++) {
		_links[i] = new LinkTextBox(this, Area(), nullptr);
		_links[i]->hide();
	}

	_text = new TextBox(this, Area(area._left + 125, area._top + 56, area._right, area._bottom), nullptr);
	_text->setMultiline(true);
	_text->setTextColor(0);
	_text->setFont(ui()->resources().getFont(3));
	_font = ui()->resources().getFont(0);
}

// ArticleViewer_dtor (428AF0)
ArticleViewer::~ArticleViewer() {
	for (int i = 0; i < kImages; i++) {
		delete _buttons[i];
		delete _pictures[i];
	}

	for (int i = 0; i < kLinks; i++)
		delete _links[i];

	delete _text;
}

// ArticleViewer_setLayout (429010)
void ArticleViewer::setLayout(bool pictures) {
	_text->setLeft(pictures ? _area._left + 125 : _area._left);
}

// ArticleViewer_setArticle (428CD0)
void ArticleViewer::setArticle(const Article *article) {
	_article = article;
	_text->setText(article->_text.c_str());

	int y = _area._top + 56;

	for (int i = 0; i < kImages; i++) {
		delete _pictures[i];
		_pictures[i] = nullptr;

		if (i >= (int)article->_images.size()) {
			_buttons[i]->disable();
			_buttons[i]->hide();

			continue;
		}

		_pictures[i] = ui()->resources().loadPictureByName(article->_images[i]._icon.c_str(), nullptr);

		const int height = _pictures[i]->height();

		_buttons[i]->enable();
		_buttons[i]->show();
		_buttons[i]->move(_area._left, y);
		_buttons[i]->resize(104, height + 4);
		_buttons[i]->setPicture(_pictures[i]);
		y += height + 6;
	}

	const int x = _text->area()._left;

	y = _text->textHeight() + _text->area()._top + 12;

	for (int i = 0; i < kLinks; i++) {
		LinkTextBox *link = _links[i];

		if (i >= (int)article->_links.size()) {
			link->disable();
			link->hide();

			continue;
		}

		link->setText(article->_links[i]._text.c_str());
		link->setLink(article->_links[i]._address);
		link->setTooltipText(article->_links[i]._address);

		const int width = ui()->screen().textWidth(link->font(), link->text().c_str());
		const int height = link->font()->_info._height;

		link->enable();
		link->show();
		link->move(x, y);
		link->resize(width, height);
		y += height + 8;
	}

	_dirty = true;
}

// ArticleViewer_onCommand (428F70)
void ArticleViewer::onCommand(Control *child, int code) {
	const int id = child->index();

	if (id >= 0 && id < (int)_article->_images.size()) {
		if (!ImagePopup::instance())
			ImagePopup::get();

		ImagePopup::instance()->show(_article->_images[id]._picture, _article->_images[id]._author);
	} else if (id >= kImages && id < (int)_article->_links.size() + kImages) {
		ui()->map()->_host->openUrl(static_cast<LinkTextBox *>(child)->link());
	}
}

// ArticleViewer_draw (428BA0)
void ArticleViewer::paint() {
	Screen &screen = ui()->screen();

	screen.rectangle(kHeader, _area._left, _area._top, _area._right, _area._top + 46);
	screen.rectangle(kPanel, _area._left, _area._top + 47, _area._right, _area._bottom);

	if (_article) {
		const int height = _font->_info._height;
		const int x = _area._left + 8;
		const int y = (2 * (_area._top - height) + 40) / 2;
		const int y2 = height + y + 6;
		const int offset = _font->_shadowOffset;

		_font->_info._color = kHeadText;
		_font->_shadowColor = kHeadShadow;

		_font->_info._color = kHeadShadow;
		screen.text(_font, _article->_head1.c_str(), x + offset, y + offset);
		_font->_info._color = kHeadText;
		screen.text(_font, _article->_head1.c_str(), x, y);

		_font->_info._color = kHeadShadow;
		screen.text(_font, _article->_head2.c_str(), x + offset, y2 + offset);
		_font->_info._color = kHeadText;
		screen.text(_font, _article->_head2.c_str(), x, y2);
	}

	Control::paint();
}

// HelpScreen_ctor (426520)
HelpScreen::HelpScreen() : Dialog(Area(0, 0, 940, 680), "dt_book", kCancel | kCenterFull | kFullScreen) {
}

// HelpScreen_dtor (426590)
HelpScreen::~HelpScreen() {
	delete _viewer;
	delete _slider;
	delete _list;
	delete _tabs;
}

// HelpScreen_get (41D4C0)
HelpScreen *HelpScreen::get() {
	HelpScreen *screen = new HelpScreen();

	delete _instance;
	_instance = screen;

	return screen;
}

// HelpScreen_onShow (426640)
void HelpScreen::createButtons() {
	Dialog::createButtons();

	_tabs = new TabBar(this);
	_tabs->addTextTab("tab_book_1");
	_tabs->addTextTab("tab_book_2");
	_tabs->addTextTab("tab_book_3");
	_tabs->addTextTab("tab_book_4");

	const int left = _area._left;
	const int top = _area._top;

	_list = new StripedList(this, Area(left + 22, top + 71, left + 248, top + 643), nullptr);
	_slider = new VSlider(this, Area(left + 247, top + 72, 0, top + 644), nullptr);
	_viewer = new ArticleViewer(this, Area(left + 287, top + 71, left + 909, top + 627));
	_list->setKeys(true);
	_list->setWheel(true);
	_tabs->setCurrent(book()._tab);
	ui()->app().host()->hideAmbient(false);
}

// HelpScreen_onClose (426880)
void HelpScreen::onClose() {
	ui()->app().host()->refreshAmbient();
	_instance = nullptr;
	delete this;
}

// HelpScreen_onCommand (4268C0)
void HelpScreen::onCommand(Control *child, int code) {
	switch (child->index()) {
	case 1:
		book()._tab = code;
		fillList();
		_list->select(book()._selected[code]);
		_slider->setValue(_list->selected() - _list->visibleCount() / 2);
		break;

	case 2:
		selectArticle(code);
		break;

	case 3:
		_list->setTop(code);
		break;

	default:
		Dialog::onCommand(child, code);
		break;
	}
}

// HelpScreen_selectArticle (426960)
void HelpScreen::selectArticle(int row) {
	book()._selected[book()._tab] = row;
	_slider->setRange(0, MAX(_list->childCount() - _list->visibleCount(), 0));
	_slider->setValue(_list->top());

	// crash guard: the original reads the row without a test
	Control *item = _list->child(row);

	if (!item)
		return;

	_viewer->setLayout(book()._tab == 0);
	_viewer->setArticle(book().at(item->data()));
}

// HelpScreen_fillList (426A10)
void HelpScreen::fillList() {
	_list->clear();

	for (uint i = 0; i < book().size(); i++) {
		const Article *article = book().at(i);

		if (article->_tab != book()._tab)
			continue;

		const Common::String text = article->_heading ? article->_title + " ^" : "_" + article->_title;
		Label *label = new Label(_list, text.c_str());

		label->setFont(ui()->resources().getFont(1));
		label->setData(i);

		if (article->_heading)
			label->disable();
	}
}

// HelpScreen_open (426D30)
void HelpScreen::open(const char *name) {
	if (name) {
		int counts[BookArticles::kTabs] = { 0, 0, 0, 0 };

		for (uint i = 0; i < book().size(); i++) {
			const Article *article = book().at(i);

			// crash guard: the original indexes the counts by the tab without a test
			if (article->_tab < 0 || article->_tab >= BookArticles::kTabs)
				continue;

			counts[article->_tab]++;

			if (!article->_heading && article->_key == name) {
				book()._tab = article->_tab;
				book()._selected[article->_tab] = counts[article->_tab] - 1;

				break;
			}
		}
	}

	createButtons();
}

// TooltipPopup_ctor (4233E0)
TooltipPopup::TooltipPopup() : Dialog(Area(), nullptr, 0) {
	for (int i = 0; i < kLinks; i++) {
		_links[i] = new LinkTextBox(this, Area(), nullptr);
		_links[i]->setBackground(true, kPopupFill);
		_links[i]->hide();
	}

	_font = ui()->resources().getFont(3);
}

// TooltipPopup_dtor (423560)
TooltipPopup::~TooltipPopup() {
	for (int i = 0; i < kLinks; i++)
		delete _links[i];
}

// the code at 409640
TooltipPopup *TooltipPopup::get() {
	TooltipPopup *popup = new TooltipPopup();

	delete _instance;
	_instance = popup;

	return popup;
}

// TooltipPopup_release (423630)
void TooltipPopup::onClose() {
	_instance = nullptr;
	delete this;
}

bool TooltipPopup::onLeftDown(const MouseEvent &event) {
	close();

	return true;
}

bool TooltipPopup::onRightDown(const MouseEvent &event) {
	close();

	return true;
}

bool TooltipPopup::onKeyDown(const KeyEvent &event) {
	close();

	return true;
}

// TooltipPopup_onLinkClick (423CA0)
void TooltipPopup::onCommand(Control *child, int code) {
	const Common::String link = static_cast<LinkTextBox *>(child)->link();

	if (!HelpScreen::instance())
		HelpScreen::get();

	HelpScreen::instance()->open(link.c_str());
}

// TooltipPopup_draw (423650)
void TooltipPopup::paint() {
	Screen &screen = ui()->screen();
	const int left = _area._left;
	const int top = _area._top;
	const int right = _area._right;
	const int bottom = _area._bottom;

	screen.line(0, left - 1, top - 1, right + 1, top - 1);
	screen.line(0, left - 1, bottom + 1, right + 1, bottom + 1);
	screen.line(0, left - 1, top - 1, left - 1, bottom + 1);
	screen.line(0, right + 1, top - 1, right + 1, bottom + 1);
	screen.rectangle(kPopupFill, left, top, right, bottom);

	_font->_info._color = 0;
	drawLines(screen, _font, left + 8, 0, top + 8, _font->_info._height + 2, _lines);
	Control::paint();
}

// TooltipPopup_show (423720)
void TooltipPopup::show(const Common::String &textKey, const Area &anchor) {
	Resources &res = ui()->resources();
	TextLines pairs[kLinks];
	uint count = 0;

	createButtons();

	Common::String body = res.getText(textKey);

	if (body.contains('|')) {
		TextLines parts;

		splitText(body, "|", parts);

		if (!parts.empty())
			body = parts[0];

		// crash guard: the original keeps two links
		for (uint i = 1; i < parts.size() && count < kLinks; i++)
			splitText(parts[i], ";", pairs[count++]);
	}

	res.eraseText(textKey);

	FontData *linkFont = _links[0]->font();
	int width = 500;
	int next = 500;
	int linkTop = 0;
	int left;
	int top;
	int right;
	int bottom;

	for (;;) {
		_lines.clear();

		int height = wrapWords(ui()->screen(), _font, body, width, _lines) * (_font->_info._height + 2) - 2;

		if (count > 0) {
			linkTop = height + 15;
			height += count * (linkFont->_info._height + 12) + 13;
		}

		const int total = height + 16;
		const int wide = width + 16;

		if (anchor._bottom >= 384 || anchor._bottom + total >= 768) {
			if (anchor._top <= 384 || anchor._top - total <= 0) {
				left = (1024 - wide) / 2;
				right = left + wide;
				top = (768 - total) / 2;
				bottom = top + total;
			} else {
				left = anchor._right - wide;
				right = anchor._right;
				top = anchor._top - total - 4;
				bottom = anchor._top - 4;
			}
		} else {
			right = anchor._right;
			left = right - wide;
			top = anchor._bottom + 4;
			bottom = anchor._bottom + total + 4;
		}

		const bool fits = left > 0 && right < 1024 && top > 0 && bottom < 768;

		next += next / 20;

		// crash guard: the original widens the text until it fits, without a limit
		if (fits || next > 1008)
			break;

		width = next;
	}

	_area._left = left;
	_area._top = top;
	_area._right = right;
	_area._bottom = bottom;

	int y = linkTop + top + 8;

	for (uint i = 0; i < kLinks; i++) {
		LinkTextBox *link = _links[i];

		if (i >= count) {
			link->disable();
			link->hide();

			continue;
		}

		link->setText(pairs[i].size() > 0 ? pairs[i][0].c_str() : "");
		link->setLink(pairs[i].size() > 1 ? pairs[i][1] : Common::String());
		link->setTooltipText(res.getText("tt_book_url"));

		const int linkWidth = ui()->screen().textWidth(link->font(), link->text().c_str());
		const int linkHeight = link->font()->_info._height;

		link->enable();
		link->show();
		link->move(left + 22, y);
		link->resize(linkWidth, linkHeight);
		y += linkHeight + 12;
	}

	_dirty = true;
}

} // End of namespace AniGames

} // End of namespace NGI
