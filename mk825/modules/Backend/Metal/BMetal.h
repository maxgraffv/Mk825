#pragma once

// Metal backend, compiled in only on Apple platforms (METAL_AVAILABLE comes from CMake)
#if METAL_AVAILABLE
#define NS_PRIVATE_IMPLEMENTATION
#define MTL_PRIVATE_IMPLEMENTATION
#include <Foundation/Foundation.hpp>
#include <Metal/Metal.hpp>
//#include "mlx/mlx.h" <- metal ready framework, maybe use as benchmark; No support

#include "Backend/ABackend.h"
#include "Abstract/Frame.h"
#include "Tensor/Tensor.h"
#include <algorithm>
#include <exception>
#include <stdexcept>
#include <iostream>

static const char* kSource = R"(
#include <metal_stdlib>
using namespace metal;

kernel void add_arrays(device const float* a   [[buffer(0)]],
                       device const float* b   [[buffer(1)]],
                       device float*       out [[buffer(2)]],
                       uint id [[thread_position_in_grid]])
{
    out[id] = a[id] + b[id];
}

kernel void up_exposure(device const uchar* img [[buffer(0)]],
                        constant float& gain [[buffer(1)]],
                        device uchar* out [[buffer(2)]],
                        uint id [[thread_position_in_grid]]
)
{
    out[id] = uchar(min(float(img[id]) * gain, 255.0f));
}


kernel void kMatmul( device const float* a [[buffer(0)]],
                    device const float* b [[buffer(1)]],
                    device float* out [[buffer(2)]],
                    uint2 id [[thread_position_in_grid]]

)
{
    uint N = 2;
    uint col = id.x;
    uint row = id.y;
    float v = 0; 

        for (int k = 0; k < N; k++)
        {
            float l = a[row * N + k];
            float t = b[k * N + col];
            v += l * t;
        }
    out[ row * N + col ] = v;
}



/*k source end*/)";


namespace mk825
{

class BMetal : public mk825::ABackend
{
    private:
        NS::AutoreleasePool* pool = NS::AutoreleasePool::alloc()->init();
        MTL::Device* device = MTL::CreateSystemDefaultDevice();
        NS::Error* error = nullptr;
        MTL::Library* lib = nullptr;
        MTL::Function* fn = nullptr; 
        MTL::ComputePipelineState* pso = nullptr;


    public:
        // Runtime check: a Metal device exists (it may not, e.g. in a macOS VM or CI)
        static bool isAvailable()
        {
            MTL::Device* d = MTL::CreateSystemDefaultDevice();
            if ( !d )
                return false;
            d->release();
            return true;
        }

        BMetal() : ABackend("Metal")
        {
            if ( !device ) {
                // The destructor does not run when the constructor throws
                pool->release();
                throw std::runtime_error("BMetal: no Metal device available");
            }

            lib = device->newLibrary(
                NS::String::string(kSource, NS::UTF8StringEncoding), nullptr, &error
            );

            if (!lib) {
                std::cerr << error->localizedDescription()->utf8String() << "\n";
                return ;
            }

            
        }


        void foo()
        {
            MTL::Buffer* a;
            MTL::Buffer* b;
            MTL::Buffer* out;

            MTL::CommandQueue* queue;
            MTL::CommandBuffer* cmd;
            MTL::ComputeCommandEncoder* enc;

            const NS::UInteger n = 1 << 20;
            const NS::UInteger bytes = n * sizeof(float);

            fn = lib->newFunction(
                NS::String::string("add_arrays", NS::UTF8StringEncoding)
            );

            pso = device->newComputePipelineState(fn, &error);

            a = device->newBuffer(bytes, MTL::ResourceStorageModeShared);
            b = device->newBuffer(bytes, MTL::ResourceStorageModeShared);
            out = device->newBuffer(bytes, MTL::ResourceStorageModeShared);

            queue = device->newCommandQueue();
            cmd = queue->commandBuffer();
            enc = cmd->computeCommandEncoder();

            auto* pa = static_cast<float*>(a->contents());
            auto* pb = static_cast<float*>(b->contents());
            for (NS::UInteger i = 0; i < n; ++i) {
                pa[i] = float(i);
                pb[i] = 2.0f * float(i);
            }

            enc->setComputePipelineState(pso);
            enc->setBuffer(a, 0, 0);
            enc->setBuffer(b, 0, 1);
            enc->setBuffer(out, 0, 2);

            NS::UInteger tg = std::min<NS::UInteger>(pso->maxTotalThreadsPerThreadgroup(), n);
            enc->dispatchThreads(MTL::Size(n, 1, 1), MTL::Size(tg, 1, 1));
            enc->endEncoding();

            cmd->commit();
            cmd->waitUntilCompleted();

            auto* po = static_cast<float*>(out->contents());
            std::cout << "out[123] = " << po[123] << " (expected 369)\n";

            out->release(); b->release(); a->release();
            queue->release(); pso->release(); fn->release();
        }

        void up_exp(Frame& frame, float gain)
        {
            MTL::Buffer* img;
            MTL::Buffer* out;

            MTL::CommandQueue* queue;
            MTL::CommandBuffer* cmd;
            MTL::ComputeCommandEncoder* enc;

            const NS::UInteger bytes = frame.size() * sizeof(uint8_t);

            fn = lib->newFunction(
                NS::String::string("up_exposure", NS::UTF8StringEncoding)
            );

            pso = device->newComputePipelineState(fn, &error);

            img = device->newBuffer(bytes, MTL::ResourceStorageModeShared);
            out = device->newBuffer(bytes, MTL::ResourceStorageModeShared);

            queue = device->newCommandQueue();
            cmd = queue->commandBuffer();
            enc = cmd->computeCommandEncoder();

            std::memcpy(img->contents(), frame.data(), bytes);

            enc->setComputePipelineState(pso);
            enc->setBuffer(img, 0, 0);
            enc->setBuffer(out, 0, 2);
            enc->setBytes(&gain, sizeof(float), 1);

            const NS::UInteger n =frame.size();
            NS::UInteger tg = std::min<NS::UInteger>(pso->maxTotalThreadsPerThreadgroup(), n);
            enc->dispatchThreads(MTL::Size(n, 1, 1), MTL::Size(tg, 1, 1));
            enc->endEncoding();

            cmd->commit();
            cmd->waitUntilCompleted();

            std::memcpy(frame.data(), out->contents(), bytes);

            out->release(); img->release();
            queue->release(); pso->release(); fn->release();
        }

        template <typename T>
        bool b_is2d(Tensor<T> t)
        {
            bool is2d = false;
            if( t.shape().size() == 2)
                is2d = true;

            return is2d;
        }

        template <typename T>
        Tensor<T> matmul(Tensor<T> a, Tensor<T> b)
        {
            if ( !(b_is2d(a) && b_is2d(b)))
                throw std::runtime_error("Matmul error");

            Tensor<T> t = a;

            MTL::Buffer* A;
            MTL::Buffer* B;
            MTL::Buffer* out;

            MTL::CommandQueue* queue;
            MTL::CommandBuffer* cmd;
            MTL::ComputeCommandEncoder* enc;

            const NS::UInteger bytesA = a.size() * sizeof(T);
            const NS::UInteger bytesB = a.size() * sizeof(T);
            const NS::UInteger bytesOut = a.size() * sizeof(T);

            fn = lib->newFunction(
                NS::String::string("kMatmul", NS::UTF8StringEncoding)
            );

            pso = device->newComputePipelineState(fn, &error);

            A = device->newBuffer(bytesA, MTL::ResourceStorageModeShared);
            B = device->newBuffer(bytesB, MTL::ResourceStorageModeShared);
            out = device->newBuffer(bytesOut, MTL::ResourceStorageModeShared);

            queue = device->newCommandQueue();
            cmd = queue->commandBuffer();
            enc = cmd->computeCommandEncoder();

            std::memcpy(A->contents(), a.data()->data(), bytesA);
            std::memcpy(B->contents(), b.data()->data(), bytesB);

            enc->setComputePipelineState(pso);
            enc->setBuffer(A, 0, 0);
            enc->setBuffer(B, 0, 1);
            enc->setBuffer(out, 0, 2);
            //enc->setBytes(&gain, sizeof(float), 1);

            const NS::UInteger n =a.size();
            NS::UInteger tg = std::min<NS::UInteger>(pso->maxTotalThreadsPerThreadgroup(), n);
            enc->dispatchThreads(MTL::Size(n, 1, 1), MTL::Size(tg, 1, 1));
            enc->endEncoding();

            cmd->commit();
            cmd->waitUntilCompleted();

            std::memcpy(t.data()->data(), out->contents(), bytesOut);

            out->release(); A->release(); B->release();
            queue->release(); pso->release(); fn->release();

            return t;
        }

        ~BMetal()
        {
            if ( lib ) lib->release();
            device->release();
            pool->release();
        }
};

} // -- namespace mk825

#endif // METAL_AVAILABLE
