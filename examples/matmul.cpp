#include "mk825.h"

#include <chrono>
#include <iostream>
#include <thread>

namespace mk = mk825;

int main()
{
    mk::BMetal bm;

    mk::Tensor<uint8_t> t1 = mk::Tensor<uint8_t>::zeros( {2, 2} );
    mk::Tensor<uint8_t> t2 = mk::Tensor<uint8_t>::zeros( {2, 2} );

    t1 = mk::Tensor<uint8_t>::toTensor( {{1, 2}, {1, 6}}, {2, 2} );
    t2 = mk::Tensor<uint8_t>::toTensor( {{5, 1}, {0, 3}}, {2, 2} );

    

    mk::Tensor<uint8_t> t =  t1*t2;//bm.matmul(t1, t2);

    t.printflat();
    
        std::cout << "" << std::endl;
    // should be 5 7 5 19
    for(auto e : t.shape())
        std::cout << e << " ";
    t.flatten();
        std::cout << "" << std::endl;
    for(auto e : t.shape())
        std::cout << e << std::endl;

    return 0;
}

