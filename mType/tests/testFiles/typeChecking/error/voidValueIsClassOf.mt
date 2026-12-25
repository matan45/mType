// MYT-748 error: a call to a void function has no value, here as the
// left side of isClassOf.
function quiet(): void { print("ran"); }

print(quiet() isClassOf Object);
