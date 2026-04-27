#ifndef __DATA_HPP__
#define __DATA_HPP__

#include "common.hpp"

#include <iostream>
#include <string>
#include <format>
#include <memory>

// for loading the ct head scans
#include "stb_image.h"

class VolumeData
{
public:
    short buffer[NUM_SLICES * SLICE_IMAGE_HEIGHT * SLICE_IMAGE_WIDTH];
};

/**
 * Loads ct scan data into RAM
 */
std::unique_ptr<VolumeData> loadCTData();

#endif