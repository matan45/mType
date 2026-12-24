interface Change { function apply(string by): void; }
int total = 0;
Change change = by -> total = by;
change.apply("a");
