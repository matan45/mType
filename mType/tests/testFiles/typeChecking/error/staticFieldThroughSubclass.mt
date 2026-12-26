// MYT-749 error: a static field that is named through a subclass has the type
// of its declaration; it had none, and the int went into the string.
class Counter { public static int total = 1; }
class LoudCounter extends Counter { }
string text = LoudCounter::total;
print(text);
