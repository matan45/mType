// A program without any await: blockOn alone starts the event loop.

print("one");
blockOn(delay(3));
print("two");
delay(3);
print("three");
