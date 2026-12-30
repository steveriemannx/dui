// Reproducible microbenchmarks for core dui paths.
//
// The tool runs each scenario in-process, records every timing sample and emits
// structured JSON so results can be compared across revisions and stored as
// environment-specific baselines. It is not a correctness test and never
// fabricates a measurement: a scenario that cannot run is omitted from metrics.

#include "dui/Box/VBox.h"
#include "dui/Core/Control.h"
#include "dui/Core/GlobalManager.h"
#include "dui/Core/MemoryResourceManager.h"
#include "dui/Core/ResourceParam.h"
#include "dui/Core/Window.h"
#include "dui/Core/WindowBuilder.h"
#include "dui/Image/ImageDecoderFactory.h"
#include "dui/Image/ImageDecoder_PNG.h"
#include "dui/Image/ImageDecoder_WEBP.h"
#include "dui/Image/ImageDecoder_GIF.h"
#include "dui/Image/ImageDecoder_SVG.h"
#include "dui/Image/ImageDecoder_ICO.h"
#include "dui/Image/ImageDecoder_Common.h"
#include "dui/Utils/FilePathUtil.h"
#include "dui/Utils/FileUtil.h"
#include "dui/Utils/StringConvert.h"

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <fstream>
#include <functional>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#define DUI_TEST_SOURCE_ROOT_TEXT_IMPL(value) (value)
#define DUI_TEST_SOURCE_ROOT_TEXT(value) DUI_TEST_SOURCE_ROOT_TEXT_IMPL(value)

namespace {

using Clock = std::chrono::steady_clock;

struct Sample
{
    std::vector<double> microseconds;
};

void AppendU32(std::vector<uint8_t>& out, uint32_t value)
{
    for (int i = 0; i < 4; ++i) {
        out.push_back(static_cast<uint8_t>(value >> (i * 8)));
    }
}

void AppendU64(std::vector<uint8_t>& out, uint64_t value)
{
    for (int i = 0; i < 8; ++i) {
        out.push_back(static_cast<uint8_t>(value >> (i * 8)));
    }
}

std::vector<uint8_t> BuildArchive()
{
    const std::vector<std::pair<std::string, std::string>> entries = {
        { "themes/default/global.xml", "<Global/>" },
        { "lang/en_US.txt", "hello=Hello" },
    };
    std::vector<uint8_t> blob;
    AppendU32(blob, 0x52495544);
    AppendU32(blob, 1);
    AppendU32(blob, static_cast<uint32_t>(entries.size()));
    size_t offset = 12;
    for (const auto& entry : entries) {
        offset += 4 + entry.first.size() + 16;
    }
    for (const auto& entry : entries) {
        AppendU32(blob, static_cast<uint32_t>(entry.first.size()));
        blob.insert(blob.end(), entry.first.begin(), entry.first.end());
        AppendU64(blob, static_cast<uint64_t>(offset));
        AppendU64(blob, static_cast<uint64_t>(entry.second.size()));
        offset += entry.second.size();
    }
    for (const auto& entry : entries) {
        blob.insert(blob.end(), entry.second.begin(), entry.second.end());
    }
    return blob;
}

Sample Measure(int iterations, int warmup, const std::function<void()>& body)
{
    for (int i = 0; i < warmup; ++i) {
        body();
    }
    Sample sample;
    sample.microseconds.reserve(static_cast<size_t>(iterations));
    for (int i = 0; i < iterations; ++i) {
        const auto start = Clock::now();
        body();
        const auto end = Clock::now();
        sample.microseconds.push_back(
            std::chrono::duration<double, std::micro>(end - start).count());
    }
    return sample;
}

template <typename Prepare, typename Action>
Sample MeasureCycle(int iterations, int warmup, Prepare prepare, Action action)
{
    for (int i = 0; i < warmup; ++i) {
        auto context = prepare();
        action(context);
    }
    Sample sample;
    sample.microseconds.reserve(static_cast<size_t>(iterations));
    for (int i = 0; i < iterations; ++i) {
        auto context = prepare();
        const auto start = Clock::now();
        action(context);
        const auto end = Clock::now();
        sample.microseconds.push_back(
            std::chrono::duration<double, std::micro>(end - start).count());
    }
    return sample;
}

double Median(std::vector<double> values)
{
    if (values.empty()) {
        return 0.0;
    }
    std::sort(values.begin(), values.end());
    const size_t middle = values.size() / 2;
    if ((values.size() % 2) == 0) {
        return (values[middle - 1] + values[middle]) / 2.0;
    }
    return values[middle];
}

std::string JsonEscape(const std::string& text)
{
    std::ostringstream out;
    for (char ch : text) {
        switch (ch) {
        case '\\': out << "\\\\"; break;
        case '"': out << "\\\""; break;
        case '\n': out << "\\n"; break;
        case '\r': out << "\\r"; break;
        case '\t': out << "\\t"; break;
        default:
            if (static_cast<unsigned char>(ch) < 0x20) {
                out << "\\u" << std::hex << std::setw(4) << std::setfill('0')
                    << static_cast<int>(static_cast<unsigned char>(ch)) << std::dec;
            } else {
                out << ch;
            }
            break;
        }
    }
    return out.str();
}

void EmitMetric(std::ostream& out, const std::string& name, const std::string& unit,
                const Sample& sample, bool last)
{
    const std::vector<double> sorted = [&sample]() {
        std::vector<double> values = sample.microseconds;
        std::sort(values.begin(), values.end());
        return values;
    }();
    const double median = Median(sample.microseconds);
    const double minimum = sorted.empty() ? 0.0 : sorted.front();
    const double maximum = sorted.empty() ? 0.0 : sorted.back();
    out << "    \"" << JsonEscape(name) << "\": {"
        << "\"unit\": \"" << JsonEscape(unit) << "\", "
        << "\"samples\": [";
    for (size_t i = 0; i < sample.microseconds.size(); ++i) {
        if (i != 0) {
            out << ", ";
        }
        out << std::fixed << std::setprecision(3) << sample.microseconds[i];
    }
    out << "], "
        << "\"median_us\": " << std::fixed << std::setprecision(3) << median << ", "
        << "\"min_us\": " << minimum << ", "
        << "\"max_us\": " << maximum
        << "}" << (last ? "" : ",") << "\n";
}

std::string BuildPlatformName()
{
#if defined(DUI_BUILD_FOR_WIN)
    return "windows";
#elif defined(DUI_BUILD_FOR_MACOS)
    return "macos";
#elif defined(DUI_BUILD_FOR_FREEBSD)
    return "freebsd";
#elif defined(DUI_BUILD_FOR_LINUX)
    return "linux";
#else
    return "unknown";
#endif
}

} // namespace

int main(int argc, char** argv)
{
    std::string outputPath;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if ((arg == "--output") && ((i + 1) < argc)) {
            outputPath = argv[++i];
        } else if (arg == "--help") {
            std::cout << "Usage: dui_benchmarks [--output FILE]\n";
            return 0;
        } else {
            std::cerr << "unknown argument: " << arg << "\n";
            return 2;
        }
    }

    const ui::FilePath root(DUI_TEST_SOURCE_ROOT_TEXT(DUI_TEST_SOURCE_ROOT));
    ui::LocalFilesResParam resources(ui::FilePathUtil::JoinFilePath(
        root, ui::FilePath("resources")));
    ui::GlobalManager& global = ui::GlobalManager::Instance();
    if (!global.Startup(resources)) {
        std::cerr << "benchmark setup failed: GlobalManager::Startup returned false\n";
        return 1;
    }

    std::ostringstream metrics;
    {
        std::string xml = "<Window caption='bench' width='800' height='600'><VBox>";
        for (int i = 0; i < 500; ++i) {
            xml += "<Label text='row " + std::to_string(i) + "'/>";
        }
        xml += "</VBox></Window>";
        Sample sample = Measure(40, 5, [&xml]() {
            ui::WindowBuilder builder;
            (void)builder.ParseXmlData(xml);
        });
        EmitMetric(metrics, "xml_parse_500_labels", "us", sample, false);
    }
    {
        const std::vector<uint8_t> blob = BuildArchive();
        Sample sample = Measure(200, 20, [&blob]() {
            ui::MemoryResourceManager manager;
            (void)manager.Open(blob.data(), blob.size());
            manager.Close();
        });
        EmitMetric(metrics, "memory_archive_open", "us", sample, false);
    }
    {
        std::vector<uint8_t> pngData;
        const ui::FilePath pngPath = ui::FilePathUtil::JoinFilePath(
            root, ui::FilePath("resources/themes/default/render/autumn.png"));
        if (ui::FileUtil::ReadFileData(pngPath, pngData) && !pngData.empty()) {
            ui::ImageDecoderFactory factory;
            factory.AddImageDecoder(std::make_shared<ui::ImageDecoder_PNG>());
            factory.AddImageDecoder(std::make_shared<ui::ImageDecoder_WEBP>());
            factory.AddImageDecoder(std::make_shared<ui::ImageDecoder_GIF>());
            factory.AddImageDecoder(std::make_shared<ui::ImageDecoder_SVG>());
            factory.AddImageDecoder(std::make_shared<ui::ImageDecoder_ICO>());
            factory.AddImageDecoder(std::make_shared<ui::ImageDecoder_Common>());
            Sample sample = Measure(30, 3, [&factory, &pngData]() {
                ui::ImageDecodeParam param;
                param.m_bAssertEnabled = false;
                param.m_pFileData = std::make_shared<std::vector<uint8_t>>(pngData);
                (void)factory.LoadImageData(param);
            });
            EmitMetric(metrics, "png_decode_autumn", "us", sample, false);
        } else {
            std::cerr << "warning: autumn.png fixture missing; png metric omitted\n";
        }
    }
    {
        ui::VBox box(nullptr);
        for (int i = 0; i < 1000; ++i) {
            ui::Control* control = new ui::Control(nullptr);
            control->SetFixedWidth(ui::UiFixedInt::MakeInt(10), false, false);
            control->SetFixedHeight(ui::UiFixedInt::MakeInt(10), false, false);
            box.AddItem(control);
        }
        int size = 400;
        Sample sample = Measure(30, 3, [&box, &size]() {
            box.SetPos(ui::UiRect(0, 0, size, size));
            size = (size == 400) ? 401 : 400;
        });
        EmitMetric(metrics, "layout_1000_controls", "us", sample, false);
    }
    {
        struct BoxContext
        {
            std::unique_ptr<ui::Box> box;
            std::vector<ui::Control*> controls;
        };
        Sample attach = MeasureCycle(
            30, 3,
            []() {
                BoxContext context;
                context.box = std::make_unique<ui::VBox>(nullptr);
                context.controls.reserve(100);
                for (int i = 0; i < 100; ++i) {
                    context.controls.push_back(new ui::Control(nullptr));
                }
                return context;
            },
            [](BoxContext& context) {
                for (ui::Control* control : context.controls) {
                    context.box->AddItem(control);
                }
            });
        EmitMetric(metrics, "box_attach_owned_100", "us", attach, false);

        Sample teardown = MeasureCycle(
            30, 3,
            []() {
                BoxContext context;
                context.box = std::make_unique<ui::VBox>(nullptr);
                context.controls.reserve(100);
                for (int i = 0; i < 100; ++i) {
                    ui::Control* control = new ui::Control(nullptr);
                    context.box->AddItem(control);
                    context.controls.push_back(control);
                }
                return context;
            },
            [](BoxContext& context) {
                context.box.reset();
            });
        EmitMetric(metrics, "box_teardown_owned_100", "us", teardown, false);
    }
    {
        // Explicit bulk removal versus container destruction at increasing
        // child counts. Keep both operations on identical trees so changes in
        // complexity are visible separately from steady-state layout.
        for (int childCount : {100, 1000}) {
            struct BoxContext
            {
                std::unique_ptr<ui::VBox> box;
            };
            auto prepare = [childCount]() {
                BoxContext context;
                context.box = std::make_unique<ui::VBox>(nullptr);
                for (int i = 0; i < childCount; ++i) {
                    context.box->AddItem(new ui::Control(nullptr));
                }
                return context;
            };
            const int iterations = (childCount <= 100) ? 30 : 12;
            const int warmup = (childCount <= 100) ? 3 : 2;
            const std::string suffix = std::to_string(childCount);

            Sample removeAll = MeasureCycle(
                iterations, warmup, prepare,
                [](BoxContext& context) {
                    context.box->RemoveAllItems();
                });
            EmitMetric(metrics, "box_remove_all_owned_" + suffix, "us", removeAll, false);

            Sample removeEach = MeasureCycle(
                iterations, warmup, prepare,
                [childCount](BoxContext& context) {
                    for (int i = 0; i < childCount; ++i) {
                        context.box->RemoveItemAt(0);
                    }
                });
            EmitMetric(metrics, "box_remove_each_owned_" + suffix, "us", removeEach, false);

            Sample destroy = MeasureCycle(
                iterations, warmup, prepare,
                [](BoxContext& context) {
                    context.box.reset();
                });
            EmitMetric(metrics, "box_teardown_owned_" + suffix, "us", destroy, false);
        }
    }
    {
        std::string xml = "<Window caption='bench' width='800' height='600'><VBox>";
        for (int i = 0; i < 500; ++i) {
            xml += "<Label text='row " + std::to_string(i) + "'/>";
        }
        xml += "</VBox></Window>";
        ui::WindowBuilder builder;
        if (!builder.ParseXmlData(xml)) {
            std::cerr << "warning: benchmark XML fixture failed; create/teardown metrics omitted\\n";
        } else {
            struct XmlContext
            {
                std::unique_ptr<ui::Window> window;
                std::unique_ptr<ui::Control> root;
            };
            Sample create = MeasureCycle(
                20, 2,
                [&]() {
                    XmlContext context;
                    context.window = std::make_unique<ui::Window>();
                    context.window->SetResourcePath(global.GetResourcePath());
                    return context;
                },
                [&](XmlContext& context) {
                    context.root.reset(builder.CreateControls(context.window.get()));
                });
            EmitMetric(metrics, "xml_create_500_labels", "us", create, false);

            Sample teardown = MeasureCycle(
                20, 2,
                [&]() {
                    XmlContext context;
                    context.window = std::make_unique<ui::Window>();
                    context.window->SetResourcePath(global.GetResourcePath());
                    context.root.reset(builder.CreateControls(context.window.get()));
                    return context;
                },
                [&](XmlContext& context) {
                    context.root.reset();
                });
            EmitMetric(metrics, "xml_teardown_500_labels", "us", teardown, false);
        }
    }
    {
        std::string text(4096, 'x');
        for (size_t i = 0; i < text.size(); i += 7) {
            text[i] = static_cast<char>('a' + (i % 26));
        }
        Sample sample = Measure(200, 20, [&text]() {
            const std::wstring wide = ui::StringConvert::UTF8ToWString(text);
            const std::string back = ui::StringConvert::WStringToUTF8(wide);
            (void)back;
        });
        EmitMetric(metrics, "utf8_utf16_roundtrip_4k", "us", sample, true);
    }

    global.Shutdown();

    std::ostringstream report;
    report << "{\n"
           << "  \"schema_version\": 1,\n"
           << "  \"metadata\": {\n"
           << "    \"platform\": \"" << BuildPlatformName() << "\",\n"
           << "    \"render_backend\": \"raster\",\n"
#if defined(NDEBUG)
           << "    \"build_type\": \"Release\",\n"
#else
           << "    \"build_type\": \"Debug\",\n"
#endif
           << "    \"compiler\": \"" << JsonEscape(__VERSION__) << "\",\n"
           << "    \"architecture\": \"" << JsonEscape(DUI_BENCHMARK_ARCH) << "\",\n"
           << "    \"theme\": \"default\",\n"
           << "    \"notes\": \"in-process wall clock, single thread\"\n"
           << "  },\n"
           << "  \"metrics\": {\n"
           << metrics.str()
           << "  }\n"
           << "}\n";

    if (outputPath.empty()) {
        std::cout << report.str();
    } else {
        std::ofstream file(outputPath, std::ios::binary | std::ios::trunc);
        if (!file) {
            std::cerr << "could not open output file: " << outputPath << "\n";
            return 1;
        }
        file << report.str();
    }
    return 0;
}
