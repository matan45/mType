// MYT-652: a project compiles each file through a bundle that only imports
// it, so Lombok did nothing in a project or .mtcLib build.
@Data
@Builder
class Person {
    private string name;
    private int age;
}
