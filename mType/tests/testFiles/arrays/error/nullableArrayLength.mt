// MYT-749 error: the length of an array that may be null.
int[]? row = null;
function find(): int[]? { return row; }
int[]? found = find();
print(found.length);
