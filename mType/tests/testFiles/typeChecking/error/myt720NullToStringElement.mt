// MYT-720: null does not go into a primitive, `string` included.
string[] names = ["a"];
names[0] = null;
print(names[0]);
