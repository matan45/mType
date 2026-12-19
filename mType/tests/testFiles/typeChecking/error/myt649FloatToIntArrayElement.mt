// MYT-649: no implicit narrowing into an int[] element (the element kept the float).
int[] counts = [1];
counts[0] = 2.5;
print(counts[0]);

// Expected error: Type mismatch: cannot assign float to int
