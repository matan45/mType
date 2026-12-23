// MYT-720: null does not go into a primitive, `string` included.
function show(string s): void { print(s); }

bool c = true;
show(c ? "a" : (c ? null : "b"));
