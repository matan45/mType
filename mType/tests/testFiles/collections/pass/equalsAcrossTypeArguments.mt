// MYT-741: equals of the collections compares elements, not type arguments: a
// list of animals equals a list of dogs that holds the same objects.
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/collections/LinkedList.mt";
import * from "../../lib/collections/HashSet.mt";
import * from "../../lib/collections/LinkedHashSet.mt";
import * from "../../lib/collections/HashMap.mt";
import * from "../../lib/collections/LinkedHashMap.mt";
import * from "../../lib/primitives/String.mt";

class Animal { public constructor() { } }
class Dog extends Animal { public constructor() : super() { } }

Dog rex = new Dog();
ArrayList<Animal> animals = new ArrayList<Animal>();
animals.add(rex);
LinkedList<Dog> dogs = new LinkedList<Dog>();
dogs.add(rex);
print("list " + animals.equals(dogs) + " " + dogs.equals(animals) + " " + animals.equals(new ArrayList<String>()));

HashSet<Animal> animalSet = new HashSet<Animal>();
animalSet.add(rex);
LinkedHashSet<Dog> dogSet = new LinkedHashSet<Dog>();
dogSet.add(rex);
print("set " + animalSet.equals(dogSet) + " " + dogSet.equals(animalSet));

HashMap<String, Animal> animalMap = new HashMap<String, Animal>();
animalMap.put(new String("rex"), rex);
LinkedHashMap<Object, Dog> dogMap = new LinkedHashMap<Object, Dog>();
dogMap.put(new String("rex"), rex);
print("map " + animalMap.equals(dogMap) + " " + dogMap.equals(animalMap));
