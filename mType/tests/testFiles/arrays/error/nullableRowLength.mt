// MYT-749 error: the length of a row that may be null.
int[]?[] rows = [[1, 2], null];
print(rows[0].length);
