// MYT-748 error: a call to a void function has no value, here as the
// operand of throw (it failed only at run time).
function quiet(): void { print("ran"); }

throw quiet();
