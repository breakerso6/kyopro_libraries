// GitHub: https://github.com/breakerso6/kyopro_libraries/blob/feature/icpc-extra-libraries/libraries/data_structure/BitVector.hpp
// SPDX-License-Identifier: CC0-1.0

#pragma once
#include <bits/stdc++.h>

namespace bit_vector_detail {
inline uint64_t mask(size_t n) { return n == 64 ? ~uint64_t(0) : (uint64_t(1) << n) - 1; }

class Reference {
    uint64_t* word_;
    uint64_t mask_;
public:
    Reference(uint64_t* word, size_t bit) : word_(word), mask_(uint64_t(1) << bit) {}
    Reference(const Reference&) = default;
    operator bool() const { return (*word_ & mask_) != 0; }
    Reference& operator=(bool value) { *word_ = (*word_ & ~mask_) | (value ? mask_ : 0); return *this; }
    Reference& operator=(const Reference& other) { return *this = bool(other); }
    Reference& operator|=(bool value) { if (value) *word_ |= mask_; return *this; }
    Reference& operator&=(bool value) { if (!value) *word_ &= ~mask_; return *this; }
    Reference& operator^=(bool value) { if (value) *word_ ^= mask_; return *this; }
    void flip() { *word_ ^= mask_; }
    friend void swap(Reference a, Reference b) { bool value = a; a = b; b = value; }
    friend void swap(Reference a, bool& b) { bool value = a; a = b; b = value; }
    friend void swap(bool& a, Reference b) { swap(b, a); }
};

template<bool Const>
struct Iterator {
    using iterator_category = std::random_access_iterator_tag;
    using value_type = bool;
    using difference_type = std::ptrdiff_t;
    using pointer = void;
    using reference = std::conditional_t<Const, bool, Reference>;
    using word_pointer = std::conditional_t<Const, const uint64_t*, uint64_t*>;
    word_pointer words = nullptr;
    difference_type bit = 0;
    Iterator() = default;
    Iterator(word_pointer p, difference_type i) : words(p), bit(i) {}
    template<bool C, std::enable_if_t<Const && !C, int> = 0>
    Iterator(const Iterator<C>& other) : words(other.words), bit(other.bit) {}
    reference operator*() const {
        if constexpr (Const) return (words[size_t(bit) / 64] >> (size_t(bit) % 64)) & 1;
        else return Reference(words + size_t(bit) / 64, size_t(bit) % 64);
    }
    reference operator[](difference_type n) const { return *(*this + n); }
    Iterator& operator++() { ++bit; return *this; }
    Iterator operator++(int) { auto old = *this; ++*this; return old; }
    Iterator& operator--() { --bit; return *this; }
    Iterator operator--(int) { auto old = *this; --*this; return old; }
    Iterator& operator+=(difference_type n) { bit += n; return *this; }
    Iterator& operator-=(difference_type n) { bit -= n; return *this; }
    friend Iterator operator+(Iterator it, difference_type n) { return it += n; }
    friend Iterator operator+(difference_type n, Iterator it) { return it += n; }
    friend Iterator operator-(Iterator it, difference_type n) { return it -= n; }
    template<bool C> difference_type operator-(const Iterator<C>& other) const { return bit - other.bit; }
    template<bool C> bool operator==(const Iterator<C>& other) const { return words == other.words && bit == other.bit; }
    template<bool C> bool operator!=(const Iterator<C>& other) const { return !(*this == other); }
    template<bool C> bool operator<(const Iterator<C>& other) const { return bit < other.bit; }
    template<bool C> bool operator>(const Iterator<C>& other) const { return other < *this; }
    template<bool C> bool operator<=(const Iterator<C>& other) const { return !(other < *this); }
    template<bool C> bool operator>=(const Iterator<C>& other) const { return !(*this < other); }
};
} // namespace bit_vector_detail

template<bool Const>
class BasicBitView {
    template<bool> friend class BasicBitView;
    using word_pointer = std::conditional_t<Const, const uint64_t*, uint64_t*>;
    word_pointer words_ = nullptr;
    size_t offset_ = 0, size_ = 0;

    void store(size_t pos, size_t n, uint64_t value) const {
        static_assert(!Const, "cannot modify a const bit view");
        size_t absolute = offset_ + pos, word = absolute / 64, shift = absolute % 64;
        size_t first = std::min(n, 64 - shift);
        uint64_t m = bit_vector_detail::mask(first) << shift;
        words_[word] = (words_[word] & ~m) | ((value << shift) & m);
        if (first < n) {
            m = bit_vector_detail::mask(n - first);
            words_[word + 1] = (words_[word + 1] & ~m) | ((value >> first) & m);
        }
    }
    template<bool C, class Op>
    void combine(const BasicBitView<C>& other, Op op) const {
        static_assert(!Const, "cannot modify a const bit view");
        if (size_ != other.size_) throw std::invalid_argument("bit view sizes differ");
        bool overlap = words_ == other.words_ && offset_ != other.offset_ &&
            offset_ < other.offset_ + size_ && other.offset_ < offset_ + size_;
        std::vector<uint64_t> saved;
        if (overlap) for (size_t i = 0; i < size_; i += 64) saved.push_back(other.word(i));
        for (size_t i = 0; i < size_; i += 64)
            store(i, std::min(size_t(64), size_ - i), op(word(i), overlap ? saved[i / 64] : other.word(i)));
    }
public:
    using reference = std::conditional_t<Const, bool, bit_vector_detail::Reference>;
    using iterator = bit_vector_detail::Iterator<Const>;
    BasicBitView() = default;
    BasicBitView(word_pointer words, size_t offset, size_t n) : words_(words), offset_(offset), size_(n) {}
    BasicBitView(const BasicBitView&) = default;
    template<bool C, std::enable_if_t<Const && !C, int> = 0>
    BasicBitView(const BasicBitView<C>& other) : words_(other.words_), offset_(other.offset_), size_(other.size_) {}
    // Assignment copies bits, just like assignment to a row of vector<bool>.
    BasicBitView& operator=(const BasicBitView& other) { return assign(other); }
    template<bool C> BasicBitView& operator=(const BasicBitView<C>& other) { return assign(other); }
    template<bool C> BasicBitView& assign(const BasicBitView<C>& other) {
        combine(other, [](uint64_t, uint64_t b) { return b; }); return *this;
    }
    size_t size() const { return size_; }
    bool empty() const { return size_ == 0; }
    reference operator[](size_t i) const {
        assert(i < size_);
        size_t bit = offset_ + i;
        if constexpr (Const) return (words_[bit / 64] >> (bit % 64)) & 1;
        else return reference(words_ + bit / 64, bit % 64);
    }
    iterator begin() const { return iterator(words_, std::ptrdiff_t(offset_)); }
    iterator end() const { return begin() + std::ptrdiff_t(size_); }
    uint64_t word(size_t pos) const {
        assert(pos < size_);
        size_t n = std::min(size_t(64), size_ - pos), bit = offset_ + pos, shift = bit % 64;
        uint64_t value = words_[bit / 64] >> shift;
        if (n > 64 - shift) value |= words_[bit / 64 + 1] << (64 - shift);
        return value & bit_vector_detail::mask(n);
    }
    void fill(bool value) const {
        for (size_t i = 0; i < size_; i += 64) store(i, std::min(size_t(64), size_ - i), value ? ~uint64_t(0) : 0);
    }
    void flip() const {
        for (size_t i = 0; i < size_; i += 64) store(i, std::min(size_t(64), size_ - i), ~word(i));
    }
    size_t count() const {
        size_t result = 0;
        for (size_t i = 0; i < size_; i += 64) result += __builtin_popcountll(word(i));
        return result;
    }
    bool any() const { for (size_t i = 0; i < size_; i += 64) if (word(i)) return true; return false; }
    bool none() const { return !any(); }
    bool all() const { return count() == size_; }
    size_t find_first() const { return find_from(0); }
    size_t find_next(size_t pos) const { return pos >= size_ ? size_ : find_from(pos + 1); }
    size_t find_from(size_t pos) const {
        for (; pos < size_; pos += std::min(size_t(64), size_ - pos)) {
            uint64_t value = word(pos);
            if (value) return pos + size_t(__builtin_ctzll(value));
        }
        return size_;
    }
    template<bool C> BasicBitView& operator|=(const BasicBitView<C>& other) { combine(other, [](uint64_t a, uint64_t b) { return a | b; }); return *this; }
    template<bool C> BasicBitView& operator&=(const BasicBitView<C>& other) { combine(other, [](uint64_t a, uint64_t b) { return a & b; }); return *this; }
    template<bool C> BasicBitView& operator^=(const BasicBitView<C>& other) { combine(other, [](uint64_t a, uint64_t b) { return a ^ b; }); return *this; }
};

using BitView = BasicBitView<false>;
using ConstBitView = BasicBitView<true>;

class BitVector {
    size_t size_ = 0;
    std::vector<uint64_t> words_;
    static size_t word_count(size_t n) {
        if (n > size_t(std::numeric_limits<std::ptrdiff_t>::max())) throw std::length_error("too many bits");
        return n / 64 + (n % 64 != 0);
    }
    void trim() { if (size_ % 64) words_.back() &= bit_vector_detail::mask(size_ % 64); }
public:
    using value_type = bool;
    using reference = bit_vector_detail::Reference;
    using const_reference = bool;
    using iterator = bit_vector_detail::Iterator<false>;
    using const_iterator = bit_vector_detail::Iterator<true>;
    BitVector() = default;
    explicit BitVector(size_t n, bool value = false) : size_(n), words_(word_count(n), value ? ~uint64_t(0) : 0) { trim(); }
    BitVector(std::initializer_list<bool> values) : BitVector(values.size()) { std::copy(values.begin(), values.end(), begin()); }
    explicit BitVector(const std::vector<bool>& values) : BitVector(values.size()) { std::copy(values.begin(), values.end(), begin()); }
    template<bool C> explicit BitVector(BasicBitView<C> values) : BitVector(values.size()) { view() = values; }
    BitVector(const BitVector&) = default;
    BitVector& operator=(const BitVector&) = default;
    BitVector(BitVector&& other) noexcept : size_(std::exchange(other.size_, 0)), words_(std::move(other.words_)) { other.words_.clear(); }
    BitVector& operator=(BitVector&& other) noexcept { if (this != &other) { size_ = std::exchange(other.size_, 0); words_ = std::move(other.words_); other.words_.clear(); } return *this; }
    size_t size() const { return size_; }
    bool empty() const { return size_ == 0; }
    const std::vector<uint64_t>& words() const { return words_; }
    BitView view() { return BitView(words_.data(), 0, size_); }
    ConstBitView view() const { return ConstBitView(words_.data(), 0, size_); }
    BitView view(size_t offset, size_t n) { assert(offset <= size_ && n <= size_ - offset); return BitView(words_.data(), offset, n); }
    ConstBitView view(size_t offset, size_t n) const { assert(offset <= size_ && n <= size_ - offset); return ConstBitView(words_.data(), offset, n); }
    reference operator[](size_t i) { return view()[i]; }
    bool operator[](size_t i) const { return view()[i]; }
    reference front() { return (*this)[0]; }
    bool front() const { return (*this)[0]; }
    reference back() { return (*this)[size_ - 1]; }
    bool back() const { return (*this)[size_ - 1]; }
    iterator begin() { return view().begin(); }
    iterator end() { return view().end(); }
    const_iterator begin() const { return view().begin(); }
    const_iterator end() const { return view().end(); }
    const_iterator cbegin() const { return begin(); }
    const_iterator cend() const { return end(); }
    void assign(size_t n, bool value) { BitVector next(n, value); swap(next); }
    void resize(size_t n, bool value = false) {
        size_t old = size_;
        words_.resize(word_count(n), 0); size_ = n;
        if (n > old && value) view(old, n - old).fill(true);
        trim();
    }
    void reserve(size_t n) { words_.reserve(word_count(n)); }
    void clear() { words_.clear(); size_ = 0; }
    void push_back(bool value) { size_t i = size_; resize(i + 1); (*this)[i] = value; }
    void pop_back() { assert(size_); resize(size_ - 1); }
    void swap(BitVector& other) noexcept { std::swap(size_, other.size_); words_.swap(other.words_); }
    friend void swap(BitVector& a, BitVector& b) noexcept { a.swap(b); }
    void fill(bool value) { std::fill(words_.begin(), words_.end(), value ? ~uint64_t(0) : 0); trim(); }
    void flip() { for (auto& word : words_) word = ~word; trim(); }
    size_t count() const { size_t n = 0; for (auto word : words_) n += __builtin_popcountll(word); return n; }
    bool any() const { for (auto word : words_) if (word) return true; return false; }
    bool none() const { return !any(); }
    bool all() const { return count() == size_; }
    size_t find_first() const { return view().find_first(); }
    size_t find_next(size_t pos) const { return view().find_next(pos); }
    BitVector& operator|=(const BitVector& other) { view() |= other.view(); return *this; }
    BitVector& operator&=(const BitVector& other) { view() &= other.view(); return *this; }
    BitVector& operator^=(const BitVector& other) { view() ^= other.view(); return *this; }
    BitVector& operator<<=(size_t shift) {
        if (shift >= size_) { fill(false); return *this; }
        size_t whole = shift / 64, part = shift % 64;
        for (size_t i = words_.size(); i-- > 0;) {
            uint64_t value = i >= whole ? words_[i - whole] << part : 0;
            if (part && i > whole) value |= words_[i - whole - 1] >> (64 - part);
            words_[i] = value;
        }
        trim(); return *this;
    }
    BitVector& operator>>=(size_t shift) {
        if (shift >= size_) { fill(false); return *this; }
        size_t whole = shift / 64, part = shift % 64;
        for (size_t i = 0; i < words_.size(); ++i) {
            uint64_t value = i + whole < words_.size() ? words_[i + whole] >> part : 0;
            if (part && i + whole + 1 < words_.size()) value |= words_[i + whole + 1] << (64 - part);
            words_[i] = value;
        }
        trim(); return *this;
    }
    friend BitVector operator|(BitVector a, const BitVector& b) { return a |= b; }
    friend BitVector operator&(BitVector a, const BitVector& b) { return a &= b; }
    friend BitVector operator^(BitVector a, const BitVector& b) { return a ^= b; }
    friend BitVector operator~(BitVector a) { a.flip(); return a; }
    friend BitVector operator<<(BitVector a, size_t shift) { return a <<= shift; }
    friend BitVector operator>>(BitVector a, size_t shift) { return a >>= shift; }
    friend bool operator==(const BitVector& a, const BitVector& b) { return a.size_ == b.size_ && a.words_ == b.words_; }
    friend bool operator!=(const BitVector& a, const BitVector& b) { return !(a == b); }
};
