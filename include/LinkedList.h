#ifndef LINKED_LIST_H
#define LINKED_LIST_H

#include <cstddef>
#include <functional>

/**
 * Danh sach lien ket don tong quat (class template Datatype).
 * Tim kiem tuyen tinh, chen dau/cuoi, xoa va Merge Sort.
 */
template <typename Datatype>
class LinkedList {
private:
    struct Node {
        Datatype data;
        Node* next;

        explicit Node(const Datatype& value);
    };

    Node* head_;
    Node* tail_;
    std::size_t size_;

    static Node* merge(Node* left, Node* right, const std::function<bool(const Datatype&, const Datatype&)>& compare);

    static Node* mergeSort(Node* first, const std::function<bool(const Datatype&, const Datatype&)>& compare);

public:
    LinkedList();

    LinkedList(const LinkedList& other);

    LinkedList(LinkedList&& other) noexcept;

    LinkedList& operator=(LinkedList other);

    ~LinkedList();

    void hoanDoi(LinkedList& other) noexcept;

    bool rong() const;
    std::size_t kichThuoc() const;

    void themDau(const Datatype& value);

    void themCuoi(const Datatype& value);

    Datatype* dauDanhSach();
    const Datatype* dauDanhSach() const;

    bool xoaDau();

    Datatype* timNeu(const std::function<bool(const Datatype&)>& predicate);

    const Datatype* timNeu(const std::function<bool(const Datatype&)>& predicate) const;

    bool xoaDauTienNeu(const std::function<bool(const Datatype&)>& predicate);

    void duyet(const std::function<void(Datatype&)>& func);

    void duyet(const std::function<void(const Datatype&)>& func) const;

    void sapXep(const std::function<bool(const Datatype&, const Datatype&)>& compare);

    void xoaTatCa();
};

#endif
