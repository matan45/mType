// Test: a builtin native's int result does not go into a string (it did,
// silently, and the string held an int).
string s = "abc";
string t = strLength(s);
print(t);
