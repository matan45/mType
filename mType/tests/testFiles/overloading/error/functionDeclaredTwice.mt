// MYT-742: the second declaration used to replace the first silently.
function size(int n): int { return n; }
function size(int m): string { return "other"; }

print(size(1));
