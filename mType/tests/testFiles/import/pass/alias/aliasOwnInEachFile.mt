// The same alias names different symbols in two files of a program.
import { ShapeError as Crate } from "shapes.mt";
import { Holder } from "reexporter.mt";

Object o = new Crate("mine");
print(o isClassOf Crate);
print(new Holder().made());
print(((Crate) o).getMessage());
