interface Change { function apply(int by): void; }
final int total = 0;
Change change = by -> total = by;
change.apply(1);
