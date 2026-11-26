#pragma once

#include <string>
#include <vector>
#include <stdexcept>
#include "Abstract/Frame.h"
#include "stb_image.h"

namespace mk825
{

class Dataset : public std::vector<Frame>
{

};

/**
 *  ADataLoader
 *  Base class for Data Loaders
 **/
template <typename T>
class ADataLoader
{
private:



public:
    virtual T loadOne(std::string& path) = 0;
    virtual Dataset loadAll(std::string& path) = 0;


};



class ImageLoader : public ADataLoader<Frame>
{
private:
    std::vector<std::string> listJpegs(std::string path)
    {
        std::vector<std::string> list = std::vector<std::string>();
        return list;
    }


public:
    Frame loadOne(std::string& path) override
    {
        int w, h, c = 3, file_channels;
        uint8_t* img = stbi_load(path.c_str(), &w, &h, &file_channels, c);
        if (!img)
            throw std::runtime_error("ImageLoader - loadOne(): " + path + ": " + stbi_failure_reason());

        mk825::Frame frame(w, h, c);
        std::memcpy(frame.data(), img, w*h*c);
        stbi_image_free(img);


        return frame;
    }

    Dataset loadAll(std::string& path) override
    {
        std::string full_path = std::string();

        for(std::string img : listJpegs(path))
        {

        }

        Frame frame = this->loadOne(full_path);
        Dataset ds;
        ds.push_back(std::move(frame));

        return ds;
    }



};



} // -- namespace mk825