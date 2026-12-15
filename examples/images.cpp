#include "mk825.h"

#include <thread>
#include <chrono>

namespace mk = mk825;

int main()
{
    mk::ImageLoader loader;
    std::string basepath = std::getenv("HOME");
    basepath += "/Desktop/Mk825";

    std::string testimg = basepath;
    testimg += "/assets/cnn/test/testamr.jpg";

    mk::Frame img = loader.loadOne(testimg);
    //mk::Dataset train_ds = loader.fetchAll(path + "/train");
    std::string testpath = basepath;
    testpath += "/assets/cnn/test";
    mk::Dataset test_ds = loader.fetchAll(testpath);

    mk::Window w;
    w.show(img);

    std::this_thread::sleep_for(std::chrono::seconds(5));

    return 0;
}