#include "Queue.h"
#include "KhachHang.h"

template <typename Datatype>
bool Queue<Datatype>::rong() const { return data_.rong(); }

template <typename Datatype>
std::size_t Queue<Datatype>::kichThuoc() const { return data_.kichThuoc(); }

template <typename Datatype>
void Queue<Datatype>::vaoHang(const Datatype& value) { data_.themCuoi(value); }

template <typename Datatype>
bool Queue<Datatype>::raHang() { return data_.xoaDau(); }

template <typename Datatype>
Datatype* Queue<Datatype>::dauHang() { return data_.dauDanhSach(); }

template <typename Datatype>
const Datatype* Queue<Datatype>::dauHang() const { return data_.dauDanhSach(); }

template <typename Datatype>
void Queue<Datatype>::duyet(const std::function<void(const Datatype&)>& func) const { data_.duyet(func); }

// Khoi tao template tuong minh.
template class Queue<KhachHang>;
template class Queue<int>;
