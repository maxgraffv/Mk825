#pragma once

#include <string>

#if defined(MK825_HAS_CUDA)
#define CUDA_AVAILABLE true
#else
#define CUDA_AVAILABLE false
#endif

namespace mk825
{

class ABackend
{
    private:
        std::string _name;



    public:
        ABackend(std::string n) : _name(n)
        {

        }

        std::string name() const
        {
            return _name;
        }

        static bool isCudaAvailable()
        {
            bool isAva = CUDA_AVAILABLE;
            return isAva;
        }



};


}