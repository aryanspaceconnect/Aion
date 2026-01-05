#include <cstdint>
#include <vector>
#include <cmath>
#include <algorithm>

namespace Aion {
namespace Math {

// A point in N-dimensional space
struct Point {
    std::vector<uint32_t> coordinates;
};

class SpaceFillingCurve {
public:
    // Convert 2D coordinates (x, y) to a 1D Hilbert index
    // Simplified for demonstration: Order N=16 (Grid size 65536 x 65536)
    static uint64_t hilbert_2d(uint32_t x, uint32_t y) {
        uint64_t d = 0;
        uint32_t s = 65536 / 2; // Start with half the dimension size

        while (s > 0) {
            uint32_t rx = (x & s) > 0;
            uint32_t ry = (y & s) > 0;

            d += s * s * ((3 * rx) ^ ry);
            rot(s, x, y, rx, ry);

            s /= 2;
        }
        return d;
    }

    // Z-Order Curve (Morton Code) - Faster but less locality than Hilbert
    // Interleaves bits of x and y.
    static uint64_t z_order_2d(uint32_t x, uint32_t y) {
        return split_by_3(x) | (split_by_3(y) << 1);
    }

    // Convert arbitrary N-dimensional point to 1D index using Z-Order
    // This scales to "Infinite" dimensions by interleaving bits from all coords
    static uint64_t map_nd_to_1d(const Point& p) {
        uint64_t index = 0;
        int bits = 64; // Limit for uint64
        int dim = p.coordinates.size();

        for (int i = 0; i < bits / dim; i++) {
            for (int d = 0; d < dim; d++) {
                uint64_t bit = (p.coordinates[d] >> i) & 1;
                index |= (bit << (i * dim + d));
            }
        }
        return index;
    }

private:
    // Helper to rotate/flip the quadrant for Hilbert
    static void rot(uint32_t n, uint32_t& x, uint32_t& y, uint32_t rx, uint32_t ry) {
        if (ry == 0) {
            if (rx == 1) {
                x = n - 1 - x;
                y = n - 1 - y;
            }
            std::swap(x, y);
        }
    }

    // Helper for Z-Order: spreads bits. 00001111 -> 01010101 (simplified)
    // This specific implementation is a placeholder for the bit-twiddling magic
    static uint64_t split_by_3(uint32_t a) {
        uint64_t x = a & 0x1fffff; // mask 21 bits
        x = (x | x << 32) & 0x1f00000000ffff;
        x = (x | x << 16) & 0x1f0000ff0000ff;
        x = (x | x << 8)  & 0x100f00f00f00f00f;
        x = (x | x << 4)  & 0x10c30c30c30c30c3;
        x = (x | x << 2)  & 0x1249249249249249;
        return x;
    }
};

} // namespace Math
} // namespace Aion
