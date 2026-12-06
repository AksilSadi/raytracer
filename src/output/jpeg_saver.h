#pragma once

#include "output/image_saver.h"

class JpegSaver : public ImageSaver {
public:
    void save(const Image& image, const std::string& path) const override;
};
