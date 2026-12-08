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
#include "common/frac.h"
#include "common/tokenizer.h"
#include "common/translation.h"

#include "gui/widgets/list.h"
#include "gui/widgets/scrollbar.h"
#include "gui/dialog.h"
#include "gui/gui-manager.h"
#include "gui/animation/FluidScroll.h"

#include "gui/ThemeEval.h"

namespace GUI {

bool ListWidgetDefaultMatcher(void *, int, const Common::U32String &item, const Common::U32String &token) {
	return item.contains(token);
}

ListWidget::ListWidget(Dialog *boss, const Common::String &name, const Common::U32String &tooltip, uint32 cmd)
	: EditableWidget(boss, name, tooltip), _cmd(cmd) {

	_entriesPerPage = 0;
	_scrollBarWidth = 0;

	_scrollBar = new ScrollBarWidget(this, _w - _scrollBarWidth, 0, _scrollBarWidth, _h);
	_scrollBar->setTarget(this);

	// WIDGET_HOOK_DRAG: prevent hooking by a container as we need drag for ourselves
	setFlags(WIDGET_ENABLED | WIDGET_CLEARBG | WIDGET_WANT_TICKLE | WIDGET_TRACK_MOUSE | WIDGET_HOOK_DRAG);
	_type = kListWidget;
	_editMode = false;
	_numberingMode = kListNumberingOne;
	_currentPos = 0;
	_selectedItem = -1;
	_lastSelectionStartItem = -1;
	_multiSelectEnabled = false;
	_currentKeyDown = 0;

	_quickSelectTime = 0;

	// The item is selected, thus _bgcolor is used to draw the caret and _textcolorhi to erase it
	_caretInverse = true;

	// Disable text selection
	_disableSelection = true;

	// FIXME: This flag should come from widget definition
	_editable = true;

	_quickSelect = true;
	_editColor = ThemeEngine::kFontColorNormal;
	_dictionarySelect = false;

	_filterMatcher = ListWidgetDefaultMatcher;
	_filterMatcherArg = nullptr;

	_lastRead = -1;

	_hlLeftPadding = _hlRightPadding = 0;
	_leftPadding = _rightPadding = 0;
	_topPadding = _bottomPadding = 0;
	_itemSpacing = 0;

	_scrollPos = 0.0f;
	_fluidScroller = new FluidScroller();
	_wasAnimating = false;
	_isMouseDown = false;
	_isDragging = false;
	_editDragging = false;
	_dragStartY = _dragLastY = 0;
}

ListWidget::ListWidget(Dialog *boss, int x, int y, int w, int h, bool scale, const Common::U32String &tooltip, uint32 cmd)
	: EditableWidget(boss, x, y, w, h, scale, tooltip), _cmd(cmd) {

	_entriesPerPage = 0;
	_scrollBarWidth = 0;

	_scrollBar = new ScrollBarWidget(this, _w - _scrollBarWidth, 0, _scrollBarWidth, _h);
	_scrollBar->setTarget(this);

	// WIDGET_HOOK_DRAG: prevent hooking by a container as we need drag for ourselves
	setFlags(WIDGET_ENABLED | WIDGET_CLEARBG | WIDGET_WANT_TICKLE | WIDGET_TRACK_MOUSE | WIDGET_HOOK_DRAG);
	_type = kListWidget;
	_editMode = false;
	_numberingMode = kListNumberingOne;
	_currentPos = 0;
	_selectedItem = -1;
	_lastSelectionStartItem = -1;
	_multiSelectEnabled = false;
	_currentKeyDown = 0;

	_quickSelectTime = 0;

	// The item is selected, thus _bgcolor is used to draw the caret and _textcolorhi to erase it
	_caretInverse = true;

	// Disable text selection
	_disableSelection = true;

	// FIXME: This flag should come from widget definition
	_editable = true;

	_quickSelect = true;
	_editColor = ThemeEngine::kFontColorNormal;
	_dictionarySelect = false;

	_filterMatcher = ListWidgetDefaultMatcher;
	_filterMatcherArg = nullptr;

	_lastRead = -1;

	_hlLeftPadding = _hlRightPadding = 0;
	_leftPadding = _rightPadding = 0;
	_topPadding = _bottomPadding = 0;
	_itemSpacing = 0;

	_scrollBarWidth = 0;

	_scrollPos = 0.0f;
	_fluidScroller = new FluidScroller();
	_wasAnimating = false;
	_isMouseDown = false;
	_isDragging = false;
	_editDragging = false;
	_dragStartY = _dragLastY = 0;
}

ListWidget::~ListWidget() {
	unregisterTickleWidget(this);
	delete _fluidScroller;
}

ListWidget::ListWidget(Dialog *boss, int x, int y, int w, int h, const Common::U32String &tooltip, uint32 cmd)
	: ListWidget(boss, x, y, w, h, false, tooltip, cmd) {
}

void ListWidget::copyListData(const Common::U32StringArray &list) {
	Common::U32String stripped;

	_dataList.clear();
	_cleanedList.clear();

	for (uint i = 0; i < list.size(); ++i) {
		stripped = stripGUIformatting(list[i]);

		_dataList.push_back(ListData(list[i], stripped));
		_cleanedList.push_back(stripped);
	}
}


bool ListWidget::containsWidget(Widget *w) const {
	if (w == _scrollBar || _scrollBar->containsWidget(w))
		return true;
	return false;
}

Widget *ListWidget::findWidget(int x, int y) {
	if (x >= _w - _scrollBarWidth)
		return _scrollBar;

	return this;
}

int ListWidget::findDataIndex(int dataIndex) const {
	// The given index is an index in the _dataList.
	// We want the index in the current _list (which may be filtered) for this data.
	// Sanity check to avoid iterating on the _listIndex if we know the given index is invalid.
	if (dataIndex < -1 || dataIndex >= (int)_dataList.size())
		return -1;
	for (uint i = 0; i < _listIndex.size(); ++i) {
		if (_listIndex[i] == dataIndex)
			return i;
	}
	return -1;
}

void ListWidget::setSelected(int item) {
	if (item == -1) {
		// Clear selection
		clearSelection();
		_selectedItem = -1;
		markAsDirty();
		return;
	}

	if (item < 0 || item >= (int)_list.size())
		return;

	// We only have to do something if the widget is enabled and the selection actually changes
	if (isEnabled() && (_selectedItem == -1 || _selectedItem >= (int)_list.size() || _listIndex[_selectedItem] != item)) {
		if (_editMode)
			abortEditMode();

		_selectedItem = findDataIndex(item);

		// Clear previous selections and mark only this item
		if (_multiSelectEnabled) {
			clearSelection();
		}
		markSelectedItem(_selectedItem, true);

		// Notify clients that the selection changed.
		sendCommand(kListSelectionChangedCmd, _selectedItem);

		if (_selectedItem != -1 && !isItemVisible(_selectedItem)) {
			// scroll selected item to center if possible
			_currentPos = _selectedItem - _entriesPerPage / 2;
			scrollToCurrent();
		}
		markAsDirty();
	}
}

bool ListWidget::isItemSelected(int item) const {
	// Convert to actual item index if filtering is active
	int actualItem = item;
	if (!_listIndex.empty() && item >= 0 && item < (int)_listIndex.size()) {
		actualItem = _listIndex[item];
	}

	if (actualItem >= 0 && actualItem < (int)_selectedItems.size()) {
		return _selectedItems[actualItem];
	}
	return false;
}

void ListWidget::markSelectedItem(int item, bool state) {
	// Initialize _lastSelectionStartItem if not already set
	if (state && _lastSelectionStartItem == -1) {
		_lastSelectionStartItem = item;
	}

	// Convert to actual item index if filtering is active
	int actualItem = item;
	if (!_listIndex.empty() && item >= 0 && item < (int)_listIndex.size()) {
		actualItem = _listIndex[item];
	}

	if (actualItem >= 0 && actualItem < (int)_selectedItems.size()) {
		_selectedItems[actualItem] = state;
		markAsDirty();
	}
}

void ListWidget::clearSelection() {
	// Fill all with false to clear selection
	Common::fill(_selectedItems.begin(), _selectedItems.end(), false);
	_lastSelectionStartItem = -1;
	markAsDirty();
}

void ListWidget::selectItemRange(int from, int to) {
	if (from > to)
		SWAP(from, to);

	for (int i = from; i <= to; ++i) {
		markSelectedItem(i, true);
	}
	markAsDirty();
}

void ListWidget::setList(const Common::U32StringArray &list) {
	if (_editMode && _caretVisible)
		drawCaret(true);

	// Copy everything
	copyListData(list);
	_list = list;
	_filter.clear();
	_listIndex.clear();

	int size = list.size();
	if (_currentPos >= size)
		_currentPos = size - 1;
	if (_currentPos < 0)
		_currentPos = 0;
	_scrollPos = (float)_currentPos * (kLineHeight + _itemSpacing);
	_fluidScroller->setPosition(_scrollPos, false);
	_selectedItem = -1;
	// Resize and clear bool array
	_selectedItems.clear();
	_selectedItems.resize(size, false);
	_lastSelectionStartItem = -1;
	_editMode = false;
	g_system->setFeatureState(OSystem::kFeatureVirtualKeyboard, false);
	scrollBarRecalc();
}

void ListWidget::append(const Common::String &s) {
	Common::U32String stripped = stripGUIformatting(s);
	_dataList.push_back(ListData(s, stripped));
	_cleanedList.push_back(stripped);
	_list.push_back(s);

	setFilter(_filter, false);

	scrollBarRecalc();
}

int ListWidget::getVisualPos(int dataIndex) const {
	// If no filtering, visual index equals data index
	if (_listIndex.empty()) {
		return dataIndex;
	}

	// Find visual index by searching _listIndex for dataIndex
	for (uint i = 0; i < _listIndex.size(); ++i) {
		if (_listIndex[i] == dataIndex) {
			return i;
		}
	}

	// Not found
	return -1;
}

void ListWidget::scrollTo(int item) {
	int size = _list.size();
	if (item >= size)
		item = size - 1;
	if (item < 0)
		item = 0;

	if (_currentPos != item) {
		_currentPos = item;
		_scrollPos = (float)_currentPos * (kLineHeight + _itemSpacing);
		_fluidScroller->setPosition(_scrollPos, false);
		checkBounds();
		scrollBarRecalc();
		markAsDirty();
	}
}

void ListWidget::scrollBarRecalc() {
	const int lineHeight = kLineHeight + _itemSpacing;
	const int visibleHeight = _h - _topPadding - _bottomPadding;
	_scrollBar->_numEntries = _list.size() * lineHeight;
	_scrollBar->_entriesPerPage = visibleHeight;
	int maxScroll = MAX(0, _scrollBar->_numEntries - _scrollBar->_entriesPerPage);
	_scrollBar->_currentPos = CLIP<int>((int)_scrollPos, 0, maxScroll);
	_scrollBar->_singleStep = lineHeight;
	_scrollBar->recalc();
	_fluidScroller->setBounds((float)maxScroll, (float)visibleHeight, (float)_scrollBar->_singleStep);
}

void ListWidget::handleTickle() {
	if (_editMode)
		EditableWidget::handleTickle();
	_scrollBar->handleTickle();

	if (_fluidScroller->update(g_system->getMillis(), _scrollPos)) {
		applyScrollPos();
	} else {
		unregisterTickleWidget(this);
	}
}

void ListWidget::cancelTickle() {
	_fluidScroller->stopAnimation();
}

void ListWidget::applyScrollPos() {
	const int lineHeight = kLineHeight + _itemSpacing;
	_currentPos = (int)(_scrollPos / lineHeight);
	scrollBarRecalc();
	g_gui.scheduleTopDialogRedraw();
}

void ListWidget::handleMouseDown(int x, int y, int button, int clickCount) {
	if (!isEnabled())
		return;

	_isMouseDown = true;
	_isDragging = false;
	_editDragging = false;
	_dragLastY = 0;
	_wasAnimating = _fluidScroller->isAnimating();
	_fluidScroller->stopAnimation();

	if (_editMode) {
		if (button == 1 && findItem(x, y) == _selectedItem) {
			_editDragging = true;
			clearSelection();
			updateEditCaret(getEditTextX(x));
			return;
		}
		abortEditMode();
	}

	if (button == 1) {
		_dragStartY = y;
		_dragLastY = y;
	}
}

void ListWidget::handleMouseUp(int x, int y, int button, int clickCount) {
	if (button == 1 || button == 2) {
		if (_editDragging) {
			_editDragging = false;
			_isMouseDown = false;
			_wasAnimating = false;
			if (clickCount == 2 && (_selectedItem == findItem(x, y)) && _selectedItem >= 0) {
				sendCommand(kListItemDoubleClickedCmd, _selectedItem);
			}
			return;
		}
		if (_isMouseDown && button == 1 && _isDragging) {
			_fluidScroller->startFling();
			registerTickleWidget(this);
		}

		if (_isMouseDown && !_isDragging && !_wasAnimating) {
			// Perform selection
			int newSelectedItem = findItem(x, y);
			if (newSelectedItem != -1) {
				// Get modifier keys
				int modifiers = g_system->getEventManager()->getModifierState();
				bool ctrlClick = (modifiers & Common::KBD_CTRL) != 0;
				bool shiftClick = (modifiers & Common::KBD_SHIFT) != 0;

				// Only handle multi-select if it's enabled
				if (_multiSelectEnabled && (shiftClick || ctrlClick)) {
					if (shiftClick && _lastSelectionStartItem != -1) {
						// Shift+Click: Select range from last selection start to current item
						_selectedItem = newSelectedItem;
						selectItemRange(_lastSelectionStartItem, newSelectedItem);
						_lastSelectionStartItem = newSelectedItem;
						sendCommand(kListSelectionChangedCmd, _selectedItem);
					} else if (ctrlClick) {
						// Ctrl+Click: Add/remove from selection
						if (isItemSelected(newSelectedItem)) {
							markSelectedItem(newSelectedItem, false);
						} else {
							markSelectedItem(newSelectedItem, true);
							_selectedItem = newSelectedItem;
							_lastSelectionStartItem = newSelectedItem;
						}
						sendCommand(kListSelectionChangedCmd, _selectedItem);
					}
				} else {
					// Regular click: Clear previous selection and select only this item
					clearSelection();
					_selectedItem = newSelectedItem;
					markSelectedItem(newSelectedItem, true);
					sendCommand(kListSelectionChangedCmd, _selectedItem);
				}

				// Notify clients if an item was clicked
				if (newSelectedItem >= 0) {
					sendCommand(kListItemSingleClickedCmd, _selectedItem);
				}

				markAsDirty();
			}
		}

		_isMouseDown = false;
		_isDragging = false;
	}

	// If this was a double click and the mouse is still over
	// the selected item, send the double click command
	if (!_wasAnimating && clickCount == 2 && (_selectedItem == findItem(x, y)) &&
		_selectedItem >= 0) {
		sendCommand(kListItemDoubleClickedCmd, _selectedItem);
	}
	_wasAnimating = false;
}

void ListWidget::cancelDrag() {
	if (_isDragging) {
		_fluidScroller->stopAnimation();
	}
	_dragStartY = _dragLastY = 0;
	_isMouseDown = false;
	_isDragging = false;
}

void ListWidget::handleMouseWheel(int x, int y, int direction) {
	if (!_scrollBar->isVisible())
		return;

	_fluidScroller->handleMouseWheel(direction);
	registerTickleWidget(this);
}

void ListWidget::handleMouseMoved(int x, int y, int button) {
	if (!isEnabled())
		return;

	if (_editMode && _editDragging) {
		int editX = getEditTextX(x);
		if (!g_gui.useRTL() && editX < 0 && _editScrollOffset > 0) {
			_editScrollOffset += editX;
			if (_editScrollOffset < 0)
				_editScrollOffset = 0;
		}
		updateEditCaret(editX);
		return;
	}

	if (_isMouseDown && _dragLastY != 0 && _scrollBar->isVisible()) {
		if (!_isDragging && ABS(y - _dragStartY) > kDragThreshold)
			_isDragging = true;

		if (_isDragging) {
			int deltaY = _dragLastY - y;
			_dragLastY = y;

			if (deltaY != 0) {
				_fluidScroller->feedDrag(g_system->getMillis(), deltaY);
				_scrollPos = _fluidScroller->getVisualPosition();

				applyScrollPos();
			}
			return;
		}
	}

	// Determine if we are inside the widget
	if (x < 0 || x > _w)
		return;

	// First check whether the selection changed
	int item = findItem(x, y);

	if (item != -1) {
		if(_lastRead != item) {
			read(stripGUIformatting(_list[item]));
			_lastRead = item;
		}
	}
	else
		_lastRead = -1;
}

void ListWidget::handleMouseLeft(int button) {
	_lastRead = -1;
}


int ListWidget::findItem(int x, int y) const {
	if (y < _topPadding || y >= _h - _bottomPadding)
		return -1;

	int item = (y - _topPadding + (int)_scrollPos) / (kLineHeight + _itemSpacing);

	if (item >= 0 && item < (int)_list.size())
		return item;
	else
		return -1;
}

static int matchingCharsIgnoringCase(const char *x, const char *y, bool &stop, bool dictionary) {
	int match = 0;
	if (dictionary) {
		x = scumm_skipArticle(x);
		y = scumm_skipArticle(y);
	}
	while (*x && *y && tolower(*x) == tolower(*y)) {
		++x;
		++y;
		++match;
	}
	stop = !*y || (*x && (tolower(*x) >= tolower(*y)));
	return match;
}

int ListWidget::findSelectableItem(int item, int direction) const {
	int newItem = item;
	while (newItem >= 0 && newItem < (int)_list.size()) {
		if (isItemSelectable(newItem))
			return newItem;
		newItem += direction;
	}
	return -1;
}

bool ListWidget::handleKeyDown(Common::KeyState state) {
	bool handled = true;
	bool dirty = false;
	int oldSelectedItem = _selectedItem;

	if (!_editMode && !(state.flags & (Common::KBD_CTRL | Common::KBD_ALT)) &&
			state.keycode <= Common::KEYCODE_z && Common::isPrint(state.ascii)) {
		// Quick selection mode: Go to first list item starting with this key
		// (or a substring accumulated from the last couple key presses).
		// Only works in a useful fashion if the list entries are sorted.
		// Keys held with Ctrl or Alt are left alone, so that they can still
		// reach the dialog's hotkey handling.
		uint32 time = g_system->getMillis();
		if (_quickSelectTime < time) {
			_quickSelectStr = (char)state.ascii;
		} else {
			_quickSelectStr += (char)state.ascii;
		}
		_quickSelectTime = time + kQuickSelectDelay;

		if (_quickSelect) {
			clearSelection();
			markSelectedItem(_selectedItem, false);

			// FIXME: This is bad slow code (it scans the list linearly each time a
			// key is pressed); it could be much faster. Only of importance if we have
			// quite big lists to deal with -- so for now we can live with this lazy
			// implementation :-)
			int newSelectedItem = 0;
			int bestMatch = 0;
			bool stop;
			for (const auto &entry : _list) {
				const int match = matchingCharsIgnoringCase(stripGUIformatting(entry).encode().c_str(), _quickSelectStr.c_str(), stop, _dictionarySelect);
				if (match > bestMatch || stop) {
					_selectedItem = newSelectedItem;
					bestMatch = match;
					if (stop)
						break;
				}
				newSelectedItem++;
			}

			markSelectedItem(_selectedItem, true);
			scrollToCurrent();
		} else {
			sendCommand(_cmd, 0);
		}
	} else if (_editMode) {
		// Class EditableWidget handles all text editing related key presses for us
		handled = EditableWidget::handleKeyDown(state);
	} else {
		// not editmode

		switch (state.keycode) {
		case Common::KEYCODE_RETURN:
		case Common::KEYCODE_KP_ENTER: {
			// Disable activation if multi-select is enabled and multiple items are selected
			int selectedCount = 0;
			for (int i = 0; i < (int)_selectedItems.size(); ++i) {
				if (_selectedItems[i]) selectedCount++;
			}
			if (_multiSelectEnabled && selectedCount > 1) {
					break;
			}
			if (_selectedItem >= 0) {
				// override continuous enter keydown
				if (_editable && (_currentKeyDown != Common::KEYCODE_RETURN && _currentKeyDown != Common::KEYCODE_KP_ENTER)) {
					dirty = true;
					startEditMode();
				} else
					sendCommand(kListItemActivatedCmd, _selectedItem);
			}
			scrollToCurrent();
			break;
		}

		// Keypad & special keys
		//   - if num lock is set, we do not handle the keypress
		//   - if num lock is not set, we either fall down to the special key case
		//     or ignore the key press for 0, 4, 5 and 6

		case Common::KEYCODE_KP_PERIOD:
			if (state.flags & Common::KBD_NUM) {
				handled = false;
				break;
			}
			// fall through
		case Common::KEYCODE_BACKSPACE:
		case Common::KEYCODE_DELETE:
			if (_selectedItem >= 0) {
				sendCommand(kListItemRemovalRequestCmd, _selectedItem);
			}
			scrollToCurrent();
			break;

		case Common::KEYCODE_KP1:
			if (state.flags & Common::KBD_NUM) {
				handled = false;
				break;
			}
			// fall through
		case Common::KEYCODE_END:
			clearSelection();
			scrollTo((int)_list.size() - 1);
			_selectedItem = findSelectableItem((int)_list.size() - 1, -1);
			markSelectedItem(_selectedItem, true);
			scrollToCurrent();
			break;

		case Common::KEYCODE_KP2:
			if (state.flags & Common::KBD_NUM) {
				handled = false;
				break;
			}
			// fall through
		case Common::KEYCODE_DOWN:
			// Down: Add next item to selection (Ctrl+Click logic without toggle)
			if (_selectedItem < (int)_list.size() - 1) {
				int newItem = _selectedItem + 1;
				bool scrolled = false;
				if (_multiSelectEnabled && g_system->getEventManager()->getModifierState() & Common::KBD_SHIFT) {
					// Skip selecting Group Headers
					newItem = findSelectableItem(newItem, 1);

					if (newItem != -1) {
						if (_lastSelectionStartItem < newItem)
							markSelectedItem(newItem, true);
						else
							markSelectedItem(_selectedItem, false);
						_selectedItem = newItem;
						scrolled = true;
					}
				} else {
					clearSelection();
					// Skip selecting Group Headers
					newItem = findSelectableItem(newItem, 1);
					if (newItem != -1) {
						_selectedItem = newItem;
						scrolled = true;
					}
					// If dead end, restore the previous selection
					markSelectedItem(_selectedItem, true);
				}
				if (_selectedItem < (int)_list.size() && !isItemVisible(_selectedItem))
					scrollToCurrent();
				// If there are no selectable items, Scroll to Bottom
				if (!scrolled)
					scrollTo((int)_list.size() - 1);
			}
			break;

		case Common::KEYCODE_KP3:
			if (state.flags & Common::KBD_NUM) {
				handled = false;
				break;
			}
			// fall through
		case Common::KEYCODE_PAGEDOWN:
			{
				int newItem = _selectedItem + _entriesPerPage - 1;
				if (newItem >= (int)_list.size()) {
					newItem = _list.size() - 1;
					scrollTo((int)_list.size() - 1);
				}

				newItem = findSelectableItem(newItem, -1);

				if (newItem != -1) {
					clearSelection();
					_selectedItem = newItem;
					markSelectedItem(_selectedItem, true);
					scrollToCurrent();
				}
				break;
			}

		case Common::KEYCODE_KP7:
			if (state.flags & Common::KBD_NUM) {
				handled = false;
				break;
			}
			// fall through
		case Common::KEYCODE_HOME:
			clearSelection();
			scrollTo(0);
			_selectedItem = findSelectableItem(0, 1);
			markSelectedItem(_selectedItem, true);
			scrollToCurrent();
			break;

		case Common::KEYCODE_KP8:
			if (state.flags & Common::KBD_NUM) {
				handled = false;
				break;
			}
			// fall through
		case Common::KEYCODE_UP:
			// Up: Add previous item to selection (Ctrl+Click logic without toggle)
			if (_selectedItem > 0) {
				int newItem = _selectedItem - 1;
				bool scrolled = false;
				if (_multiSelectEnabled && g_system->getEventManager()->getModifierState() & Common::KBD_SHIFT) {
					// Skip selecting Group Headers
					newItem = findSelectableItem(newItem, -1);
					if (newItem != -1) {
						if (_lastSelectionStartItem > newItem)
							markSelectedItem(newItem, true);
						else
							markSelectedItem(_selectedItem, false);
						_selectedItem = newItem;
						scrolled = true;
					}
				} else {
					clearSelection();
					// Skip selecting Group Headers
					newItem = findSelectableItem(newItem, -1);
					if (newItem != -1) {
						_selectedItem = newItem;
						scrolled = true;
					}
					// If dead end, restore the previous selection
					markSelectedItem(_selectedItem, true);
				}
				if (_selectedItem >= 0 && !isItemVisible(_selectedItem))
					scrollToCurrent();
				// If there are no selectable items, Scroll to Top
				if (!scrolled)
					scrollTo(0);
			}
			break;

		case Common::KEYCODE_KP9:
			if (state.flags & Common::KBD_NUM) {
				handled = false;
				break;
			}
			// fall through
		case Common::KEYCODE_PAGEUP:
			{
				int newItem = _selectedItem - _entriesPerPage + 1;
				if (newItem < 0) {
					newItem = 0;
					scrollTo(0);
				}

				newItem = findSelectableItem(newItem, 1);

				if (newItem != -1) {
					clearSelection();
					_selectedItem = newItem;
					markSelectedItem(_selectedItem, true);
					scrollToCurrent();
				}
				break;
			}
		default:
			handled = false;
		}
	}

	if (dirty || _selectedItem != oldSelectedItem)
		markAsDirty();

	if (_selectedItem != oldSelectedItem) {
		if (_selectedItem >= 0 && _selectedItem < (int)_list.size())
			read(stripGUIformatting(_list[_selectedItem]));
		_lastRead = -1;

		sendCommand(kListSelectionChangedCmd, _selectedItem);
		// also draw scrollbar
		_scrollBar->markAsDirty();
	}

	return handled;
}

bool ListWidget::handleKeyUp(Common::KeyState state) {
	if (state.keycode == _currentKeyDown)
		_currentKeyDown = 0;
	return true;
}

Common::U32String ListWidget::getSpokenDescription() const {
	// Name the list by the text before it, or its tooltip. Fall back on
	// naming the kind of control only when there is neither, so that an
	// unlabelled list is still audible rather than silent. Follow it with
	// the current selection, so that arriving here says what is under the
	// cursor.
	// I18N: Spoken by text-to-speech to name an unlabelled list of items
	Common::U32String description = findSpokenName(_("list"));

	if (_selectedItem >= 0 && _selectedItem < (int)_list.size())
		description += Common::U32String(", ") + stripGUIformatting(_list[_selectedItem]);

	return description;
}

void ListWidget::receivedFocusWidget() {
	_inversion = ThemeEngine::kTextInversionFocus;

	// Redraw the widget so the selection color will change
	markAsDirty();
}

void ListWidget::lostFocusWidget() {
	_inversion = ThemeEngine::kTextInversion;
	// If we lose focus, we simply forget the user changes
	_editMode = false;
	_editDragging = false;
	clearSelection();
	g_system->setFeatureState(OSystem::kFeatureVirtualKeyboard, false);
	drawCaret(true);
	markAsDirty();
}

void ListWidget::handleCommand(CommandSender *sender, uint32 cmd, uint32 data) {
	switch (cmd) {
	case kSetPositionCmd:
		if ((int)_scrollPos != (int)data) {
			_scrollPos = (float)data;
			_fluidScroller->stopAnimation();
			_scrollPos = _fluidScroller->setPosition(_scrollPos, false);
			applyScrollPos();

			// Scrollbar actions cause list focus (which triggers a redraw)
			// NOTE: ListWidget's boss is always GUI::Dialog
			((GUI::Dialog *)_boss)->setFocusWidget(this);
		}
		break;
	default:
		break;
	}
}

void ListWidget::drawWidget() {
	int i, pos, len = _list.size();
	Common::U32String buffer;

	// Draw a thin frame around the list.
	g_gui.theme()->drawWidgetBackground(Common::Rect(_x, _y, _x + _w, _y + _h),
	                                    ThemeEngine::kWidgetBackgroundBorder);

	// Draw the list items
	const int lineHeight = kLineHeight + _itemSpacing;
	const int firstItem = MAX(0, (int)(_scrollPos / lineHeight));
	const int offset = _scrollPos < 0 ? (int)_scrollPos : (int)_scrollPos % lineHeight;

	Common::Rect innerRect(_x, _y + _topPadding, _x + _w - _scrollBarWidth, _y + _h - _bottomPadding);
	Common::Rect oldClip = g_gui.theme()->swapClipRect(innerRect.findIntersectingRect(g_gui.theme()->getClipRect()));

	for (i = 0, pos = firstItem; i <= _entriesPerPage && pos < len; i++, pos++) {
		const int y = _y + _topPadding + lineHeight * i - offset;
		ThemeEngine::TextInversionState inverted = ThemeEngine::kTextInversionNone;

		// Draw the selected item inverted, on a highlighted background.
		if (isItemSelected(pos))
			inverted = _inversion;

		// Get state for drawing the item text
		ThemeEngine::WidgetStateInfo itemState = getItemState(pos);

		Common::Rect r(getEditRect());
		int pad = _leftPadding;
		int rtlPad = (_x + r.left + _leftPadding) - (_x + _hlLeftPadding);

		// If in numbering mode & not in RTL based GUI, we first print a number prefix
		if (_numberingMode != kListNumberingOff && g_gui.useRTL() == false) {
			buffer = Common::String::format("%2d. ", (pos + _numberingMode));
			g_gui.theme()->drawText(Common::Rect(_x + _hlLeftPadding, y, _x + r.left + _leftPadding, y + lineHeight),
									buffer, itemState, _drawAlign, inverted, _leftPadding, true);
			pad = 0;
		}

		Common::Rect r1(_x + r.left, y, _x + r.right, y + lineHeight);

		if (g_gui.useRTL()) {
			if (_scrollBar->isVisible()) {
				r1.translate(_scrollBarWidth, 0);
			}

			if (_numberingMode != kListNumberingOff) {
				r1.translate(-rtlPad, 0);
			}
		}

		ThemeEngine::FontColor color = ThemeEngine::kFontColorFormatting;
		bool useEllipsis = true;

		if (_selectedItem == pos && _editMode) {
			buffer = _editString;
			color = _editColor;
			adjustOffset();
			if (_drawAlign != Graphics::kTextAlignRight)
				pad -= _editScrollOffset;
			useEllipsis = false;
		} else {
			buffer = _list[pos];
		}

		drawFormattedText(r1, buffer, itemState, _drawAlign, inverted, pad, useEllipsis, color);

		// If in numbering mode & using RTL layout in GUI, we print a number suffix after drawing the text
		if (_numberingMode != kListNumberingOff && g_gui.useRTL()) {
			buffer = Common::String::format(" .%2d", (pos + _numberingMode));

			Common::Rect r2 = r1;

			r2.left = r1.right;
			r2.right = r1.right + rtlPad;

			g_gui.theme()->drawText(r2, buffer, itemState, _drawAlign, inverted, _leftPadding, true);
		}
	}

	g_gui.theme()->swapClipRect(oldClip);

	if (_editMode) {
		EditableWidget::drawWidget();
	}
}

Common::Rect ListWidget::getEditRect() const {
	const int scrollbarW = (_scrollBar && _scrollBar->isVisible()) ? _scrollBarWidth : 0;
	int editWidth = _w - _hlLeftPadding - _hlRightPadding - scrollbarW;
	// Ensure r will always be a valid rect
	if (editWidth < 0) {
		editWidth = 0;
	}

	const int fontHeight = g_gui.getFontHeight();
	const int lineHeight = kLineHeight + _itemSpacing;

	// Center the caret/text vertically inside the line
	Common::Rect r(_hlLeftPadding, 0, _hlLeftPadding + editWidth, fontHeight);
	const int offset = (_selectedItem - _currentPos) * lineHeight + _topPadding + (lineHeight - fontHeight) / 2;
	r.top += offset;
	r.bottom += offset;

	if (_numberingMode != kListNumberingOff) {
		// FIXME: Assumes that all digits have the same width.
		Common::String temp = Common::String::format("%2d. ", (_list.size() - 1 + _numberingMode));
		r.left += g_gui.getStringWidth(temp) + _leftPadding;
		// Make sure we don't go farther than right
		if (r.right < r.left) {
			r.right = r.left;
		}
	}

	return r;
}

int ListWidget::getEditTextX(int x) const {
	const Common::Rect r(getEditRect());
	if (g_gui.useRTL()) {
		int r1Left = r.left;
		if (_scrollBar && _scrollBar->isVisible())
			r1Left += _scrollBarWidth;
		if (_numberingMode != kListNumberingOff)
			r1Left -= (r.left + _leftPadding - _hlLeftPadding);
		return x - r1Left;
	}
	return x - (r.left + (_numberingMode == kListNumberingOff ? _leftPadding : 0));
}

void ListWidget::updateEditCaret(int editX) {
	if (_caretVisible)
		drawCaret(true);
	setCaretPos(findCaretPosAt(editX, getEditRect().width()));
	_caretTime = g_system->getMillis() + kCaretBlinkTime;
	markAsDirty();
}

int ListWidget::getCaretOffset() const {
	Common::U32String substr(_editString.begin(), _editString.begin() + _caretPos);
	Common::U32String stripped = stripGUIformatting(substr);
	return g_gui.getStringWidth(stripped, _font) - _editScrollOffset;
}

void ListWidget::checkBounds() {
	if (_currentPos < 0 || _entriesPerPage > (int)_list.size())
		_currentPos = 0;
	else if (_currentPos + _entriesPerPage > (int)_list.size())
		_currentPos = _list.size() - _entriesPerPage;
}

void ListWidget::scrollToCurrent() {
	// Only do something if the current item is not in our view port
	if (_selectedItem != -1 && _selectedItem < _currentPos) {
		// it's above our view
		_currentPos = _selectedItem;
	} else if (_selectedItem >= _currentPos + _entriesPerPage ) {
		// it's below our view
		_currentPos = _selectedItem - _entriesPerPage + 1;
	}

	checkBounds();
	_scrollPos = (float)_currentPos * (kLineHeight + _itemSpacing);
	_scrollBar->_currentPos = (int)_scrollPos;
	_scrollBar->recalc();
	_fluidScroller->setPosition(_scrollPos, false);
}

void ListWidget::scrollToEnd() {
	_currentPos = MAX(0, (int)_list.size() - _entriesPerPage);
	_scrollPos = (float)_currentPos * (kLineHeight + _itemSpacing);
	_scrollBar->_currentPos = (int)_scrollPos;
	_fluidScroller->setPosition(_scrollPos, false);
	_scrollBar->recalc();
	_scrollBar->markAsDirty();
}

void ListWidget::startEditMode() {
	if (_editable && !_editMode && _selectedItem >= 0) {
		_editMode = true;
		_editDragging = false;
		setEditString(stripGUIformatting(_list[_selectedItem]));
		_editColor = ThemeEngine::kFontColorNormal;
		markAsDirty();
		g_system->setFeatureState(OSystem::kFeatureVirtualKeyboard, true);
		sendCommand(kListItemEditModeStartedCmd, _selectedItem);
	}
}

void ListWidget::endEditMode() {
	if (!_editMode)
		return;
	// send a message that editing finished with a return/enter key press
	_editMode = false;
	_editDragging = false;
	clearSelection();
	_list[_selectedItem] = _editString;
	g_system->setFeatureState(OSystem::kFeatureVirtualKeyboard, false);
	sendCommand(kListItemActivatedCmd, _selectedItem);
}

void ListWidget::abortEditMode() {
	// undo any changes made
	assert(_selectedItem >= 0);
	_editMode = false;
	_editDragging = false;
	clearSelection();
	drawCaret(true);
	markAsDirty();
	g_system->setFeatureState(OSystem::kFeatureVirtualKeyboard, false);
}

void ListWidget::reflowLayout() {
	Widget::reflowLayout();

	_leftPadding = g_gui.xmlEval()->getVar("Globals.ListWidget.Padding.Left", 0);
	_rightPadding = g_gui.xmlEval()->getVar("Globals.ListWidget.Padding.Right", 0);
	_topPadding = g_gui.xmlEval()->getVar("Globals.ListWidget.Padding.Top", 0);
	_bottomPadding = g_gui.xmlEval()->getVar("Globals.ListWidget.Padding.Bottom", 0);
	_hlLeftPadding = g_gui.xmlEval()->getVar("Globals.ListWidget.hlLeftPadding", 0);
	_hlRightPadding = g_gui.xmlEval()->getVar("Globals.ListWidget.hlRightPadding", 0);
	_itemSpacing = g_gui.xmlEval()->getVar("Globals.ListWidget.itemSpacing", 0);

	_scrollBarWidth = g_gui.xmlEval()->getVar("Globals.Scrollbar.Width", 0);

	// HACK: Once we take padding into account, there are times where
	// integer rounding leaves a big chunk of white space in the bottom
	// of the list.
	// We do a rough rounding on the decimal places of Entries Per Page,
	// to add another entry even if it goes a tad over the padding.
	frac_t entriesPerPage = intToFrac(_h - _topPadding - _bottomPadding) / (kLineHeight + _itemSpacing);

	// Our threshold before we add another entry is 0.9375 (0xF000 with FRAC_BITS being 16).
	const frac_t threshold = intToFrac(15) / 16;

	if ((frac_t)(entriesPerPage & FRAC_LO_MASK) >= threshold)
		entriesPerPage += FRAC_ONE;

	_entriesPerPage = fracToInt(entriesPerPage);
	assert(_entriesPerPage > 0);

	if (_scrollBar) {
		_scrollBar->resize(_w - _scrollBarWidth, 0, _scrollBarWidth, _h, false);
		scrollBarRecalc();
		scrollToCurrent();
	}
}

void ListWidget::setFilter(const Common::U32String &filter, bool redraw) {
	// FIXME: This method does not deal correctly with edit mode!
	// Until we fix that, let's make sure it isn't called while editing takes place
	assert(!_editMode);

	Common::U32String filt = filter;
	filt.toLowercase();

	if (_filter == filt) // Filter was not changed
		return;

	_filter = filt;

	if (_filter.empty()) {
		// No filter -> display everything

		_list.clear();

		for (uint i = 0; i < _dataList.size(); ++i)
			_list.push_back(_dataList[i].orig);

		_listIndex.clear();
	} else {
		// Restrict the list to everything which matches all tokens in _filter, ignoring case.

		Common::U32StringTokenizer tok(_filter);
		Common::U32String tmp;
		int n = 0;

		_list.clear();
		_listIndex.clear();

		for (auto i = _dataList.begin(); i != _dataList.end(); ++i, ++n) {
			tmp = i->clean;
			tmp.toLowercase();
			bool matches = true;
			tok.reset();
			while (!tok.empty()) {
				if (!_filterMatcher(_filterMatcherArg, n, tmp, tok.nextToken())) {
					matches = false;
					break;
				}
			}

			if (matches) {
				_list.push_back(i->orig);
				_listIndex.push_back(n);
			}
		}
	}

	_currentPos = 0;
	_scrollPos = 0.0f;
	_fluidScroller->setPosition(_scrollPos);
	_selectedItem = -1;
	_lastSelectionStartItem = -1;

	if (redraw) {
		scrollBarRecalc();
		// Redraw the whole dialog. This is annoying, as this might be rather
		// expensive when really only the list widget and its scroll bar area
		// to be redrawn. However, since the scrollbar might change its
		// visibility status, and the list its width, we cannot just redraw
		// the two.
		// TODO: A more efficient (and elegant?) way to handle this would be to
		// introduce a kind of "BoxWidget" or "GroupWidget" which defines a
		// rectangular region and subwidgets can be placed within it.
		// Such a widget could also (optionally) draw a border (or even different
		// kinds of borders) around the objects it groups; and also a 'title'
		// (I am borrowing these "ideas" from the NSBox class in Cocoa :).
		g_gui.scheduleTopDialogRedraw();
	}
}

Common::U32String ListWidget::getThemeColor(byte r, byte g, byte b) {
	return Common::U32String::format("\001c%02x%02x%02x", r, g, b);
}

Common::U32String ListWidget::getThemeColor(ThemeEngine::FontColor color) {
	switch (color) {
	case ThemeEngine::kFontColorNormal:
		return Common::U32String("\001C{normal}");
	case ThemeEngine::kFontColorAlternate:
		return Common::U32String("\001C{alternate}");
	default:
		return Common::U32String("\001C{unknown}");
	}
}

ThemeEngine::FontColor ListWidget::getThemeColor(const Common::U32String &color) {
	if (color == U"normal")
		return ThemeEngine::kFontColorNormal;

	if (color == U"alternate")
		return ThemeEngine::kFontColorAlternate;

	warning("ListWidget::getThemeColor(): Malformed color (\"%s\")", color.encode().c_str());

	return ThemeEngine::kFontColorNormal;
}

Common::U32String ListWidget::stripGUIformatting(const Common::U32String &str) {
	Common::U32String stripped;
	const Common::u32char_type_t *s = str.c_str();

	while (*s) {
		if (*s != '\001') { // normal symbol
			stripped += *s++;
			continue;
		}

		s++; // skip \001
		switch (*s) {
		case '\001':  // \001\001 -> \001
			stripped += *s++;
			break;

		case 'c': // \001cRRGGBB
			s += 7; // check length?
			break;

		case 'C': // \001C{color-name}
			while (*s && *s++ != '}')
				;
			break;

		default:
			warning("Wrong string format (%c)", *s ? *s : '?');
			break;
		}
	}

	return stripped;
}

Common::U32String ListWidget::escapeString(const Common::U32String &str) {
	Common::U32String escaped;
	const Common::u32char_type_t *s = str.c_str();

	while (*s) {
		if (*s == '\001')
			escaped += '\001';
		escaped += *s++;
	}

	return escaped;
}

void ListWidget::drawFormattedText(const Common::Rect &r, const Common::U32String &str, ThemeEngine::WidgetStateInfo state,
				Graphics::TextAlign align, ThemeEngine::TextInversionState inverted, int deltax, bool useEllipsis,
				ThemeEngine::FontColor color) {
	Common::U32String chunk;
	const Common::u32char_type_t *s = str.c_str();
	ThemeEngine::FontStyle curfont = ThemeEngine::kFontStyleBold;
	ThemeEngine::FontColor curcolor = ThemeEngine::kFontColorNormal;
	Common::U32String tmp;

	while (*s) {
		if (*s != '\001') { // normal symbol
			chunk += *s++;
			continue;
		}

		if (chunk.size()) {
			g_gui.theme()->drawText(r, chunk, state, align, inverted, deltax, useEllipsis, curfont, curcolor);

			deltax += g_gui.theme()->getStringWidth(chunk, curfont);
			chunk.clear();
		}

		s++; // skip \001
		switch (*s) {
		case '\001':  // \001\001 -> \001
			chunk += *s++;
			break;

		case 'c': // \001cRRGGBB
			s += 7; // check length?
			break;

		case 'C': // \001C{color-name}
			tmp.clear();
			s++;
			if (*s == '{')
				s++;
			else
				error("ListWidget::drawFormattedText(): Malformatted \\001C color (%c)", *s);

			while (*s && *s != '}')
				tmp += *s++;

			if (*s == '}')	// skip the closing bracket
				s++;

			if (color == ThemeEngine::kFontColorFormatting)
				curcolor = getThemeColor(tmp);
			else
				curcolor = color;	// Ignore color and use the requested one

			break;

		default:
			warning("ListWidget::drawFormattedText(): Wrong string format (\\001%c)", *s ? *s : '?');
			break;
		}
	}

	if (chunk.size() || str.empty())
		g_gui.theme()->drawText(r, chunk, state, align, inverted, deltax, useEllipsis, curfont, curcolor);
}

} // End of namespace GUI
