// Test array casting with mixed null and non-null elements
// Demonstrates safe handling of null values during type casting

class Entity {
    public int id;
}

class Player extends Entity {
    public string name;

    constructor(int playerId, string playerName) {
        id = playerId;
        name = playerName;
    }
}


function testArrayWithNullElements(): void {
    print("Testing array casting with null elements");

    // Create Entity array and populate with Player instances (and nulls)
    // Individual element assignment allows upcasting Player -> Entity
    Entity?[] entities = new Entity?[5];
    entities[0] = new Player(1, "Alice");
    entities[1] = null;  // Null element
    entities[2] = new Player(3, "Bob");
    entities[3] = null;  // Null element
    entities[4] = new Player(5, "Charlie");

    print("Array length: " + entities.length);

    // Iterate and check for null
    for (int i = 0; i < entities.length; i = i + 1) {
        Entity? entity = entities[i];
        if (entity == null) {
            print("Entity at index " + i + ": null");
        } else {
            print("Entity at index " + i + " id: " + entity.id);
        }
    }

    // Safe downcast of non-null elements
    Entity? entity0 = entities[0];
    if (entity0 != null) {
        Player p = (Player)entity0;
        print("Player 0 name: " + p.name);
    }

    Entity? entity2 = entities[2];
    if (entity2 != null) {
        Player p = (Player)entity2;
        print("Player 2 name: " + p.name);
    }

    Entity? entity4 = entities[4];
    if (entity4 != null) {
        Player p = (Player)entity4;
        print("Player 4 name: " + p.name);
    }

    print("Array with null elements casting completed");
}

testArrayWithNullElements();
