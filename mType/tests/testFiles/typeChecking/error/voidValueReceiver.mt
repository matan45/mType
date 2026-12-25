// MYT-748 error: a call to a void function has no value, here as the
// receiver of a call.
function quiet(): void { print("ran"); }

quiet().toString();
