// MYT-749 error: a row that may be null, stepped.
int[]?[] rows = [[1, 2], null];
rows[0][1]++;
