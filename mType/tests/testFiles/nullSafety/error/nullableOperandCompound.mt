import { Int } from "../../lib/primitives/Int.mt";
Int? n = new Int(1);
function find(): Int? { return null; }
n = find();
n += 1;
