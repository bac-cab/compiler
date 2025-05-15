#pragma once

#include <cstddef>
#include <memory>
#include <new>

namespace util {

template <typename T, size_t N> struct StackStorage {
  T array[N];
  size_t used{0};

public:
  constexpr StackStorage() = default;

  constexpr T *allocate(size_t count) {
    size_t sz = N - used;
    if (sz < count) {
      throw std::bad_alloc();
    }
    T *result = array + used;
    used += count;
    return result;
  }

  template <typename U, size_t M>
  constexpr StackStorage(const StackStorage<U, M> &) = delete;

  constexpr StackStorage(const StackStorage &other) = delete;

  constexpr StackStorage &operator=(const StackStorage &other) = delete;
};

template <typename T, size_t N> class StackAllocator {
  StackStorage<T, N> *storage_;

public:
  using value_type = T;
  using size_type = size_t;

  using propagate_on_container_copy_assignment = std::true_type;
  using propagate_on_container_move_assignment = std::true_type;
  using propagate_on_container_swap = std::true_type;

  constexpr StackAllocator() = default;
  constexpr StackAllocator(StackStorage<T, N> *storage) : storage_(storage) {}

  template <typename U>
  constexpr StackAllocator(const StackAllocator<U, N> other)
      : storage_(other.get_storage()) {}

  constexpr StackAllocator(const StackAllocator &other)
      : storage_(other.storage_) {}

  constexpr void swap(StackAllocator &other) { swap(storage_, other.storage_); }

  constexpr StackAllocator &operator=(StackAllocator &other) {
    if (this == &other) {
      return *this;
    }
    storage_ = other.storage_;
    return *this;
  }

  constexpr StackStorage<T, N> *get_storage() const { return storage_; }

  constexpr T *allocate(size_t n) { return storage_->allocate(n); }

  constexpr void deallocate(T *, size_t) {}

  constexpr bool operator==(const StackAllocator &other) const = default;

  template <typename U>
  // NOLINTNEXTLINE
  struct rebind {
    using other = StackAllocator<U, N>;
  };
};

template <typename T> struct Node {
  Node *prev{this};
  Node *next{this};
  T value{};
  constexpr Node() : value() {}
  constexpr Node(const T &value) : value(value) {}
};

template <typename T, typename NodeAllocator = std::allocator<Node<T>>>
class List {
  template <typename U> class BaseIterator;

  using NodeAllocTraits = std::allocator_traits<NodeAllocator>;
  using NodeT = Node<T>;

  static_assert(std::is_same_v<typename NodeAllocTraits::value_type, NodeT>,
                "aboba");

public:
  using allocator_type = NodeAllocator;
  using iterator = BaseIterator<T>;
  using const_iterator = BaseIterator<const T>;
  using reverse_iterator = std::reverse_iterator<iterator>;
  using const_reverse_iterator = std::reverse_iterator<const_iterator>;

private:
  [[no_unique_address]] NodeAllocator node_alloc_;
  NodeT fake_{};
  size_t size_{0};

public:
  constexpr void clear() {
    while (size_) {
      pop_back();
    }
  }

  constexpr explicit List(const NodeAllocator &alloc)
      : node_alloc_(alloc), fake_(), size_(0) {}

  // NOLINTNEXTLINE
  constexpr List() : List(NodeAllocator()) {}

  constexpr List(size_t count, const T &value,
                 const NodeAllocator &alloc = NodeAllocator())
      : List(alloc) {
    try {
      for (size_t i = 0; i < count; ++i) {
        push_back(value);
      }
    } catch (...) {
      clear();
      throw;
    }
  }

  // NOLINTNEXTLINE
  constexpr List(size_t count, const NodeAllocator &alloc = NodeAllocator())
      : List(alloc) {
    try {
      for (size_t i = 0; i < count; ++i) {
        emplace_back();
      }
    } catch (...) {
      clear();
      throw;
    }
  }

  constexpr NodeAllocator get_allocator() const { return node_alloc_; }

  constexpr List(const List &other)
      : node_alloc_(other.node_alloc_), fake_(), size_(0) {
    try {
      for (const auto &it : other) {
        push_back(it);
      }
    } catch (...) {
      clear();
      throw;
    }
  }

private:
  constexpr void basic_swap(List &other) {
    fake_.next->prev = &other.fake_;
    other.fake_.next->prev = &fake_;

    std::swap(fake_, other.fake_);
    std::swap(size_, other.size_);

    fake_.prev->next = &fake_;
    other.fake_.prev->next = &other.fake_;
  }

public:
  constexpr void swap(List &other) {
    if constexpr (NodeAllocTraits::propagate_on_container_swap::value) {
      std::swap(node_alloc_, other.node_alloc_);
    }

    basic_swap(other);
  }

  constexpr List(List &&other) {
    basic_swap(other);
    node_alloc_ = other.node_alloc_;
    other.clear();
  }

  constexpr List &operator=(List other) {
    basic_swap(other);
    if constexpr (NodeAllocTraits::propagate_on_container_copy_assignment::
                      value) {
      node_alloc_ = other.node_alloc_;
    }
    return *this;
  }

  constexpr size_t size() const { return size_; }

  constexpr iterator begin() { return iterator(fake_.next); }

  constexpr const_iterator begin() const { return const_iterator(fake_.next); }

  constexpr const_iterator cbegin() const { return const_iterator(fake_.next); }

  constexpr iterator end() { return iterator(&fake_); }

  constexpr const_iterator end() const { return const_iterator(&fake_); }

  constexpr const_iterator cend() const { return const_iterator(&fake_); }

  constexpr reverse_iterator rbegin() {
    return std::reverse_iterator<iterator>(end());
  }

  constexpr reverse_iterator rend() {
    return std::reverse_iterator<iterator>(begin());
  }

  constexpr const_reverse_iterator rbegin() const {
    return std::reverse_iterator<const_iterator>(end());
  }

  constexpr const_reverse_iterator rend() const {
    return std::reverse_iterator<const_iterator>(begin());
  }

  template <typename... Args>
  constexpr iterator emplace(const_iterator iter_pos, Args &&...args) {
    NodeT *new_node = nullptr;
    NodeT *pos = iter_pos.node_;
    new_node = NodeAllocTraits::allocate(node_alloc_, 1);
    try {
      NodeAllocTraits::construct(node_alloc_, new_node,
                                 std::forward<Args>(args)...);
    } catch (...) {
      NodeAllocTraits::deallocate(node_alloc_, new_node, 1);
      throw;
    }
    new_node->prev = pos->prev;
    new_node->next = pos;
    pos->prev->next = new_node;
    pos->prev = new_node;
    ++size_;
    return iterator(new_node);
  }

  constexpr iterator insert(const_iterator iter_pos, const T &value) {
    return emplace(iter_pos, value);
  }

  constexpr void erase(const_iterator iter_pos) {
    NodeT *pos = iter_pos.node_;
    pos->prev->next = pos->next;
    pos->next->prev = pos->prev;
    --size_;
    NodeAllocTraits::destroy(node_alloc_, pos);
    NodeAllocTraits::deallocate(node_alloc_, pos, 1);
  }

  constexpr void push_back(const T &value) { 
    insert(end(), value);
  }

  template <typename... Args> constexpr void emplace_back(Args... args) {
    emplace(end(), args...);
  }

  constexpr void push_front(const T &value) { insert(begin(), value); }

  constexpr void pop_back() {
    auto it = end();
    erase(--it);
  }

  constexpr void pop_front() { erase(begin()); }

  constexpr bool empty() const { return size() == 0; }

  constexpr void operator+=(List other) {
    if (other.empty()) {
      return;
    }
    size_ += other.size_;

    fake_.prev->next = other.fake_.next;
    other.fake_.next->prev = fake_.prev;
    other.fake_.prev->next = &fake_;
    fake_.prev = other.fake_.prev;
  }
};

template <typename T, typename AllocL, typename AllocR>
constexpr bool operator==(const List<T, AllocL> &l, const List<T, AllocR> &r) {
  if (l.size() != r.size()) {
    return false;
  }
  auto lit = l.begin();
  auto rit = r.begin();
  for (size_t i = 0; i < l.size(); ++i) {
    if (*lit != *rit) {
      return false;
    }
    ++lit, ++rit;
  }
  return true;
}

template <typename T, typename Allocator>
template <typename U>
class List<T, Allocator>::BaseIterator {
public:
  using value_type = U;
  using reference = U &;
  using pointer = U *;
  using size_type = size_t;
  using difference_type = ptrdiff_t;
  using iterator_tag = std::bidirectional_iterator_tag;

  friend List<T, Allocator>;

public:
  NodeT *node_;

public:
  constexpr BaseIterator() : node_(nullptr) {}
  constexpr BaseIterator(const NodeT *node) : node_(const_cast<NodeT *>(node)) {}

  constexpr reference operator*() { return node_->value; }
  constexpr pointer operator->() { return &(node_->value); }
  constexpr BaseIterator &operator++() {
    *this = BaseIterator(node_->next);
    return *this;
  }
  constexpr BaseIterator operator++(int) {
    BaseIterator copy = *this;
    ++(*this);
    return copy;
  }

  constexpr BaseIterator &operator--() {
    *this = BaseIterator(node_->prev);
    return *this;
  }
  constexpr BaseIterator operator--(int) {
    BaseIterator copy = *this;
    --(*this);
    return copy;
  }

  constexpr operator BaseIterator<const U>() const {
    return BaseIterator<const U>(node_);
  }

  constexpr bool operator==(const BaseIterator &other) const {
    return node_ == other.node_;
  }
};

} // namespace util
