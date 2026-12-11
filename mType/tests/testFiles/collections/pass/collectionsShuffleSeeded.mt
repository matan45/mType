// MYT-588 AC5: Collections::shuffle with a seeded Random is deterministic:
// the same seed gives the same order twice, a permutation of the input.
import * from "../../lib/utils/Collections.mt";
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/math/Random.mt";
import * from "../../lib/primitives/Int.mt";

function shuffled(int seed): ArrayList<Int> {
    ArrayList<Int> xs = new ArrayList<Int>();
    for (int i = 0; i < 10; i = i + 1) { xs.add(i); }
    Collections::shuffle<Int>(xs, new Random(seed));
    return xs;
}

ArrayList<Int> a = shuffled(42);
ArrayList<Int> b = shuffled(42);
ArrayList<Int> c = shuffled(7);
int sum = 0;
for (Int x : a) { sum = sum + x.getValue(); }
print("same seed, same order: " + a.equals(b) + "; other seed differs: " + !a.equals(c));
print("still a permutation: size " + a.size() + " sum " + sum + " contains 9 " + a.contains(9));
print("seed 42: " + a.toString());

// Expected output:
// same seed, same order: true; other seed differs: true
// still a permutation: size 10 sum 45 contains 9 true
// seed 42: [0, 7, 4, 9, 3, 6, 2, 8, 5, 1]
