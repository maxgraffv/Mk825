#pragma once

#include <iostream>
#include <string>
#include <vector>
#include <stdexcept>
#include <filesystem>
#include <algorithm>
#include <cctype>
#include "Abstract/Frame.h"
#include "stb_image.h"

template <typename T>
bool isIn(std::vector<T> list, T e)
{
    bool isin = false;
    if ( std::ranges::find(list, e) != list.end() )
        isin = true;

    return isin;
}

namespace mk825
{
    // Shared by ImageFolder and ImageLoader
    inline bool isImage(const std::filesystem::path& p)
    {
        bool isImage = false;
        std::string ext = p.extension().string();
        std::transform(ext.begin(), ext.end(), ext.begin(), [](unsigned char c) {return std::tolower(c);});

        std::vector<std::string> image_exts = {".jpg", ".jpeg", ".png"};
        isImage = isIn<std::string>(image_exts, ext);

        return isImage;
    }

    inline bool isHidden(const std::filesystem::path& p)
    {
        bool isHidden = false;
        std::string name = p.filename().string();

        if ( name.starts_with('.') )
            isHidden = true;

        return isHidden;
    }

    class ImageFolder
    {
        private:
            std::vector<std::string>  _classes;

            struct element{
                std::string path;
                int label;
            };

            std::vector<element> elements;

        public:

            explicit ImageFolder(const std::string& root);

            size_t size() const;
            const std::string& path(size_t i) const;
            int label(size_t i) const;

            const std::vector<std::string>& classes() const
            {
                return _classes;               
            }
    };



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
    virtual T loadOne(const std::string& path, bool lazy_load) = 0;
    virtual Dataset fetchAll(const std::filesystem::path& path, bool lazy_load) = 0;


};



class ImageLoader : public ADataLoader<Frame>
{
private:



public:
    Frame loadOne(const std::string& path, bool lazy_load=true) override
    {
        int w, h, c = 3, file_channels;
        uint8_t* img = stbi_load(path.c_str(), &w, &h, &file_channels, c);
        if (!img)
            throw std::runtime_error("ImageLoader - loadOne(): " + path + ": " + stbi_failure_reason());

        mk825::Frame frame(w, h, c);
        std::memcpy(frame.data(), img, static_cast<size_t>(w) * h * c);
        stbi_image_free(img);

        return frame;
    }

    Dataset fetchAll(const std::filesystem::path& path, bool lazy_load=true ) override
    {
        std::vector<std::string> images = std::vector<std::string>();

        for(const std::filesystem::directory_entry& entry : std::filesystem::directory_iterator(path))
        {
            if (!entry.is_regular_file()) {continue;}
            if (isHidden(entry)) {continue;}
            if (!isImage(entry)) {continue;}

            images.push_back(entry.path().string());
        }

        std::ranges::sort(images);

        Dataset ds;
        std::cout << "Loaded " << images.size() << std::endl;
        return ds;
    }



};



} // -- namespace mk825