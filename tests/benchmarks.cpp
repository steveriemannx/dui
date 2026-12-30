// Reproducible microbenchmarks for core dui paths.
//
// The tool runs each scenario in-process, records every timing sample and emits
// structured JSON so results can be compared across revisions and stored as
// environment-specific baselines. It is not a correctness test and never
// fabricates a measurement: a scenario that cannot run is omitted from metrics.

#include "dui/Box/VBox.h"
#include "dui/Control/TreeGrid.h"
#include "dui/Control/TreeView.h"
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

#if defined(DUI_BUILD_FOR_MACOS)
#include <mach/mach.h>
#elif defined(DUI_BUILD_FOR_LINUX)
#include <unistd.h>
#elif defined(DUI_BUILD_FOR_FREEBSD)
#include <sys/sysctl.h>
#include <sys/user.h>
#include <unistd.h>
#elif defined(DUI_BUILD_FOR_WIN)
#include <windows.h>
#include <psapi.h>
#endif

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <fstream>
#include <functional>
#include <iomanip>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#define DUI_TEST_SOURCE_ROOT_TEXT_IMPL(value) (value)
#define DUI_TEST_SOURCE_ROOT_TEXT(value) DUI_TEST_SOURCE_ROOT_TEXT_IMPL(value)

namespace {

using Clock = std::chrono::steady_clock;

constexpr size_t kTreeBenchmarkNodes = 1000;
constexpr size_t kTreeGridInitializedNodes = 100;
constexpr int kTreeMemoryWarmup = 3;
constexpr int kTreeMemorySamples = 5;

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

bool QueryResidentMemoryBytes(uint64_t& bytes)
{
#if defined(DUI_BUILD_FOR_MACOS)
    mach_task_basic_info_data_t info{};
    mach_msg_type_number_t count = MACH_TASK_BASIC_INFO_COUNT;
    if (task_info(mach_task_self(), MACH_TASK_BASIC_INFO,
            reinterpret_cast<task_info_t>(&info), &count) != KERN_SUCCESS) {
        return false;
    }
    bytes = static_cast<uint64_t>(info.resident_size);
    return true;
#elif defined(DUI_BUILD_FOR_LINUX)
    std::ifstream statm("/proc/self/statm");
    uint64_t sizePages = 0;
    uint64_t residentPages = 0;
    if (!(statm >> sizePages >> residentPages)) {
        return false;
    }
    const long pageSize = sysconf(_SC_PAGESIZE);
    if (pageSize <= 0) {
        return false;
    }
    bytes = residentPages * static_cast<uint64_t>(pageSize);
    return true;
#elif defined(DUI_BUILD_FOR_FREEBSD)
    int mib[4] = { CTL_KERN, KERN_PROC, KERN_PROC_PID, getpid() };
    struct kinfo_proc info{};
    size_t infoSize = sizeof(info);
    if (sysctl(mib, 4, &info, &infoSize, nullptr, 0) != 0) {
        return false;
    }
    const long pageSize = sysconf(_SC_PAGESIZE);
    if (pageSize <= 0) {
        return false;
    }
    bytes = static_cast<uint64_t>(info.ki_rssize) * static_cast<uint64_t>(pageSize);
    return true;
#elif defined(DUI_BUILD_FOR_WIN)
    PROCESS_MEMORY_COUNTERS counters{};
    if (!GetProcessMemoryInfo(GetCurrentProcess(), &counters, sizeof(counters))) {
        return false;
    }
    bytes = static_cast<uint64_t>(counters.WorkingSetSize);
    return true;
#else
    (void)bytes;
    return false;
#endif
}

// Keeps every built tree alive until the whole memory-measurement scope ends so
// the allocator cannot satisfy later samples from pages freed by earlier
// samples. The metric records the resident-byte delta for each live tree.
template <typename Tree, typename Factory>
bool MeasureResidentTreeMemory(int warmup, int samples, Factory factory,
                               std::vector<std::unique_ptr<Tree>>& live,
                               Sample& sample)
{
    sample.microseconds.clear();
    uint64_t probe = 0;
    if (!QueryResidentMemoryBytes(probe)) {
        return false;
    }
    for (int i = 0; i < warmup; ++i) {
        std::unique_ptr<Tree> tree = factory();
        if (!tree) {
            return false;
        }
        live.push_back(std::move(tree));
    }
    sample.microseconds.reserve(static_cast<size_t>(samples));
    for (int i = 0; i < samples; ++i) {
        uint64_t before = 0;
        uint64_t after = 0;
        if (!QueryResidentMemoryBytes(before)) {
            return false;
        }
        std::unique_ptr<Tree> tree = factory();
        if (!tree) {
            return false;
        }
        live.push_back(std::move(tree));
        if (!QueryResidentMemoryBytes(after)) {
            return false;
        }
        const uint64_t delta = (after > before) ? (after - before) : 0;
        sample.microseconds.push_back(static_cast<double>(delta));
    }
    return !sample.microseconds.empty();
}

// Memory metrics reuse EmitMetric and the existing _us field names so
// scripts/ci/compare_benchmarks.py can read them; the unit field identifies
// the values as bytes.
bool EmitMemoryMetric(std::ostream& out, const std::string& name, const Sample& sample)
{
    if (sample.microseconds.empty() || (Median(sample.microseconds) <= 0.0)) {
        return false;
    }
    EmitMetric(out, name, "bytes", sample, false);
    return true;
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
        struct TreeAddContext
        {
            std::unique_ptr<ui::TreeView> tree;
            std::vector<ui::TreeNode*> nodes;
        };
        struct TreeReorderContext
        {
            std::unique_ptr<ui::TreeView> tree;
            std::vector<ui::TreeNode*> order;
        };

        Sample addDeep = MeasureCycle(
            12, 2,
            []() {
                TreeAddContext context;
                context.tree = std::make_unique<ui::TreeView>(nullptr);
                context.nodes.reserve(kTreeBenchmarkNodes);
                for (size_t i = 0; i < kTreeBenchmarkNodes; ++i) {
                    context.nodes.push_back(new ui::TreeNode(nullptr));
                }
                return context;
            },
            [](TreeAddContext& context) {
                ui::TreeNode* parent = context.tree->GetRootNode();
                for (ui::TreeNode* node : context.nodes) {
                    parent->AddChildNode(node);
                    parent = node;
                }
            });
        EmitMetric(metrics, "treeview_add_deep_1000", "us", addDeep, false);

        Sample removeDeep = MeasureCycle(
            12, 2,
            []() {
                TreeAddContext context;
                context.tree = std::make_unique<ui::TreeView>(nullptr);
                context.nodes.reserve(kTreeBenchmarkNodes);
                ui::TreeNode* parent = context.tree->GetRootNode();
                for (size_t i = 0; i < kTreeBenchmarkNodes; ++i) {
                    auto* node = new ui::TreeNode(nullptr);
                    parent->AddChildNode(node);
                    context.nodes.push_back(node);
                    parent = node;
                }
                return context;
            },
            [](TreeAddContext& context) {
                context.tree->RemoveAllNodes();
            });
        EmitMetric(metrics, "treeview_remove_deep_1000", "us", removeDeep, false);

        Sample addWide = MeasureCycle(
            12, 2,
            []() {
                TreeAddContext context;
                context.tree = std::make_unique<ui::TreeView>(nullptr);
                context.nodes.reserve(kTreeBenchmarkNodes);
                for (size_t i = 0; i < kTreeBenchmarkNodes; ++i) {
                    context.nodes.push_back(new ui::TreeNode(nullptr));
                }
                return context;
            },
            [](TreeAddContext& context) {
                ui::TreeNode* root = context.tree->GetRootNode();
                for (ui::TreeNode* node : context.nodes) {
                    root->AddChildNode(node);
                }
            });
        EmitMetric(metrics, "treeview_add_wide_1000", "us", addWide, false);

        Sample removeWide = MeasureCycle(
            12, 2,
            []() {
                TreeAddContext context;
                context.tree = std::make_unique<ui::TreeView>(nullptr);
                context.nodes.reserve(kTreeBenchmarkNodes);
                ui::TreeNode* root = context.tree->GetRootNode();
                for (size_t i = 0; i < kTreeBenchmarkNodes; ++i) {
                    auto* node = new ui::TreeNode(nullptr);
                    root->AddChildNode(node);
                    context.nodes.push_back(node);
                }
                return context;
            },
            [](TreeAddContext& context) {
                context.tree->RemoveAllNodes();
            });
        EmitMetric(metrics, "treeview_remove_wide_1000", "us", removeWide, false);

        Sample reorderWide = MeasureCycle(
            10, 2,
            []() {
                TreeReorderContext context;
                context.tree = std::make_unique<ui::TreeView>(nullptr);
                ui::TreeNode* root = context.tree->GetRootNode();
                std::vector<ui::TreeNode*> inserted;
                inserted.reserve(kTreeBenchmarkNodes);
                for (size_t i = 0; i < kTreeBenchmarkNodes; ++i) {
                    auto* node = new ui::TreeNode(nullptr);
                    root->AddChildNode(node);
                    inserted.push_back(node);
                }
                context.order.reserve(kTreeBenchmarkNodes);
                for (size_t i = kTreeBenchmarkNodes; i > 0; --i) {
                    context.order.push_back(inserted[i - 1]);
                }
                return context;
            },
            [](TreeReorderContext& context) {
                context.tree->GetRootNode()->ReorderChildNodes(context.order);
            });
        EmitMetric(metrics, "treeview_reorder_wide_1000", "us", reorderWide, false);

        ui::Window treeWindow;
        treeWindow.SetResourcePath(global.GetResourcePath());

        struct GridContext
        {
            std::unique_ptr<ui::TreeGrid> grid;
            ui::TreeGridNode* first = nullptr;
            ui::TreeGridNode* victim = nullptr;
            ui::TreeGridNode* moved = nullptr;
            ui::TreeGridNode* target = nullptr;
        };
        const ui::TreeGridColumn column = []() {
            ui::TreeGridColumn item;
            item.nColumnId = 1;
            item.strTitle = "Name";
            item.nWidth = 120;
            return item;
        }();

        Sample gridAddDeep = MeasureCycle(
            12, 2,
            [&treeWindow]() {
                GridContext context;
                context.grid = std::make_unique<ui::TreeGrid>(&treeWindow);
                return context;
            },
            [](GridContext& context) {
                ui::TreeGridNode* parent = context.grid->GetRootNode();
                for (size_t i = 0; i < kTreeBenchmarkNodes; ++i) {
                    parent = context.grid->AddNode(parent);
                }
            });
        EmitMetric(metrics, "treegrid_add_deep_1000", "us", gridAddDeep, false);

        Sample gridAddWide = MeasureCycle(
            12, 2,
            [&treeWindow]() {
                GridContext context;
                context.grid = std::make_unique<ui::TreeGrid>(&treeWindow);
                return context;
            },
            [](GridContext& context) {
                for (size_t i = 0; i < kTreeBenchmarkNodes; ++i) {
                    context.grid->AddNode(nullptr);
                }
            });
        EmitMetric(metrics, "treegrid_add_wide_1000", "us", gridAddWide, false);

        Sample gridRemoveWide = MeasureCycle(
            12, 2,
            [&treeWindow]() {
                GridContext context;
                context.grid = std::make_unique<ui::TreeGrid>(&treeWindow);
                for (size_t i = 0; i < kTreeBenchmarkNodes; ++i) {
                    context.grid->AddNode(nullptr);
                }
                return context;
            },
            [](GridContext& context) {
                context.grid->RemoveAllNodes();
            });
        EmitMetric(metrics, "treegrid_remove_wide_1000", "us", gridRemoveWide, false);

        Sample gridRemoveSubtreeDeep = MeasureCycle(
            12, 2,
            [&treeWindow]() {
                GridContext context;
                context.grid = std::make_unique<ui::TreeGrid>(&treeWindow);
                ui::TreeGridNode* parent = context.grid->GetRootNode();
                for (size_t i = 0; i < kTreeBenchmarkNodes; ++i) {
                    ui::TreeGridNode* node = context.grid->AddNode(parent);
                    if (i == 0) {
                        context.first = node;
                    }
                    parent = node;
                }
                return context;
            },
            [](GridContext& context) {
                context.grid->RemoveNode(context.first);
            });
        EmitMetric(metrics, "treegrid_remove_subtree_deep_1000", "us", gridRemoveSubtreeDeep, false);

        Sample gridReparent = MeasureCycle(
            12, 2,
            [&treeWindow]() {
                GridContext context;
                context.grid = std::make_unique<ui::TreeGrid>(&treeWindow);
                context.moved = context.grid->AddNode(nullptr);
                ui::TreeGridNode* chainParent = context.moved;
                for (size_t i = 1; i < (kTreeBenchmarkNodes / 2); ++i) {
                    chainParent = context.grid->AddNode(chainParent);
                }
                context.target = context.grid->AddNode(nullptr);
                for (size_t i = 1; i < (kTreeBenchmarkNodes / 2); ++i) {
                    context.grid->AddNode(context.target);
                }
                return context;
            },
            [](GridContext& context) {
                (void)context.target->AddChildNode(context.moved);
            });
        EmitMetric(metrics, "treegrid_reparent_subtree_1000", "us", gridReparent, false);

        auto prepareInitializedGrid = [&treeWindow, &column](size_t nodeCount) {
            GridContext context;
            context.grid = std::make_unique<ui::TreeGrid>(&treeWindow);
            context.grid->AddColumn(column);
            for (size_t i = 0; i < nodeCount; ++i) {
                ui::TreeGridNode* node = context.grid->AddNode(nullptr);
                context.victim = node;
            }
            return context;
        };

        Sample gridInit = MeasureCycle(
            15, 2,
            [&prepareInitializedGrid]() {
                return prepareInitializedGrid(kTreeGridInitializedNodes);
            },
            [](GridContext& context) {
                context.grid->Init();
            });
        EmitMetric(metrics, "treegrid_init_100", "us", gridInit, false);

        Sample gridAddInitialized = MeasureCycle(
            12, 2,
            [&prepareInitializedGrid]() {
                GridContext context = prepareInitializedGrid(kTreeGridInitializedNodes);
                context.grid->Init();
                return context;
            },
            [](GridContext& context) {
                context.grid->AddNode(nullptr);
            });
        EmitMetric(metrics, "treegrid_add_initialized_100", "us", gridAddInitialized, false);

        Sample gridRemoveInitialized = MeasureCycle(
            12, 2,
            [&prepareInitializedGrid]() {
                GridContext context = prepareInitializedGrid(kTreeGridInitializedNodes);
                context.grid->Init();
                return context;
            },
            [](GridContext& context) {
                context.grid->RemoveNode(context.victim);
            });
        EmitMetric(metrics, "treegrid_remove_initialized_100", "us", gridRemoveInitialized, false);

        {
            std::vector<std::unique_ptr<ui::TreeView>> liveTrees;
            std::vector<std::unique_ptr<ui::TreeGrid>> liveGrids;

            Sample deepTreeMemory;
            if (!(MeasureResidentTreeMemory<ui::TreeView>(
                      kTreeMemoryWarmup, kTreeMemorySamples,
                      []() {
                          auto tree = std::make_unique<ui::TreeView>(nullptr);
                          ui::TreeNode* parent = tree->GetRootNode();
                          for (size_t i = 0; i < kTreeBenchmarkNodes; ++i) {
                              auto* node = new ui::TreeNode(nullptr);
                              if (!parent->AddChildNode(node)) {
                                  delete node;
                                  break;
                              }
                              parent = node;
                          }
                          return tree;
                      },
                      liveTrees, deepTreeMemory) &&
                  EmitMemoryMetric(metrics, "treeview_memory_deep_1000_bytes", deepTreeMemory))) {
                std::cerr << "warning: treeview_memory_deep_1000_bytes omitted; resident memory unavailable or unobservable\n";
            }

            Sample wideTreeMemory;
            if (!(MeasureResidentTreeMemory<ui::TreeView>(
                      kTreeMemoryWarmup, kTreeMemorySamples,
                      []() {
                          auto tree = std::make_unique<ui::TreeView>(nullptr);
                          ui::TreeNode* root = tree->GetRootNode();
                          for (size_t i = 0; i < kTreeBenchmarkNodes; ++i) {
                              auto* node = new ui::TreeNode(nullptr);
                              if (!root->AddChildNode(node)) {
                                  delete node;
                                  break;
                              }
                          }
                          return tree;
                      },
                      liveTrees, wideTreeMemory) &&
                  EmitMemoryMetric(metrics, "treeview_memory_wide_1000_bytes", wideTreeMemory))) {
                std::cerr << "warning: treeview_memory_wide_1000_bytes omitted; resident memory unavailable or unobservable\n";
            }

            Sample deepGridMemory;
            if (!(MeasureResidentTreeMemory<ui::TreeGrid>(
                      kTreeMemoryWarmup, kTreeMemorySamples,
                      [&treeWindow]() {
                          auto grid = std::make_unique<ui::TreeGrid>(&treeWindow);
                          ui::TreeGridNode* parent = grid->GetRootNode();
                          for (size_t i = 0; i < kTreeBenchmarkNodes; ++i) {
                              parent = grid->AddNode(parent);
                          }
                          return grid;
                      },
                      liveGrids, deepGridMemory) &&
                  EmitMemoryMetric(metrics, "treegrid_memory_deep_1000_bytes", deepGridMemory))) {
                std::cerr << "warning: treegrid_memory_deep_1000_bytes omitted; resident memory unavailable or unobservable\n";
            }

            Sample wideGridMemory;
            if (!(MeasureResidentTreeMemory<ui::TreeGrid>(
                      kTreeMemoryWarmup, kTreeMemorySamples,
                      [&treeWindow]() {
                          auto grid = std::make_unique<ui::TreeGrid>(&treeWindow);
                          for (size_t i = 0; i < kTreeBenchmarkNodes; ++i) {
                              grid->AddNode(nullptr);
                          }
                          return grid;
                      },
                      liveGrids, wideGridMemory) &&
                  EmitMemoryMetric(metrics, "treegrid_memory_wide_1000_bytes", wideGridMemory))) {
                std::cerr << "warning: treegrid_memory_wide_1000_bytes omitted; resident memory unavailable or unobservable\n";
            }

            Sample initializedGridMemory;
            if (!(MeasureResidentTreeMemory<ui::TreeGrid>(
                      kTreeMemoryWarmup, kTreeMemorySamples,
                      [&treeWindow, &column]() {
                          auto grid = std::make_unique<ui::TreeGrid>(&treeWindow);
                          grid->AddColumn(column);
                          for (size_t i = 0; i < kTreeGridInitializedNodes; ++i) {
                              grid->AddNode(nullptr);
                          }
                          grid->Init();
                          return grid;
                      },
                      liveGrids, initializedGridMemory) &&
                  EmitMemoryMetric(metrics, "treegrid_memory_initialized_100_bytes", initializedGridMemory))) {
                std::cerr << "warning: treegrid_memory_initialized_100_bytes omitted; resident memory unavailable or unobservable\n";
            }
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
