// Error: MYT-545 — @Script needs a class body (lifecycle hooks); an
// interface cannot carry it.
@Script
interface Behaviour {
    function onUpdate(float deltaTime): void;
}

print("unreachable");
