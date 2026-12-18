/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, version 3 of the License.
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

/*
 * Based on G-Engine (https://github.com/kromenak/gengine),
 * Copyright (C) Clark Kromenaker and the G-Engine contributors.
 */

#include "gk3/GK3/UI/Sidney/SidneySearch.h"

#include "common/tokenizer.h"

#include "gk3/GK3/Actions/ActionManager.h"
#include "gk3/Engine/ObjectModel/Actor.h"
#include "gk3/Engine/Assets/AssetManager.h"
#include "gk3/Engine/UI/Font.h"
#include "gk3/GK3/GameProgress.h"
#include "gk3/Engine/IO/Ini/IniReader.h"
#include "gk3/Engine/Input/InputManager.h"
#include "gk3/GK3/Layers/LayerManager.h"
#include "gk3/GK3/UI/Sidney/Components/SidneyButton.h"
#include "gk3/GK3/UI/Sidney/Components/SidneyPopup.h"
#include "gk3/GK3/UI/Sidney/Components/SidneyUtil.h"
#include "gk3/Engine/Assets/TextAsset.h"
#include "gk3/Engine/Util/TextEncoding/TextEncode.h"
#include "gk3/Engine/Rendering/Texture.h"
#include "gk3/Engine/UI/UIButton.h"
#include "gk3/Engine/UI/UICanvas.h"
#include "gk3/Engine/UI/UIImage.h"
#include "gk3/Engine/UI/UILabel.h"
#include "gk3/Engine/UI/UINineSlice.h"
#include "gk3/Engine/UI/UIScrollRect.h"
#include "gk3/Engine/UI/UITextInput.h"
#include "gk3/Engine/UI/UIUtil.h"

// #define DEBUG_WEB_PAGES
// #define LOG_HTML_WARNINGS

namespace GK3 {

string_map_ci<Common::String> SidneySearch::MakemWebPageScoreEvents() {
	string_map_ci<Common::String> map;
	map["Vampire.html"] = "e_sidney_search_vampires";
	map["HolyGrail.html"] = "e_sidney_search_grail";
	map["Quaternity.html"] = "e_sidney_search_quaternity";
	map["StMichael.html"] = "e_sidney_search_st_michael";
	map["Pythagoras.html"] = "e_sidney_search_pythagoras";
	map["Asmodeus.html"] = "e_sidney_search_asmodeus";
	map["Chessboard.html"] = "e_sidney_search_chessboard";
	map["Duality.html"] = "e_sidney_search_duality";
	map["Solomon.html"] = "e_sidney_search_solomon";
	map["StVincent.html"] = "e_sidney_search_st_vincent";
	map["TempleEntry.html"] = "e_sidney_search_temple_solomon";
	map["TempleFloorPlan.html"] = "e_sidney_analysis_send_email_for_floor_plan";
	map["Soul.html"] = "e_sidney_search_soul";
	map["Hexagram.html"] = "e_sidney_search_hexagram";
	map["Seal.html"] = "e_sidney_search_seal";
	return map;
}

string_map_ci<Common::String> SidneySearch::MakemWebPageFlagEvents() {
	string_map_ci<Common::String> map;
	map["Vampire.html"] = "Vampire";
	map["RA.html"] = "RA";
	map["Asmodeus.html"] = "Asmodeus";
	map["Quaternity.html"] = "Quaternity";
	map["StMichael.html"] = "StMichael";
	map["Pythagoras.html"] = "Pythagoras";
	map["Chessboard.html"] = "Chessboard";
	map["Duality.html"] = "Duality";
	map["Solomon.html"] = "Solomon";
	map["StVincent.html"] = "StVincent";
	map["TempleEntry.html"] = "SolomonTemple";
	map["Soul.html"] = "Soul";
	map["Hexagram.html"] = "Hexagram";
	map["Seal.html"] = "Seal";
	map["AlchemyTiltedSquare.html"] = "AlchemyTiltedSquare";
	map["TempleFloorplan.html"] = "TempleFloorplan";
	return map;
}

namespace {
const float kWebpageWidth = 520.0f;
const float kScrollbarWidth = 8.0f;
const float kWebpageContentsWidth = kWebpageWidth - kScrollbarWidth;

// Crazy enough, when we show search results, we've actually got to parse some HTML here! And not particularly well formed HTML at that!
// These structs will help to parse the HTML tree and store an in-memory representation.

// An HTML attribute is a key/value pair associated with an HTML element.
struct HtmlAttribute {
	Common::String key;
	Common::String value;
};

// An HTML element typically consists of open and close tags, plus contents in between those tags.
// The open tag can also have zero or more HTML attributes.
struct HtmlElement {
	bool isTag = false;

	// Either stores an HTML tag OR text data in leaf nodes.
	Common::String tagOrData;

	// If this is a tag, any attributes associated with the tag.
	Common::Array<HtmlAttribute> attributes;

	// An ordered list of contents inside the HTML element.
	// These are themselves elements, giving us the tree structure.
	Common::Array<HtmlElement> contents;

	void FindLinks(Common::Array<Common::String> &links) {
		// If this element is a link, find its href and add the link to the links list.
		if (tagOrData.equalsIgnoreCase("A")) {
			for (HtmlAttribute &attribute : attributes) {
				if (attribute.key.equalsIgnoreCase("HREF")) {
					links.push_back(attribute.value);
				}
			}
		}

		// Recursively check all children.
		for (HtmlElement &child : contents) {
			child.FindLinks(links);
		}
	}
};

template<size_t N>
bool ContainsIgnoreCase(const char *const (&list)[N], const Common::String &value) {
	for (size_t i = 0; i < N; ++i) {
		if (value.equalsIgnoreCase(list[i])) {
			return true;
		}
	}
	return false;
}

const int kLongestValidHtmlTag = 18;

// To properly parse the HTML, we need to know what are or are not valid tags.
// Without this, any text wrapped in < > can be errantly considered to be a tag.
const char *const kValidHtmlTags[] = {
	"HTML",
	"HEAD",
	"TITLE",
	"BODY",
	"P",
	"FONT",
	"HR",
	"A",
	"I",
	"B",
	"U",
	"BR",
	"LI",
	"IMG",
	"UL",
	"OL",
	"TT",
	"DIV",

	// These are unused for rendering, but a few pages include tables of data.
	// Enumerating these tags helps clean up the rendered output. Funny enough...the original game didn't do this!
	"CENTER",
	"TABLE",
	"TR",
	"TD",

	// For some reason, the Russian HTML pages contain some additional HTML tags that we should consider valid.
	// These aren't used for rendering, but we don't want them appearing as body content.
	"st1:Place",
	"st1:PlaceType",
	"st1:PlaceName",
	"st1:Street",
	"st1:City",
	"st1:State",
	"st1:PostalCode",
	"st1:Address",
	"st1:Country-Region"};

// Some tags do not require close tags and require special processing when parsing the HTML tree.
const char *const kHtmlTagsWithNoCloseTag[] = {
	"P",
	"BR",
	"LI",
	"HR",
	"IMG"};

void ParseHtml(TextAsset *html, HtmlElement &root) {
	// We need a valid asset pointer.
	if (html == nullptr) {
		return;
	}

	// Keeps track of where we are in the HTML tree as we parse it.
	Common::Array<HtmlElement *> parseStack;

	// Holds current content string (outside of tags) that is being built.
	Common::String content;

	// Iterate until we reach the end of the HTML text, parsing each character in turn.
	const Common::U32String htmlText(reinterpret_cast<const char *>(html->GetText()), html->GetTextLength(), Common::kUtf8);
	uint32 it = 0;
	const uint32 end = htmlText.size();
	while (it < end) {
		// Read a character.
		uint32_t codePoint = htmlText[it++];

		// Line breaks outside of page content (in HEAD area for example) should be ignored.
		// But if inside page content, just use a space rather than an actual line break.
		// Page contents use <P> and <BR> tags when they actually want a line break.
		if (codePoint == '\n' || codePoint == '\r') {
			if (!content.empty() && content.lastChar() != ' ') {
				codePoint = ' ';
			} else {
				continue;
			}
		}

		// If next code point isn't <, then this is just content - easy.
		if (codePoint != '<') {
			content += Common::U32String(codePoint).encode(Common::kUtf8);
			continue;
		}

		// Ok, the code point is <, so this could be a tag OR it could be "<" used inside of content.
		// Figure it out!
		if (codePoint == '<') {
			// Read in tag string one character at a time.
			// If, at any point while reading in, we detect that this isn't a valid tag, just add the string to content and early out.
			bool validTag = false;
			Common::String possibleContentStr = "<";
			Common::String tagStr;
			bool isCloseTag = false;
			bool firstChar = true;
			while (it < end) {
				// Read in one character.
				uint32_t tagCodePoint = htmlText[it++];
				possibleContentStr += Common::U32String(tagCodePoint).encode(Common::kUtf8);

				// Detect if this is a close tag (e.g. /FONT /A etc).
				if (firstChar && tagCodePoint == '/') {
					isCloseTag = true;
					continue;
				}
				firstChar = false;

				// If we ever encounter a '>' symbol, then the tag is closed and we can break out of here.
				if (tagCodePoint == '>') {
					if (!validTag) {
						content.append(possibleContentStr);
					}
					break;
				}

				// If we ever encounter '<', then we're in trouble - tags can't have other tags inside of them!
				// So in this case, we must assume that the initial '<' was content. And perhaps this one will be an actual open tag!
				// Rewind one character and break out of here so the outer while loop will start at this '<' on the next loop.
				if (tagCodePoint == '<') {
					content.append(possibleContentStr);
					--it;
					break;
				}

				// Not a special character, so append to the tag string.
				tagStr += Common::U32String(tagCodePoint).encode(Common::kUtf8);

				// If we haven't detected a valid tag yet, try now.
				if (!validTag) {
					Common::String temp = tagStr;
					temp.trim();
					validTag = ContainsIgnoreCase(kValidHtmlTags, temp);

					// All valid tags are 4 characters or less (and all ASCII to boot, so we can use length() here).
					// If we didn't get a valid tag at that point, break outta here because this isn't a valid tag!
					if (!validTag && temp.size() >= kLongestValidHtmlTag) {
						content.append(possibleContentStr);
						break;
					}
				}
			} // read in tag while loop

			// If we didn't detect a valid tag, get outta here.
			if (!validTag) {
				continue;
			}

			// A full tag consists of the tag keyword and also possibly attributes (e.g. <FONT SIZE=1>).
			// Split on spaces so the first token is the keyword and any subsequent ones are attributes.
			Common::Array<Common::String> tokens = Common::StringTokenizer(tagStr, " ").split();
			if (tokens.empty()) {
				continue; // empty brackets, like <>? Ignore?
			}

			// Make sure the first token is a valid tag.
			// We need to check this here in case the first letters were a valid tag, but without a space after (e.g. <FONTHello My Name Is...)
			bool firstTokenIsValidTag = ContainsIgnoreCase(kValidHtmlTags, tokens[0]);
			if (!firstTokenIsValidTag) {
				continue;
			}

			// We encountered a valid tag, but content isn't empty.
			// Add to current element's contents before continuing.
			if (!content.empty()) {
				// Find and remove certain control tags that may be present in the content.
				// TODO: There's likely a more efficient way to detect and replace these, but this works in a pinch.
				{
					// Replace &nbsp; with a space. In at least one spot, the semicolon is absent...
					Common::replace(content, "&nbsp;", " ");
					Common::replace(content, "&nbsp", " ");

					// Though &supX; is used for superscript, in context these HTML pages misuse them as different types of quotes.
					Common::replace(content, "&sup1;", "'");
					Common::replace(content, "&sup2;", "\"");
					Common::replace(content, "&sup3;", "\"");

					// Replace &quot; with ". Also instances where semicolon is missing.
					Common::replace(content, "&quot;", "\"");
					Common::replace(content, "&quot", "\"");

					// Special and accented characters.
					Common::replace(content, "&aelig;", "æ");
					Common::replace(content, "&eacute;", "é");
					Common::replace(content, "&amp;", "&");
					Common::replace(content, "&gt;", ">");

					// In at least one spot, a somewhat unique tab/whitespace is used. It shows as an unknown character when rendered.
					// Just replace with a normal space.
					Common::replace(content, "	", " ");
				}

				HtmlElement textElement;
				textElement.tagOrData = content;
				parseStack.back()->contents.push_back(textElement);

				// Added the content; clear working string for next time.
				content.clear();
			}

			// Handle close tags.
			if (isCloseTag) {
				// But then again, some web pages inconsistently use close tags on elements we usually expect no close tag on...
				// Just ignore them in that case.
				if (!ContainsIgnoreCase(kHtmlTagsWithNoCloseTag, tokens[0])) {
					// The close tag should match whatever's on the back of the parse stack.
					// If not, it means we have a close tag with a mistmatched open tag.
					if (parseStack.back()->tagOrData.equalsIgnoreCase(tokens[0])) {
						// Closed this tag, so pop it off the parse stack.
						parseStack.pop_back();

						// In some rare cases (Gematria.html), there is errantly some extra HTML after the closing HTML tag.
						// To deal with that gracefully, just assume we're done parsing if we hit the </HTML> tag in a document.
						if (tokens[0].equalsIgnoreCase("HTML") && parseStack.empty()) {
							return;
						}
					} else {
#if defined(LOG_HTML_WARNINGS)
						LOG_WARNING("HTML: close tag %s doesn't match with an open tag in %s. Ignoring!", tokens[0].c_str(), html->GetName().c_str());
#endif
					}
				}
			} else // this is an open tag
			{
				HtmlElement element;
				element.isTag = true;
				element.tagOrData = tokens[0];

				// Remaining tokens are attributes.
				for (int i = 1; i < static_cast<int>(tokens.size()); ++i) {
					// Each attribute should be either a keyword or a key/value pair (e.g. SRC="BLAH")
					Common::Array<Common::String> attributeTokens = Common::StringTokenizer(tokens[i], "=").split();

					// Make sure quotes are removed from around attributes.
					for (Common::String &attributeToken : attributeTokens) {
						StringUtil::RemoveQuotes(attributeToken);
					}

					if (attributeTokens.empty()) {
						continue;
					} else if (attributeTokens.size() == 1) {
						element.attributes.emplace_back();
						element.attributes.back().key = attributeTokens[0];
					} else {
						element.attributes.emplace_back();
						element.attributes.back().key = attributeTokens[0];
						element.attributes.back().value = attributeTokens[1];
					}
				}

				// Ok, we've fully parsed this open tag. Figure out what to do with it now.

				// The HTML tag is special: it's the root of the HTML. Save it as such.
				if (element.tagOrData.equalsIgnoreCase("HTML")) {
					assert(parseStack.empty());
					root = element;
					parseStack.push_back(&root);
				} else if (ContainsIgnoreCase(kHtmlTagsWithNoCloseTag, tokens[0])) {
					// These tags do not have close tags.
					// They don't have children, so no need to put them on the parse stack.
					parseStack.back()->contents.push_back(element);
				} else // a normal tag that should have a close tag later
				{
					// Add to contents of the current parent element.
					parseStack.back()->contents.push_back(element);

					// We are now *inside* this element.
					parseStack.push_back(&parseStack.back()->contents.back());
				}
			}
		} // end tag processing
	} // while there are characters to parse in the HTML text

// If we get here, the full HTML file was parsed. If the HTML was well-formed, the parse stack should be empty.
// In other words, if well-formed, every open tag (<HTML>) had a close tag (</HTML>).
#if defined(LOG_HTML_WARNINGS)
	if (!parseStack.empty()) {
		// Hopefully it still renders correctly...
		LOG_WARNING("HTML: HTML file is not well formed; not all open tags had expected close tags.");
	}
#endif
}

void ParseHtml(const Common::String &pageName, HtmlElement &root) {
	// Load the HTML text.
	TextAsset *html = gAssetManager->LoadAsset<TextAsset>(pageName, AssetScope::Scene);
	if (html == nullptr) {
		// The game is sometimes not great about specifying the correct extension here, so we have to be careful.
		// If it didn't load, try using HTML instead of HTM or vice-versa.
		if (Path::GetExtension(pageName).equalsIgnoreCase("HTML")) {
			html = gAssetManager->LoadAsset<TextAsset>(Common::Path(pageName, Path::kSeparator).removeExtension().baseName() + ".HTM", AssetScope::Scene);
		} else if (Path::GetExtension(pageName).equalsIgnoreCase("HTM")) {
			html = gAssetManager->LoadAsset<TextAsset>(Common::Path(pageName, Path::kSeparator).removeExtension().baseName() + ".HTML", AssetScope::Scene);
		}
	}

	// Parse the HTML text to an in-memory HTML tree representation.
	ParseHtml(html, root);
}

struct LinkRedirect {
	const char *from;
	const char *to;
};
const LinkRedirect kMisspellRedirects[] = {
	{"Altered_States_Of_Conciousness.html", "ALTERED_STATES_OF_CONSCIOUSNESS.HTML"},
	{"Apporpts.html", "APPORTS.HTML"},
	{"Blackwood_algeron.html", "BLACKWOOD_ALGERNON.HTML"},
	{"Cephalomnacy.html", "CEPHALOMANCY.HTML"},
	{"Cledonism_or_cledomantia.html", "CLEDONISM_OR_CLEDONOMANTIA.HTML"},
	{"House_of_the_seven_gables_the.html", "HOUSE_OF_SEVEN_GABLES_THE.HTML"},
	{"Incommunicable axiom.html", "INCOMMUNICABLE_AXIOM.HTML"},
	{"Khylysty.html", "KHLYSTY.HTML"},
	{"Lampdomancy.html", "LAMPODOMANCY.HTML"},
	{"Law_of_true-falsehoods.html", "LAW_OF_TRUE-FALSHOODS.HTML"},
	{"Leviation.html", "LEVITATION.HTML"},
	{"magic squares.html", "MAGIC_SQUARES.HTML"},
	{"metemphyschosis.html", "METEMPSYCHOSIS.HTML"},
	{"NUMA_POMPLILIUS.HTML", "NUMA_POMPILIUS.HTML"},
	{"ONIMNANCY_OR_ONYCOMONACY.HTML", "ONIMANCY_OR_ONYCOMANCY.HTML"},
	{"PSYCHOKNESIS_PK.HTML", "PSYCHOKINESIS_PK.HTML"},
	{"RASPUTIAN.HTML", "RASPUTIN.HTML"},
	{"TETRAGRAMMMATION.HTML", "TETRAGRAMMATIOM.HTML"}};

void SanitizeLink(Common::String &link) {
	// Sometimes, links start with a # symbol. It seems like this should go to SOURCES?
	if (!link.empty() && link.firstChar() == '#') {
		link = "SOURCES.HTML";
		return;
	}

	// Sometimes, the link contains path info that we don't care about (e.g. !HTML_rus/divination.html").
	size_t separatorIndex = link.find('/');
	if (separatorIndex != Common::String::npos) {
		link = link.substr(separatorIndex + 1);
	}

	// Make sure the link is uppercased too, for consistency.
	link.toUppercase();

	// On occasion, the link will have multiple extensions. Or inconsistent extensions (HTM vs HTML).
	// Safest thing is to get rid of the extension entirely.
	Common::String extension = Path::HasExtension(link) ? Path::GetExtension(link, true) : ".HTML";
	while (Path::HasExtension(link)) {
		link = Common::Path(link, Path::kSeparator).removeExtension().toString(Path::kSeparator);
	}
	link += extension;

	// Wouldn't you know it, some of the page links are misspelled! Consider this a bug fix.
	for (size_t i = 0; i < ARRAYSIZE(kMisspellRedirects); ++i) {
		if (link.equalsIgnoreCase(kMisspellRedirects[i].from)) {
			link = kMisspellRedirects[i].to;
			break;
		}
	}
}
} // namespace

void SidneySearch::Init(Actor *parent) {
	// Add background. This will also be the root for this screen.
	mRoot = SidneyUtil::CreateBackground(parent);
	mRoot->SetName("Search");

	// Add main menu button.
	SidneyUtil::CreateMainMenuButton(mRoot, [&]() {
		Hide();
	});

	// Add menu bar.
	// This menu bar only has one dropdown (web page history) that is oddly positioned...
	mMenuBar.Init(mRoot, SidneyUtil::GetSearchLocalizer().GetText("ScreenName"));
	mMenuBar.SetFirstDropdownPosition(405.0f);
	mMenuBar.AddDropdown(SidneyUtil::GetSearchLocalizer().GetText("HistoryMenuName"));

	// Create popup.
	mPopup = new SidneyPopup(mRoot);

	// Add search bar (top area).
	{
		// Background w/ border.
		UINineSlice *searchBarPanel = UI::CreateWidgetActor<UINineSlice>("SearchBarBox", mRoot, SidneyUtil::GetGrayBoxParams(SidneyUtil::TransBgColor()));
		searchBarPanel->GetRectTransform()->SetPivot(0.0f, 1.0f);
		searchBarPanel->GetRectTransform()->SetAnchor(0.0f, 1.0f);
		searchBarPanel->GetRectTransform()->SetAnchoredPosition(60.0f, -88.0f);
		searchBarPanel->GetRectTransform()->SetSizeDelta(kWebpageWidth, 48.0f);

		// Reset button.
		SidneyButton *resetButton = SidneyUtil::CreateSmallButton(searchBarPanel->GetOwner());
		resetButton->SetName("ResetButton");
		resetButton->GetRectTransform()->SetAnchor(AnchorPreset::TopLeft);
		resetButton->GetRectTransform()->SetAnchoredPosition(14.0f, -17.0f);
		resetButton->SetText(SidneyUtil::GetSearchLocalizer().GetText("Reset"));
		resetButton->SetPressCallback([this]() {
			OnResetButtonPressed();
		});

		// Search button.
		SidneyButton *searchButton = SidneyUtil::CreateSmallButton(searchBarPanel->GetOwner());
		searchButton->SetName("SearchButton");
		searchButton->GetRectTransform()->SetAnchor(AnchorPreset::TopLeft);
		searchButton->GetRectTransform()->SetAnchoredPosition(426.0f, -17.0f);
		searchButton->SetText(SidneyUtil::GetSearchLocalizer().GetText("Search"));
		searchButton->SetPressCallback([this]() {
			OnSearchButtonPressed();
		});

		// Text input field.
		UINineSlice *searchInputPanel = UI::CreateWidgetActor<UINineSlice>("SearchBar", searchBarPanel, SidneyUtil::GetGrayBoxParams(Color32::Black));
		searchInputPanel->GetRectTransform()->SetAnchor(AnchorPreset::TopLeft);
		searchInputPanel->GetRectTransform()->SetAnchoredPosition(100.0f, -17.0f);
		searchInputPanel->GetRectTransform()->SetSizeDelta(320.0f, 15.0f);

		mTextInput = UI::CreateWidgetActor<UITextInput>("TextInput", searchInputPanel);
		mTextInput->GetRectTransform()->SetAnchor(AnchorPreset::TopLeft);
		mTextInput->GetRectTransform()->SetAnchoredPosition(4.0f, 0.0f);
		mTextInput->GetRectTransform()->SetSizeDelta(316.0f, 15.0f);
		mTextInput->SetFont(gAssetManager->LoadAsset<Font>("F_TIMES.FON"));
		mTextInput->SetVerticalAlignment(VerticalAlignment::Bottom);
		mTextInput->SetText("");
		mTextInput->SetMaxLength(35); // should be enough?

		// The user isn't allowed to unfocus this text input.
		mTextInput->AllowInputToChangeFocus(false);

		// Create text input field caret.
		UIImage *caretImage = UI::CreateWidgetActor<UIImage>("Caret", mTextInput);
		caretImage->SetTexture(Texture::GetWhite());
		caretImage->GetRectTransform()->SetAnchor(AnchorPreset::LeftStretch, false);
		caretImage->GetRectTransform()->SetPivot(0.0f, 0.0f);
		caretImage->GetRectTransform()->SetSizeDelta(2.0f, 0.0f);

		mTextInput->SetCaret(caretImage);
		mTextInput->SetCaretBlinkInterval(0.5f);
	}

	// Add navigation bar (bottom area).
	{
		// Background.
		UINineSlice *navBarPanel = UI::CreateWidgetActor<UINineSlice>("NavBox", mRoot, SidneyUtil::GetGrayBoxParams(SidneyUtil::TransBgColor()));
		navBarPanel->GetRectTransform()->SetPivot(0.0f, 1.0f);
		navBarPanel->GetRectTransform()->SetAnchor(0.0f, 1.0f);
		navBarPanel->GetRectTransform()->SetAnchoredPosition(60.0f, -390.0f);
		navBarPanel->GetRectTransform()->SetSizeDelta(kWebpageWidth, 28.0f);

		// Back button.
		mHistoryBackButton = SidneyUtil::CreateSmallButton(navBarPanel->GetOwner());
		mHistoryBackButton->SetName("BackButton");
		mHistoryBackButton->GetRectTransform()->SetAnchor(AnchorPreset::TopLeft);
		mHistoryBackButton->GetRectTransform()->SetAnchoredPosition(63.0f, -8.0f);
		mHistoryBackButton->SetText(SidneyUtil::GetSearchLocalizer().GetText("Back"));
		mHistoryBackButton->SetPressCallback([this]() {
			OnBackButtonPressed();
		});
		mHistoryBackButton->GetButton()->SetCanInteract(false);

		// Forward button.
		mHistoryForwardButton = SidneyUtil::CreateSmallButton(navBarPanel->GetOwner());
		mHistoryForwardButton->SetName("ForwardButton");
		mHistoryForwardButton->GetRectTransform()->SetAnchor(AnchorPreset::TopLeft);
		mHistoryForwardButton->GetRectTransform()->SetAnchoredPosition(155.0f, -8.0f);
		mHistoryForwardButton->SetText(SidneyUtil::GetSearchLocalizer().GetText("Forward"));
		mHistoryForwardButton->SetPressCallback([this]() {
			OnForwardButtonPressed();
		});
		mHistoryForwardButton->GetButton()->SetCanInteract(false);

		// Hovered link target label.
		mLinkTargetLabel = UI::CreateWidgetActor<UILabel>("HoveredLinkLabel", navBarPanel->GetOwner());
		mLinkTargetLabel->GetRectTransform()->SetAnchor(AnchorPreset::Right);
		mLinkTargetLabel->GetRectTransform()->SetAnchoredPosition(-5.0f, 0.0f);
		mLinkTargetLabel->GetRectTransform()->SetSizeDelta(0.0f, 28.0f);
		mLinkTargetLabel->SetFont(gAssetManager->LoadAsset<Font>("F_TIMES.FON"));
		mLinkTargetLabel->SetHorizonalAlignment(HorizontalAlignment::Right);
		mLinkTargetLabel->SetVerticalAlignment(VerticalAlignment::Center);
	}

	// Add search results web page area (middle).
	{
		UIImage *resultsPanel = UI::CreateWidgetActor<UIImage>("WebPageBackground", mRoot);
		resultsPanel->SetColor(Color32(0, 0, 0, 128));
		resultsPanel->GetRectTransform()->SetAnchor(AnchorPreset::TopLeft);
		resultsPanel->GetRectTransform()->SetAnchoredPosition(60.0f, -136.0f);
		resultsPanel->GetRectTransform()->SetSizeDelta(kWebpageWidth, 254.0f);
		mWebPageRoot = resultsPanel->GetOwner();

		mWebPageWidgetsCanvas = UI::CreateCanvas("WebPage", resultsPanel, 1);
		mWebPageWidgetsCanvas->SetMasked(true);
		mWebPageWidgetsCanvas->GetRectTransform()->SetAnchor(AnchorPreset::CenterStretch);
		mWebPageWidgetsCanvas->GetRectTransform()->SetAnchoredPosition(0.0f, 0.0f);
		mWebPageWidgetsCanvas->GetRectTransform()->SetSizeDelta(0.0f, 0.0f);

		mWebPageScrollRect = new UIScrollRect(mWebPageWidgetsCanvas->GetOwner());
		mWebPageScrollRect->GetRectTransform()->SetAnchor(AnchorPreset::CenterStretch);
		mWebPageScrollRect->GetRectTransform()->SetSizeDelta(0.0f, 0.0f);
		mWebPageScrollRect->SetScrollbarWidth(kScrollbarWidth);

		// Web page area is disabled by default. It enables when you search for something.
		mWebPageRoot->SetActive(false);
	}

	// Read in all the search terms and correlated pages.
	{
		TextAsset *textFile = gAssetManager->LoadAsset<TextAsset>("SIDSEARCH.TXT");
		IniReader parser(textFile->GetText(), textFile->GetTextLength());
		parser.SetMultipleKeyValuePairsPerLine(false);

		// Each section's name correlates to the associated HTML page.
		// Each section then has a single line ("text") with a comma-separated list of terms.
		IniSection section;
		while (parser.ReadNextSection(section)) {
			SanitizeLink(section.name);

			// Add this page to the set of all known pages for debug iteration.

			// Some localizations (e.g. Italian) hard-wrap the term list onto multiple lines, breaking at a space.
			// A line without a "text" key continues the previous line's term list.
			Common::String termsText;
			for (auto &line : section.lines) {
				if (line.entries[0].key == "text") {
					termsText = line.entries[0].value;
				} else if (!termsText.empty()) {
					termsText += " " + line.entries[0].key;
				}
			}

			Common::Array<Common::String> terms = Common::StringTokenizer(termsText, ",").split();
			for (auto &term : terms) {
				// Terms are sometimes separated by ", " rather than "," - and a trailing comma leaves an empty term.
				term.trim();
				if (!term.empty()) {
					mSearchTerms[term] = section.name;
				}
			}
		}
	}

	// Read in all the dialogue triggers for visiting certain pages under certain conditions.
	{
		TextAsset *textFile = gAssetManager->LoadAsset<TextAsset>("SIDNEYDIALOG.TXT");
		IniReader parser(textFile->GetText(), textFile->GetTextLength());
		parser.SetMultipleKeyValuePairsPerLine(false);

		// Each section's name correlates to the associated HTML page.
		// Each section then has key/value pairs with trigger conditions and results.
		IniSection section;
		while (parser.ReadNextSection(section)) {
			DialogueTrigger trigger;
			for (auto &line : section.lines) {
				if (line.entries[0].key.equalsIgnoreCase("ME")) {
					trigger.licensePlate = line.entries[0].value;
				} else if (line.entries[0].key.equalsIgnoreCase("Flag")) {
					trigger.flagToSet = line.entries[0].value;
				} else if (line.entries[0].key.equalsIgnoreCase("Flags")) {
					trigger.requiredFlags = Common::StringTokenizer(line.entries[0].value, ",").split();
				} else if (line.entries[0].key.equalsIgnoreCase("LSR")) {
					trigger.lsrMin = line.entries[0].GetValueAsInt();
				} else if (line.entries[0].key.equalsIgnoreCase("LSRMax")) {
					trigger.lsrMax = line.entries[0].GetValueAsInt();
				}
			}
			mDialogueTriggers[section.name] = trigger;
		}
	}

	// Hide by default.
	Hide();
}

void SidneySearch::Show() {
	// Show this screen.
	mRoot->SetActive(true);

	// Focus text input.
	mTextInput->Focus();

	// Handle repopulating this screen when it is shown after a save game load.
	if (!mHistory.empty() && mHistoryIndex >= 0 && mHistoryIndex < static_cast<int>(mHistory.size())) {
		if (!mCurrentPageName.equalsIgnoreCase(mHistory[mHistoryIndex])) {
			ShowWebPage(mHistory[mHistoryIndex]);
		}
	}

	// Make sure history menu is populated, in case we come back here after loading a save.
	RefreshHistoryMenu();
}

void SidneySearch::Hide() {
	// Hide the screen.
	mRoot->SetActive(false);

	// Make sure the input is not focused.
	mTextInput->Unfocus();
}

void SidneySearch::OnUpdate(float deltaTime) {
	if (!mRoot->IsActive()) {
		return;
	}

	// If enter is pressed, and text input is focused, act like a search was done.
	if (gInputManager->IsKeyLeadingEdge(Common::KEYCODE_RETURN) && mTextInput->IsFocused()) {
		OnSearchButtonPressed();
	}

	// If a link is hovered, we need to update the link target label.
	mLinkTargetLabel->SetText("");
	for (auto &entry : mWebPageLinks) {
		if (entry._key->IsHovered()) {
			mLinkTargetLabel->SetText(entry._value);
			break;
		}
	}

	// Keep menu bar updated.
	mMenuBar.Update();

	// When search is active, and the scene is the top layer, the text input should stay focused.
	// On the other hand, if another layer is open (e.g. inventory, save/load, etc), we should unfocus until we return to this layer.
	bool sceneIsTopLayer = gLayerManager->IsTopLayer("SceneLayer");
	if (sceneIsTopLayer) {
		// Only take focus if nothing else has it - fixes stealing focus from the debug console, for example.
		if (!gInputManager->IsTextInput()) {
			mTextInput->Focus();
		}
	} else {
		mTextInput->Unfocus();
	}
}

void SidneySearch::OnPersist(PersistState &ps) {
	ps.Xfer(mHistory);
	ps.Xfer(mHistoryIndex);

	Common::String inputText = mTextInput->GetText();
	ps.Xfer(inputText);
	if (ps.isLoading()) {
		mTextInput->SetText(inputText);
	}
}

void SidneySearch::ShowWebPage(const Common::String &pageName) {
	// First, make sure any previous web page has been cleared.
	ClearWebPage();

	// Parse the HTML text to an in-memory HTML tree representation.
	HtmlElement root;
	ParseHtml(pageName, root);

	// At this point, we've got a fully fleshed out HTML structure.
	// Next, we need to create the UI elements to graphically reflect that.

	// To render the HTML: all leaf nodes (ones with no children) are renderable.
	// Parent nodes to the leaf nodes may modify how a leaf node renders (e.g. if leaf node parent is a <B> tag, the leaf node is bolded).

	// As we parse the HTML tree to render it, we need to keep track of the current "path" through the tree.
	// We start at the root, at child index 0.
	Common::Array<HtmlElement *> parseStack;
	Common::Array<int> parseIndexes;
	parseStack.push_back(&root);
	parseIndexes.push_back(0);

	// Keep track of position to render at, from top-left.
	Math::Vector2d resultsPos(0.0f, 0.0f);

	// Parse the HTML, starting at the root, in a depth-first way.
	// This *could* work recursively, but the algorithm is done iteratively here.
	bool isTextContinuation = false;
	float lastFontGlyphHeight = 0.0f;
	bool hadBulletOnLastLine = false;
	while (!parseStack.empty()) {
		// Each iteration of this loop parses the contents of whichever HtmlElement is at the back of the parse stack.
		HtmlElement *parentElement = parseStack.back();
		int &index = parseIndexes.back();

		// If we've parsed all the contents for this element, pop it off the parse stack - we're done with it.
		if (index >= static_cast<int>(parentElement->contents.size())) {
			parseStack.pop_back();
			parseIndexes.pop_back();
		} else // still a valid index...
		{
			// Grab the child element at the current index.
			HtmlElement &element = parseStack.back()->contents[index];

			// Increment the index for next iteration of the while loop.
			++index;

			// Check if this is a leaf node in the HTML tree.
			// If so, it means this is something we can render! Otherwise, we need to keep searching.
			bool isLeaf = element.contents.empty();
			if (!isLeaf) {
				// We don't render anything within the HEAD element, so we can ignore that entire subtree.
				if (element.tagOrData.equalsIgnoreCase("HEAD")) {
					continue;
				}

				// If not a leaf, we need to explore this element's children.
				// Push this element onto the parse stack, along with a new parse index of 0.
				parseStack.push_back(&element);
				parseIndexes.push_back(0);
			} else {
				// This is a leaf node, so we will render it.
				// However, we need to look at the current stack of tags to see what render mods are applied.

				/*
				// NOTE: this can be helpful to debug what element is being rendered, and what tags should be applied to it.
				Common::String toRender;
				for(int i = 0; i < parseStack.size(); ++i)
				{
					toRender += parseStack[i]->tagOrData + " > ";
				}
				*/

				// For text rendering, font parameters.
				int fontSize = 0;
				bool bold = false;
				bool italic = false;

				// For links, what page to link to.
				Common::String link;

				// Iterate the parse stack to see what tags this leaf node is nested within.
				// Depending on the tags, it may alter how this leaf node renders (e.g. if we're nested within a B tag, we use a bold font).
				for (int i = 0; i < static_cast<int>(parseStack.size()); ++i) {
					if (parseStack[i]->tagOrData.equalsIgnoreCase("Font")) {
						if (!parseStack[i]->attributes.empty()) {
							int fontSizeDiff = atoi(parseStack[i]->attributes[0].value.c_str());
							fontSize = MAX(fontSize + fontSizeDiff, 0);
						}
					} else if (parseStack[i]->tagOrData.equalsIgnoreCase("B")) {
						bold = true;
					} else if (parseStack[i]->tagOrData.equalsIgnoreCase("I")) {
						italic = true;
					} else if (parseStack[i]->tagOrData.equalsIgnoreCase("A")) {
						link = parseStack[i]->attributes[0].value;
						SanitizeLink(link);
					}
				}

				// Determine what font to use.
				Common::String fontName = (fontSize == 2 ? "F_TIMES_2.FON" : "F_TIMES.FON");
				if (bold && italic) {
					LOG_WARNING("HTML: unsupported text format bold AND italic...");
				} else if (bold) {
					fontName = (fontSize == 2 ? "F_TIMES_B_2.FON" : "F_TIMES_B.FON");
				} else if (italic) {
					if (fontSize != 0) {
						LOG_WARNING("HTML: unsupported text format (italic font size %i)", fontSize);
					}
					fontName = "F_TIMES_I.FON";
				}
				// TODO: Assets exist for underlined font (normal and +2) and bold+underlined font (normal and +2). But never used in-game?

				// Links always use the link variant of the font.
				if (!link.empty()) {
					fontName = "F_TIMES_L.FON";
				}

				// Handle rendering the leaf data.
				if (element.isTag) {
					const float kLineBreakHeight = 15.0f;
					if (element.tagOrData.equalsIgnoreCase("P") ||
						element.tagOrData.equalsIgnoreCase("BR")) {
						if (isTextContinuation && !hadBulletOnLastLine) {
							resultsPos.setY(resultsPos.getY() - lastFontGlyphHeight);
						}

						// This just breaks to the next line.
						resultsPos.setX(0.0f);
						resultsPos.setY(resultsPos.getY() - kLineBreakHeight);

						hadBulletOnLastLine = false;
						isTextContinuation = false;
					} else if (element.tagOrData.equalsIgnoreCase("LI")) {
						// List items should always be on a new line.
						// Usually the data does this manually with a <BR> at the end, but sometimes it's forgotten.
						if (resultsPos.getX() > 0.0f) {
							resultsPos.setX(0.0f);
							resultsPos.setY(resultsPos.getY() - kLineBreakHeight);
						}

						UIImage *bulletImage = UI::CreateWidgetActor<UIImage>("BulletPoint", mWebPageScrollRect);
						bulletImage->SetTexture(gAssetManager->LoadAsset<Texture>("SIDNEYBULLET.BMP", AssetScope::Global), true);
						bulletImage->GetRectTransform()->SetAnchor(AnchorPreset::TopLeft);
						bulletImage->GetRectTransform()->SetAnchoredPosition(resultsPos);
						mWebPageWidgets.push_back(bulletImage);

						// Move over next to the bullet, but stay on the same line.
						// The next thing (likely some text) will go next to the bullet.
						resultsPos.setX(resultsPos.getX() + bulletImage->GetRectTransform()->GetRect().width + 2.0f);

						hadBulletOnLastLine = true;
						isTextContinuation = false;
					} else if (element.tagOrData.equalsIgnoreCase("HR")) {
						// Always flush with left side.
						resultsPos.setX(0.0f);
						resultsPos.setY(resultsPos.getY() - kLineBreakHeight);

						// Make an image with the horizontal rule.
						UIImage *hrImage = UI::CreateWidgetActor<UIImage>("HR", mWebPageScrollRect);
						hrImage->SetTexture(gAssetManager->LoadAsset<Texture>("HORIZONTALRULE.BMP"), true);
						hrImage->GetRectTransform()->SetAnchor(AnchorPreset::TopLeft);
						hrImage->GetRectTransform()->SetAnchoredPosition(resultsPos);
						hrImage->GetRectTransform()->SetSizeDeltaX(kWebpageContentsWidth);
						mWebPageWidgets.push_back(hrImage);

						// Jump down below the image.
						resultsPos.setX(0.0f);
						resultsPos.setY(resultsPos.getY() - hrImage->GetRectTransform()->GetRect().height);

						isTextContinuation = false;
					} else if (element.tagOrData.equalsIgnoreCase("IMG")) {
						// Create the image at the appropriate size.
						UIImage *image = UI::CreateWidgetActor<UIImage>("Image", mWebPageScrollRect);
						image->SetTexture(gAssetManager->LoadAsset<Texture>(element.attributes[0].value, AssetScope::Global), true);
						image->GetRectTransform()->SetAnchor(AnchorPreset::TopLeft);
						image->GetRectTransform()->SetAnchoredPosition(resultsPos);
						mWebPageWidgets.push_back(image);

						// Jump down below the image.
						resultsPos.setX(0.0f);
						resultsPos.setY(resultsPos.getY() - image->GetRectTransform()->GetRect().height);

						isTextContinuation = false;
					}
				} else // text or link
				{
					Font *font = gAssetManager->LoadAsset<Font>(fontName);
					lastFontGlyphHeight = font->GetGlyphHeight();

					// The logic here is a bit complex due to having to *continue* pre-existing lines if they start midway through a previous line of text.
					const float kMinWidthToContinueLine = 50.0f;
					if (!isTextContinuation) {
						// The logic is easiest if this IS NOT a text continuation. We just create a normal label because everything is left-aligned already.
						UILabel *label = CreateWebPageText(element.tagOrData, font, resultsPos, kWebpageContentsWidth, link);
						resultsPos.setX(label->GetNextCharPos().getX());
						resultsPos.setY(resultsPos.getY() - label->GetTextHeight());
						resultsPos.setY(resultsPos.getY() + font->GetGlyphHeight());
					} else {
						// Ok, so we are rendering MORE text, and the last thing we rendered was ALSO text.
						// We need to make sure this new text is positioned such that it appears to flow naturally after the previous text.

						// The easiest way to achieve this right now is to finish the last line with one label, then do the rest of the text in a new label.

						// First, based on the space available in the last line, see if we can fit it all in there.
						Rect r(0, 0, kWebpageContentsWidth - resultsPos.getX(), 1000.0f);
						TextLayout layout(r, font, HorizontalAlignment::Left, VerticalAlignment::Top, HorizontalOverflow::Wrap, VerticalOverflow::Overflow);
						layout.AddLine(element.tagOrData);

						// Best case, we can fit this all in the space on the remaining line.
						if (layout.GetLineCount() == 1) {
							UILabel *label = CreateWebPageText(element.tagOrData, font, resultsPos, kWebpageContentsWidth - resultsPos.getX(), link);
							resultsPos.setX(resultsPos.getX() + label->GetNextCharPos().getX());
							resultsPos.setY(resultsPos.getY() - label->GetTextHeight());
							resultsPos.setY(resultsPos.getY() + font->GetGlyphHeight());

							// For proper link highlight and click areas, resize the label to equal the text width.
							if (!link.empty()) {
								label->GetRectTransform()->SetSizeDeltaX(label->GetTextWidth());
							}
						} else {
							// This is the harder case, where the text doesn't fit in the remaining space on the current line.
							// First, we need to split the text based on what fits on the current line and what fits on the next line onwards.
							int lastCharIndexOnFirstLine = 0;
							float firstY = layout.GetChar(0)->pos.getY();
							for (auto &c : layout.GetChars()) {
								if (c.pos.getY() == firstY) {
									++lastCharIndexOnFirstLine;
								} else {
									break;
								}
							}

							const Common::U32String elementText(element.tagOrData, Common::kUtf8);
							Common::String firstLineText = elementText.substr(0, lastCharIndexOnFirstLine).encode(Common::kUtf8);
							Common::String remainingText = elementText.substr(lastCharIndexOnFirstLine + 1).encode(Common::kUtf8);

							// Create one label for the text that'll fit in the remaining space on the current line.
							UILabel *lineOne = CreateWebPageText(firstLineText, font, resultsPos, kWebpageContentsWidth - resultsPos.getX(), link);
							resultsPos.setX(0.0f);
							resultsPos.setY(resultsPos.getY() - lineOne->GetTextHeight());

							// Create another label for any remaining text that must be shunted to the next line.
							UILabel *remaining = CreateWebPageText(remainingText, font, resultsPos, kWebpageContentsWidth, link);
							resultsPos.setX(remaining->GetNextCharPos().getX());
							resultsPos.setY(resultsPos.getY() - remaining->GetTextHeight());
							resultsPos.setY(resultsPos.getY() + font->GetGlyphHeight());

							// If this is a link, resize the with of the labels to ensure click/highlight area is correct.
							if (!link.empty()) {
								lineOne->GetRectTransform()->SetSizeDeltaX(lineOne->GetTextWidth());
								remaining->GetRectTransform()->SetSizeDeltaX(remaining->GetTextWidth());
							}
						}
					}

					// If there's enough space remaining at the end of the current line, we could continue the next piece of text on this line.
					isTextContinuation = kWebpageContentsWidth - resultsPos.getX() > kMinWidthToContinueLine;

					// But if we won't continue text on this line, do a carriage return to the next line.
					if (!isTextContinuation) {
						resultsPos.setX(0.0f);
						resultsPos.setY(resultsPos.getY() - font->GetGlyphHeight());
					}
				}
			}
		}
	}

	// Create some extra space at the bottom of the web page using an empty label.
	UILabel *spacerLabel = UI::CreateWidgetActor<UILabel>("Spacer", mWebPageScrollRect);
	spacerLabel->GetRectTransform()->SetAnchor(AnchorPreset::TopLeft);
	spacerLabel->GetRectTransform()->SetSizeDeltaY(50.0f);
	spacerLabel->GetRectTransform()->SetAnchoredPosition(resultsPos);
	mWebPageWidgets.push_back(spacerLabel);

	// Make sure the web page root UI element is active, so you can see everything!
	mWebPageRoot->SetActive(true);

	// Save current page name.
	mCurrentPageName = pageName;

	// We are now on this web page. Trigger any known events that can happen when entering this page.
	TriggerWebPageEvents(pageName);
}

UILabel *SidneySearch::CreateWebPageText(const Common::String &text, Font *font, const Math::Vector2d &pos, float width, Common::String &link) {
	// Create a label with the appropriate font and text.
	UILabel *label = UI::CreateWidgetActor<UILabel>("PageText", mWebPageScrollRect);
	label->SetFont(font);
	label->SetText(text);

	// Alignment and overflow settings are always the same.
	label->SetHorizonalAlignment(HorizontalAlignment::Left);
	label->SetVerticalAlignment(VerticalAlignment::Top);
	label->SetHorizontalOverflow(HorizontalOverflow::Wrap);
	label->GetRectTransform()->SetAnchor(AnchorPreset::TopLeft);

	// Set position and width.
	label->GetRectTransform()->SetAnchoredPosition(pos);
	label->GetRectTransform()->SetSizeDeltaX(width);

	// Setting the size to the text height ensures a tight fit vertically.
	label->GetRectTransform()->SetSizeDeltaY(label->GetTextHeight());

	// Add to widgets.
	mWebPageWidgets.push_back(label);

	// If this is a link, also make this bit of text act as a button.
	if (!link.empty()) {
		UIButton *button = label->GetOwner()->AddComponent<UIButton>();
		button->SetHighlightCursorOnHover(true);
		button->SetPressCallback([link, this](UIButton *) {
			ShowWebPage(link);

			// When you click on a link, it gets added to the web page history.
			AddToHistory(link);
			RefreshHistoryMenu();
		});
		mWebPageWidgets.push_back(button);
		mWebPageLinks[button] = link;
	}
	return label;
}

void SidneySearch::TriggerWebPageEvents(const Common::String &pageName) {
	// When you visit a page, we *may* need to trigger some dialogue.
	auto dialogueIt = mDialogueTriggers.find(pageName);
	if (dialogueIt != mDialogueTriggers.end()) {
		// There is dialogue to trigger, now let's see if we meet all the conditions...

		// First, these triggers only occur one time.
		// If the flag to set upon triggering this dialogue is already set, then we already triggered it - don't do it again.
		bool metAllRequirements = !gGameProgress->GetFlag(dialogueIt->_value.flagToSet);

		// Second, you must be within the required LSR steps min/max inclusive.
		if (metAllRequirements) {
			int currentLsrStep = SidneyUtil::GetCurrentLSRStep();
			metAllRequirements = (dialogueIt->_value.lsrMin < 0 || currentLsrStep >= dialogueIt->_value.lsrMin) &&
								 (dialogueIt->_value.lsrMax < 0 || currentLsrStep <= dialogueIt->_value.lsrMax);
		}

		// Finally, any flag conditions must be met.
		if (metAllRequirements) {
			for (auto &flag : dialogueIt->_value.requiredFlags) {
				// Figure out if this requirement was met. The ability to put "!SomeFlag" makes it slightly more complex.
				bool metFlagRequirement = false;
				if (flag.firstChar() == '!') {
					metFlagRequirement = !gGameProgress->GetFlag(flag.substr(1));
				} else {
					metFlagRequirement = gGameProgress->GetFlag(flag);
				}

				// If any flag requirement isn't met, then we haven't met all the requirements.
				if (!metFlagRequirement) {
					metAllRequirements = false;
					break;
				}
			}
		}

		// Finally, we can play the dialogue trigger if we still met all requirements.
		if (metAllRequirements) {
			// Play the dialogue.
			Common::String command = Common::String::format("wait StartDialogue(\"%s\", 1)", dialogueIt->_value.licensePlate.c_str());
			gActionManager->ExecuteSheepAction(command, [](const Action *action) {
				// One of the conditions for ending Day 3, 7AM is to search for the temple floor plan. This causes some dialogue to play.
				// SO, if this is the last condition met, after that dialogue plays, we should force end the timeblock by exiting Sidney.
				if (gGameProgress->GetTimeblock() == Timeblock(3, 7)) {
					SidneyUtil::CheckForceExitSidney307A();
				}
			});

			// Set the flag.
			gGameProgress->SetFlag(dialogueIt->_value.flagToSet);
		}
	}

	// Visiting certain pages may trigger score gain.
	auto scoreEventIt = mWebPageScoreEvents.find(pageName);
	if (scoreEventIt != mWebPageScoreEvents.end()) {
		gGameProgress->ChangeScore(scoreEventIt->_value);
	}

	// Visiting certain pages may trigger a flag being set for internal logic.
	auto flagEventIt = mWebPageFlagEvents.find(pageName);
	if (flagEventIt != mWebPageFlagEvents.end()) {
		gGameProgress->SetFlag(flagEventIt->_value);
	}
}

void SidneySearch::AddToHistory(const Common::String &pageName) {
	// If we add a new page to history, but we aren't at the newest page in the history, anything newer gets truncated.
	if (mHistoryIndex != static_cast<int>(mHistory.size()) - 1) {
		mHistory.erase(mHistory.begin() + mHistoryIndex + 1, mHistory.end());
	}

	// Add to history, keeping max size in mind.
	if (mHistory.size() == kMaxHistorySize) {
		mHistory.erase(mHistory.begin());
	}
	mHistory.push_back(pageName);

	// Our current history page is now this one.
	mHistoryIndex = mHistory.size() - 1;
}

void SidneySearch::RefreshHistoryMenu() {
	// Clear existing dropdown choices.
	mMenuBar.ClearDropdownChoices(0);

	// Repopulate dropdown choices with page history, starting with latest at top.
	for (int i = mHistory.size() - 1; i >= 0; --i) {
		Common::String lowerHistoryName = mHistory[i];
		lowerHistoryName.toLowercase();
		Common::String dropdownText = Common::String::format("%i. %s", i + 1, lowerHistoryName.c_str());
		Common::String link = mHistory[i];
		mMenuBar.AddDropdownChoice(dropdownText, [link, this]() {
			ShowWebPage(link);
		});
	}

	// If the history menu changes (meaning history has been added or removed), it may also affect the history buttons.
	RefreshHistoryButtons();
}

void SidneySearch::RefreshHistoryButtons() {
	// Update whether back/forward buttons are enabled.
	// They aren't enabled if there's no history...
	if (mHistoryIndex == -1 || mHistory.empty()) {
		mHistoryBackButton->GetButton()->SetCanInteract(false);
		mHistoryForwardButton->GetButton()->SetCanInteract(false);
	} else {
		// If there is history, enable them when there is history in that direction.
		mHistoryForwardButton->GetButton()->SetCanInteract(mHistoryIndex < static_cast<int>(mHistory.size()) - 1);
		mHistoryBackButton->GetButton()->SetCanInteract(mHistoryIndex > 0);
	}
}

void SidneySearch::ClearWebPage() {
	// Reset web page scroll back to the top.
	mWebPageScrollRect->SetNormalizedScrollValue(0.0f);

	// Destroy all widgets that were created for this web page.
	for (UIWidget *widget : mWebPageWidgets) {
		widget->GetOwner()->Destroy();
	}
	mWebPageWidgets.clear();

	// Clear list of web page links (they were destroyed in the previous for loop).
	mWebPageLinks.clear();

	// Hide the web page root entirely.
	mWebPageRoot->SetActive(false);
}

void SidneySearch::OnSearchButtonPressed() {
	auto it = mSearchTerms.find(mTextInput->GetText());
	if (it != mSearchTerms.end()) {
		ShowWebPage(it->_value);

		// When you search for a link, it gets added to the web page history.
		AddToHistory(it->_value);
		RefreshHistoryMenu();
	} else {
		// In the original game, they keep the text input focused when the popup appears.
		// But also still stop input from going to the text input.
		// In our case, for simplicity, I think I'm OK temporarily unfocusing...
		mTextInput->Unfocus();

		// Show a popup that says "what you're searching for can't be found."
		mPopup->ResetToDefaults();
		mPopup->SetTextAlignment(HorizontalAlignment::Center);
		mPopup->SetText(SidneyUtil::GetSearchLocalizer().GetText("NotFound"));
		mPopup->ShowOneButton([this]() {
			mTextInput->Focus();
		});
	}
}

void SidneySearch::OnResetButtonPressed() {
	// Reset clears any text input and hides the current web page.
	mTextInput->Clear();
	ClearWebPage();
}

void SidneySearch::OnBackButtonPressed() {
	mHistoryIndex = MAX(mHistoryIndex - 1, 0);
	ShowWebPage(mHistory[mHistoryIndex]);
	RefreshHistoryButtons();
}

void SidneySearch::OnForwardButtonPressed() {
	mHistoryIndex = MIN<int>(mHistoryIndex + 1, mHistory.size() - 1);
	ShowWebPage(mHistory[mHistoryIndex]);
	RefreshHistoryButtons();
}

} // namespace GK3
