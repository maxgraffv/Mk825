#pragma once

#include <string>
#include <vector>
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

            bool _b_cuda_available() const 
            {
                //mk825::ABackend::isAvailable();
                return true;
            }

            bool _b_metal_available() const
            {
                //mk825::BMetal::isAvailable();
                return true;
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
            }


    };

} // -- namespace mk825