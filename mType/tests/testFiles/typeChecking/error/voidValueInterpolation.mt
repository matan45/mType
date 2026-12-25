// MYT-748 error: a call to a void function has no value, here as a part of an
// interpolated string.
function quiet(): void { print("ran"); }

string s = $"got {quiet()}";
print(s);
