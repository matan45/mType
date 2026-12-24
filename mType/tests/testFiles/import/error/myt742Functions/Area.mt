// MYT-742: two overloads of one function.
function area(int side): int { return side * side; }
function area(string side): int { return 0; }
