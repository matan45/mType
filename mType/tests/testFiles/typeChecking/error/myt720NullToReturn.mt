// MYT-720: null does not go into a primitive, `string` included.
function name(): string { return null; }

print(name());
