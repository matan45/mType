// MYT-748 error: a call to a void function has no value, here as the
// condition of an if.
function quiet(): void { print("ran"); }

if (quiet()) { print("yes"); } else { print("no"); }
