#pragma once

#include <cstdint>
#include <cstring>

namespace smlt {
class half {
    /* Basic implementation of half-floats until C++23 is widely supported */

public:
    half() :
        data_(0) {}

    half(const float v) :
        data_(float_to_half(v)) {}

    operator float() const {
        return half_to_float(data_);
    }

    half operator*(const half& rhs) const {
        return half_to_float(data_) * half_to_float(rhs.data_);
    }

    half operator/(const half& rhs) const {
        return half_to_float(data_) / half_to_float(rhs.data_);
    }

    half operator+(const half& rhs) const {
        return half_to_float(data_) + half_to_float(rhs.data_);
    }

    half operator-(const half& rhs) const {
        return half_to_float(data_) - half_to_float(rhs.data_);
    }

    half& operator+=(const half& rhs) {
        if(this == &rhs) {
            return *this;
        }

        *this = *this + rhs;
        return *this;
    }

    half& operator-=(const half& rhs) {
        if(this == &rhs) {
            return *this;
        }

        *this = *this - rhs;
        return *this;
    }

    half& operator*=(const half& rhs) {
        if(this == &rhs) {
            return *this;
        }

        *this = *this * rhs;
        return *this;
    }

    half& operator/=(const half& rhs) {
        if(this == &rhs) {
            return *this;
        }

        *this = *this / rhs;
        return *this;
    }

    const uint16_t* data() const {
        return &data_;
    }

    /* Constructs a half directly from its raw IEEE-754 binary16 bit
     * pattern, e.g. when decoding one straight out of a file/buffer rather
     * than converting down from an existing float. */
    static half from_bits(uint16_t bits) {
        half h;
        h.data_ = bits;
        return h;
    }

private:
    uint16_t data_;

    /* Hide a bit pattern from the compiler's floating-point analysis.
     *
     * With -ffast-math (which enables -ffinite-math-only) Clang/GCC are
     * allowed to assume that no NaN/Inf values exist. When converting a
     * float to half, they can therefore treat the infinity branch below as
     * dead code and fold infinities to NaNs. Laundering the extracted bits
     * prevents that without adding any instructions. */
    static inline uint32_t launder_u32(uint32_t value) {
#if (defined(__clang__) || defined(__GNUC__)) && !defined(_MSC_VER)
        __asm__ volatile("" : "+r"(value));
#endif
        return value;
    }

    static uint16_t float_to_half(const float a) {
        uint32_t ia;
        std::memcpy(&ia, &a, sizeof(ia));
        ia = launder_u32(ia);

        uint16_t ir;

        ir = (ia >> 16) & 0x8000;
        if((ia & 0x7f800000) == 0x7f800000) {
            if((ia & 0x7fffffff) == 0x7f800000) {
                ir |= 0x7c00; /* infinity */
            } else {
                ir |= 0x7e00 | ((ia >> (24 - 11)) & 0x1ff); /* NaN, quietened */
            }
        } else if((ia & 0x7f800000) >= 0x33000000) {
            int shift = (int)((ia >> 23) & 0xff) - 127;
            if(shift > 15) {
                ir |= 0x7c00; /* infinity */
            } else {
                ia = (ia & 0x007fffff) | 0x00800000; /* extract mantissa */
                if(shift < -14) {                    /* denormal */
                    ir |= ia >> (-1 - shift);
                    ia = ia << (32 - (-1 - shift));
                } else { /* normal */
                    ir |= ia >> (24 - 11);
                    ia = ia << (32 - (24 - 11));
                    ir = ir + ((14 + shift) << 10);
                }
                /* IEEE-754 round to nearest of even */
                if((ia > 0x80000000) || ((ia == 0x80000000) && (ir & 1))) {
                    ir++;
                }
            }
        }
        return ir;
    }

    static float half_to_float(const uint16_t h) {
        uint32_t sign = (h & 0x8000) << 16;
        uint32_t exponent = ((h >> 10) & 0x1F);
        uint32_t mantissa = (h & 0x3FF);

        if(exponent == 0) {
            if(mantissa == 0) {
                float result; std::memcpy(&result, &sign, sizeof(result)); return result; // Zero
            } else {
                // Subnormal
                while((mantissa & 0x400) == 0) {
                    mantissa <<= 1;
                    exponent--;
                }
                exponent++;
                mantissa &= ~0x400;
            }
        } else if(exponent == 31) {
            uint32_t tmp = (sign | 0x7F800000 | (mantissa << 13));
            tmp = launder_u32(tmp);
            float result; std::memcpy(&result, &tmp, sizeof(result)); return result; // Inf or NaN
        }

        exponent = exponent + (127 - 15);
        mantissa = mantissa << 13;

        uint32_t f_bits = sign | (exponent << 23) | mantissa;
        f_bits = launder_u32(f_bits);
        float result; std::memcpy(&result, &f_bits, sizeof(result)); return result;
    }
};

} // namespace smlt
