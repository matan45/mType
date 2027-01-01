// MYT-698 follow-up: of a long chain of causes the report has the nearest ones
// and the one it began with.
import * from "../../lib/exceptions/Exception.mt";

Exception last = new Exception("step 0");
for (int i = 1; i <= 30; i++) { last = new Exception("step " + i, last); }

throw last;
