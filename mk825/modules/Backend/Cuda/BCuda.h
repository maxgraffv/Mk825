#pragma once

// CUDA backend, compiled in only when CMake found the CUDA toolkit
#if CUDA_AVAILABLE

#include "Backend/ABackend.h"
#include <iostream>
#include <stdexcept>



int _ker();

namespace mk825{

// Runtime check: NVIDIA GPU with a working driver (defined in BCuda.cu)
bool cudaIsAvailable();

class BCuda : public mk825::ABackend
{

    private:



    public:
        static bool isAvailable()
        {
            return cudaIsAvailable();
        }

        BCuda() : ABackend("Cuda")
        {
            if ( !isAvailable() )
                throw std::runtime_error("BCuda: no NVIDIA GPU or driver available");
        }
    
        void ker()
        {
            std::cout << "Kernel: " << _ker() << std::endl;;
        }


        


};
} // -- namespace mk825

#endif // CUDA_AVAILABLE
