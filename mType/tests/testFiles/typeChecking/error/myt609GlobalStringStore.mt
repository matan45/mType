// MYT-609: a store to a global is checked against the global's declared
// type: `int g = 1; g = "s";` used to compile and print s.
int g = 1;
g = "s";
print(g);
