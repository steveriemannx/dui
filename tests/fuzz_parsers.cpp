// libFuzzer entries for dui's untrusted-input parsers.
//
// Build with -DDUI_BUILD_FUZZERS=ON on a Clang toolchain and feed a corpus
// directory to the resulting dui_fuzz_parsers executable. The target selects a
// parser from the first byte and passes the remaining bytes as untrusted input.

#include "dui/Core/MemoryResourceManager.h"
#include "dui/Core/WindowBuilder.h"
#include "dui/Image/ImageDecoderFactory.h"
#include "dui/Image/ImageDecoder_Common.h"
#include "dui/Image/ImageDecoder_GIF.h"
#include "dui/Image/ImageDecoder_ICO.h"
#include "dui/Image/ImageDecoder_PNG.h"
#include "dui/Image/ImageDecoder_SVG.h"
#include "dui/Image/ImageDecoder_WEBP.h"
#include "dui/Utils/FilePath.h"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace {

void FuzzXml(const uint8_t* data, size_t size)
{
    ui::WindowBuilder builder;
    (void)builder.ParseXmlData(std::string(reinterpret_cast<const char*>(data), size));
}

void FuzzArchive(const uint8_t* data, size_t size)
{
    ui::MemoryResourceManager manager;
    if (manager.Open(data, size)) {
        std::vector<std::string> fileList;
        (void)manager.GetFileList(ui::FilePath(""), fileList);
        for (const std::string& file : fileList) {
            std::vector<unsigned char> content;
            (void)manager.GetData(ui::FilePath(file), content);
        }
        manager.Close();
    }
}

void FuzzImage(const uint8_t* data, size_t size)
{
    static ui::ImageDecoderFactory factory = []() {
        ui::ImageDecoderFactory result;
        result.AddImageDecoder(std::make_shared<ui::ImageDecoder_SVG>());
        result.AddImageDecoder(std::make_shared<ui::ImageDecoder_PNG>());
        result.AddImageDecoder(std::make_shared<ui::ImageDecoder_GIF>());
        result.AddImageDecoder(std::make_shared<ui::ImageDecoder_WEBP>());
        result.AddImageDecoder(std::make_shared<ui::ImageDecoder_ICO>());
        result.AddImageDecoder(std::make_shared<ui::ImageDecoder_Common>());
        return result;
    }();
    ui::ImageDecodeParam param;
    param.m_bAssertEnabled = false;
    param.m_pFileData = std::make_shared<std::vector<uint8_t>>(data, data + size);
    param.m_nIconSize = 64;
    param.m_loadLimits.m_nMaxWidth = 4096;
    param.m_loadLimits.m_nMaxHeight = 4096;
    param.m_loadLimits.m_nMaxPixels = 8ull << 20;
    param.m_loadLimits.m_nMaxTotalPixels = 16ull << 20;
    param.m_loadLimits.m_nMaxFrames = 64;
    param.m_loadLimits.m_nMaxFileSize = 1ull << 20;
    (void)factory.LoadImageData(param);
}

} // namespace

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    if (data == nullptr || size < 2) {
        return 0;
    }
    const uint8_t* payload = data + 1;
    const size_t payloadSize = size - 1;
    switch (data[0] % 3) {
    case 0:
        FuzzXml(payload, payloadSize);
        break;
    case 1:
        FuzzArchive(payload, payloadSize);
        break;
    case 2:
        FuzzImage(payload, payloadSize);
        break;
    default:
        break;
    }
    return 0;
}
