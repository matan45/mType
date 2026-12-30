// MYT-720: null does not go into a primitive, `string` included.
function name(bool c): string { return c ? "a" : null; }

print(name(false));
