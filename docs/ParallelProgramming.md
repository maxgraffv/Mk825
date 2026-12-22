# Parallel Programming

## Kernels

each GPU kernel is called by CPU

"""
Metal

kernel void foo()
"""


"""
CUDA

__global__ void foo()
"""


### Helper Functions

"""
Metal
void helper()
"""


"""
CUDA
__device__ void helper()
"""

### CPU Function
"""
Metal
void fun()
"""


"""
CUDA
__host__ void helper()
"""




## Matmul kernel implementation
