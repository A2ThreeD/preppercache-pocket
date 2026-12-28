/*
 * PrepperCache Pocket
 * Copyright (c) 2026 Aaron Morris / A2ThreeD.
 * License terms: CrossPoint LICENSE
 * SPDX-License-Identifier: MIT
 */

#if defined(PREPPERCACHE_POCKET)

#include "PrepperCacheActivity.h"

#include <FsHelpers.h>
#include <HalDisplay.h>
#include <HalStorage.h>
#include <Memory.h>

#include <algorithm>
#include <array>
#include <string_view>
#include <vector>

#include "CategoryIcons.h"
#include "OfflineMapActivity.h"
#include "activities/UiListActivity.h"
#include "activities/home/FileBrowserActivity.h"
#include "activities/network/CrossPointWebServerActivity.h"
#include "activities/reader/ReaderActivity.h"
#include "activities/settings/SettingsListActivity.h"
#include "activities/util/KeyboardEntryActivity.h"
#include "components/UITheme.h"
#include "components/UiAppHelpers.h"
#include "components/icons/search24.h"

namespace preppercache {
namespace {
namespace fui = freeink::ui;
constexpr const char* root = "/PrepperCache/";
constexpr size_t listingLimit = 128;
constexpr size_t resultLimit = 64;
constexpr int16_t homeRowHeight = 68;
constexpr size_t indexLimit = 1024 * 1024;

enum class Screen { Home, Survival, Maps, Documents, Wikipedia, MapPacks, Search, Utilities };
enum class Action { Show, Book, Map, Find, Books, Files, Settings, Transfer };
struct Row {
  std::string label;
  std::string subtitle;
  Action action;
  Screen target = Screen::Documents;
  std::string path;
  const freeink::Icon* icon = nullptr;
};

std::string foldAscii(std::string_view text) {
  std::string folded(text);
  for (char& ch : folded) {
    if (ch >= 'A' && ch <= 'Z') ch += 'a' - 'A';
  }
  return folded;
}

bool isBook(const std::string& path) {
  return FsHelpers::hasEpubExtension(std::string_view(path)) || FsHelpers::hasTxtExtension(std::string_view(path)) ||
         FsHelpers::hasXtcExtension(path) || FsHelpers::hasMarkdownExtension(path);
}

bool validPath(std::string_view path) {
  if (path.empty() || path.size() > 320 || path.find_first_of("\\:") != std::string_view::npos ||
      std::any_of(path.begin(), path.end(), [](unsigned char ch) { return ch < 32; })) {
    return false;
  }
  while (true) {
    const size_t slash = path.find('/');
    const auto part = path.substr(0, slash);
    if (part.empty() || part == "." || part == "..") return false;
    if (slash == std::string_view::npos) return true;
    path.remove_prefix(slash + 1);
  }
}

enum class IndexStatus { Ok, Missing, Invalid };

IndexStatus findBooks(const std::string& query, bool wikiOnly, std::vector<Row>& rows, bool& limited) {
  auto file = Storage.open("/PrepperCache/search.tsv");
  if (!file) return IndexStatus::Missing;
  if (file.isDirectory() || file.fileSize64() > indexLimit) return IndexStatus::Invalid;
  const auto needle = foldAscii(query);
  std::array<char, 1024> block;
  std::string line;
  line.reserve(1536);  // At most one index record in memory during the scan.
  bool oversized = false;
  bool header = true;
  int bytes = 0;
  while ((bytes = file.read(block.data(), block.size())) > 0) {
    for (int i = 0; i < bytes; ++i) {
      const char ch = block[i];
      if (ch != '\n') {
        if (line.size() < 1536)
          line.push_back(ch);
        else
          oversized = true;
        continue;
      }
      if (header) {
        if (oversized || line != "PCSEARCH1") return IndexStatus::Invalid;
        header = false;
      } else if (!oversized) {
        const size_t first = line.find('\t');
        const size_t second = first == std::string::npos ? first : line.find('\t', first + 1);
        if (second != std::string::npos && first > 0) {
          const std::string path = line.substr(first + 1, second - first - 1);
          if (validPath(path) && (!wikiOnly || path.starts_with("Wikipedia/")) && isBook(path) &&
              (foldAscii(std::string_view(line).substr(0, first)).find(needle) != std::string::npos ||
               foldAscii(std::string_view(line).substr(second + 1)).find(needle) != std::string::npos)) {
            if (rows.size() - 1 == resultLimit) {
              limited = true;
              return IndexStatus::Ok;
            }
            rows.push_back({line.substr(0, first), "", Action::Book, Screen::Documents, std::string(root) + path});
          }
        }
      }
      line.clear();
      oversized = false;
    }
  }
  return bytes < 0 || header || !line.empty() || oversized ? IndexStatus::Invalid : IndexStatus::Ok;
}

class PrepperCacheActivity final : public UiListActivity {
 public:
  PrepperCacheActivity(GfxRenderer& renderer, MappedInputManager& input, Screen view, std::string title,
                       std::string folder = {}, bool cleanRefresh = false, bool wikiOnly = false)
      : UiListActivity(view == Screen::Utilities ? "PrepperCacheUtilities" : "PrepperCache", renderer, input),
        view(view),
        title(std::move(title)),
        folder(std::move(folder)),
        cleanRefresh(cleanRefresh),
        wikiOnly(wikiOnly) {}

  void onEnter() override {
    loadRows();
    UiListActivity::onEnter();
  }

  bool isHomeActivity() const override { return view == Screen::Home; }

 private:
  int listCount() const override { return static_cast<int>(rows.size()); }
  const char* headerTitle() const override { return title.c_str(); }
  void onBackButton() override {
    if (view != Screen::Home) finish();
  }

  void drawChrome() override {
    if (view != Screen::Home) {
      UiListActivity::drawChrome();
      return;
    }
    const auto& metrics = UITheme::getInstance().getMetrics();
    const int width = renderer.getScreenWidth();
    const int titleFont = uiScaleSpec().titleFontId;
    const int y = metrics.topPadding + (metrics.headerHeight - renderer.getLineHeight(titleFont)) / 2;
    const int separator = metrics.topPadding + metrics.headerHeight - 1;
    constexpr int inset = 18;
    constexpr int batteryReserve = 76;
    const auto visibleTitle = renderer.truncatedText(titleFont, title.c_str(), width - 2 * inset - batteryReserve);
    renderer.drawText(titleFont, inset, y, visibleTitle.c_str(), true, EpdFontFamily::BOLD);
    GUI.drawBatteryLeft(renderer, Rect{width - batteryReserve, y + 4, 18, 12}, true);
    renderer.drawLine(inset, separator, width - inset, separator);
  }

  void drawFooter() override {
    if (view != Screen::Home) {
      UiListActivity::drawFooter();
      return;
    }
    const auto labels = mappedInput.mapLabels("", "Select", "Up", "Down");
    GUI.drawButtonHints(renderer, labels.btn1, labels.btn2, labels.btn3, labels.btn4);
  }

  void buildScreen(UiScreen& screen) override {
    const auto& metrics = UITheme::getInstance().getMetrics();
    screen.setContentMarginFromScreen({static_cast<int16_t>(metrics.topPadding + metrics.headerHeight), 0,
                                       static_cast<int16_t>(metrics.buttonHintsHeight), 0});
    screen.spacer(static_cast<int16_t>(metrics.verticalSpacing));
    if (!message.empty()) {
      auto text = screen.theme().smallText;
      text.maxLines = 3;
      auto band = screen.takeTop(56);
      band.x += 18;
      band.width -= 36;
      screen.target().text(band, message.c_str(), text);
    }

    fui::ListProps props;
    props.items = items.data();
    props.count = static_cast<uint16_t>(items.size());
    props.action = ACTION_ROW;
    if (view == Screen::Home) props.rowHeight = homeRowHeight;
    props.subtitleText = screen.theme().smallText;
    props.subtitleText.maxLines = 2;
    syncListViewport(screen, props);
    if (view == Screen::Home) props.partialTrailingRow = false;
    screen.list(props);
  }

  void render(RenderLock&& lock) override {
    UiListActivity::render(std::move(lock));
    if (cleanRefresh) {
      renderer.displayBuffer(HalDisplay::FULL_REFRESH);
      cleanRefresh = false;
    }
  }

  void show(Screen target, const std::string& label, const std::string& path = {}) {
    auto next = makeUniqueNoThrow<PrepperCacheActivity>(renderer, mappedInput, target, label, path);
    if (next) activityManager.pushActivity(std::move(next));
  }

  void activateIndex(int index) override {
    app.clearTapFlash();
    const auto& row = rows[index];
    switch (row.action) {
      case Action::Show:
        show(row.target, row.label, row.path);
        break;
      case Action::Book: {
        auto file = Storage.open(row.path.c_str());
        if (!file || file.isDirectory()) {
          {
            RenderLock lock(*this);
            message = "Document missing or unreadable";
          }
          requestUpdate();
          break;
        }
        file.close();
        auto reader = ReaderActivity::create(renderer, mappedInput, row.path, false);
        if (reader) {
          reader->returnToParentOnBack();
          activityManager.pushActivity(std::move(reader));
        }
        break;
      }
      case Action::Map: {
        auto map = makeUniqueNoThrow<OfflineMapActivity>(renderer, mappedInput, row.path, row.label);
        if (map) activityManager.pushActivity(std::move(map));
        break;
      }
      case Action::Find: {
        if (view == Screen::Wikipedia) {
          auto search = makeUniqueNoThrow<PrepperCacheActivity>(renderer, mappedInput, Screen::Search, "Find article",
                                                                "", false, true);
          if (search) activityManager.pushActivity(std::move(search));
        } else {
          openKeyboard();
        }
        break;
      }
      case Action::Books:
        activityManager.goToLibrary();
        break;
      case Action::Files:
        if (auto browser = makeUniqueNoThrow<FileBrowserActivity>(renderer, mappedInput)) {
          activityManager.pushActivity(std::move(browser));
        }
        break;
      case Action::Settings:
        if (auto settings = makeUniqueNoThrow<SettingsListActivity>(renderer, mappedInput)) {
          activityManager.pushActivity(std::move(settings));
        }
        break;
      case Action::Transfer:
        if (auto transfer = makeUniqueNoThrow<CrossPointWebServerActivity>(renderer, mappedInput)) {
          activityManager.pushActivity(std::move(transfer));
        }
        break;
    }
  }

  void openKeyboard() {
    auto keyboard =
        makeUniqueNoThrow<KeyboardEntryActivity>(renderer, mappedInput, "Search", query, 48, InputType::Text);
    if (!keyboard) return;
    startActivityForResult(std::move(keyboard), [this](const ActivityResult& result) {
      if (result.isCancelled) return;
      const auto& typed = std::get<KeyboardResult>(result.data).text;
      const auto first = typed.find_first_not_of(" \t");
      const std::string term =
          first == std::string::npos ? "" : typed.substr(first, typed.find_last_not_of(" \t") - first + 1);
      std::vector<Row> found{{"Change search", term, Action::Find}};
      bool limited = false;
      const auto status = term.empty() ? IndexStatus::Ok : findBooks(term, wikiOnly, found, limited);
      std::string notice;
      if (term.empty())
        notice = "Enter a search term";
      else if (status == IndexStatus::Missing)
        notice = "Search index missing from microSD";
      else if (status == IndexStatus::Invalid) {
        found.erase(found.begin() + 1, found.end());
        notice = "Search index invalid or unreadable";
      } else if (found.size() == 1)
        notice = "No matching documents";
      else if (limited)
        notice = "More matches available. Try a more specific search.";
      {
        RenderLock lock(*this);
        query = term;
        message = std::move(notice);
        rows = std::move(found);
        bindRows();
        moveSelectionTo(rows.size() > 1 ? 1 : 0);
      }
      requestUpdate();
    });
  }

  void listFolder(bool maps) {
    const std::string path = std::string(root) + folder;
    auto directory = Storage.open(path.c_str());
    const size_t first = rows.size();
    if (directory && directory.isDirectory()) {
      for (auto file = directory.openNextFile(); file; file = directory.openNextFile()) {
        char name[256];
        if (!file.getName(name, sizeof(name)) || name[0] == '.' || !validPath(name) ||
            std::string_view(name).find('/') != std::string_view::npos)
          continue;
        const std::string entry = path + "/" + name;
        if (maps ? !file.isDirectory() || !Storage.exists((entry + "/map.txt").c_str())
                 : file.isDirectory() || !isBook(entry))
          continue;
        if (rows.size() - first == listingLimit) {
          message = "Showing up to 128 items";
          break;
        }
        const std::string label(name);
        rows.push_back({maps ? label : label.substr(0, label.find_last_of('.')), "", maps ? Action::Map : Action::Book,
                        Screen::Documents, entry});
      }
    }
    std::sort(rows.begin() + first, rows.end(), [](const Row& a, const Row& b) { return a.label < b.label; });
    if (rows.size() == first) message = "No content in " + path;
  }

  void bindRows() {
    items.clear();
    items.reserve(rows.size());
    for (size_t i = 0; i < rows.size(); ++i) {
      fui::ListItem item;
      item.label = rows[i].label.c_str();
      if (!rows[i].subtitle.empty()) item.subtitle = rows[i].subtitle.c_str();
      if (rows[i].icon) item.icon = fui::bitmapFromIcon(*rows[i].icon);
      item.actionValue = static_cast<int16_t>(i);
      items.push_back(item);
    }
  }

  void loadRows() {
    switch (view) {
      case Screen::Home:
        rows = {
            {"Prepare", "Building and preparing beforehand", Action::Show, Screen::Documents, "Prepare",
             &icon_bookmark_24},
            {"Survival", "Critical Knowledge for Survival Situations", Action::Show, Screen::Survival, "",
             &icons::mountain},
            {"Rebuild and Repair", "How to fix things", Action::Show, Screen::Documents, "Rebuild and Repair",
             &icons::wrench},
            {"Wikipedia", "", Action::Show, Screen::Wikipedia, "Wikipedia", &icon_book_open_24},
            {"Library / Books", "", Action::Books, Screen::Documents, "", &icon_library_24},
            {"Maps", "", Action::Show, Screen::Maps, "", &icons::map},
            {"Search", "", Action::Show, Screen::Search, "", &Search24Icon},
            {"Settings / Utilities", "", Action::Show, Screen::Utilities, "", &icon_settings_24},
        };
        break;
      case Screen::Utilities:
        rows = {
            {"Settings", "", Action::Settings, Screen::Documents, "", &icon_settings_24},
            {"Browse Files", "", Action::Files, Screen::Documents, "", &icon_folder_24},
            {"File Transfer", "", Action::Transfer, Screen::Documents, "", &icon_upload_24},
        };
        break;
      case Screen::Survival:
        rows = {
            {"Shelter", "", Action::Show, Screen::Documents, "Survival/Shelter", &icons::shelter},
            {"Food", "", Action::Show, Screen::Documents, "Survival/Food", &icons::food},
            {"Water", "", Action::Show, Screen::Documents, "Survival/Water", &icons::water},
            {"Fire", "", Action::Show, Screen::Documents, "Survival/Fire", &icons::fire},
            {"First Aid", "", Action::Show, Screen::Documents, "Survival/First Aid", &icons::firstAid},
            {"Medicine", "", Action::Show, Screen::Documents, "Survival/Medicine", &icons::medicine},
            {"Defense", "", Action::Show, Screen::Documents, "Survival/Defense", &icons::defense},
        };
        break;
      case Screen::Maps:
        rows = {
            {"Regional Street Maps", "", Action::Show, Screen::MapPacks, "Maps/Regional Street Maps", &icons::map},
            {"Topographical Maps", "", Action::Show, Screen::MapPacks, "Maps/Topographical Maps", &icons::mountain},
        };
        break;
      case Screen::Wikipedia:
        rows = {{"Find article", "", Action::Find}};
        listFolder(false);
        break;
      case Screen::Documents:
        listFolder(false);
        break;
      case Screen::MapPacks:
        listFolder(true);
        break;
      case Screen::Search:
        rows = {{"Enter search term", "", Action::Find}};
        break;
    }
    bindRows();
  }

  const Screen view;
  const std::string title;
  const std::string folder;
  bool cleanRefresh;
  const bool wikiOnly;
  std::string query;
  std::string message;
  std::vector<Row> rows;
  std::vector<fui::ListItem> items;
};
}  // namespace

std::unique_ptr<Activity> makeHome(GfxRenderer& renderer, MappedInputManager& input, bool cleanRefresh) {
  return makeUniqueNoThrow<PrepperCacheActivity>(renderer, input, Screen::Home, "PrepperCache Pocket", "",
                                                 cleanRefresh);
}

}  // namespace preppercache

#endif
