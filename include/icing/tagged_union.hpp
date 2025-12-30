#pragma once

#include <cstddef>
#include <type_traits>
#include <algorithm>
#include <utility>
#include <memory>

namespace icing {

template<typename... Ts>
class tagged_union {
private:
    static constexpr std::size_t max_size = std::max({sizeof(Ts)...});
    static constexpr std::size_t max_align = std::max({alignof(Ts)...});

    int tag_;
    alignas(max_align) std::byte buffer_[max_size];

public:
    // default constructor - creates empty union
    tagged_union() noexcept : tag_(-1) {}

    // destructor
    ~tagged_union() noexcept {
        destroy();
    }

    // copy constructor
    tagged_union(tagged_union const& other) {
        copy_construct_from(other);
    }

    // copy assignment
    tagged_union& operator=(tagged_union const& other) {
        if (this != &other) {
            destroy();
            copy_construct_from(other);
        }
        return *this;
    }

    // move constructor
    tagged_union(tagged_union&& other) noexcept {
        move_construct_from(std::move(other));
    }

    // move assignment
    tagged_union& operator=(tagged_union&& other) noexcept {
        if (this != &other) {
            destroy();
            move_construct_from(std::move(other));
        }
        return *this;
    }

    // constructor from any of the types (with perfect forwarding)
    template<typename T>
        requires ((std::is_same_v<std::remove_cvref_t<T>, Ts> || ...)
               && !std::is_same_v<std::remove_cvref_t<T>, tagged_union>)
    explicit tagged_union(T&& value) {
        using U = std::remove_cvref_t<T>;
        tag_ = of<U>();
        new (buffer_) U(std::forward<T>(value));
    }

    // assignment from any of the types (with perfect forwarding)
    template<typename T>
        requires ((std::is_same_v<std::remove_cvref_t<T>, Ts> || ...)
               && !std::is_same_v<std::remove_cvref_t<T>, tagged_union>)
    tagged_union& operator=(T&& value) {
        using U = std::remove_cvref_t<T>;
        destroy();
        tag_ = of<U>();
        new (buffer_) U(std::forward<T>(value));
        return *this;
    }

    template<typename T>
    static constexpr int of() noexcept {
        int index = 0;
        int result = -1;
        (void)((std::is_same_v<T, Ts> ? (result = index, true) : (++index, false)) || ...);
        return result;
    }

    int tag() const noexcept {
        return tag_;
    }

    explicit operator bool() const noexcept {
        return tag_ >= 0;
    }

    template<typename T>
    T const& as() const noexcept {
        return *reinterpret_cast<T const*>(buffer_);
    }

    template<typename T>
    T& as() noexcept {
        return *reinterpret_cast<T*>(buffer_);
    }

private:
    // helper to destroy the active object
    void destroy() noexcept {
        if (tag_ == -1) return;

        int index = 0;
        (void)((index++ == tag_ ? (std::destroy_at(reinterpret_cast<Ts*>(buffer_)), true) : false) || ...);
    }

    // helper to copy construct from another tagged_union
    void copy_construct_from(tagged_union const& other) {
        tag_ = other.tag_;
        if (tag_ == -1) return;

        int index = 0;
        (void)((index++ == tag_ ? (new (buffer_) Ts(*reinterpret_cast<Ts const*>(other.buffer_)), true) : false) || ...);
    }

    // helper to move construct from another tagged_union
    void move_construct_from(tagged_union&& other) noexcept {
        tag_ = other.tag_;
        if (tag_ == -1) return;

        int index = 0;
        (void)((index++ == tag_ ? (new (buffer_) Ts(std::move(*reinterpret_cast<Ts*>(other.buffer_))), true) : false) || ...);
    }
};

} // namespace icing

#ifdef ICING_ENABLE_TEST

#include <doctest/doctest.h>
#include <string>

TEST_CASE("tagged_union: default constructor creates empty union") {
    icing::tagged_union<int, double, std::string> u;
    CHECK(u.tag() == -1);
    CHECK(!u);
}

TEST_CASE("tagged_union: construction from int") {
    icing::tagged_union<int, double, std::string> u{42};
    CHECK(u.tag() == 0);
    CHECK(u);
    CHECK(u.as<int>() == 42);
}

TEST_CASE("tagged_union: construction from double") {
    icing::tagged_union<int, double, std::string> u{3.14};
    CHECK(u.tag() == 1);
    CHECK(u);
    CHECK(u.as<double>() == doctest::Approx(3.14));
}

TEST_CASE("tagged_union: construction from string") {
    icing::tagged_union<int, double, std::string> u{std::string("hello")};
    CHECK(u.tag() == 2);
    CHECK(u);
    CHECK(u.as<std::string>() == "hello");
}

TEST_CASE("tagged_union: of() returns compile-time type index") {
    using union_t = icing::tagged_union<int, double, std::string>;
    static_assert(union_t::of<int>() == 0);
    static_assert(union_t::of<double>() == 1);
    static_assert(union_t::of<std::string>() == 2);
}

TEST_CASE("tagged_union: copy constructor") {
    icing::tagged_union<int, double, std::string> u1{42};
    icing::tagged_union<int, double, std::string> u2{u1};
    CHECK(u2.tag() == 0);
    CHECK(u2.as<int>() == 42);
}

TEST_CASE("tagged_union: copy constructor with string") {
    icing::tagged_union<int, double, std::string> u1{std::string("hello")};
    icing::tagged_union<int, double, std::string> u2{u1};
    CHECK(u2.tag() == 2);
    CHECK(u2.as<std::string>() == "hello");
}

TEST_CASE("tagged_union: copy constructor from empty union") {
    icing::tagged_union<int, double, std::string> u1;
    icing::tagged_union<int, double, std::string> u2{u1};
    CHECK(u2.tag() == -1);
    CHECK(!u2);
}

TEST_CASE("tagged_union: copy assignment") {
    icing::tagged_union<int, double, std::string> u1{42};
    icing::tagged_union<int, double, std::string> u2{3.14};
    u2 = u1;
    CHECK(u2.tag() == 0);
    CHECK(u2.as<int>() == 42);
}

TEST_CASE("tagged_union: copy assignment with string") {
    icing::tagged_union<int, double, std::string> u1{std::string("hello")};
    icing::tagged_union<int, double, std::string> u2{42};
    u2 = u1;
    CHECK(u2.tag() == 2);
    CHECK(u2.as<std::string>() == "hello");
}

TEST_CASE("tagged_union: move constructor") {
    icing::tagged_union<int, double, std::string> u1{std::string("hello")};
    icing::tagged_union<int, double, std::string> u2{std::move(u1)};
    CHECK(u2.tag() == 2);
    CHECK(u2.as<std::string>() == "hello");
}

TEST_CASE("tagged_union: move assignment") {
    icing::tagged_union<int, double, std::string> u1{std::string("hello")};
    icing::tagged_union<int, double, std::string> u2{42};
    u2 = std::move(u1);
    CHECK(u2.tag() == 2);
    CHECK(u2.as<std::string>() == "hello");
}

TEST_CASE("tagged_union: assignment from int") {
    icing::tagged_union<int, double, std::string> u{std::string("hello")};
    u = 42;
    CHECK(u.tag() == 0);
    CHECK(u.as<int>() == 42);
}

TEST_CASE("tagged_union: assignment from double") {
    icing::tagged_union<int, double, std::string> u{42};
    u = 3.14;
    CHECK(u.tag() == 1);
    CHECK(u.as<double>() == doctest::Approx(3.14));
}

TEST_CASE("tagged_union: assignment from string") {
    icing::tagged_union<int, double, std::string> u{42};
    u = std::string("hello");
    CHECK(u.tag() == 2);
    CHECK(u.as<std::string>() == "hello");
}

TEST_CASE("tagged_union: non-const as()") {
    icing::tagged_union<int, double, std::string> u{42};
    u.as<int>() = 100;
    CHECK(u.as<int>() == 100);
}

TEST_CASE("tagged_union: handles different sized types") {
    struct small { char c; };
    struct large { char buffer[128]; };

    icing::tagged_union<small, large> u1{small{'a'}};
    CHECK(u1.tag() == 0);
    CHECK(u1.as<small>().c == 'a');

    icing::tagged_union<small, large> u2{large{}};
    CHECK(u2.tag() == 1);
}

TEST_CASE("tagged_union: proper alignment") {
    struct alignas(16) aligned_type { int x; };
    struct normal_type { int x; };

    icing::tagged_union<normal_type, aligned_type> u{aligned_type{42}};
    CHECK(u.tag() == 1);
    CHECK(u.as<aligned_type>().x == 42);
    CHECK(reinterpret_cast<std::uintptr_t>(&u.as<aligned_type>()) % 16 == 0);
}

struct destructor_test {
    static int count;
    destructor_test() { ++count; }
    ~destructor_test() { --count; }
    destructor_test(destructor_test const&) { ++count; }
    destructor_test(destructor_test&&) noexcept { ++count; }
};

int destructor_test::count = 0;

TEST_CASE("tagged_union: destructor is called") {
    destructor_test::count = 0;
    {
        icing::tagged_union<int, destructor_test> u{destructor_test{}};
        CHECK(destructor_test::count == 1);
    }
    CHECK(destructor_test::count == 0);
}

TEST_CASE("tagged_union: destructor is called on reassignment") {
    destructor_test::count = 0;
    {
        icing::tagged_union<int, destructor_test> u{destructor_test{}};
        CHECK(destructor_test::count == 1);
        u = 42;
        CHECK(destructor_test::count == 0);
    }
    CHECK(destructor_test::count == 0);
}

#endif // ICING_ENABLE_TEST
