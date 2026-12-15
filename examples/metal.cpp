#include "mk825.h"

#include <chrono>
#include <iostream>
#include <thread>

namespace mk = mk825;

int main()
{
    mk::ImageLoader loader;
    std::string basepath = std::getenv("HOME");
    basepath += "/Desktop/Mk825";

    std::string testimg = basepath;
    testimg += "/assets/cnn/test/testamr.jpg";

    mk::Frame img = loader.loadOne(testimg);

    mk::Window w;
    w.show(img);

    std::this_thread::sleep_for(std::chrono::seconds(3));

    mk::BMetal bm;
    bm.up_exp(img, 2);

    w.show(img);

    std::this_thread::sleep_for(std::chrono::seconds(5));

    return 0;
}

