#pragma once

#include <string>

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





};


}