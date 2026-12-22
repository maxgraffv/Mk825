#include "mk825.h"



int main()
{
    mk825::Tensor<float> t1 =  mk825::Tensor<float>::toTensor({1.0, 5.0, 6.0, 8.0}, {2, 2});
    mk825::Tensor<float> t2 =  mk825::Tensor<float>::toTensor({1.0, 5.0, 6.0, 8.0}, {2, 2});

    mk825::Device dev;
    for(auto e : dev.devlist() )
        std::cout << dev.toString(e) << std::endl;







    return 0;
}