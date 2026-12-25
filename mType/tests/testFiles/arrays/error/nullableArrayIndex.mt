// MYT-749 error: an element of an array that may be null.
int[]? row = null;
function find(): int[]? { return row; }
int[]? found = find();
print(found[0]);
