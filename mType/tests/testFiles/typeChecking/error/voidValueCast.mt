// MYT-748 error: a call to a void function has no value, here as the
// operand of a cast.
function quiet(): void { print("ran"); }

Object? o = (Object) quiet();
print(o == null);
