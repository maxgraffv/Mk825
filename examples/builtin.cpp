#include "mk825.h"

#include <chrono>
#include <iostream>
#include <thread>

namespace mk = mk825;

int main()
{
    BuiltInCamera cam = BuiltInCamera();
    cam.stream();


    std::this_thread::sleep_for(std::chrono::milliseconds(300));

    mk::Frame frame = cam.getFrame();
    std::cout << frame.width() << "x" << frame.height()
              << ", first pixel BGR: " << int(frame.get(0)) << " "
              << int(frame.get(1)) << " " << int(frame.get(2)) << "\n";

    cam.stop();


    return 0;
}

