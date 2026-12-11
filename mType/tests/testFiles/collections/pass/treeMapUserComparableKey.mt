// MYT-587: a user class that implements Comparable as the key of
// TreeMap::natural; keys the comparator calls equal are one key (put
// replaces the value), and a user key ordered by Comparators::comparing.
import * from "../../lib/collections/TreeMap.mt";
import * from "../../lib/functional/Comparators.mt";
import * from "../../lib/interfaces/Comparable.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

class Version implements Comparable<Version> {
    public int major;
    public int minor;
    constructor(int major, int minor) { this.major = major; this.minor = minor; }
    public function compareTo(Version other): int {
        if (this.major != other.major) { return this.major - other.major; }
        return this.minor - other.minor;
    }
    public function toString(): string { return this.major + "." + this.minor; }
}

class City {
    public string name;
    public Int population;
    constructor(string name, int population) { this.name = name; this.population = new Int(population); }
    public function toString(): string { return this.name; }
}

TreeMap<Version, String> releases = TreeMap::natural<Version, String>();
releases.put(new Version(2, 0), "two");
releases.put(new Version(1, 10), "one-ten");
releases.put(new Version(1, 2), "one-two");
releases.put(new Version(1, 10), "one-ten again");
print(releases.toString() + " size " + releases.size());
print("floor 1.5: " + releases.floorKey(new Version(1, 5)) + ", get 1.10: " + releases.get(new Version(1, 10)));

TreeMap<City, Int> byPopulation = new TreeMap<City, Int>(Comparators::comparing<City, Int>(c -> c.population));
byPopulation.put(new City("Oslo", 700), 1);
byPopulation.put(new City("Tokyo", 14000), 2);
byPopulation.put(new City("Reykjavik", 140), 3);
print("by population: " + byPopulation.keys().toString());

// Expected output:
// {1.2=one-two, 1.10=one-ten again, 2.0=two} size 3
// floor 1.5: 1.2, get 1.10: one-ten again
// by population: [Reykjavik, Oslo, Tokyo]
