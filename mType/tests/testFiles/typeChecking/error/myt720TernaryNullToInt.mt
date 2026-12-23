// MYT-720: null does not go into a primitive, `string` included.
bool c = true;
int n = c ? null : 1;
print(n);
