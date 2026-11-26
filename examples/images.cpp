#include "mk825.h"

#include <thread>
#include <chrono>

namespace mk = mk825;

int main()
{
    mk::ImageLoader loader;
    std::string path = std::getenv("HOME");
    path += "/Desktop/Mk825/assets/cnn";
    path += "/test/testamr.jpg";

    mk::Frame img = loader.loadOne(path);
    //mk::Dataset train_ds = loader.loadAll(path + "/train");
    //mk::Dataset test_ds = loader.loadAll(path + "/test");

    mk::Window w;
    w.show(img);

    std::this_thread::sleep_for(std::chrono::seconds(5));

    return 0;
}

