#pragma once

#include <cstdint>
#include <memory>
#include <cstring>

namespace mk825
{

class Frame
{
    private:
        const int _frame_width, _frame_height, _frame_channels;
        std::shared_ptr<uint8_t[]> _data = nullptr;
        int _data_length = 0;

    public:
        Frame(int w, int h, int c) 
        : _frame_width(w), _frame_height(h), _frame_channels(c)
        {
            this->_data_length = _frame_width * _frame_height * _frame_channels;
            this->_data = std::shared_ptr<uint8_t[]>(new uint8_t[_data_length]());
        }

        uint8_t get(int i) {return _data[i];}

        uint8_t* data() { return _data.get(); }
        const uint8_t* data() const { return _data.get(); }

        int width() const {return _frame_width;}
        int height() const {return _frame_height;}
        int channels() const {return _frame_channels;}
        int size() const {return _data_length;}
        
        // Deep Copy
        Frame clone() const
        {
            Frame copy(_frame_width, _frame_height, _frame_channels);
            std::memcpy(copy.data(), data(), _data_length);
            return copy;
        }

        void resize(int new_w, int new_h)
        {
            /*
                Via BOX FILTER
            */
        }
};

}