// MYT-752 (1): no primitive is a T, which is always an object type.
function <T> five(T value): T {
    T number = 5;
    return number;
}

print(five<Object>(new Object()) != null);
