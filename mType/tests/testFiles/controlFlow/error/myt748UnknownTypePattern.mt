// MYT-748: the case never matched.
Object o = new int[1];
match (o) { case Missing m -> print("missing"); default -> print("no"); }
