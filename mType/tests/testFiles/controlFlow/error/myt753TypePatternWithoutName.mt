// MYT-753: a type pattern needs a name for the value.
Object o = new int[3];
match (o) { case int[] -> print("ints"); default -> print("no"); }
