// The value of an assignment is null when what was stored is.
class Note {}
Note? maybe = new Note();
Note note = (maybe = null);
print("never");
