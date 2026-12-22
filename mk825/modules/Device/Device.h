#pragma once

#include <string>
#include <vector>
#include <stdexcept>
#include "Backend/Metal/BMetal.h"
#include "Backend/Cuda/BCuda.h"

namespace mk825
{
    

    class Device
    {
        private:

            enum class AllDevsEnum
            {
                CPU, CUDA, METAL
            };

            AllDevsEnum _currentDev = AllDevsEnum::CPU;
            std::vector<AllDevsEnum> _available_devs = {AllDevsEnum::CPU};

            // ABackend _backend;

            // Compiled in (CMake) and present on this machine (runtime)
            bool _b_cuda_available() const
            {
#if CUDA_AVAILABLE
                return BCuda::isAvailable();
#else
                return false;
#endif
            }

            bool _b_metal_available() const
            {
#if METAL_AVAILABLE
                return BMetal::isAvailable();
#else
                return false;
#endif
            }

        public:
            Device()
            {
                if ( _b_cuda_available() )
                {
                    _available_devs.push_back(AllDevsEnum::CUDA);
                } 
                if ( _b_metal_available() ) 
                {
                    _available_devs.push_back(AllDevsEnum::METAL);
                }
            }

            std::vector<AllDevsEnum> devlist() {return _available_devs;}

            std::string toString(AllDevsEnum d)
            {
                switch(d)
                {
                    case AllDevsEnum::CPU: return "cpu";
                    case AllDevsEnum::CUDA: return "cuda";
                    case AllDevsEnum::METAL: return "metal";
                }
                throw std::invalid_argument("Device.h toString: unsupported conversion");
            }

            void list_devices()
            {
                for(auto e : this->devlist() )
                    std::cout << toString(e) << std::endl;
            }


    };

} // -- namespace mk825