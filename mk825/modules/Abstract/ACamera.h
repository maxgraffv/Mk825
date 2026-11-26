#pragma once

#include "Abstract/Frame.h"
#include <atomic>
#include <memory>
#include <mutex>

class ACamera
{
    private:   
        int _framerate = 0;
        const int _resolution_width, _resolution_height;
    
    protected:
        
        std::unique_ptr<mk825::Frame> _frame;
        std::mutex _frame_mutex;
        std::atomic<bool> _streaming = {false};


    public:
        ACamera( int w, int h, int c )
        : _resolution_width(w), _resolution_height(h), 
        _frame(std::make_unique<mk825::Frame>(w, h, c))
        {

        }

        bool isStreaming() const
        {
            return _streaming;
        }

        virtual ~ACamera() = default;
        
        virtual void stream() = 0;

        virtual void stop() = 0;

        mk825::Frame getFrame()
        {
            std::lock_guard<std::mutex> lock(_frame_mutex);
            return _frame->clone();
        }
};