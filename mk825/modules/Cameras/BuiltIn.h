#pragma once

// AVFoundation camera, available only on Apple platforms
#if defined(__APPLE__)

#include "Abstract/ACamera.h"

class BuiltInCamera : public ACamera
{
    private:    
        struct Impl;
        std::unique_ptr<Impl> _impl;

    public:

        BuiltInCamera();
        ~BuiltInCamera() override;

        void stream() override;

        void stop() override;
};

#endif // __APPLE__
