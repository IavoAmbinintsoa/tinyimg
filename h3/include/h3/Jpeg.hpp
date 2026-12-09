#pragma once

#include <string>

#include "h3/Types.hpp"

namespace h3 {

RGBImage readJpeg(const std::string& path);
GrayImage toGrayscale(const RGBImage& image);

}  // namespace h3
