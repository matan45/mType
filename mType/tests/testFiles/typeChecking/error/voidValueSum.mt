// MYT-748 error: a call to a void function has no value, here as the
// operand of an arithmetic operator (it failed only at run time).
function quiet(): void { print("ran"); }

print(1 + quiet());
