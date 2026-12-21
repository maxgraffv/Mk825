#if defined(MK825_HAS_CUDA)
#include <cuda_runtime.h>


__global__ void ker(int* np)
{
    *np += 1;
}

int _ker()
{
    int threads = 256;
    int n = 1;
    int* np = &n;
    int blocks = (n + threads - 1) / threads;


    int *cuda_np;
    cudaMalloc(&cuda_np, sizeof(*cuda_np));
    cudaMemcpy(cuda_np, np, sizeof(*np), cudaMemcpyHostToDevice);

    ker<<<1, 1>>>(cuda_np);
    //   blocks, threads

    cudaMemcpy(np, cuda_np, sizeof(*np), cudaMemcpyDeviceToHost);
    cudaFree(cuda_np);

    return n;
}

bool _b_cuda_available()
{
#if defined(MK825_HAS_CUDA)
    int count = 0;
    return cudaGetDeviceCount(&count) == cudaSuccess && count > 0;
#else
    return false;   // zbudowane bez CUDA
#endif
}

#endif
