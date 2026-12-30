// MYT-735: an array read before it is assigned is a compile error; it was a
// null array at run time.
print("Testing uninitialized array access");

// Declare array variable but don't initialize
int[] uninitializedArray;

// Attempting to access length should cause error
print("Length: " + uninitializedArray.length);

print("This should not be reached");
