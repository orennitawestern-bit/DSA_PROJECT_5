#include "LinkedList.h"
#include "ChuyenBay.h"
#include "KhachHang.h"
#include "MayBay.h"
#include "Ve.h"

#include <utility>

template <typename Datatype>
LinkedList<Datatype>::Node::Node(const Datatype& value) : data(value), next(nullptr) {}

template <typename Datatype>
typename LinkedList<Datatype>::Node* LinkedList<Datatype>::merge(Node* left, Node* right, const std::function<bool(const Datatype&, const Datatype&)>& compare) {
    Node* result = nullptr;
    Node** lastLink = &result;
    while (left != nullptr && right != nullptr) {
        if (compare(right->data, left->data)) {
            *lastLink = right;
            right = right->next;
        } else {
            *lastLink = left;
            left = left->next;
        }
        lastLink = &((*lastLink)->next);
    }
    *lastLink = (left != nullptr) ? left : right;
    return result;
}

template <typename Datatype>
typename LinkedList<Datatype>::Node* LinkedList<Datatype>::mergeSort(Node* first, const std::function<bool(const Datatype&, const Datatype&)>& compare) {
    if (first == nullptr || first->next == nullptr) {
        return first;
    }
    Node* slow = first;
    Node* fast = first->next;
    while (fast != nullptr && fast->next != nullptr) {
        slow = slow->next;
        fast = fast->next->next;
    }
    Node* right = slow->next;
    slow->next = nullptr;
    return merge(mergeSort(first, compare), mergeSort(right, compare), compare);
}

template <typename Datatype>
LinkedList<Datatype>::LinkedList() : head_(nullptr), tail_(nullptr), size_(0) {}

template <typename Datatype>
LinkedList<Datatype>::LinkedList(const LinkedList& other) : LinkedList() {
    other.duyet([this](const Datatype& value) { themCuoi(value); });
}

template <typename Datatype>
LinkedList<Datatype>::LinkedList(LinkedList&& other) noexcept
    : head_(other.head_), tail_(other.tail_), size_(other.size_) {
    other.head_ = nullptr;
    other.tail_ = nullptr;
    other.size_ = 0;
}

template <typename Datatype>
LinkedList<Datatype>& LinkedList<Datatype>::operator=(LinkedList other) {
    hoanDoi(other);
    return *this;
}

template <typename Datatype>
LinkedList<Datatype>::~LinkedList() { xoaTatCa(); }

template <typename Datatype>
void LinkedList<Datatype>::hoanDoi(LinkedList& other) noexcept {
    std::swap(head_, other.head_);
    std::swap(tail_, other.tail_);
    std::swap(size_, other.size_);
}

template <typename Datatype>
bool LinkedList<Datatype>::rong() const { return size_ == 0; }

template <typename Datatype>
std::size_t LinkedList<Datatype>::kichThuoc() const { return size_; }

template <typename Datatype>
void LinkedList<Datatype>::themDau(const Datatype& value) {
    Node* node = new Node(value);
    node->next = head_;
    head_ = node;
    if (tail_ == nullptr) tail_ = node;
    ++size_;
}

template <typename Datatype>
void LinkedList<Datatype>::themCuoi(const Datatype& value) {
    Node* node = new Node(value);
    if (tail_ != nullptr) tail_->next = node;
    else head_ = node;
    tail_ = node;
    ++size_;
}

template <typename Datatype>
Datatype* LinkedList<Datatype>::dauDanhSach() { return (head_ != nullptr) ? &head_->data : nullptr; }

template <typename Datatype>
const Datatype* LinkedList<Datatype>::dauDanhSach() const { return (head_ != nullptr) ? &head_->data : nullptr; }

template <typename Datatype>
bool LinkedList<Datatype>::xoaDau() {
    if (head_ == nullptr) return false;
    Node* old = head_;
    head_ = head_->next;
    delete old;
    --size_;
    if (head_ == nullptr) tail_ = nullptr;
    return true;
}

template <typename Datatype>
Datatype* LinkedList<Datatype>::timNeu(const std::function<bool(const Datatype&)>& predicate) {
    for (Node* current = head_; current != nullptr; current = current->next) {
        if (predicate(current->data)) return &current->data;
    }
    return nullptr;
}

template <typename Datatype>
const Datatype* LinkedList<Datatype>::timNeu(const std::function<bool(const Datatype&)>& predicate) const {
    for (const Node* current = head_; current != nullptr; current = current->next) {
        if (predicate(current->data)) return &current->data;
    }
    return nullptr;
}

template <typename Datatype>
bool LinkedList<Datatype>::xoaDauTienNeu(const std::function<bool(const Datatype&)>& predicate) {
    Node* previous = nullptr;
    Node* current = head_;
    while (current != nullptr) {
        if (predicate(current->data)) {
            if (previous != nullptr) previous->next = current->next;
            else head_ = current->next;
            if (tail_ == current) tail_ = previous;
            delete current;
            --size_;
            return true;
        }
        previous = current;
        current = current->next;
    }
    return false;
}

template <typename Datatype>
void LinkedList<Datatype>::duyet(const std::function<void(Datatype&)>& func) {
    for (Node* current = head_; current != nullptr; current = current->next) {
        func(current->data);
    }
}

template <typename Datatype>
void LinkedList<Datatype>::duyet(const std::function<void(const Datatype&)>& func) const {
    for (const Node* current = head_; current != nullptr; current = current->next) {
        func(current->data);
    }
}

template <typename Datatype>
void LinkedList<Datatype>::sapXep(const std::function<bool(const Datatype&, const Datatype&)>& compare) {
    head_ = mergeSort(head_, compare);
    tail_ = head_;
    while (tail_ != nullptr && tail_->next != nullptr) tail_ = tail_->next;
}

template <typename Datatype>
void LinkedList<Datatype>::xoaTatCa() {
    while (xoaDau()) {}
}

// Khoi tao template tuong minh cho cac kieu du lieu cua du an.
template class LinkedList<int>;
template class LinkedList<MayBay>;
template class LinkedList<ChuyenBay>;
template class LinkedList<Ve>;
template class LinkedList<KhachHang>;
