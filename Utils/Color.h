#pragma once

#include <cstdint>

namespace Utils
{
    // RGBA components normally use the [0, 1] range; clamping is explicit.
    class Color
    {
    public:
        float r = 0.0f;
        float g = 0.0f;
        float b = 0.0f;
        float a = 1.0f;

        constexpr Color() = default;

        constexpr Color(float r, float g, float b, float a = 1.0f)
            : r(r), g(g), b(b), a(a)
        {
        }

        static constexpr Color FromRGBA8(std::uint8_t r, std::uint8_t g,
            std::uint8_t b, std::uint8_t a = 255)
        {
            return { r / 255.0f, g / 255.0f, b / 255.0f, a / 255.0f };
        }

        constexpr Color WithAlpha(float alpha) const
        {
            return { r, g, b, alpha };
        }

        constexpr Color Clamped() const
        {
            return { Clamp01(r), Clamp01(g), Clamp01(b), Clamp01(a) };
        }

        // t = 0 returns from, t = 1 returns to. Values outside [0, 1] extrapolate.
        static constexpr Color Lerp(const Color& from, const Color& to, float t)
        {
            return {
                from.r + (to.r - from.r) * t,
                from.g + (to.g - from.g) * t,
                from.b + (to.b - from.b) * t,
                from.a + (to.a - from.a) * t
            };
        }

    private:
        static constexpr float Clamp01(float value)
        {
            return value < 0.0f ? 0.0f : (value > 1.0f ? 1.0f : value);
        }
    };

    namespace Colors
    {
        inline constexpr Color White{ 1.0f, 1.0f, 1.0f, 1.0f };
        inline constexpr Color Yellow{ 1.0f, 0.8f, 0.2f, 1.0f };
        inline constexpr Color Red{ 1.0f, 0.35f, 0.35f, 1.0f };
    }
}
