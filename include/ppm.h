/**
 * This load a ppm file and transform it into a image in this library
 */
#pragma once

#include <fstream>
#include <stdexcept>
#include <string>
#include <vector>
#include "image.h"
#include "type.h"

class PPM {
    private:
        /**
         * Read the next integer of the stream, skipping spaces and
         * comments (a comment starts with '#' and ends at the end of the line)
         */
        static int readInt(std::istream& in)
        {
            in >> std::ws;
            while (in.peek() == '#') {
                std::string comment;
                std::getline(in, comment);
                in >> std::ws;
            }
            int value;
            if (!(in >> value))
                throw std::runtime_error("PPM: invalid or missing number");
            return value;
        }

    public:
        static RGBImage load(const std::string& filename)
        {
            std::ifstream file (filename, std::ios::binary);
            if (!file)
                throw std::runtime_error("PPM: cannot open " + filename);

            // Header : magic number, width, height, max value
            std::string magic;
            file >> magic;
            if (magic != "P3" && magic != "P6")
                throw std::runtime_error("PPM: unsupported format " + magic);

            int width    = readInt(file);
            int height   = readInt(file);
            int maxValue = readInt(file);
            if (width <= 0 || height <= 0 || maxValue <= 0 || maxValue > 255)
                throw std::runtime_error("PPM: invalid header");

            RGBImage image(width, height);

            if (magic == "P3") {
                // Text version : every value is written as a decimal number
                for (int y = 0; y < height; y++) {
                    for (int x = 0; x < width; x++) {
                        Pixel& p = image.at(x, y);
                        p.r = static_cast<uint8_t>(readInt(file));
                        p.g = static_cast<uint8_t>(readInt(file));
                        p.b = static_cast<uint8_t>(readInt(file));
                    }
                }
            } else {
                // Binary version : exactly one whitespace, then 3 raw bytes per pixel
                file.get();
                for (int y = 0; y < height; y++) {
                    for (int x = 0; x < width; x++) {
                        unsigned char rgb[3];
                        file.read(reinterpret_cast<char*>(rgb), 3);
                        if (!file)
                            throw std::runtime_error("PPM: file is too short");
                        Pixel& p = image.at(x, y);
                        p.r = rgb[0];
                        p.g = rgb[1];
                        p.b = rgb[2];
                    }
                }
            }
            return image;
        }

        static void save(const RGBImage& image, const std::string& filename)
        {
            std::ofstream file (filename, std::ios::binary);
            if (!file)
                throw std::runtime_error("PPM: cannot open " + filename);

            // Header : magic number, width, height, max value
            file << "P6\n" << image.getWidth() << " " << image.getHeight() << "\n255\n";

            // Data : 3 raw bytes per pixel, row by row
            for (int y = 0; y < image.getHeight(); y++) {
                for (int x = 0; x < image.getWidth(); x++) {
                    const Pixel& p = image.at(x, y);
                    unsigned char rgb[3] = { p.r, p.g, p.b };
                    file.write(reinterpret_cast<const char*>(rgb), 3);
                }
            }

            if (!file)
                throw std::runtime_error("PPM: error while writing " + filename);
        }

        static GrayImage grayscale(const RGBImage& image)
        {
            //Y=0.299R+0.587G+0.114B
            GrayImage gray(image.getWidth(), image.getHeight());
            for(int y = 0; y < image.getHeight(); y++){
                for(int x = 0; x < image.getWidth(); x++){
                    const Pixel& p = image.at(x, y);
                    gray.at(x, y).value = static_cast<uint8_t>(p.r*0.299 + p.g*0.587 + p.b*0.114 + 0.5);
                }
            }
            return gray;
        }
};
