/**
 * This load a ppm file and transform it into a image in this library
 */
#pragma once

#include "include.h"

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
        static Image load(const std::string& filename)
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

            Image image(width, height);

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

        static std::vector<GrayPixel> grayscale(const Image& image)
        {
            /**
             * Y=0.299R+0.587G+0.114B
             * 
             * This paper explain us why using different weight for the color not just the average 
             * https://cal-cs180.github.io/fa26/discussions/cs180_disc2_solutions.pdf
             */
            std::vector<GrayPixel> grayPixels;
            for(int y = 0; y < image.getHeight(); y++){
                for(int x = 0; x < image.getWidth(); x++){
                    const Pixel& p = image.at(x, y);
                    GrayPixel gray;
                    gray.value = static_cast<uint8_t>(p.r*0.299 + p.g*0.587 + p.b*0.114 + 0.5);
                    grayPixels.push_back(gray);
                }
            }
            return grayPixels;
        }
};