///-----------------------------------------------------------------------------
/// MarineTelematics Template Library - (c) 2025 Marine Telematics
///-----------------------------------------------------------------------------
///
/// @file utility.h
/// @author Gabriel Novalski (gabriel@marinetelematics.com.br)
/// @date 01-02-2026
///
///-----------------------------------------------------------------------------

#ifndef MTL_UTILITY_H
#define MTL_UTILITY_H

#include <span>
#include <cstdint>
#include <type_traits>
#include <utility>

namespace mtl
{
/// @brief Base of the builder a class hands out while it is being configured: the object stays out of
/// reach until `setup()`, which runs `T::setup(args...)` and returns it.
/// @note The derived builder carries the configuration methods and reaches the object through `object()`.
/// `T` keeps its `setup()` private and declares `friend class mtl::builder_object<T>`.
///
/// @code
/// class adc
/// {
///     public:
///     class builder : public mtl::builder_object<adc>
///     {
///         public:
///         using builder_object::builder_object;
///
///         auto with_bus(spi &bus) -> builder &
///         {
///             this->object()._bus = &bus;
///             return *this;
///         }
///     };
///
///     static auto create() -> builder;
///
///     private:
///     friend class mtl::builder_object<adc>;
///     void setup();
///
///     spi *_bus = nullptr;
/// };
///
/// adc &ready = adc::create().with_bus(bus).setup();
/// @endcode
template<typename T>
class builder_object
{
    public:
    constexpr explicit builder_object(T &obj)
        : _obj{&obj}
    {
    }

    template<typename... Args>
    constexpr auto setup(Args &&...args) -> T &
    {
        this->_obj->setup(std::forward<Args>(args)...);
        return *this->_obj;
    }

    protected:
    constexpr auto object() -> T &
    {
        return *this->_obj;
    }

    private:
    T *_obj;
};

/// @brief Support macro to create "method chaining" functions in the format 'with_name(type value) -> builder<T> &'.
#define MTL_BUILDER_OBJECT_WITH(name, type, member)         \
    auto with_##name(type const value) -> decltype(*this) & \
    {                                                       \
        this->object().member = value;                      \
        return *this;                                       \
    }

/// @brief Runs a callable object at the end of the scope.
/// @note This class is menat to be used by `mtl::defer`
template<typename Fn>
struct final_action
{
    static_assert(std::is_invocable_v<Fn>, "Fn must be invocable");

    Fn f;
    ~final_action() { f(); }
};

/// @brief Runs a callable object at the end of the scope of the calle.
///
/// @code
/// static mutex<int> _mutex_obj;
/// void increment_mutex_val()
/// {
///     _mutex_obj.lock();
///     auto _ = mtl::defer([&] { _mutex_obj.unlock(); })
/// 
///     return _mutex_obj.with_lock([](int &val) { return ++val; });
/// }
/// @endcode
template<typename Fn, typename Ret = final_action<Fn>>
[[nodiscard]] auto defer(Fn &&f) -> Ret
{
    return {f};
}

/// @brief Converts a value into a BCD representation, useful for displays.
inline auto to_bcd(const uint8_t value) -> uint8_t
{
    const uint8_t tens  = value / 10u;
    const uint8_t units = value % 10u;
    return (uint8_t)((tens << 4u) | units);
}

/// @brief Converts a value into a BCD representation, useful for displays.
inline auto to_bcd(const uint16_t value) -> uint16_t
{
    const uint16_t thousands = value / 1000u;
    const uint16_t hundreds  = (value / 100u) % 10u;
    const uint16_t tens      = (value / 10u) % 10u;
    const uint16_t units     = value % 10u;

    return (uint16_t)((thousands << 12u) | (hundreds << 8u) | (tens << 4u) | units);
}

template<typename T>
auto as_bytes(T &obj) -> std::span<uint8_t>
{
    return {reinterpret_cast<uint8_t *>(&obj), sizeof(T)};
}

template<typename T>
auto as_bytes(const T &obj) -> std::span<const uint8_t>
{
    return {reinterpret_cast<const uint8_t *>(&obj), sizeof(T)};
}
}

#endif
