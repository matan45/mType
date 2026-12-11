import * from "../exceptions/IllegalArgumentException.mt";

// Random: pseudo-random numbers.
//
// The static methods draw from the runtime's generator (not seedable).
// MYT-588: an instance is a SEEDED generator (a linear congruential
// generator), so a sequence can be repeated: new Random(42) always yields the
// same numbers, which Collections::shuffle uses for a deterministic shuffle.
public class Random {
    private int state;

    // Seeded from the runtime's generator.
    public constructor() {
        this.state = __random_nextInt(0, 2147483647);
    }

    public constructor(int seed) {
        this.state = seed % 2147483648;
        if (this.state < 0) {
            this.state = this.state + 2147483648;
        }
    }

    public static function nextInt(int min, int max): int {
        return __random_nextInt(min, max);
    }

    public static function nextFloat(float min, float max): float {
        return __random_nextFloat(min, max);
    }

    // The next number of this generator's sequence, in [0, bound).
    public function nextBelow(int bound): int {
        if (bound <= 0) {
            throw new IllegalArgumentException("Random.nextBelow: bound must be positive, was " + bound);
        }
        this.state = (this.state * 1103515245 + 12345) % 2147483648;
        return (this.state / 65536) % bound;
    }
}
