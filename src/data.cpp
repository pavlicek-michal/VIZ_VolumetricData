#define STB_IMAGE_IMPLEMENTATION
#include "data.hpp"

std::unique_ptr<VolumeData> loadCTData()
{
    // saves the data in a 3d array in RAM, to be uploaded to the GPU later
    auto volumeData = std::make_unique<VolumeData>();

    int width, height, channels; // set by stbi_load
    bool firstRun = true;        // for printing out stats
    for (int sliceNum = 1; sliceNum < NUM_SLICES; sliceNum++)
    {
        std::string currentFile = std::format("data/cthead-16bit{:03}.png", sliceNum);

        unsigned short *fileData = stbi_load_16(currentFile.c_str(), &width, &height, &channels, 0);

        if (firstRun)
        {
            print(LogStatus::INFO, LogSystem::IO, "Slice info", std::format("width: {}, height: {}, channels: {}", width, height, channels));
            firstRun = false;
        }
        else if (width != SLICE_IMAGE_WIDTH || height != SLICE_IMAGE_HEIGHT || channels != 1)
        {
            // check that the dimensions and channels are consistent across all slices
            print(LogStatus::ERROR, LogSystem::IO, "Inconsistent slice dimensions or channels", std::format("path: {}, width: {}, height: {}, channels: {}", currentFile, width, height, channels));
            stbi_image_free(fileData);
            continue;
        }

        if (!fileData)
        {
            print(LogStatus::ERROR, LogSystem::IO, "Failed to load file", std::format("path: {}, slice: {}", currentFile, sliceNum));
            stbi_image_free(fileData);
        }

        // save the data
        for (int y = 0; y < height; y++)
        {
            for (int x = 0; x < width; x++)
            {
                int index = y * width + x;
                volumeData->buffer[sliceNum * SLICE_IMAGE_WIDTH * SLICE_IMAGE_HEIGHT + index] = fileData[index];
            }
        }

        stbi_image_free(fileData);
    }

    return volumeData;
}