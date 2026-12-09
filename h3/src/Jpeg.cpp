#include "h3/Jpeg.hpp"

#include <csetjmp>
#include <cstdio>
#include <cstdlib>
#include <stdexcept>

#include <jpeglib.h>

namespace h3 {
namespace {

struct JpegErrorManager {
    jpeg_error_mgr pub;
    std::jmp_buf jump;
};

void jpegErrorExit(j_common_ptr cinfo) {
    auto* err = reinterpret_cast<JpegErrorManager*>(cinfo->err);
    std::longjmp(err->jump, 1);
}

}  // namespace

RGBImage readJpeg(const std::string& path) {
    std::FILE* file = std::fopen(path.c_str(), "rb");
    if (!file)
        throw std::runtime_error("Cannot open JPEG: " + path);

    jpeg_decompress_struct cinfo{};
    JpegErrorManager jerr{};
    cinfo.err = jpeg_std_error(&jerr.pub);
    jerr.pub.error_exit = jpegErrorExit;

    if (setjmp(jerr.jump)) {
        jpeg_destroy_decompress(&cinfo);
        std::fclose(file);
        throw std::runtime_error("Invalid JPEG: " + path);
    }

    jpeg_create_decompress(&cinfo);
    jpeg_stdio_src(&cinfo, file);
    jpeg_read_header(&cinfo, TRUE);
    cinfo.out_color_space = JCS_RGB;
    jpeg_start_decompress(&cinfo);

    if (cinfo.output_width <= 0 || cinfo.output_height <= 0 || cinfo.output_components != 3) {
        jpeg_destroy_decompress(&cinfo);
        std::fclose(file);
        throw std::runtime_error("Unsupported JPEG layout: " + path);
    }

    RGBImage image(static_cast<int>(cinfo.output_width), static_cast<int>(cinfo.output_height));
    const std::size_t rowBytes = static_cast<std::size_t>(image.width) * 3;
    while (cinfo.output_scanline < cinfo.output_height) {
        const int y = static_cast<int>(cinfo.output_scanline);
        std::uint8_t* row = image.pixel(0, y);
        JSAMPROW rows[1] = {row};
        jpeg_read_scanlines(&cinfo, rows, 1);
        (void)rowBytes;
    }

    jpeg_finish_decompress(&cinfo);
    jpeg_destroy_decompress(&cinfo);
    std::fclose(file);
    return image;
}

GrayImage toGrayscale(const RGBImage& image) {
    GrayImage gray(image.width, image.height);
    for (int y = 0; y < image.height; ++y) {
        for (int x = 0; x < image.width; ++x) {
            const std::uint8_t* p = image.pixel(x, y);
            gray.at(x, y) = 0.299f * p[0] + 0.587f * p[1] + 0.114f * p[2];
        }
    }
    return gray;
}

}  // namespace h3
