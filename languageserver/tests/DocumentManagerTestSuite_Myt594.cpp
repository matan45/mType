// MYT-594 — the missing-interface-method diagnostic counts methods inherited
// from base classes (walked by name through analysis::TypeHierarchy, with the
// base's type parameters bound from each `extends` clause), so it agrees with
// the compiler's implements-check. An inherited ABSTRACT method does not
// implement anything for a concrete class. Truly missing methods, including
// ones from a parent interface (MYT-595), are still reported.

#include "DocumentManagerTestSuite.hpp"

#include "../src/DocumentManager.hpp"
#include "TestFixtures.hpp"

#include <string>
#include <vector>

namespace mtype::lsp::test {

namespace {

// Messages of the document's MissingInterfaceMethod diagnostics.
std::vector<std::string> missingInterfaceMethods(const std::string& uri, const std::string& src) {
    auto docMgr = makeDocManager(uri, src);
    auto* doc = docMgr->getDocument(uri);
    require(doc != nullptr, "document should exist");
    std::vector<std::string> messages;
    for (const auto& d : doc->diagnostics) {
        if (d.sourceExceptionType == "MissingInterfaceMethod") messages.push_back(d.message);
    }
    return messages;
}

std::string joined(const std::vector<std::string>& messages) {
    std::string all;
    for (const auto& m : messages) all += "\n  " + m;
    return all;
}

void requireNoMissing(const std::string& uri, const std::string& src, const std::string& why) {
    const auto missing = missingInterfaceMethods(uri, src);
    require(missing.empty(), why + ", got:" + joined(missing));
}

} // namespace

void registerMyt594DocumentManagerTests(LspTestHarness& harness) {
    harness.addTest("MYT-594: a method inherited from the base class satisfies the interface", []() {
        requireNoMissing("file:///myt594_inherited.mt",
            "interface Coll<T> {\n"
            "    function size(): int;\n"
            "    function isBlank(): bool;\n"
            "}\n"
            "abstract class AbstractColl<T> implements Coll<T> {\n"
            "    public abstract function size(): int;\n"
            "    public function isBlank(): bool { return this.size() == 0; }\n"
            "}\n"
            "class ArrayColl<T> extends AbstractColl<T> implements Coll<T> {\n"
            "    public function size(): int { return 0; }\n"
            "}\n",
            "isBlank() is inherited from AbstractColl");
    });

    harness.addTest("MYT-594: an inherited method is seen with the base's type parameter renamed", []() {
        requireNoMissing("file:///myt594_renamed.mt",
            "interface Coll<E> {\n"
            "    function get(int i): E;\n"
            "}\n"
            "class AbstractColl<E> {\n"
            "    private E item;\n"
            "    public function get(int i): E { return this.item; }\n"
            "}\n"
            "class ArrayColl<T> extends AbstractColl<T> implements Coll<T> {\n"
            "}\n",
            "get(int): E from AbstractColl<E> is get(int): T in ArrayColl<T>");
    });

    harness.addTest("MYT-594: an inherited method with the wrong type is still reported", []() {
        const auto missing = missingInterfaceMethods("file:///myt594_wrong_type.mt",
            "class Animal {}\n"
            "class Plant {}\n"
            "interface Coll<E> {\n"
            "    function get(int i): E;\n"
            "}\n"
            "class PlantBox {\n"
            "    public function get(int i): Plant { return new Plant(); }\n"
            "}\n"
            "class Zoo extends PlantBox implements Coll<Animal> {\n"
            "}\n");
        require(missing.size() == 1 && missing[0].find("'get'") != std::string::npos,
            "get(int): Plant does not implement get(int): Animal, got:" + joined(missing));
    });

    harness.addTest("MYT-750: a static and a private method implement no interface method", []() {
        const auto missing = missingInterfaceMethods("file:///myt750_not_callable.mt",
            "interface Shape {\n"
            "    function area(): int;\n"
            "    function name(): string;\n"
            "    function size(): int;\n"
            "}\n"
            "class Square implements Shape {\n"
            "    public static function area(): int { return 1; }\n"
            "    private function name(): string { return \"s\"; }\n"
            "    public function size(): int { return 2; }\n"
            "}\n");
        require(missing.size() == 2 && missing[0].find("'area'") != std::string::npos &&
                    missing[1].find("'name'") != std::string::npos,
            "area() is static and name() is private, got:" + joined(missing));
    });

    harness.addTest("MYT-750: a private overload does not hide the public one of a generic parent", []() {
        requireNoMissing("file:///myt750_private_beside.mt",
            "class Apple {}\n"
            "interface Taker {\n"
            "    function put(Apple a): int;\n"
            "}\n"
            "class Base {\n"
            "    public function put(Apple a): int { return 1; }\n"
            "}\n"
            "class Mid<U> extends Base {\n"
            "    private function put(U u): int { return 2; }\n"
            "}\n"
            "class Low extends Mid<Apple> implements Taker {}\n",
            "put(Apple) is inherited from Base");
    });

    harness.addTest("MYT-594: methods inherited through several levels satisfy the interface", []() {
        requireNoMissing("file:///myt594_multi_level.mt",
            "interface Runnable {\n"
            "    function run(): void;\n"
            "}\n"
            "class A {\n"
            "    public function run(): void {}\n"
            "}\n"
            "class B extends A {}\n"
            "class C extends B implements Runnable {}\n",
            "run() is inherited from the grandparent A");
    });

    harness.addTest("MYT-594: an inherited method is substituted through a generic chain", []() {
        requireNoMissing("file:///myt594_generic_chain.mt",
            "class Animal {}\n"
            "class Bag<T> {}\n"
            "interface Supplier<T> {\n"
            "    function get(): T;\n"
            "}\n"
            "class Base<X> {\n"
            "    private X v;\n"
            "    public function get(): X { return this.v; }\n"
            "}\n"
            "class Mid<Y> extends Base<Bag<Y>> {}\n"
            "class Leaf extends Mid<Animal> implements Supplier<Bag<Animal>> {}\n",
            "Base.get(): X is get(): Bag<Animal> seen from Leaf");
    });

    harness.addTest("MYT-594/595: a truly missing parent-interface method is reported once", []() {
        const auto missing = missingInterfaceMethods("file:///myt594_missing_parent.mt",
            "interface Named {\n"
            "    function name(): string;\n"
            "}\n"
            "interface Shape extends Named {\n"
            "    function area(): int;\n"
            "}\n"
            "class Base {\n"
            "    public function area(): int { return 1; }\n"
            "}\n"
            "class Sq extends Base implements Shape {}\n");
        require(missing.size() == 1 && missing[0].find("'name'") != std::string::npos,
            "only Named.name() is missing (area() is inherited), got:" + joined(missing));
    });

    harness.addTest("MYT-594: an inherited abstract method does not satisfy a concrete class", []() {
        const auto missing = missingInterfaceMethods("file:///myt594_abstract_concrete.mt",
            "interface Shape {\n"
            "    function area(): int;\n"
            "    function name(): string;\n"
            "}\n"
            "abstract class AB {\n"
            "    public abstract function area(): int;\n"
            "    public abstract function name(): string;\n"
            "}\n"
            "class Sq extends AB implements Shape {}\n");
        require(missing.size() == 2,
            "concrete Sq has only abstract providers for area() and name(), got:" + joined(missing));
    });

    harness.addTest("MYT-594: an inherited abstract method satisfies an abstract class", []() {
        requireNoMissing("file:///myt594_abstract_abstract.mt",
            "interface Shape {\n"
            "    function area(): int;\n"
            "    function name(): string;\n"
            "}\n"
            "abstract class AB {\n"
            "    public abstract function area(): int;\n"
            "    public abstract function name(): string;\n"
            "}\n"
            "abstract class Mid extends AB implements Shape {}\n",
            "abstract Mid may leave the abstract declarations to subclasses");
    });

    harness.addTest("MYT-594: an Object method satisfies the interface", []() {
        requireNoMissing("file:///myt594_object.mt",
            "interface Printable {\n"
            "    function toString(): string;\n"
            "}\n"
            "class P implements Printable {}\n",
            "every class inherits toString(): string from Object");
    });
}

} // namespace mtype::lsp::test
