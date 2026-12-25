// MYT-749 error: a loop over an array that may be null.
function find(): int[]? { return null; }
for (int x : find()) { print(x); }
