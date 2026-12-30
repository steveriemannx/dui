// Golden-image regression coverage for offscreen control rendering.
//
// Each scenario paints a deterministic control tree through the Skia raster
// backend and compares a 64-bit FNV-1a digest of the bitmap against the
// environment-specific baseline file under tests/golden/. Set
// DUI_UPDATE_GOLDEN=1 only when intentionally reviewing a visual change.

#include "dui/Box/VBox.h"
#include "dui/Control/Button.h"
#include "dui/Control/Label.h"
#include "dui/Core/GlobalManager.h"
#include "dui/Core/ResourceParam.h"
#include "dui/Core/UiColor.h"
#include "dui/Core/UiRect.h"
#include "dui/Utils/FilePathUtil.h"

#include <catch2/catch_test_macros.hpp>

#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <map>
#include <sstream>
#include <string>

#define DUI_TEST_SOURCE_ROOT_TEXT_IMPL(value) (value)
#define DUI_TEST_SOURCE_ROOT_TEXT(value) DUI_TEST_SOURCE_ROOT_TEXT_IMPL(value)

namespace {

uint64_t HashBitmap(const ui::IBitmap& bitmap)
{
    const uint8_t* pixels = static_cast<const uint8_t*>(bitmap.GetPixelBits());
    REQUIRE(pixels != nullptr);
    const size_t rowBytes = bitmap.GetRowBytes();
    const size_t height = bitmap.GetHeight();
    uint64_t hash = 14695981039346656037ull;
    for (size_t y = 0; y < height; ++y) {
        const uint8_t* row = pixels + (y * rowBytes);
        for (size_t x = 0; x < rowBytes; ++x) {
            hash ^= row[x];
            hash *= 1099511628211ull;
        }
    }
    return hash;
}

std::string HexHash(uint64_t hash)
{
    std::ostringstream out;
    out << std::hex << hash;
    return out.str();
}

struct GoldenScenario
{
    std::string name;
    std::string theme;
    ui::UiColor background;
    std::string textColor;
    ui::UiColor buttonColor;
    bool disabled = false;
};

std::shared_ptr<ui::IBitmap> RenderScenario(const GoldenScenario& scenario)
{
    ui::VBox root(nullptr);
    root.SetBkColor(scenario.background);
    root.SetPadding(ui::UiPadding(8, 8, 8, 8), false);

    auto* label = new ui::Label(nullptr);
    label->SetText("Golden controls");
    label->SetStateTextColor(ui::kControlStateNormal, scenario.textColor);
    label->SetFixedWidth(ui::UiFixedInt::MakeInt(204), false, false);
    label->SetFixedHeight(ui::UiFixedInt::MakeInt(28), false, false);

    auto* button = new ui::Button(nullptr);
    button->SetText("OK");
    button->SetBkColor(scenario.buttonColor);
    button->SetStateTextColor(ui::kControlStateNormal, scenario.textColor);
    if (scenario.disabled) {
        button->SetStateTextColor(ui::kControlStateDisabled, "#FF808080");
    }
    button->SetFixedWidth(ui::UiFixedInt::MakeInt(204), false, false);
    button->SetFixedHeight(ui::UiFixedInt::MakeInt(32), false, false);
    button->SetEnabled(!scenario.disabled);
    root.AddItem(label);
    root.AddItem(button);

    root.SetPos(ui::UiRect(0, 0, 220, 100));
    return std::shared_ptr<ui::IBitmap>(root.CreateSnapshot(true));
}

std::map<std::string, std::string> LoadBaseline(const std::string& path)
{
    std::map<std::string, std::string> entries;
    std::ifstream file(path);
    std::string line;
    while (std::getline(file, line)) {
        if (line.empty() || line[0] == '#') {
            continue;
        }
        const size_t equals = line.find('=');
        if (equals == std::string::npos) {
            continue;
        }
        entries[line.substr(0, equals)] = line.substr(equals + 1);
    }
    return entries;
}

std::string BaselinePath()
{
#if defined(DUI_BUILD_FOR_WIN)
    const char* platform = "windows";
#elif defined(DUI_BUILD_FOR_MACOS)
    const char* platform = "macos";
#elif defined(DUI_BUILD_FOR_FREEBSD)
    const char* platform = "freebsd";
#elif defined(DUI_BUILD_FOR_LINUX)
    const char* platform = "linux";
#else
    const char* platform = "unknown";
#endif
    const std::string root = DUI_TEST_SOURCE_ROOT_TEXT(DUI_TEST_SOURCE_ROOT);
    return root + "/tests/golden/" + platform + "-" + DUI_GOLDEN_ARCH + ".txt";
}

} // namespace

TEST_CASE("Golden control rendering", "[golden]")
{
    const ui::FilePath root(DUI_TEST_SOURCE_ROOT_TEXT(DUI_TEST_SOURCE_ROOT));
    ui::LocalFilesResParam resources(ui::FilePathUtil::JoinFilePath(
        root, ui::FilePath("resources")));
    ui::GlobalManager& global = ui::GlobalManager::Instance();
    REQUIRE(global.Startup(resources));
    struct ShutdownGuard {
        ~ShutdownGuard() { ui::GlobalManager::Instance().Shutdown(); }
    } guard;

    const std::vector<GoldenScenario> scenarios = {
        { "light_controls", "default",
          ui::UiColor(0xFF, 0xF5, 0xF5, 0xF5), "#FF000000",
          ui::UiColor(0xFF, 0xE0, 0xE0, 0xE0), false },
        { "dark_controls", "default",
          ui::UiColor(0xFF, 0x20, 0x20, 0x20), "#FFFFFFFF",
          ui::UiColor(0xFF, 0x40, 0x40, 0x40), false },
        { "disabled_button", "default",
          ui::UiColor(0xFF, 0xF5, 0xF5, 0xF5), "#FF000000",
          ui::UiColor(0xFF, 0xE0, 0xE0, 0xE0), true },
    };

    const std::string baselinePath = BaselinePath();
    const bool update = std::getenv("DUI_UPDATE_GOLDEN") != nullptr;
    std::map<std::string, std::string> baseline;
    if (!update) {
        baseline = LoadBaseline(baselinePath);
        REQUIRE(!baseline.empty());
    }

    std::ostringstream updated;
    updated << "# Golden bitmap digests (FNV-1a 64). Metadata: platform=" << DUI_GOLDEN_PLATFORM
            << " arch=" << DUI_GOLDEN_ARCH << " backend=raster build="
#ifdef NDEBUG
            << "Release"
#else
            << "Debug"
#endif
            << " theme=default\n";
    for (const GoldenScenario& scenario : scenarios) {
        INFO("scenario=" << scenario.name);
        std::shared_ptr<ui::IBitmap> bitmap = RenderScenario(scenario);
        REQUIRE(bitmap != nullptr);
        CHECK(bitmap->GetWidth() == 220);
        CHECK(bitmap->GetHeight() == 100);
        const std::string actual = HexHash(HashBitmap(*bitmap));
        updated << scenario.name << "=" << actual << "\n";
        if (!update) {
            REQUIRE(baseline.count(scenario.name) == 1);
            CHECK(baseline[scenario.name] == actual);
        }
    }

    if (update) {
        const std::string directory = baselinePath.substr(0, baselinePath.find_last_of('/'));
        (void)directory; // caller ensures tests/golden exists
        std::ofstream file(baselinePath, std::ios::binary | std::ios::trunc);
        REQUIRE(file.good());
        file << updated.str();
    }
}
