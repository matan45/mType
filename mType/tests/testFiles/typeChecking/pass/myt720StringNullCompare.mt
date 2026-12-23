// MYT-720: comparing a string with null stays legal; it is never null.
string s;
string t = "x";
print(s == null);
print(t != null);
