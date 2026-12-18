#pragma once

#include<string>
#include "Backend/Metal/BMetal.h"

namespace mk825
{
    class Device
    {
        private:
            std::string _str_backend = "cpu"; // other option is cuda, metal

            bool _b_cuda_available() const 
            {
                
            }

            bool _b_metal_available() const
            {

            }

        public:
            Device()
            {
                if ( _b_cuda_available() )
                {
                    _str_backend = "cuda";
                } 
                else if ( _b_metal_available() ) 
                {
                    _str_backend = "metal";
                }
            }



    };

} // -- namespace mk825