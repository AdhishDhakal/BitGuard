#include "error_injector.hpp"

#include <limits>

namespace bitguard::error_injector
{

    namespace
    {

        constexpr std::uint32_t ZERO_SEED_REPLACEMENT = 0x6D2B79F5U;
        constexpr unsigned BITS_PER_BYTE = 8U;
        constexpr double RNG_RANGE = 4294967296.0;

        std::uint64_t make_flip_threshold(double ber) noexcept
        {
            if (!(ber > 0.0))
            {
                return 0;
            }
            if (ber >= 1.0)
            {
                return 1ULL << 32U;
            }
            return static_cast<std::uint64_t>(ber * RNG_RANGE);
        }

        std::size_t next_below(Xorshift32 &rng, std::size_t bound) noexcept
        {
            const std::uint64_t value = (static_cast<std::uint64_t>(rng.next()) << 32U) | static_cast<std::uint64_t>(rng.next());
            return static_cast<std::size_t>(value % static_cast<std::uint64_t>(bound));
        }

    }

    Xorshift32::Xorshift32(std::uint32_t seed) noexcept
        : state_(seed == 0U ? ZERO_SEED_REPLACEMENT : seed) {}

    std::uint32_t Xorshift32::next() noexcept
    {
        state_ ^= state_ << 13U;
        state_ ^= state_ >> 17U;
        state_ ^= state_ << 5U;
        return state_;
    }

    void flip_bit(Bytes &data, std::size_t bit_index) noexcept
    {
        const std::size_t byte_index = bit_index / BITS_PER_BYTE;
        if (byte_index >= data.size())
        {
            return;
        }

        const unsigned bit_in_byte = static_cast<unsigned>(bit_index % BITS_PER_BYTE);
        data[byte_index] ^= static_cast<std::uint8_t>(0x80U >> bit_in_byte);
    }

    std::size_t flip_random(Bytes &data, double ber, Xorshift32 &rng) noexcept
    {
        const std::uint64_t threshold = make_flip_threshold(ber);
        if (threshold == 0U)
        {
            return 0;
        }

        std::size_t flips = 0;
        for (std::size_t byte_index = 0; byte_index < data.size(); ++byte_index)
        {
            for (unsigned bit_in_byte = 0; bit_in_byte < BITS_PER_BYTE; ++bit_in_byte)
            {
                const std::uint64_t value = static_cast<std::uint64_t>(rng.next());
                if (value < threshold)
                {
                    data[byte_index] ^= static_cast<std::uint8_t>(0x80U >> bit_in_byte);
                    ++flips;
                }
            }
        }
        return flips;
    }

    bool flip_two_in_block(Bytes &data, std::size_t block_bits, Xorshift32 &rng) noexcept
    {
        if (block_bits < 2U || data.empty())
        {
            return false;
        }
        if (data.size() > std::numeric_limits<std::size_t>::max() / BITS_PER_BYTE)
        {
            return false;
        }

        const std::size_t total_bits = data.size() * BITS_PER_BYTE;
        const std::size_t block_count = total_bits / block_bits;
        if (block_count == 0U)
        {
            return false;
        }

        const std::size_t block = next_below(rng, block_count);
        const std::size_t first = next_below(rng, block_bits);
        std::size_t second = next_below(rng, block_bits - 1U);
        if (second >= first)
        {
            ++second;
        }

        const std::size_t block_start = block * block_bits;
        flip_bit(data, block_start + first);
        flip_bit(data, block_start + second);
        return true;
    }

}