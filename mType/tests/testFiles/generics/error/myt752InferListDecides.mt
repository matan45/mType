// MYT-752 (6): the list says that T is Dog; the Cat cannot change that.
import * from "../../lib/collections/ArrayList.mt";

class Animal { public constructor() { } }
class Dog extends Animal { public constructor() : super() { } }
class Cat extends Animal { public constructor() : super() { } }

function <T> addTo(List<T> list, T item): int { list.add(item); return list.size(); }

ArrayList<Dog> dogs = new ArrayList<Dog>();
addTo(dogs, new Cat());
