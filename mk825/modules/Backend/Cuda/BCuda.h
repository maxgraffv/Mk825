#pragma once

#include "Backend/ABackend.h"
#include <iostream>



int _ker();
int _cuda_devcount();

namespace mk825{
class BCuda : public mk825::ABackend
{

    private:



    public:
        BCuda() : ABackend("Cuda")
        {

        }
    
        void ker()
        {
            std::cout << "Kernel: " << _ker() << std::endl;;
        }


        


};
} // -- namespace mk825
