// Orders of a shop: repositories with a generic base class, streams, nested
// maps and comparators.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";
import * from "../../lib/interfaces/List.mt";
import * from "../../lib/interfaces/Map.mt";
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/collections/HashMap.mt";
import * from "../../lib/collections/TreeMap.mt";
import * from "../../lib/functional/Comparators.mt";
import * from "../../lib/stream/Collectors.mt";

abstract class Entity {
    protected Int id;
    public constructor(Int id) { this.id = id; }
    public function getId(): Int { return this.id; }
}

class User extends Entity {
    private String name;
    public constructor(Int id, String name) : super(id) { this.name = name; }
    public function getName(): String { return this.name; }
}

class Line {
    public String article;
    public int count;
    public constructor(String article, int count) { this.article = article; this.count = count; }
}

class Order extends Entity {
    private User user;
    private List<Line> lines;
    public constructor(Int id, User user) : super(id) {
        this.user = user;
        this.lines = new ArrayList<Line>();
    }
    public function add(String article, int count): Order {
        this.lines.add(new Line(article, count));
        return this;
    }
    public function getLines(): List<Line> { return this.lines; }
    public function getUser(): User { return this.user; }
    public function total(): int { return this.lines.stream().sumInt(line -> line.count); }
}

interface Repository<K, V> {
    function save(V value): V;
    function find(K key): V?;
    function all(): List<V>;
}

abstract class EntityRepository<V extends Entity> implements Repository<Int, V> {
    protected Map<Int, V> data = new TreeMap<Int, V>(Comparators::naturalOrder<Int>());
    public function save(V value): V { this.data.put(value.getId(), value); return value; }
    public function find(Int key): V? { return this.data.get(key); }
    public function all(): List<V> { return this.data.values(); }
}

class Users extends EntityRepository<User> {
    public constructor() { }
    public function named(String name): User? {
        for (User user : this.all()) {
            if (user.getName().equals(name)) { return user; }
        }
        return null;
    }
}

class Orders extends EntityRepository<Order> {
    public constructor() { }
    public function of(User user): List<Order> {
        return this.all().stream().filter(o -> o.getUser().getId() == user.getId())
            .collect(Collectors::toList<Order>());
    }
}

Users users = new Users();
Orders orders = new Orders();
User ann = users.save(new User(1, "Ann"));
User bob = users.save(new User(2, "Bob"));
orders.save(new Order(10, ann).add("pen", 2).add("ink", 3));
orders.save(new Order(11, bob).add("pen", 1));
orders.save(new Order(12, ann).add("cup", 9));

print(orders.of(ann).size());
for (Order order : orders.of(ann)) { print(order.getId() + ": " + order.total()); }
User? found = users.named("Bob");
if (found != null) { print(found.getId()); }
print(users.find(7) == null);

Map<String, Int> sold = new HashMap<String, Int>();
for (Order order : orders.all()) {
    for (Line line : order.getLines()) {
        sold.put(line.article, sold.getOrDefault(line.article, 0) + line.count);
    }
}
print(sold.get("pen"));
print(sold.get("mug"));

Repository<Int, User> everyone = users;
for (User user : everyone.all()) { print(user.getName()); }

Map<String, Map<String, List<Int>>> nested = new HashMap<String, Map<String, List<Int>>>();
nested.computeIfAbsent("a", k -> new HashMap<String, List<Int>>()).computeIfAbsent("b", k -> new ArrayList<Int>()).add(3);
print(nested);

List<List<Int>> grid = new ArrayList<List<Int>>();
for (int i = 0; i < 3; i++) {
    List<Int> row = new ArrayList<Int>();
    for (int j = 0; j < 3; j++) { row.add(i * j); }
    grid.add(row);
}
print(grid.get(2).get(2) + 1);
print(grid.stream().flatMap<Int>(row -> row.stream()).reduce(0, (a, b) -> a + b));

// Expected output:
// 2
// 10: 5
// 12: 9
// 2
// true
// 3
// null
// Ann
// Bob
// {a={b=[3]}}
// 5
// 9
