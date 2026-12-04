// MYT-611: a float in a row of an int[][] literal is an error (no narrowing).
// The literal used to be typed int[][] from its first row and accepted.
int[][] g = [[1, 2], [3.5]];
print("unreachable");
