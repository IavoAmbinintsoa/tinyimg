#include "h3/NyuReader.hpp"

#include <hdf5.h>

#include <stdexcept>
#include <string>

namespace h3 {
namespace {

hid_t asId(long long id) { return static_cast<hid_t>(id); }

hid_t openDataset(hid_t file, const char* name) {
    hid_t dataset = H5Dopen2(file, name, H5P_DEFAULT);
    if (dataset < 0)
        throw std::runtime_error(std::string("HDF5 dataset not found: ") + name);
    return dataset;
}

void readSlab(hid_t dataset, const hsize_t* start, const hsize_t* count,
              int rank, hid_t nativeType, void* buffer) {
    hid_t space = H5Dget_space(dataset);
    if (space < 0)
        throw std::runtime_error("HDF5: cannot get dataspace");
    if (H5Sselect_hyperslab(space, H5S_SELECT_SET, start, nullptr, count, nullptr) < 0) {
        H5Sclose(space);
        throw std::runtime_error("HDF5: cannot select hyperslab");
    }
    hid_t memory = H5Screate_simple(rank, count, nullptr);
    if (memory < 0) {
        H5Sclose(space);
        throw std::runtime_error("HDF5: cannot create memory dataspace");
    }
    const herr_t status = H5Dread(dataset, nativeType, memory, space, H5P_DEFAULT, buffer);
    H5Sclose(memory);
    H5Sclose(space);
    if (status < 0)
        throw std::runtime_error("HDF5: read failed");
}

}  // namespace

NyuReader::NyuReader(const std::string& path) {
    file_ = H5Fopen(path.c_str(), H5F_ACC_RDONLY, H5P_DEFAULT);
    if (file_ < 0)
        throw std::runtime_error("Cannot open NYU MAT/HDF5 file: " + path);

    images_ = openDataset(asId(file_), "images");
    depths_ = openDataset(asId(file_), "depths");
    labels_ = openDataset(asId(file_), "labels");

    hid_t space = H5Dget_space(asId(images_));
    hsize_t dims[4] = {0, 0, 0, 0};
    if (H5Sget_simple_extent_dims(space, dims, nullptr) != 4) {
        H5Sclose(space);
        throw std::runtime_error("NYU images must be a 4-D dataset");
    }
    H5Sclose(space);
    count_ = dims[0];
    width_ = dims[2];
    height_ = dims[3];
    if (count_ == 0 || width_ == 0 || height_ == 0)
        throw std::runtime_error("NYU images dataset is empty");
}

NyuReader::~NyuReader() {
    if (images_ >= 0) H5Dclose(asId(images_));
    if (depths_ >= 0) H5Dclose(asId(depths_));
    if (labels_ >= 0) H5Dclose(asId(labels_));
    if (file_ >= 0) H5Fclose(asId(file_));
}

RGBImage NyuReader::readImage(int index) const {
    if (index < 0 || index >= count())
        throw std::out_of_range("NYU image index");
    const std::size_t w = width_;
    const std::size_t h = height_;
    std::vector<std::uint8_t> buffer(3 * w * h);
    const hsize_t start[4] = {static_cast<hsize_t>(index), 0, 0, 0};
    const hsize_t count[4] = {1, 3, static_cast<hsize_t>(w), static_cast<hsize_t>(h)};
    readSlab(asId(images_), start, count, 4, H5T_NATIVE_UCHAR, buffer.data());

    RGBImage image(static_cast<int>(w), static_cast<int>(h));
    for (std::size_t y = 0; y < h; ++y) {
        for (std::size_t x = 0; x < w; ++x) {
            std::uint8_t* dst = image.pixel(static_cast<int>(x), static_cast<int>(y));
            for (std::size_t c = 0; c < 3; ++c)
                dst[c] = buffer[c * w * h + x * h + y];
        }
    }
    return image;
}

std::vector<std::uint16_t> NyuReader::readLabels(int index) const {
    if (index < 0 || index >= count())
        throw std::out_of_range("NYU label index");
    const std::size_t w = width_;
    const std::size_t h = height_;
    std::vector<std::uint16_t> buffer(w * h, 0);
    const hsize_t start[3] = {static_cast<hsize_t>(index), 0, 0};
    const hsize_t count[3] = {1, static_cast<hsize_t>(w), static_cast<hsize_t>(h)};
    readSlab(asId(labels_), start, count, 3, H5T_NATIVE_USHORT, buffer.data());

    std::vector<std::uint16_t> labels(w * h, 0);
    for (std::size_t y = 0; y < h; ++y)
        for (std::size_t x = 0; x < w; ++x)
            labels[y * w + x] = buffer[x * h + y];
    return labels;
}

std::vector<float> NyuReader::readDepth(int index) const {
    if (index < 0 || index >= count())
        throw std::out_of_range("NYU depth index");
    const std::size_t w = width_;
    const std::size_t h = height_;
    std::vector<float> buffer(w * h, 0.0f);
    const hsize_t start[3] = {static_cast<hsize_t>(index), 0, 0};
    const hsize_t count[3] = {1, static_cast<hsize_t>(w), static_cast<hsize_t>(h)};
    readSlab(asId(depths_), start, count, 3, H5T_NATIVE_FLOAT, buffer.data());

    std::vector<float> depth(w * h, 0.0f);
    for (std::size_t y = 0; y < h; ++y)
        for (std::size_t x = 0; x < w; ++x)
            depth[y * w + x] = buffer[x * h + y];
    return depth;
}

}  // namespace h3
