// MYT-748: also of an array.
Object o = new int[1];
match (o) { case Missing[] m -> print("missing"); default -> print("no"); }
