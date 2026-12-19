// MYT-649: an array is not a string element.
string[] names = ["a"];
names[0] = [1, 2];
print(names[0]);

// Expected error: Type mismatch: cannot assign array to string
