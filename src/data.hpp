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
 * Loads ct scan data into RAM.
 * The data is stored in a 1D array, which is uploaded to the GPU later as a 3D texture.
 * @return A unique pointer to the loaded volume data.
 */
std::unique_ptr<VolumeData> loadCTData();

#endif