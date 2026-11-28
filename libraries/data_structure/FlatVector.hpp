// GitHub: https://github.com/breakerso6/kyopro_libraries/blob/feature/icpc-extra-libraries/libraries/data_structure/FlatVector.hpp
// SPDX-License-Identifier: CC0-1.0

#pragma once
#include <bits/stdc++.h>
#include "libraries/data_structure/BitVector.hpp"

template<class T, size_t D> class FlatVector;
template<class T, size_t D, bool Const> class FlatVectorView;

namespace flat_vector_detail {
template<class T> struct Traits { using scalar_type = T; static constexpr size_t rank = 0; };
template<class T, class Alloc> struct Traits<std::vector<T, Alloc>> {
    using scalar_type = typename Traits<T>::scalar_type;
    static constexpr size_t rank = Traits<T>::rank + 1;
};
template<> struct Traits<BitVector> { using scalar_type = bool; static constexpr size_t rank = 1; };
template<class T, size_t D> struct Traits<FlatVector<T, D>> {
    using scalar_type = typename Traits<T>::scalar_type; static constexpr size_t rank = D;
};
template<class T, size_t D, bool C> struct Traits<FlatVectorView<T, D, C>> {
    using scalar_type = T; static constexpr size_t rank = D;
};
template<class T> using Storage = std::conditional_t<std::is_same_v<T, bool>, BitVector, std::vector<T>>;
template<class T, size_t D> struct Nested { using type = std::vector<typename Nested<T, D - 1>::type>; };
template<class T> struct Nested<T, 0> { using type = T; };
template<class T, class = void> struct HasShape : std::false_type {};
template<class T> struct HasShape<T, std::void_t<decltype(std::declval<const T&>().shape())>> : std::true_type {};
template<class T, size_t D, bool C> auto to_nested(FlatVectorView<T, D, C> values);

inline size_t product(size_t a, size_t b) {
    if (b && a > size_t(std::numeric_limits<std::ptrdiff_t>::max()) / b)
        throw std::length_error("FlatVector shape is too large");
    return a * b;
}
template<class Index> size_t extent(Index n) {
    static_assert(std::is_integral_v<Index>, "dimensions must be integral");
    if constexpr (std::is_signed_v<Index>) if (n < 0) throw std::invalid_argument("negative FlatVector dimension");
    if (uintmax_t(n) > uintmax_t(std::numeric_limits<std::ptrdiff_t>::max()))
        throw std::length_error("FlatVector dimension is too large");
    return size_t(n);
}
template<class V>
auto shape_of(const V& values) {
    if constexpr (HasShape<V>::value) return values.shape();
    else {
        constexpr size_t D = Traits<V>::rank;
        std::array<size_t, D> shape{};
        if constexpr (D > 0) {
            shape[0] = values.size();
            if constexpr (D > 1) if (!values.empty()) {
                auto inner = shape_of(values[0]);
                std::copy(inner.begin(), inner.end(), shape.begin() + 1);
                for (size_t i = 1; i < values.size(); ++i)
                    if (shape_of(values[i]) != inner) throw std::invalid_argument("FlatVector requires rectangular input");
            }
        }
        return shape;
    }
}
template<class V, class T> void append(const V& value, std::vector<T>& output) {
    if constexpr (Traits<V>::rank == 0) output.push_back(static_cast<T>(value));
    else for (const auto& item : value) append(item, output);
}
template<class T, size_t D, bool C> class RowIterator;
} // namespace flat_vector_detail

template<class T, size_t D, bool Const>
class FlatVectorView {
    static_assert(D > 0, "FlatVector rank must be positive");
    template<class, size_t, bool> friend class FlatVectorView;
    using storage_type = flat_vector_detail::Storage<T>;
    using storage_pointer = std::conditional_t<Const, const storage_type*, storage_type*>;
    storage_pointer storage_;
    size_t offset_;
    const size_t* shape_;
    const size_t* stride_;
    template<bool C> void same_shape(const FlatVectorView<T, D, C>& other) const {
        if (shape() != other.shape()) throw std::invalid_argument("FlatVector view shapes differ");
    }
public:
    using scalar_type = T;
    using nested_type = typename flat_vector_detail::Nested<T, D>::type;
    using value_type = typename flat_vector_detail::Nested<T, D - 1>::type;
    static constexpr size_t rank = D;
    FlatVectorView(storage_pointer storage, size_t offset, const size_t* shape, const size_t* stride)
        : storage_(storage), offset_(offset), shape_(shape), stride_(stride) {}
    FlatVectorView(const FlatVectorView&) = default;
    template<bool C, std::enable_if_t<Const && !C, int> = 0>
    FlatVectorView(const FlatVectorView<T, D, C>& other)
        : storage_(other.storage_), offset_(other.offset_), shape_(other.shape_), stride_(other.stride_) {}
    size_t size() const { return shape_[0]; }
    bool empty() const { return size() == 0; }
    size_t total_size() const { return size() * stride_[0]; }
    size_t extent(size_t axis) const { assert(axis < D); return shape_[axis]; }
    std::array<size_t, D> shape() const { std::array<size_t, D> result; std::copy(shape_, shape_ + D, result.begin()); return result; }
    decltype(auto) flat_at(size_t i) const { assert(i < total_size()); return (*storage_)[offset_ + i]; }
    decltype(auto) operator[](size_t i) const {
        assert(i < size());
        if constexpr (D == 1) return (*storage_)[offset_ + i];
        else return FlatVectorView<T, D - 1, Const>(storage_, offset_ + i * stride_[0], shape_ + 1, stride_ + 1);
    }
    template<class... Index> decltype(auto) operator()(Index... indices) const {
        static_assert(sizeof...(Index) == D, "wrong number of indices");
        std::array<size_t, D> index{size_t(indices)...};
        size_t pos = offset_;
        for (size_t i = 0; i < D; ++i) { assert(index[i] < shape_[i]); pos += index[i] * stride_[i]; }
        return (*storage_)[pos];
    }
    decltype(auto) front() const { return (*this)[0]; }
    decltype(auto) back() const { return (*this)[size() - 1]; }
    auto data() const {
        static_assert(!std::is_same_v<T, bool>, "packed bool has no bool pointer; use bits()");
        auto ptr = storage_->data(); return offset_ ? ptr + offset_ : ptr;
    }
    auto begin() const {
        if constexpr (D > 1) return flat_vector_detail::RowIterator<T, D, Const>(storage_, offset_, shape_, stride_, 0);
        else if constexpr (std::is_same_v<T, bool>) return storage_->begin() + std::ptrdiff_t(offset_);
        else return data();
    }
    auto end() const {
        if constexpr (D > 1 || std::is_same_v<T, bool>) return begin() + std::ptrdiff_t(size());
        else return size() ? begin() + size() : begin();
    }
    void fill(const T& value) const {
        static_assert(!Const, "cannot modify a const FlatVector view");
        if constexpr (std::is_same_v<T, bool>) bits().fill(value);
        else if (total_size()) std::fill(data(), data() + total_size(), value);
    }
    auto bits() const { static_assert(std::is_same_v<T, bool>, "bits() requires bool elements"); return storage_->view(offset_, total_size()); }
    nested_type to_nested() const { return flat_vector_detail::to_nested(*this); }
    operator nested_type() const { return to_nested(); }
    size_t count() const { return bits().count(); }
    bool any() const { return bits().any(); }
    bool none() const { return bits().none(); }
    bool all() const { return bits().all(); }
    void flip() const { static_assert(!Const, "cannot modify a const FlatVector view"); bits().flip(); }
    size_t find_first() const { return bits().find_first(); }
    size_t find_next(size_t pos) const { return bits().find_next(pos); }
    FlatVectorView& operator=(const FlatVectorView& other) { return copy_from(other); }
    template<bool C> FlatVectorView& operator=(const FlatVectorView<T, D, C>& other) { return copy_from(other); }
    template<bool C> FlatVectorView& copy_from(const FlatVectorView<T, D, C>& other) {
        static_assert(!Const, "cannot modify a const FlatVector view");
        same_shape(other);
        if constexpr (std::is_same_v<T, bool>) bits() = other.bits();
        else if (total_size() && (storage_ != other.storage_ || offset_ != other.offset_))
            std::copy(other.data(), other.data() + total_size(), data());
        return *this;
    }
    template<class V, std::enable_if_t<flat_vector_detail::Traits<V>::rank == D, int> = 0>
    FlatVectorView& operator=(const V& values) {
        static_assert(!Const, "cannot modify a const FlatVector view");
        if (flat_vector_detail::shape_of(values) != shape()) throw std::invalid_argument("FlatVector row shapes differ");
        std::vector<T> flat; flat.reserve(total_size()); flat_vector_detail::append(values, flat);
        std::copy(flat.begin(), flat.end(), storage_->begin() + std::ptrdiff_t(offset_));
        return *this;
    }
    template<bool C> FlatVectorView& operator|=(const FlatVectorView<T, D, C>& other) { same_shape(other); bits() |= other.bits(); return *this; }
    template<bool C> FlatVectorView& operator&=(const FlatVectorView<T, D, C>& other) { same_shape(other); bits() &= other.bits(); return *this; }
    template<bool C> FlatVectorView& operator^=(const FlatVectorView<T, D, C>& other) { same_shape(other); bits() ^= other.bits(); return *this; }
    friend void swap(FlatVectorView a, FlatVectorView b) {
        static_assert(!Const, "cannot modify a const FlatVector view");
        a.same_shape(b);
        for (size_t i = 0; i < a.total_size(); ++i) { using std::swap; swap(a.flat_at(i), b.flat_at(i)); }
    }
};

namespace flat_vector_detail {
template<class T, size_t D, bool C>
class RowIterator {
    template<class, size_t, bool> friend class RowIterator;
    using storage_pointer = std::conditional_t<C, const Storage<T>*, Storage<T>*>;
    storage_pointer storage_ = nullptr;
    size_t offset_ = 0;
    const size_t* shape_ = nullptr;
    const size_t* stride_ = nullptr;
    std::ptrdiff_t index_ = 0;
public:
    using iterator_category = std::random_access_iterator_tag;
    using value_type = typename Nested<T, D - 1>::type;
    using reference = FlatVectorView<T, D - 1, C>;
    using pointer = void;
    using difference_type = std::ptrdiff_t;
    RowIterator() = default;
    RowIterator(storage_pointer p, size_t offset, const size_t* shape, const size_t* stride, difference_type i)
        : storage_(p), offset_(offset), shape_(shape), stride_(stride), index_(i) {}
    template<bool Other, std::enable_if_t<C && !Other, int> = 0>
    RowIterator(const RowIterator<T, D, Other>& other)
        : storage_(other.storage_), offset_(other.offset_), shape_(other.shape_), stride_(other.stride_), index_(other.index_) {}
    reference operator*() const { return reference(storage_, offset_ + size_t(index_) * stride_[0], shape_ + 1, stride_ + 1); }
    reference operator[](difference_type n) const { return *(*this + n); }
    RowIterator& operator++() { ++index_; return *this; }
    RowIterator operator++(int) { auto old = *this; ++*this; return old; }
    RowIterator& operator--() { --index_; return *this; }
    RowIterator operator--(int) { auto old = *this; --*this; return old; }
    RowIterator& operator+=(difference_type n) { index_ += n; return *this; }
    RowIterator& operator-=(difference_type n) { index_ -= n; return *this; }
    friend RowIterator operator+(RowIterator it, difference_type n) { return it += n; }
    friend RowIterator operator+(difference_type n, RowIterator it) { return it += n; }
    friend RowIterator operator-(RowIterator it, difference_type n) { return it -= n; }
    template<bool Other> difference_type operator-(const RowIterator<T, D, Other>& other) const { return index_ - other.index_; }
    template<bool Other> bool operator==(const RowIterator<T, D, Other>& other) const { return storage_ == other.storage_ && offset_ == other.offset_ && index_ == other.index_; }
    template<bool Other> bool operator!=(const RowIterator<T, D, Other>& other) const { return !(*this == other); }
    template<bool Other> bool operator<(const RowIterator<T, D, Other>& other) const { return index_ < other.index_; }
    template<bool Other> bool operator>(const RowIterator<T, D, Other>& other) const { return other < *this; }
    template<bool Other> bool operator<=(const RowIterator<T, D, Other>& other) const { return !(other < *this); }
    template<bool Other> bool operator>=(const RowIterator<T, D, Other>& other) const { return !(*this < other); }
};

template<class T, size_t D, bool C> auto to_nested(FlatVectorView<T, D, C> values) {
    typename Nested<T, D>::type result;
    result.reserve(values.size());
    if constexpr (D == 1) for (auto value : values) result.push_back(T(value));
    else for (auto row : values) result.push_back(to_nested(row));
    return result;
}
} // namespace flat_vector_detail

template<class T, size_t D = flat_vector_detail::Traits<T>::rank + 1>
class FlatVector {
    static_assert(D > 0, "FlatVector rank must be positive");
public:
    using scalar_type = typename flat_vector_detail::Traits<T>::scalar_type;
    using value_type = typename flat_vector_detail::Nested<scalar_type, D - 1>::type;
    using storage_type = flat_vector_detail::Storage<scalar_type>;
    using nested_type = typename flat_vector_detail::Nested<scalar_type, D>::type;
    using nested_value_type = typename flat_vector_detail::Nested<scalar_type, D - 1>::type;
    using reference = decltype(std::declval<FlatVectorView<scalar_type, D, false>>()[size_t(0)]);
    using const_reference = decltype(std::declval<FlatVectorView<scalar_type, D, true>>()[size_t(0)]);
    using iterator = decltype(std::declval<FlatVectorView<scalar_type, D, false>>().begin());
    using const_iterator = decltype(std::declval<FlatVectorView<scalar_type, D, true>>().begin());
    static constexpr size_t rank = D;
private:
    storage_type storage_;
    std::array<size_t, D> shape_{};
    std::array<size_t, D> stride_{};
    size_t layout() {
        size_t total = 1;
        for (size_t i = D; i-- > 0;) { stride_[i] = total; total = flat_vector_detail::product(shape_[i], total); }
        return total;
    }
    void copy_flat_rows(size_t first, size_t last, const std::vector<scalar_type>& flat) {
        if (first == last || stride_[0] == 0) return;
        if constexpr (std::is_same_v<scalar_type, bool>) {
            BitVector bits(flat);
            for (size_t i = first; i < last; ++i) storage_.view(i * stride_[0], stride_[0]) = bits.view();
        } else {
            for (size_t i = first; i < last; ++i) std::copy(flat.begin(), flat.end(), storage_.begin() + i * stride_[0]);
        }
    }
    template<class Row> void copy_rows(size_t first, size_t last, const Row& row) {
        if (first == last || stride_[0] == 0) return;
        if constexpr (D == 1) {
            if constexpr (std::is_same_v<scalar_type, bool>) storage_.view(first, last - first).fill(bool(row));
            else if (first < last) std::fill(storage_.begin() + first, storage_.begin() + last, scalar_type(row));
        } else {
            std::vector<scalar_type> flat; flat.reserve(stride_[0]); flat_vector_detail::append(row, flat);
            copy_flat_rows(first, last, flat);
        }
    }
public:
    FlatVector() { layout(); }
    explicit FlatVector(size_t n) : FlatVector() { shape_[0] = flat_vector_detail::extent(n); storage_.resize(layout()); }
    template<class Row, std::enable_if_t<flat_vector_detail::Traits<Row>::rank + 1 == D, int> = 0>
    FlatVector(size_t n, const Row& row) {
        shape_[0] = flat_vector_detail::extent(n);
        auto inner = flat_vector_detail::shape_of(row);
        std::copy(inner.begin(), inner.end(), shape_.begin() + 1);
        size_t total = layout();
        if constexpr (D == 1) storage_.assign(total, scalar_type(row));
        else { storage_.resize(total); copy_rows(0, n, row); }
    }
    template<size_t R = D, std::enable_if_t<(R > 1), int> = 0>
    explicit FlatVector(std::initializer_list<std::ptrdiff_t> shape, const scalar_type& value = scalar_type()) {
        if (shape.size() != D) throw std::invalid_argument("wrong FlatVector rank");
        size_t i = 0; for (auto n : shape) shape_[i++] = flat_vector_detail::extent(n);
        storage_.assign(layout(), value);
    }
    template<class Index>
    explicit FlatVector(const std::array<Index, D>& shape, const scalar_type& value = scalar_type()) {
        for (size_t i = 0; i < D; ++i) shape_[i] = flat_vector_detail::extent(shape[i]);
        storage_.assign(layout(), value);
    }
    template<class V, std::enable_if_t<flat_vector_detail::Traits<V>::rank == D, int> = 0>
    explicit FlatVector(const V& values) {
        shape_ = flat_vector_detail::shape_of(values);
        size_t total = layout();
        std::vector<scalar_type> flat; flat.reserve(total);
        if (total) flat_vector_detail::append(values, flat);
        if constexpr (std::is_same_v<scalar_type, bool>) storage_ = BitVector(flat);
        else storage_ = std::move(flat);
    }
    FlatVector(std::initializer_list<nested_value_type> values) : FlatVector(std::vector<nested_value_type>(values)) {}
    FlatVector(const FlatVector&) = default;
    FlatVector& operator=(const FlatVector&) = default;
    FlatVector(FlatVector&& other) noexcept : storage_(std::move(other.storage_)), shape_(other.shape_), stride_(other.stride_) { other.shape_.fill(0); other.layout(); }
    FlatVector& operator=(FlatVector&& other) noexcept {
        if (this != &other) { storage_ = std::move(other.storage_); shape_ = other.shape_; stride_ = other.stride_; other.shape_.fill(0); other.layout(); }
        return *this;
    }
    auto view() { return FlatVectorView<scalar_type, D, false>(&storage_, 0, shape_.data(), stride_.data()); }
    auto view() const { return FlatVectorView<scalar_type, D, true>(&storage_, 0, shape_.data(), stride_.data()); }
    decltype(auto) operator[](size_t i) { return view()[i]; }
    decltype(auto) operator[](size_t i) const { return view()[i]; }
    template<class... Index> decltype(auto) operator()(Index... indices) { return view()(indices...); }
    template<class... Index> decltype(auto) operator()(Index... indices) const { return view()(indices...); }
    decltype(auto) front() { return view().front(); }
    decltype(auto) front() const { return view().front(); }
    decltype(auto) back() { return view().back(); }
    decltype(auto) back() const { return view().back(); }
    size_t size() const { return shape_[0]; }
    bool empty() const { return size() == 0; }
    size_t total_size() const { return storage_.size(); }
    const std::array<size_t, D>& shape() const { return shape_; }
    size_t extent(size_t axis) const { return view().extent(axis); }
    storage_type& flat() { return storage_; }
    const storage_type& flat() const { return storage_; }
    auto data() { return view().data(); }
    auto data() const { return view().data(); }
    auto begin() { return view().begin(); }
    auto end() { return view().end(); }
    auto begin() const { return view().begin(); }
    auto end() const { return view().end(); }
    auto cbegin() const { return begin(); }
    auto cend() const { return end(); }
    void fill(const scalar_type& value) {
        if constexpr (std::is_same_v<scalar_type, bool>) storage_.fill(value);
        else view().fill(value);
    }
    size_t count() const { return view().count(); }
    bool any() const { return view().any(); }
    bool none() const { return view().none(); }
    bool all() const { return view().all(); }
    void flip() { view().flip(); }
    void clear() { storage_.clear(); shape_[0] = 0; }
    void reserve(size_t n) { storage_.reserve(flat_vector_detail::product(flat_vector_detail::extent(n), stride_[0])); }
    void resize(size_t n) {
        n = flat_vector_detail::extent(n);
        storage_.resize(flat_vector_detail::product(n, stride_[0])); shape_[0] = n;
    }
    template<class Row, std::enable_if_t<flat_vector_detail::Traits<Row>::rank + 1 == D, int> = 0>
    void resize(size_t n, const Row& row) {
        if (n <= size()) { resize(n); return; }
        if constexpr (D == 1) { storage_.resize(flat_vector_detail::extent(n), scalar_type(row)); shape_[0] = n; }
        else {
            auto inner = flat_vector_detail::shape_of(row);
            if (!std::equal(inner.begin(), inner.end(), shape_.begin() + 1)) {
                if (!size()) { assign(n, row); return; }
                throw std::invalid_argument("FlatVector row shapes differ");
            }
            // Snapshot first, since row may be a view into this object.
            std::vector<scalar_type> saved; saved.reserve(stride_[0]); flat_vector_detail::append(row, saved);
            size_t old = size(); resize(n); copy_flat_rows(old, n, saved);
        }
    }
    template<class Row, std::enable_if_t<flat_vector_detail::Traits<Row>::rank + 1 == D, int> = 0>
    void push_back(const Row& row) { resize(size() + 1, row); }
    void pop_back() { assert(size()); resize(size() - 1); }
    template<class Row, std::enable_if_t<flat_vector_detail::Traits<Row>::rank + 1 == D, int> = 0>
    void assign(size_t n, const Row& row) { FlatVector next(n, row); swap(next); }
    void swap(FlatVector& other) noexcept { using std::swap; swap(storage_, other.storage_); swap(shape_, other.shape_); swap(stride_, other.stride_); }
    friend void swap(FlatVector& a, FlatVector& b) noexcept { a.swap(b); }
    nested_type to_nested() const { return flat_vector_detail::to_nested(view()); }
    FlatVector& operator|=(const FlatVector& other) { view() |= other.view(); return *this; }
    FlatVector& operator&=(const FlatVector& other) { view() &= other.view(); return *this; }
    FlatVector& operator^=(const FlatVector& other) { view() ^= other.view(); return *this; }
};

template<class V>
auto flatten_vector(const V& values) {
    using Traits = flat_vector_detail::Traits<V>;
    static_assert(Traits::rank > 0, "flatten_vector requires a vector");
    return FlatVector<typename Traits::scalar_type, Traits::rank>(values);
}
