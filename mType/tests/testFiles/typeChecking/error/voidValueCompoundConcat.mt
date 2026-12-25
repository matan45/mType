// MYT-748 error: a call to a void function has no value, here as the
// value of +=.
function quiet(): void { print("ran"); }

string s = "got ";
s += quiet();
print(s);
