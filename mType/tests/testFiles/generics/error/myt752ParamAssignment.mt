// MYT-752 (1): two type parameters are two types.
function <T, U> second(T first, U other): T {
    first = other;
    return first;
}

print(second<Object, Object>(new Object(), new Object()) != null);
