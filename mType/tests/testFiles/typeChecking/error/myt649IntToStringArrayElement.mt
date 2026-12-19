// MYT-649: a primitive element takes the rule of a variable of its type:
// an int is not a string (the element held the int).
string[] names = ["a"];
names[0] = 5;
print(names[0]);

// Expected error: Type mismatch: cannot assign int to string
