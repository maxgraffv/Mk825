#pragma once

#include <vector>
#include <stdexcept>
#include <memory>
#include <iostream>
#include <algorithm>

namespace mk825
{

template <typename T>
class Tensor {
private:
    std::vector<size_t> _shape;
    std::vector<size_t> _strides;
    size_t _offset = 0;
    std::shared_ptr<std::vector<T>> _data_sha_ptr;
    size_t _length;

public:

    Tensor(std::vector<size_t> sh)
    : _shape(sh)
    {
        size_t mul = 1;
        for( size_t e : sh){ mul *= e; }

        _length = mul;
        _data_sha_ptr = std::make_shared<std::vector<T>>(std::vector<T>( _length ));
    }

    std::shared_ptr<std::vector<T>> data()
    {
        return _data_sha_ptr;
    }

    std::vector<size_t> shape() const
    {
        return _shape;
    }

    size_t const size() const
    {
        return _length;
    }

    void fill(T value)
    {
        std::fill(_data_sha_ptr->begin(), _data_sha_ptr->end(), value);
    }

    void flatten()
    {
        this->_shape = {_length};
    }

    static void flatten(Tensor<T> t)
    {
        t.flatten();
    }

    void printflat()
    {
        for ( const T& e : *this->data() )
            std::cout << +e << " ";
    }

    static Tensor<T> toTensor( const std::vector<T>& v, const std::vector<size_t>& sh )
    {
        Tensor<T> t(sh);

        if ( v.size() != t._length )
            throw std::invalid_argument("toTensor: number of values does not match shape");

        std::copy(v.begin(), v.end(), t._data_sha_ptr->begin());

        return t;
    }

    static Tensor<T> nums( const std::vector<size_t>& sh, T e )
    {
        Tensor<T> t = Tensor<T>(sh);
        t.fill(static_cast<T>(e));

        return t;
    }

    static Tensor<T> zeros( const std::vector<size_t>& sh )
    {
        return Tensor<T>::nums(sh, 0);
    }

    static Tensor<T> ones( const std::vector<size_t>& sh )
    {
        return Tensor<T>::nums(sh, 1);
    }

    inline size_t ndim() const
    {
        return _shape.size();
    }


};


template <typename T>
Tensor<T> operator*(Tensor<T>& a, Tensor<T>& b)
{
    /*
        IF check shape for 2d
        IF a_cols == b_rows
    */
    if( a.ndim() != 2 || b.ndim() != 2 )
    {
       throw std::invalid_argument("Tensor operator*: tensors arent 2d");
    }

    size_t a_rows = a.shape()[0];
    size_t a_cols = a.shape()[1];
    size_t b_rows = b.shape()[0];
    size_t b_cols = b.shape()[1];

    if(a_cols != b_rows)
    {
        throw std::invalid_argument("Tensor operator*: incompatible tensor shapes");
    }

    size_t& out_rows = a_rows;
    size_t& out_cols = b_cols;

    Tensor<T> out = Tensor<T>::zeros({out_rows, out_cols});

    /*****
     * IF HARDWARE ACCELERATION POSSIBLE 
     */
    // if(mk825::Backend.available())
    // {
    //     mk825::
    // }

    for(int i = 0; i < out_rows; i++)
        for(int j = 0; j < out_cols; j++)
        {
            size_t out_idx = i * out_cols + j;
            out.data()->data()[out_idx] = 0;
            for(int k = 0; k < a_cols; k++)
            {
                out.data()->data()[out_idx] += a.data()->data()[i * a_cols + k] * b.data()->data()[k * b_cols + j];
            }
        }

    return out;
}





};