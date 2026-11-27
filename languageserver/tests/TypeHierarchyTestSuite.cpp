#include "TypeHierarchyTestSuite.hpp"

#include "../src/DocumentManager.hpp"
#include "../src/analysis/TypeHierarchy.hpp"
#include "../../mType/environment/registry/ClassDefinition.hpp"
#include "../../mType/environment/registry/ClassRegistry.hpp"
#include "../../mType/environment/registry/InterfaceDefinition.hpp"
#include "../../mType/environment/registry/InterfaceRegistry.hpp"
#include "../../mType/environment/registry/MethodDefinition.hpp"
#include "TestFixtures.hpp"

#include <algorithm>
#include <memory>
#include <string>
#include <vector>

namespace mtype::lsp::test {

namespace {

using analysis::ClassLink;
using analysis::InterfaceLink;
using analysis::MemberScope;
using analysis::MethodHit;
using analysis::TypeHierarchy;

const char* kUri = "file:///type_hierarchy.mt";

// Members are `public` unless a test is about access — the LSP reads the
// declared modifier and the parser default is PRIVATE.
const char* kClassSource =
    "class Animal {\n"
    "    public string name;\n"
    "    protected int age;\n"
    "    public function speak(): void {}\n"
    "    private function secret(): void {}\n"
    "}\n"
    "class Dog extends Animal {\n"
    "    public function speak(): void {}\n"
    "    public function speak(int times): void {}\n"
    "    public static function create(): Dog { return new Dog(); }\n"
    "}\n"
    "class Puppy extends Dog {\n"
    "}\n"
    "class Apple {\n"
    "}\n"
    "class Box<T> {\n"
    "    public T value;\n"
    "    public function get(): T { return this.value; }\n"
    "}\n"
    "class Mid<X> extends Box<X> {\n"
    "}\n"
    "class AppleBox extends Mid<Apple> {\n"
    "}\n"
    "interface Named {\n"
    "    function name(): string;\n"
    "}\n"
    "interface Shape extends Named {\n"
    "    function area(): int;\n"
    "}\n"
    "abstract class Base implements Shape {\n"
    "    public abstract function area(): int;\n"
    "}\n"
    "class Square implements Shape {\n"
    "    public function name(): string { return \"sq\"; }\n"
    "    public function area(): int { return 4; }\n"
    "}\n";

// Diamond D -> {C, L}, C -> B -> A, L -> A; plus P<T> <- Q (P<Impl>).
const char* kInterfaceSource =
    "interface A {\n"
    "    function a(): void;\n"
    "}\n"
    "interface B extends A {\n"
    "    function b(): void;\n"
    "}\n"
    "interface C extends B {\n"
    "    function c(): void;\n"
    "}\n"
    "interface L extends A {\n"
    "    function l(): void;\n"
    "}\n"
    "interface D extends C, L {\n"
    "    function d(): void;\n"
    "}\n"
    "class Impl {\n"
    "}\n"
    "interface P<T> {\n"
    "    function get(): T;\n"
    "}\n"
    "interface Q extends P<Impl> {\n"
    "    function q(): void;\n"
    "}\n";

std::unique_ptr<DocumentManager> openFixture(const std::string& source) {
    auto docMgr = makeDocManager(kUri, source);
    auto* doc = docMgr->getDocument(kUri);
    require(doc != nullptr && doc->isParsed && doc->environment != nullptr,
        "fixture should parse into an environment");
    return docMgr;
}

TypeHierarchy hierarchyOf(DocumentManager& docMgr) {
    return TypeHierarchy(*docMgr.getDocument(kUri)->environment);
}

std::vector<ClassLink> classChain(const TypeHierarchy& hierarchy, const std::string& start) {
    std::vector<ClassLink> chain;
    hierarchy.forEachClass(start, [&](const ClassLink& link) {
        chain.push_back(link);
        return true;
    });
    return chain;
}

std::vector<std::string> chainNames(const std::vector<ClassLink>& chain) {
    std::vector<std::string> names;
    for (const auto& link : chain) names.push_back(link.cls->getName());
    return names;
}

std::vector<std::string> interfaceOrder(const TypeHierarchy& hierarchy, const std::string& root) {
    std::vector<std::string> order;
    hierarchy.forEachInterface(root, [&](const InterfaceLink& link) {
        order.push_back(link.iface->getName());
    });
    return order;
}

int indexOf(const std::vector<std::string>& names, const std::string& name) {
    auto it = std::find(names.begin(), names.end(), name);
    return it == names.end() ? -1 : static_cast<int>(it - names.begin());
}

const MethodHit* findHit(const std::vector<MethodHit>& hits, const std::string& name) {
    auto it = std::find_if(hits.begin(), hits.end(),
        [&](const MethodHit& hit) { return hit.name == name; });
    return it == hits.end() ? nullptr : &(*it);
}

bool hasOwner(const std::vector<MethodHit>& hits, const std::string& owner) {
    return std::any_of(hits.begin(), hits.end(),
        [&](const MethodHit& hit) { return hit.owner == owner; });
}

std::shared_ptr<runtimeTypes::klass::ClassDefinition> makeClass(
    const std::string& name, const std::string& parent) {
    auto cls = std::make_shared<runtimeTypes::klass::ClassDefinition>(name);
    if (!parent.empty()) cls->setParentClassName(parent);
    return cls;
}

void registerChainTests(LspTestHarness& harness) {

    harness.addTest("class chain walks most-derived first and ends at Object", []() {
        auto docMgr = openFixture(kClassSource);
        auto chain = classChain(hierarchyOf(*docMgr), "Puppy");
        const std::vector<std::string> expected{"Puppy", "Dog", "Animal", "Object"};
        require(chainNames(chain) == expected, "expected Puppy -> Dog -> Animal -> Object");
        for (int i = 0; i < static_cast<int>(chain.size()); ++i) {
            require(chain[i].depth == i, "depth should count up from the start class");
        }
    });

    harness.addTest("generic args compose through an intermediate generic parent", []() {
        auto docMgr = openFixture(kClassSource);
        auto chain = classChain(hierarchyOf(*docMgr), "AppleBox");
        const std::vector<std::string> expected{"AppleBox", "Mid", "Box", "Object"};
        require(chainNames(chain) == expected, "expected AppleBox -> Mid -> Box -> Object");
        require(chain[1].typeArgs.at("X") == "Apple", "Mid<X> should bind X = Apple");
        require(chain[2].typeArgs.at("T") == "Apple",
            "Box<T> reached through Mid<X> extends Box<X> should bind T = Apple");
    });

    harness.addTest("generic args on the start type seed its bindings", []() {
        auto docMgr = openFixture(kClassSource);
        auto hits = hierarchyOf(*docMgr).methods("Box<Apple>", MemberScope::Instance);
        const auto* get = findHit(hits, "get");
        require(get != nullptr, "Box<Apple> should list get()");
        require(get->returnType == "Apple", "get() on Box<Apple> should return Apple, got " + get->returnType);
    });

    harness.addTest("unresolved parent continues straight to Object", []() {
        auto docMgr = openFixture("class Orphan extends Ghost {\n}\n");
        auto chain = classChain(hierarchyOf(*docMgr), "Orphan");
        const std::vector<std::string> expected{"Orphan", "Object"};
        require(chainNames(chain) == expected, "a missing parent should not end the walk before Object");
    });

    harness.addTest("inheritance cycle is walked once", []() {
        auto classes = std::make_shared<environment::registry::ClassRegistry>();
        classes->registerClass("A", makeClass("A", "B"));
        classes->registerClass("B", makeClass("B", "A"));
        TypeHierarchy hierarchy(classes, nullptr);
        const std::vector<std::string> expected{"A", "B"};
        require(chainNames(classChain(hierarchy, "A")) == expected, "cycle A <-> B should stop after B");
    });

    harness.addTest("walk stops at the depth guard", []() {
        auto classes = std::make_shared<environment::registry::ClassRegistry>();
        constexpr int kChainLength = 40;
        for (int i = 0; i < kChainLength; ++i) {
            const std::string parent = i + 1 < kChainLength ? "C" + std::to_string(i + 1) : "";
            classes->registerClass("C" + std::to_string(i), makeClass("C" + std::to_string(i), parent));
        }
        TypeHierarchy hierarchy(classes, nullptr);
        auto names = chainNames(classChain(hierarchy, "C0"));
        require(static_cast<int>(names.size()) == TypeHierarchy::kMaxDepth + 1,
            "expected kMaxDepth + 1 links, got " + std::to_string(names.size()));
        require(indexOf(names, "Object") == -1, "a capped walk must not reach Object");
    });

    harness.addTest("parentOf strips generic args and defaults to Object", []() {
        auto docMgr = openFixture(kClassSource);
        auto hierarchy = hierarchyOf(*docMgr);
        require(hierarchy.parentOf("Dog") == "Animal", "Dog's parent is Animal");
        require(hierarchy.parentOf("AppleBox") == "Mid", "AppleBox extends Mid<Apple> -> Mid");
        require(hierarchy.parentOf("Animal") == "Object", "no extends -> Object");
        require(hierarchy.parentOf("Object").empty(), "Object has no parent");
        require(hierarchy.parentOf("Nope").empty(), "unknown class has no parent");
    });

    harness.addTest("isSameOrSubclass follows the by-name chain", []() {
        auto docMgr = openFixture(kClassSource);
        auto hierarchy = hierarchyOf(*docMgr);
        require(hierarchy.isSameOrSubclass("Puppy", "Animal"), "Puppy is an Animal");
        require(hierarchy.isSameOrSubclass("Dog", "Dog"), "a class is its own lineage");
        require(hierarchy.isSameOrSubclass("Dog", "Object"), "every class is an Object");
        require(!hierarchy.isSameOrSubclass("Animal", "Dog"), "a parent is not a subclass");
        require(!hierarchy.isSameOrSubclass("Dog", "Apple"), "unrelated classes");
    });
}

void registerObjectTests(LspTestHarness& harness) {

    harness.addTest("implicit Object has four public methods without this", []() {
        TypeHierarchy hierarchy(nullptr, nullptr);
        auto object = hierarchy.findClass("Object");
        require(object != nullptr, "Object must resolve even without a registry");
        const auto& methods = object->getInstanceMethods();
        require(methods.size() == 4, "expected toString, equals, hashCode, getClass");
        for (const auto& [name, overloads] : methods) {
            require(overloads.size() == 1, name + " should have one overload");
            const auto& method = overloads.front();
            require(method->getAccessModifier() == ast::AccessModifier::PUBLIC, name + " should be public");
            for (const auto& [paramName, type] : method->getParametersWithTypes()) {
                require(paramName != "this", name + " must not carry a this parameter");
            }
        }
        auto hits = hierarchy.methods("Object", MemberScope::Instance);
        require(findHit(hits, "getClass") && findHit(hits, "getClass")->returnType == "Class",
            "getClass() returns the reflection Class");
        require(findHit(hits, "toString") && findHit(hits, "toString")->returnType == "string",
            "toString() returns string");
        const auto* equals = findHit(hits, "equals");
        require(equals && equals->params.size() == 1 && equals->params[0].first == "other"
                && equals->params[0].second == "Object",
            "equals takes (Object other)");
    });

    harness.addTest("a registry Object wins over the implicit one", []() {
        auto classes = std::make_shared<environment::registry::ClassRegistry>();
        auto object = makeClass("Object", "");
        object->addInstanceMethod("custom", std::make_shared<runtimeTypes::klass::MethodDefinition>(
            "custom", value::ValueType::VOID,
            std::vector<std::pair<std::string, value::ParameterType>>{},
            nullptr, false, ast::AccessModifier::PUBLIC));
        classes->registerClass("Object", object);
        TypeHierarchy hierarchy(classes, nullptr);
        require(hierarchy.findClass("Object") == object, "the registered Object should be returned");
        require(findHit(hierarchy.methods("Object", MemberScope::Instance), "custom") != nullptr,
            "the registered Object's members should be listed");
    });

    harness.addTest("null registries resolve nothing but Object", []() {
        TypeHierarchy hierarchy(nullptr, nullptr);
        require(!hierarchy.isKnownType("Dog"), "no registry -> no Dog");
        require(hierarchy.methods("Dog", MemberScope::Instance).empty(), "no methods for unknown types");
        require(hierarchy.fields("Dog", MemberScope::Instance).empty(), "no fields for unknown types");
        require(hierarchy.isKnownType("Object"), "Object is always known");
    });
}

void registerInterfaceTests(LspTestHarness& harness) {

    harness.addTest("forEachInterface visits a diamond once, child before parent", []() {
        auto docMgr = openFixture(kInterfaceSource);
        auto order = interfaceOrder(hierarchyOf(*docMgr), "D");
        require(order.size() == 5, "expected D, C, B, L, A exactly once each");
        require(indexOf(order, "D") < indexOf(order, "C"), "D before C");
        require(indexOf(order, "D") < indexOf(order, "L"), "D before L");
        require(indexOf(order, "C") < indexOf(order, "B"), "C before B");
        require(indexOf(order, "B") < indexOf(order, "A"), "B before A");
        require(indexOf(order, "L") < indexOf(order, "A"), "L before A");
    });

    harness.addTest("forEachInterface substitutes extends-clause generic args", []() {
        auto docMgr = openFixture(kInterfaceSource);
        auto hierarchy = hierarchyOf(*docMgr);
        bool sawP = false;
        hierarchy.forEachInterface("Q", [&](const InterfaceLink& link) {
            if (link.iface->getName() != "P") return;
            sawP = true;
            require(link.typeArgs.count("T") && link.typeArgs.at("T") == "Impl", "P<T> via Q should bind T = Impl");
        });
        require(sawP, "Q should reach P");
        auto hits = hierarchy.methods("Q", MemberScope::Instance);
        const auto* get = findHit(hits, "get");
        require(get != nullptr, "Q should list P.get()");
        require(get->owner == "P" && get->returnType == "Impl",
            "Q.get() should render as P.get(): Impl, got " + get->owner + ".get(): " + get->returnType);
    });

    harness.addTest("interface receivers list the extends graph but not Object", []() {
        auto docMgr = openFixture(kClassSource);
        auto hits = hierarchyOf(*docMgr).methods("Shape", MemberScope::Instance);
        require(findHit(hits, "area") && findHit(hits, "area")->owner == "Shape", "area() from Shape");
        require(findHit(hits, "name") && findHit(hits, "name")->owner == "Named", "name() from Named");
        require(findHit(hits, "toString") == nullptr, "interfaces do not inherit Object members");
    });

    harness.addTest("abstract classes also list their interfaces' methods", []() {
        auto docMgr = openFixture(kClassSource);
        auto hierarchy = hierarchyOf(*docMgr);
        auto hits = hierarchy.methods("Base", MemberScope::Instance);
        require(findHit(hits, "name") && findHit(hits, "name")->owner == "Named",
            "unimplemented Named.name() should be listed on abstract Base");
        require(findHit(hits, "area") && findHit(hits, "area")->owner == "Base",
            "Base's own abstract area() should win over Shape.area()");
        auto concrete = hierarchy.methods("Square", MemberScope::Instance);
        require(!hasOwner(concrete, "Named") && !hasOwner(concrete, "Shape"),
            "a concrete class lists only its class chain");
    });
}

void registerMemberTests(LspTestHarness& harness) {

    harness.addTest("override collapses into the most-derived declaration", []() {
        auto docMgr = openFixture(kClassSource);
        auto hierarchy = hierarchyOf(*docMgr);
        auto speak = hierarchy.methodsNamed("Puppy", "speak", MemberScope::Instance);
        require(speak.size() == 2, "Dog's speak() overrides Animal's; speak(int) is a second overload");
        require(speak[0].owner == "Dog" && speak[1].owner == "Dog", "both overloads are owned by Dog");
        auto secret = hierarchy.methodsNamed("Puppy", "secret", MemberScope::Instance);
        require(secret.size() == 1 && secret[0].owner == "Animal",
            "visibility is not filtered here; secret() is owned by Animal");
    });

    harness.addTest("static scope covers the receiver class only", []() {
        auto docMgr = openFixture(kClassSource);
        auto hierarchy = hierarchyOf(*docMgr);
        require(hierarchy.methods("Puppy", MemberScope::Static).empty(),
            "Puppy:: must not list Dog's statics (runtime resolves Child::m in Child only)");
        auto dogStatics = hierarchy.methods("Dog", MemberScope::Static);
        require(dogStatics.size() == 1 && dogStatics[0].name == "create", "Dog:: lists create()");
    });

    harness.addTest("inherited fields carry substituted generic types", []() {
        auto docMgr = openFixture(kClassSource);
        auto hierarchy = hierarchyOf(*docMgr);
        auto value = hierarchy.fieldNamed("AppleBox", "value", MemberScope::Instance);
        require(value.has_value(), "AppleBox inherits Box.value");
        require(value->owner == "Box" && value->type == "Apple",
            "value should be owned by Box with type Apple, got " + value->owner + ": " + value->type);
        require(hierarchy.fieldNamed("Puppy", "name", MemberScope::Instance).has_value(),
            "Puppy inherits Animal.name");
    });

    harness.addTest("declaringTypeOf finds the owner along the hierarchy", []() {
        auto docMgr = openFixture(kClassSource);
        auto hierarchy = hierarchyOf(*docMgr);
        require(hierarchy.declaringTypeOf("Puppy", "speak") == "Dog", "speak is declared on Dog");
        require(hierarchy.declaringTypeOf("Puppy", "name") == "Animal", "name is declared on Animal");
        require(hierarchy.declaringTypeOf("Puppy", "toString") == "Object", "toString comes from Object");
        require(hierarchy.declaringTypeOf("Puppy", "nope").empty(), "unknown member");
    });

    harness.addTest("queries never link ClassDefinition parents", []() {
        // The @Override checker (MT-W2002) stays quiet in the LSP only
        // because getParentClass() is null; TypeHierarchy must keep it so.
        auto docMgr = openFixture(kClassSource);
        auto hierarchy = hierarchyOf(*docMgr);
        for (const char* type : {"Puppy", "AppleBox", "Base", "Square"}) {
            (void)hierarchy.methods(type, MemberScope::Instance);
            (void)hierarchy.fields(type, MemberScope::Instance);
            (void)hierarchy.isSameOrSubclass(type, "Object");
        }
        auto classes = docMgr->getDocument(kUri)->environment->getClassRegistry();
        for (const char* name : {"Puppy", "Dog", "Animal", "AppleBox", "Mid", "Box", "Base"}) {
            auto cls = classes->findClass(name);
            require(cls != nullptr, std::string(name) + " should be registered");
            require(cls->getParentClass() == nullptr, std::string(name) + " must stay unlinked");
        }
    });
}

} // namespace

void TypeHierarchyTestSuite::registerTests(LspTestHarness& harness) {
    registerChainTests(harness);
    registerObjectTests(harness);
    registerInterfaceTests(harness);
    registerMemberTests(harness);
}

} // namespace mtype::lsp::test
