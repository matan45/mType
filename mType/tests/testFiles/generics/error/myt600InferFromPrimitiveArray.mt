// MYT-600: type arguments are objects, so `T[]` against `int[]` binds nothing
// and T cannot be inferred.

function <T> countAll(T[] items): int {
    return items.length;
}

int[] xs = new int[3];
print(countAll(xs));
