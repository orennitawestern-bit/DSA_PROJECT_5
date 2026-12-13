#ifndef QUEUE_H
#define QUEUE_H

#include "LinkedList.h"

#include <cstddef>
#include <functional>

/** Hang doi FIFO duoc cai bang danh sach lien ket don. */
template <typename Datatype>
class Queue {
private:
    LinkedList<Datatype> data_;

public:
    bool rong() const;
    std::size_t kichThuoc() const;
    void vaoHang(const Datatype& value);
    bool raHang();
    Datatype* dauHang();
    const Datatype* dauHang() const;
    void duyet(const std::function<void(const Datatype&)>& func) const;
};

#endif
